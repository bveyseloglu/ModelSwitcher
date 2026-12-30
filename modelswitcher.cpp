#include "modelswitcher.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QRegularExpression>

#include <winsock2.h>
#include <windows.h>
#include <iphlpapi.h>
#include <tlhelp32.h>

namespace {

constexpr int kBatchPort = 11436;                 // used by the start-....cmd files
constexpr qint64 kFreeTimeoutMs = 30'000;
constexpr qint64 kLoadTimeoutMs = 300'000;
const QString kOllama = QStringLiteral("http://127.0.0.1:11434");

QString processName(DWORD pid)
{
    QString name;
    if (HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) {
        wchar_t path[MAX_PATH * 4];
        DWORD size = DWORD(std::size(path));
        if (QueryFullProcessImageNameW(process, 0, path, &size))
            name = QString::fromWCharArray(path, int(size)).section(QLatin1Char('\\'), -1).toLower();
        CloseHandle(process);
    }
    return name;
}

DWORD listenerPid(int port)
{
    ULONG size = 0;
    GetExtendedTcpTable(nullptr, &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_LISTENER, 0);
    QByteArray buffer(int(size) + 4096, Qt::Uninitialized);
    size = ULONG(buffer.size());
    if (GetExtendedTcpTable(buffer.data(), &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_LISTENER, 0) != NO_ERROR)
        return 0;
    const auto *table = reinterpret_cast<const MIB_TCPTABLE_OWNER_PID *>(buffer.constData());
    for (DWORD i = 0; i < table->dwNumEntries; ++i) {
        if (ntohs(u_short(table->table[i].dwLocalPort)) == port)
            return table->table[i].dwOwningPid;
    }
    return 0;
}

// Name and PID of any model engine that is running, or an empty string.
QString runningEngine()
{
    QString found;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
        return found;
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    for (BOOL ok = Process32FirstW(snapshot, &entry); ok && found.isEmpty(); ok = Process32NextW(snapshot, &entry)) {
        const QString name = QString::fromWCharArray(entry.szExeFile).toLower();
        if (name == QLatin1String("llama-server.exe") || name == QLatin1String("strata.exe")
            || name == QLatin1String("strata-nemochonk.exe"))
            found = QStringLiteral("%1 (PID %2)").arg(name).arg(entry.th32ProcessID);
    }
    CloseHandle(snapshot);
    return found;
}

} // namespace

ModelSwitcher::ModelSwitcher(QObject *parent) : QObject(parent)
{
    m_network.setTransferTimeout(10'000);
    connect(&m_timer, &QTimer::timeout, this, [this] { if (m_tick) m_tick(); });

    // The config folder is next to the program or in a folder above it.
    QDir dir(QCoreApplication::applicationDirPath());
    while (!dir.exists(QStringLiteral("config/models.json")) && dir.cdUp()) { }
    m_root = dir.absolutePath();
    dir.mkpath(QStringLiteral("logs"));

    QFile file(dir.filePath(QStringLiteral("config/models.json")));
    QJsonParseError error{};
    QJsonArray list;
    if (file.open(QIODevice::ReadOnly))
        list = QJsonDocument::fromJson(file.readAll(), &error).array();
    if (list.isEmpty()) {
        set(Failed, tr("config/models.json could not be read. %1").arg(error.errorString()));
        return;
    }
    m_models = list.toVariantList();
    for (const QJsonValue &model : std::as_const(list)) {
        const QJsonArray configs = model[QStringLiteral("configs")].toArray();
        for (const QJsonValue &config : configs)
            m_configs.insert(config[QStringLiteral("id")].toString(), config.toObject());
    }
    set(Idle, tr("No model loaded"));
}

ModelSwitcher::~ModelSwitcher()
{
    if (m_process)
        m_process->disconnect(this);
    closeJob();
    if (m_process)
        m_process->waitForFinished(5000);
}

void ModelSwitcher::activate(const QString &id)
{
    if (!m_configs.contains(id) || m_state == Ejecting || (id == m_activeId && m_state != Failed))
        return;
    m_nextId = id;
    freeMemory();
}

void ModelSwitcher::eject()
{
    if (m_state == Ejecting)
        return;
    m_nextId.clear();
    freeMemory();
}

void ModelSwitcher::set(State state, const QString &message)
{
    m_state = state;
    m_message = message;
    emit changed();
}

void ModelSwitcher::fail(const QString &message)
{
    m_timer.stop();
    if (m_process)
        m_process->disconnect(this);
    closeJob();
    m_activeId.clear();
    set(Failed, message);
}

// Stops whatever holds a model, like unload-models.cmd did: our own server, a server started
// by one of the batch files, and models loaded by Ollama. Ollama itself keeps running.
void ModelSwitcher::freeMemory()
{
    m_timer.stop();
    m_activeId.clear();
    set(Ejecting, tr("Ejecting..."));
    if (m_process) {
        m_process->disconnect(this);
        connect(m_process, &QProcess::finished, m_process, &QObject::deleteLater);
        if (m_process->state() == QProcess::NotRunning)
            m_process->deleteLater();
        m_process = nullptr;
    }
    closeJob();

    const DWORD pid = listenerPid(kBatchPort);
    if (pid && processName(pid) == QLatin1String("llama-server.exe")) {
        if (HANDLE process = OpenProcess(PROCESS_TERMINATE, FALSE, pid)) {
            TerminateProcess(process, 0);
            CloseHandle(process);
        }
    }
    unloadOllama();
}

void ModelSwitcher::unloadOllama()
{
    QNetworkReply *reply = m_network.get(QNetworkRequest(QUrl(kOllama + QStringLiteral("/api/ps"))));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        // If Ollama is not running there is no answer and nothing to unload.
        const QJsonArray loaded = QJsonDocument::fromJson(reply->readAll())[QStringLiteral("models")].toArray();
        for (const QJsonValue &model : loaded) {
            QNetworkRequest request(QUrl(kOllama + QStringLiteral("/api/generate")));
            request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
            const QJsonObject body{{QStringLiteral("model"), model[QStringLiteral("name")]}, {QStringLiteral("keep_alive"), 0}};
            QNetworkReply *unload = m_network.post(request, QJsonDocument(body).toJson());
            connect(unload, &QNetworkReply::finished, unload, &QObject::deleteLater);
        }
        waitUntilFree();
    });
}

void ModelSwitcher::waitUntilFree()
{
    m_since.start();
    m_tick = [this] {
        const QString engine = runningEngine();
        if (engine.isEmpty()) {
            m_timer.stop();
            if (m_nextId.isEmpty())
                set(Idle, tr("No model loaded"));
            else
                startServer();
        } else if (m_since.hasExpired(kFreeTimeoutMs)) {
            fail(tr("Another model is still running: %1. Close it, then try again.").arg(engine));
        }
    };
    m_timer.start(300);
}

void ModelSwitcher::startServer()
{
    m_activeId = std::exchange(m_nextId, QString());
    const QJsonObject config = m_configs.value(m_activeId);
    const int port = config[QStringLiteral("port")].toInt();
    if (listenerPid(port))
        return fail(tr("Port %1 is already used by another program.").arg(port));

    // Strata reads its settings from a file: fill in the folders and save a copy next to the logs.
    QString profile = config[QStringLiteral("profile")].toString();
    if (!profile.isEmpty()) {
        QFile in(m_root + QLatin1Char('/') + profile);
        QFile out(QStringLiteral("%1/logs/%2.profile.json").arg(m_root, m_activeId));
        if (!in.open(QIODevice::ReadOnly) || !out.open(QIODevice::WriteOnly))
            return fail(tr("%1 could not be prepared.").arg(profile));
        out.write(expand(QString::fromUtf8(in.readAll())).toUtf8());
        profile = out.fileName();
    }

    QStringList args;
    for (const QJsonValue &arg : config[QStringLiteral("args")].toArray())
        args << expand(arg.toString().replace(QLatin1String("${PROFILE}"), profile));
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("PYTHONDONTWRITEBYTECODE"), QStringLiteral("1"));
    const QJsonObject extra = config[QStringLiteral("env")].toObject();
    for (auto it = extra.begin(); it != extra.end(); ++it)
        environment.insert(it.key(), expand(it.value().toString()));

    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    m_job = CreateJobObjectW(nullptr, nullptr);
    if (!m_job || !SetInformationJobObject(m_job, JobObjectExtendedLimitInformation, &limits, sizeof(limits)))
        return fail(tr("Windows could not prepare the model process."));

    m_process = new QProcess(this);
    m_process->setProcessEnvironment(environment);
    m_process->setWorkingDirectory(m_root + QStringLiteral("/logs"));
    m_process->setProcessChannelMode(QProcess::MergedChannels);
    m_process->setStandardOutputFile(logPath());
    m_process->setStandardInputFile(QProcess::nullDevice());
    connect(m_process, &QProcess::finished, this, &ModelSwitcher::serverStopped);
    m_process->start(expand(config[QStringLiteral("program")].toString()), args);
    if (!m_process->waitForStarted())
        return fail(tr("The model server could not start: %1").arg(m_process->errorString()));

    HANDLE process = OpenProcess(PROCESS_SET_QUOTA | PROCESS_TERMINATE, FALSE, DWORD(m_process->processId()));
    const bool contained = process && AssignProcessToJobObject(m_job, process);
    if (process)
        CloseHandle(process);
    if (!contained) {
        m_process->kill();
        return fail(tr("Windows could not take control of the model process."));
    }

    m_since.start();
    set(Loading, tr("Loading %1...").arg(label()));
    m_tick = [this] { checkHealth(); };
    m_timer.start(500);
}

void ModelSwitcher::checkHealth()
{
    if (m_since.hasExpired(kLoadTimeoutMs))
        return fail(tr("%1 did not finish loading in 5 minutes.").arg(label()));
    set(Loading, tr("Loading %1... %2 s").arg(label()).arg(m_since.elapsed() / 1000));

    const QJsonObject config = m_configs.value(m_activeId);
    const QUrl url(QStringLiteral("http://127.0.0.1:%1%2").arg(config[QStringLiteral("port")].toInt())
                       .arg(config[QStringLiteral("health")].toString()));
    QNetworkReply *reply = m_network.get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply, server = m_process] {
        reply->deleteLater();
        if (m_state != Loading || server != m_process || reply->error() != QNetworkReply::NoError)
            return;
        m_timer.stop();
        set(Ready, tr("%1 is ready").arg(label()));
    });
}

void ModelSwitcher::serverStopped()
{
    fail(tr("%1 stopped. %2").arg(label(), lastLogLine()));
}

void ModelSwitcher::closeJob()
{
    if (m_job) {
        TerminateJobObject(m_job, 0);
        CloseHandle(m_job);
        m_job = nullptr;
    }
}

// Replaces ${APP} with this app's folder and ${NAME} with the environment variable NAME.
QString ModelSwitcher::expand(QString text) const
{
    static const QRegularExpression pattern(QStringLiteral(R"(\$\{(\w+)\})"));
    text.replace(QLatin1String("${APP}"), m_root);
    for (QRegularExpressionMatch match = pattern.match(text); match.hasMatch(); match = pattern.match(text)) {
        QString value = qEnvironmentVariable(match.captured(1).toLatin1().constData());
        if (match.captured(1) != QLatin1String("PATH"))
            value = QDir::fromNativeSeparators(value);
        text.replace(match.capturedStart(), match.capturedLength(), value);
    }
    return text;
}

QString ModelSwitcher::logPath() const
{
    return QStringLiteral("%1/logs/%2.log").arg(m_root, m_activeId);
}

QString ModelSwitcher::lastLogLine() const
{
    QFile file(logPath());
    if (!file.open(QIODevice::ReadOnly))
        return {};
    file.seek(qMax<qint64>(0, file.size() - 4096));
    const QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    return lines.isEmpty() ? QString() : lines.last().trimmed().left(300);
}

QString ModelSwitcher::label() const
{
    return m_configs.value(m_activeId)[QStringLiteral("label")].toString();
}
