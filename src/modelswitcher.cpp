#include "modelswitcher.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QUrl>

#include <winsock2.h>
#include <windows.h>
#include <dxgi.h>
#include <iphlpapi.h>
#include <tlhelp32.h>
#include <wrl/client.h>

#include <algorithm>
#include <utility>

namespace {

constexpr int kBatchPort = 11436;                 // used by the start-....cmd files
constexpr qint64 kFreeTimeoutMs = 30'000;
constexpr qint64 kLoadTimeoutMs = 300'000;
constexpr int kSpeedIntervalMs = 1'000;
constexpr qint64 kSpeedWindowMs = 2'000;          // the current speed is measured over this time
constexpr qint64 kHistoryMs = 1'800'000;           // the longest time frame of the graph
constexpr int kMaxPoints = 300;                    // in the graph
constexpr int kMinSessionSamples = 3;             // seconds of writing before the average counts
constexpr int kUsageIntervalMs = 1'000;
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

// Name and PID of a running program with one of these names, or an empty string.
QString runningEngine(const QStringList &names)
{
    QString found;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
        return found;
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    for (BOOL ok = Process32FirstW(snapshot, &entry); ok && found.isEmpty(); ok = Process32NextW(snapshot, &entry)) {
        const QString name = QString::fromWCharArray(entry.szExeFile).toLower();
        if (names.contains(name))
            found = QStringLiteral("%1 (PID %2)").arg(name).arg(entry.th32ProcessID);
    }
    CloseHandle(snapshot);
    return found;
}

// The usage readers return -1 when there is no reading.

// Average over all cores since the previous call.
int readCpuPercent()
{
    static quint64 lastIdle = 0;
    static quint64 lastTotal = 0;
    FILETIME idleTime, kernelTime, userTime;
    if (!GetSystemTimes(&idleTime, &kernelTime, &userTime))
        return -1;
    const auto ticks = [](const FILETIME &time) { return quint64(time.dwHighDateTime) << 32 | time.dwLowDateTime; };
    const quint64 idle = ticks(idleTime);
    const quint64 total = ticks(kernelTime) + ticks(userTime);  // the kernel time includes the idle time
    const quint64 idleSpan = idle - std::exchange(lastIdle, idle);
    const quint64 previousTotal = std::exchange(lastTotal, total);
    if (previousTotal == 0 || total <= previousTotal)
        return -1;
    return qBound(0, qRound(100.0 - 100.0 * double(idleSpan) / double(total - previousTotal)), 100);
}

// The first NVIDIA card (NVML) or AMD Radeon card (ADL), read through the installed graphics driver.
int readNvidiaGpuPercent()
{
    struct Utilization { unsigned int gpu, memory; };
    using Init = int (*)();
    using GetHandle = int (*)(unsigned int, void **);
    using GetUtilization = int (*)(void *, Utilization *);
    static GetUtilization getUtilization = nullptr;
    static void *const device = []() -> void * {
        const HMODULE nvml = LoadLibraryExW(L"nvml.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!nvml)
            return nullptr;
        const auto init = reinterpret_cast<Init>(GetProcAddress(nvml, "nvmlInit_v2"));
        const auto getHandle = reinterpret_cast<GetHandle>(GetProcAddress(nvml, "nvmlDeviceGetHandleByIndex_v2"));
        getUtilization = reinterpret_cast<GetUtilization>(GetProcAddress(nvml, "nvmlDeviceGetUtilizationRates"));
        void *handle = nullptr;
        if (!init || !getHandle || !getUtilization || init() != 0 || getHandle(0, &handle) != 0)
            return nullptr;
        return handle;
    }();
    Utilization utilization{};
    return device && getUtilization(device, &utilization) == 0 ? int(utilization.gpu) : -1;
}

void *__stdcall adlAlloc(int size)
{
    return size > 0 ? std::malloc(std::size_t(size)) : nullptr;
}

int readAmdGpuPercent()
{
    constexpr int kAdlMaxPath = 256;
    constexpr int kAdlPmLogMaxSensors = 256;
    constexpr int kAdlPmLogActivityGfx = 19;    // ADL_PMLOG_INFO_ACTIVITY_GFX

    struct AdapterInfo
    {
        int size;
        int adapterIndex;
        char udid[kAdlMaxPath];
        int busNumber;
        int deviceNumber;
        int functionNumber;
        int vendorId;
        char adapterName[kAdlMaxPath];
        char displayName[kAdlMaxPath];
        int present;
        int exist;
        char driverPath[kAdlMaxPath];
        char driverPathExt[kAdlMaxPath];
        char pnpString[kAdlMaxPath];
        int osDisplayIndex;
    };
    struct PmActivity
    {
        int size;
        int engineClock;
        int memoryClock;
        int vddc;
        int activityPercent;
        int currentPerformanceLevel;
        int currentBusSpeed;
        int currentBusLanes;
        int maximumBusLanes;
        int reserved;
    };
    struct SingleSensorData { int supported; int value; };
    struct PmLogDataOutput { int size; SingleSensorData sensors[kAdlPmLogMaxSensors]; };

    using AllocCallback = void *(__stdcall *)(int);
    using ControlCreate = int (*)(AllocCallback, int, void **);
    using NumberOfAdaptersGet = int (*)(void *, int *);
    using AdapterInfoGet = int (*)(void *, AdapterInfo *, int);
    using AdapterActiveGet = int (*)(void *, int, int *);
    using QueryPmLogDataGet = int (*)(void *, int, PmLogDataOutput *);
    using CurrentActivityGet = int (*)(void *, int, PmActivity *);

    struct AdlState
    {
        void *context = nullptr;
        int adapter = -1;
        QueryPmLogDataGet queryPmLog = nullptr;
        CurrentActivityGet queryActivity = nullptr;
    };

    static const AdlState state = []() -> AdlState {
        const HMODULE adl = LoadLibraryExW(L"atiadlxx.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!adl)
            return {};
        const auto create = reinterpret_cast<ControlCreate>(GetProcAddress(adl, "ADL2_Main_Control_Create"));
        const auto getCount = reinterpret_cast<NumberOfAdaptersGet>(GetProcAddress(adl, "ADL2_Adapter_NumberOfAdapters_Get"));
        const auto getInfos = reinterpret_cast<AdapterInfoGet>(GetProcAddress(adl, "ADL2_Adapter_AdapterInfo_Get"));
        const auto getActive = reinterpret_cast<AdapterActiveGet>(GetProcAddress(adl, "ADL2_Adapter_Active_Get"));
        const auto queryPmLog = reinterpret_cast<QueryPmLogDataGet>(GetProcAddress(adl, "ADL2_New_QueryPMLogData_Get"));
        const auto queryActivity = reinterpret_cast<CurrentActivityGet>(GetProcAddress(adl, "ADL2_Overdrive5_CurrentActivity_Get"));
        if (!create || !getCount || !getInfos || (!queryPmLog && !queryActivity))
            return {};

        void *context = nullptr;
        int count = 0;
        if (create(adlAlloc, 1, &context) != 0 || !context || getCount(context, &count) != 0 || count <= 0)
            return {};

        QList<AdapterInfo> infos(count);
        for (AdapterInfo &info : infos)
            info.size = sizeof(AdapterInfo);
        if (getInfos(context, infos.data(), int(count * sizeof(AdapterInfo))) != 0)
            return {};

        int fallback = -1;
        for (const AdapterInfo &info : std::as_const(infos)) {
            if (!info.present || !info.exist)
                continue;
            if (fallback < 0)
                fallback = info.adapterIndex;
            int active = 0;
            if (getActive && getActive(context, info.adapterIndex, &active) == 0 && active)
                return {context, info.adapterIndex, queryPmLog, queryActivity};
        }
        return fallback >= 0 ? AdlState{context, fallback, queryPmLog, queryActivity} : AdlState{};
    }();

    if (!state.context || state.adapter < 0)
        return -1;
    if (state.queryPmLog) {
        PmLogDataOutput data{};
        data.size = sizeof(data);
        if (state.queryPmLog(state.context, state.adapter, &data) == 0
            && data.sensors[kAdlPmLogActivityGfx].supported) {
            return qBound(0, data.sensors[kAdlPmLogActivityGfx].value, 100);
        }
    }
    if (state.queryActivity) {
        PmActivity activity{};
        activity.size = sizeof(activity);
        if (state.queryActivity(state.context, state.adapter, &activity) == 0)
            return qBound(0, activity.activityPercent, 100);
    }
    return -1;
}

int readGpuPercent()
{
    const int nvidia = readNvidiaGpuPercent();
    return nvidia >= 0 ? nvidia : readAmdGpuPercent();
}

int readMemoryPercent()
{
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    return GlobalMemoryStatusEx(&status) ? int(status.dwMemoryLoad) : -1;
}

// Only the model: "i9-9900K" from "Intel(R) Core(TM) i9-9900K CPU @ 3.60GHz",
// "Ryzen 7 9700X" from "AMD Ryzen 7 9700X 8-Core Processor".
QString processorModel()
{
    const QSettings key(QStringLiteral(R"(HKEY_LOCAL_MACHINE\HARDWARE\DESCRIPTION\System\CentralProcessor\0)"), QSettings::NativeFormat);
    static const QRegularExpression extra(QStringLiteral(
        R"(\((R|TM)\)|@.*|\bw(ith|/) Radeon.*|\b\d+th Gen\b|\b(Intel|AMD|CPU|Processor)\b|\b[\w-]+-Core\b|\bCore(?=\W+(TM\)\s*)?(i\d|Ultra)))"));
    return key.value(QStringLiteral("ProcessorNameString")).toString().remove(extra).simplified();
}

// The graphics card with the most memory, such as "RX 9070 XT", and its memory in GB.
// 131072 is 128K and 1048576 is 1M, but 200000 is 200K: round numbers count in thousands, the others in 1024s.
QString contextLabel(int tokens)
{
    const double unit = tokens % 1000 == 0 ? 1000 : 1024;
    const double thousands = tokens / unit;
    return thousands < unit ? QStringLiteral("%1K").arg(qRound(thousands))
                            : QStringLiteral("%1M").arg(QString::number(thousands / unit, 'g', 3));
}

QStringList graphicsSpecs()
{
    Microsoft::WRL::ComPtr<IDXGIFactory1> factory;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))))
        return {};
    DXGI_ADAPTER_DESC1 best{};
    Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
    for (UINT i = 0; SUCCEEDED(factory->EnumAdapters1(i, &adapter)); ++i) {
        DXGI_ADAPTER_DESC1 card{};
        if (SUCCEEDED(adapter->GetDesc1(&card)) && !(card.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
            && card.DedicatedVideoMemory > best.DedicatedVideoMemory) {
            best = card;
        }
    }
    if (!best.DedicatedVideoMemory)
        return {};
    static const QRegularExpression extra(QStringLiteral(R"(\((R|TM)\)|\b(NVIDIA|GeForce|AMD|Radeon|Intel|GPU)\b)"));
    // Windows reports slightly less than the card has, such as 15.9 GB.
    return {QString::fromWCharArray(best.Description).remove(extra).simplified(),
            QStringLiteral("%1 GB VRAM").arg(qRound(double(best.DedicatedVideoMemory) / (1 << 30)))};
}

} // namespace

ModelSwitcher::ModelSwitcher(QObject *parent) : QObject(parent)
{
    m_network.setTransferTimeout(10'000);
    connect(&m_timer, &QTimer::timeout, this, [this] { if (m_tick) m_tick(); });
    connect(&m_speedTimer, &QTimer::timeout, this, &ModelSwitcher::updateSpeed);
    m_clock.start();
    connect(&m_usageTimer, &QTimer::timeout, this, &ModelSwitcher::updateUsage);
    m_usageTimer.start(kUsageIntervalMs);
    updateUsage();

    // The build copies the model lists next to the program. The logs and model files stay in the
    // project folder, which has the originals; a copy of the program elsewhere uses its own folder.
    const QStringList listNames{QStringLiteral("models.json"), QStringLiteral("models.*.json")};
    const QDir appDir(QCoreApplication::applicationDirPath());
    m_root = appDir.absolutePath();
    for (QDir dir = appDir; dir.cdUp(); ) {
        if (!dir.entryList(listNames, QDir::Files).isEmpty()) {
            m_root = dir.absolutePath();
            break;
        }
    }
    QDir(m_root).mkpath(QStringLiteral("logs"));

    // Each computer can have its own list, models.<computer name>.json. The others use models.json.
    const QString ownList = appDir.filePath(QStringLiteral("models.%1.json").arg(qEnvironmentVariable("COMPUTERNAME")));
    const QString sharedList = appDir.filePath(QStringLiteral("models.json"));
    QFile file(!QFile::exists(ownList) && QFile::exists(sharedList) ? sharedList : ownList);
    m_configPath = QDir::toNativeSeparators(appDir.relativeFilePath(file.fileName()));
    QJsonParseError error{};
    QJsonDocument document;
    QByteArray text;
    if (file.open(QIODevice::ReadOnly)) {
        text = file.readAll();
        document = QJsonDocument::fromJson(text, &error);
    }
    const QJsonArray list = document.array();
    if (!file.exists() || (file.isOpen() && text.trimmed().isEmpty()) || (document.isArray() && list.isEmpty())) {
        m_needsSetup = true;
        set(Idle, tr("No model loaded"));
        return;
    }
    if (list.isEmpty()) {
        const QString reason = !file.isOpen() ? file.errorString()
                             : error.error != QJsonParseError::NoError ? error.errorString() : tr("It is not a list of models.");
        set(Failed, tr("%1 could not be read. %2").arg(QDir::toNativeSeparators(file.fileName()), reason));
        return;
    }
    m_models = list.toVariantList();
    arrangeColumns();
    for (const QJsonValue &model : std::as_const(list)) {
        const QString engine = model[QStringLiteral("process")].toString().toLower();
        if (!engine.isEmpty() && !m_engines.contains(engine))
            m_engines.append(engine);
        const QJsonArray configs = model[QStringLiteral("configs")].toArray();
        for (const QJsonValue &config : configs) {
            QJsonObject setup = config.toObject();
            setup[QStringLiteral("name")] = model[QStringLiteral("name")];
            m_configs.insert(setup[QStringLiteral("id")].toString(), setup);
        }
    }
    loadRecordedSpeeds();
    loadLastUsed();
    set(Idle, tr("No model loaded"));
}

// One column for each context size that any model has. A model with two setups of the same size gets two columns for it.
void ModelSwitcher::arrangeColumns()
{
    struct Column { int tokens; QString label; };
    QList<Column> columns;
    const auto contextOf = [](const QVariant &setup) { return setup.toMap().value(QStringLiteral("context")).toInt(); };

    for (const QVariant &model : std::as_const(m_models)) {
        QHash<QString, int> used;
        const QVariantList setups = model.toMap().value(QStringLiteral("configs")).toList();
        for (const QVariant &setup : setups) {
            const QString label = contextLabel(contextOf(setup));
            const auto same = std::count_if(columns.cbegin(), columns.cend(), [&](const Column &c) { return c.label == label; });
            if (++used[label] > same)
                columns.append({contextOf(setup), label});
        }
    }
    std::stable_sort(columns.begin(), columns.end(), [](const Column &a, const Column &b) { return a.tokens < b.tokens; });
    for (const Column &column : std::as_const(columns))
        m_contextColumns.append(column.label);

    for (QVariant &entry : m_models) {
        QVariantMap model = entry.toMap();
        QVariantList setups = model.value(QStringLiteral("configs")).toList();
        QVariantList cells;
        for (const QString &label : std::as_const(m_contextColumns)) {
            const auto setup = std::find_if(setups.begin(), setups.end(),
                                            [&](const QVariant &s) { return contextLabel(contextOf(s)) == label; });
            cells.append(setup == setups.end() ? QVariant::fromValue(nullptr) : *setup);
            if (setup != setups.end())
                setups.erase(setup);
        }
        model[QStringLiteral("columns")] = cells;
        entry = model;
    }
}

ModelSwitcher::~ModelSwitcher()
{
    saveRecordedSpeeds();
    m_speedTimer.stop();
    if (m_speedReply)
        m_speedReply->disconnect(this);
    if (m_process)
        m_process->disconnect(this);
    closeJob();
    if (m_process)
        m_process->waitForFinished(5000);
}

void ModelSwitcher::activate(const QString &id)
{
    if (!m_configs.contains(id) || (m_state != Idle && m_state != Failed))
        return;
    m_nextId = id;
    freeMemory();
}

void ModelSwitcher::eject()
{
    if (!loaded())
        return;
    m_nextId.clear();
    freeMemory();
}

void ModelSwitcher::copySetupPrompt() const
{
    QFile file(QStringLiteral(":/docs/setup-prompt.txt"));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
        QGuiApplication::clipboard()->setText(QString::fromUtf8(file.readAll()));
}

void ModelSwitcher::openFolder(const QString &name) const
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(QCoreApplication::applicationDirPath() + QLatin1Char('/') + name));
}

QString ModelSwitcher::computerSpecs() const
{
    QStringList specs{processorModel()};
    specs += graphicsSpecs();
    specs.removeAll(QString());
    return specs.join(QStringLiteral(" · "));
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
    stopSpeed();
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
    stopSpeed();
    m_activeId.clear();
    set(Ejecting, m_nextId.isEmpty() ? tr("Ejecting...") : tr("Preparing..."));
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
        const QString engine = runningEngine(m_engines);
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

    // Strata reads its settings from a file: fill in the folders and save them next to the logs.
    QString profile;
    const QJsonObject settings = config[QStringLiteral("profile")].toObject();
    if (!settings.isEmpty()) {
        QFile out(QStringLiteral("%1/logs/%2.profile.json").arg(m_root, m_activeId));
        if (!out.open(QIODevice::WriteOnly))
            return fail(tr("%1 could not be written.").arg(QDir::toNativeSeparators(out.fileName())));
        out.write(expand(QString::fromUtf8(QJsonDocument(settings).toJson())).toUtf8());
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
    set(Loading, tr("Loading %1...").arg(shortLabel()));
    m_tick = [this] { checkHealth(); };
    m_timer.start(500);
}

void ModelSwitcher::checkHealth()
{
    if (m_since.hasExpired(kLoadTimeoutMs))
        return fail(tr("%1 did not finish loading in 5 minutes.").arg(shortLabel()));
    set(Loading, tr("Loading %1... %2 s").arg(shortLabel()).arg(m_since.elapsed() / 1000));

    const QJsonObject config = m_configs.value(m_activeId);
    const QUrl url(QStringLiteral("http://127.0.0.1:%1%2").arg(config[QStringLiteral("port")].toInt())
                       .arg(config[QStringLiteral("health")].toString()));
    QNetworkReply *reply = m_network.get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply, server = m_process] {
        reply->deleteLater();
        if (m_state != Loading || server != m_process || reply->error() != QNetworkReply::NoError)
            return;
        m_timer.stop();
        saveLastUsed();
        set(Ready, tr("%1 is ready").arg(shortLabel()));
        startSpeed();
    });
}

void ModelSwitcher::serverStopped()
{
    fail(tr("%1 stopped. %2").arg(shortLabel(), lastLogLine()));
}

void ModelSwitcher::startSpeed()
{
    m_history.clear();
    m_sessionSum = 0;
    m_sessionSamples = 0;
    m_speedTimer.start(kSpeedIntervalMs);
    emit speedChanged();
}

// The graph keeps its last values until the next model is ready.
void ModelSwitcher::stopSpeed()
{
    saveRecordedSpeeds();
    m_speedTimer.stop();
    if (m_speedReply) {
        m_speedReply->disconnect(this);
        connect(m_speedReply, &QNetworkReply::finished, m_speedReply, &QObject::deleteLater);
        m_speedReply->abort();
        m_speedReply = nullptr;
    }
    m_written.clear();
    m_speed = 0;
    emit speedChanged();
}

void ModelSwitcher::updateSpeed()
{
    const qint64 now = m_clock.elapsed();
    // llama-server answers late while it reads a long prompt; nothing is being written then.
    if (m_speedReply && now - m_askedAt > kSpeedWindowMs) {
        m_written.clear();
        m_speed = 0;
    }
    m_history.append({now, m_speed});
    while (now - m_history.first().ms > kHistoryMs)
        m_history.removeFirst();
    if (m_speed > 0)        // only the time spent writing counts
        recordSpeed();
    else
        saveRecordedSpeeds();
    emit speedChanged();

    if (m_speedReply)
        return;
    const QJsonObject config = m_configs.value(m_activeId);
    m_askedAt = now;
    m_speedReply = m_network.get(QNetworkRequest(QUrl(QStringLiteral("http://127.0.0.1:%1%2")
        .arg(config[QStringLiteral("port")].toInt()).arg(config[QStringLiteral("status")].toString()))));
    connect(m_speedReply, &QNetworkReply::finished, this, [this] {
        QNetworkReply *reply = std::exchange(m_speedReply, nullptr);
        reply->deleteLater();
        readSpeed(reply->readAll());    // no answer counts as not writing
    });
}

void ModelSwitcher::readSpeed(const QByteArray &answer)
{
    const QJsonDocument document = QJsonDocument::fromJson(answer);
    if (!document.isArray()) {          // Strata's /status has the speed itself
        m_speed = document[QStringLiteral("tokens_per_s")].toDouble();
        return;
    }

    // llama-server's /slots has the number of tokens written so far.
    const QJsonValue slot = document[0];
    const qint64 now = m_clock.elapsed();
    const int task = slot[QStringLiteral("id_task")].toInt(-1);
    const double count = slot[QStringLiteral("next_token")][0][QStringLiteral("n_decoded")].toDouble();
    if (task != m_task || !slot[QStringLiteral("is_processing")].toBool())
        m_written.clear();
    m_task = task;
    m_speed = 0;
    if (!slot[QStringLiteral("is_processing")].toBool() || count <= 0)
        return;
    m_written.append({now, count});
    while (now - m_written.first().ms > kSpeedWindowMs + kSpeedIntervalMs / 2)
        m_written.removeFirst();
    const Sample &first = m_written.first();
    if (now > first.ms)
        m_speed = qMax(0.0, (count - first.value) * 1000.0 / double(now - first.ms));
}

// Keeps the average speed of this session, from loading to ejecting, for the model's button.
void ModelSwitcher::recordSpeed()
{
    m_sessionSum += m_speed;
    ++m_sessionSamples;
    if (m_sessionSamples < kMinSessionSamples)
        return;
    m_recordedSpeeds[m_activeId] = m_sessionSum / m_sessionSamples;
    m_speedsUnsaved = true;
    emit recordedSpeedsChanged();
}

// Called when a reply ends, so that the speeds are still there after a restart.
void ModelSwitcher::saveRecordedSpeeds()
{
    if (!std::exchange(m_speedsUnsaved, false))
        return;
    QSaveFile file(recordedSpeedsPath());
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(QJsonObject::fromVariantMap(m_recordedSpeeds)).toJson());
        file.commit();
    }
}

void ModelSwitcher::loadRecordedSpeeds()
{
    QFile file(recordedSpeedsPath());
    if (!file.open(QIODevice::ReadOnly))
        return;     // nothing recorded yet
    const QJsonObject speeds = QJsonDocument::fromJson(file.readAll()).object();
    for (auto it = speeds.begin(); it != speeds.end(); ++it) {
        if (m_configs.contains(it.key()) && it.value().toDouble() > 0)
            m_recordedSpeeds.insert(it.key(), it.value().toDouble());
    }
}

QString ModelSwitcher::recordedSpeedsPath() const
{
    return m_root + QStringLiteral("/logs/speeds.json");
}

void ModelSwitcher::loadLastUsed()
{
    QFile file(lastUsedPath());
    if (!file.open(QIODevice::ReadOnly))
        return;     // no model used yet
    const QString id = QString::fromUtf8(file.readAll()).trimmed();
    if (m_configs.contains(id))
        m_lastUsedId = id;
}

void ModelSwitcher::saveLastUsed()
{
    m_lastUsedId = m_activeId;
    QSaveFile file(lastUsedPath());
    if (file.open(QIODevice::WriteOnly)) {
        file.write(m_lastUsedId.toUtf8());
        file.commit();
    }
}

QString ModelSwitcher::lastUsedPath() const
{
    return m_root + QStringLiteral("/logs/last-used.txt");
}

// The first sample in the last seconds.
QList<ModelSwitcher::Sample>::const_iterator ModelSwitcher::historyBegin(int seconds) const
{
    if (m_history.isEmpty())
        return m_history.cend();
    const qint64 start = m_history.last().ms - seconds * 1000LL;
    return std::find_if(m_history.cbegin(), m_history.cend(), [start](const Sample &sample) { return sample.ms >= start; });
}

double ModelSwitcher::averageSpeedOver(int seconds) const
{
    double sum = 0;
    int writing = 0;
    for (auto sample = historyBegin(seconds); sample != m_history.cend(); ++sample) {
        if (sample->value > 0) {
            sum += sample->value;
            ++writing;
        }
    }
    return writing ? sum / writing : 0;
}

// Long time frames have more samples than the graph has pixels, so neighbours are averaged into one point.
QList<QPointF> ModelSwitcher::speedHistory() const
{
    QList<QPointF> points;
    const qint64 step = (m_historySeconds + kMaxPoints - 1) / kMaxPoints * 1000LL;
    for (auto sample = historyBegin(m_historySeconds); sample != m_history.cend();) {
        // Groups start at fixed times, so the points don't change while the graph moves.
        const qint64 group = sample->ms / step;
        double age = 0;
        double value = 0;
        int count = 0;
        do {
            age += double(m_history.last().ms - sample->ms) / 1000.0;
            value += sample->value;
            ++count;
            ++sample;
        } while (step > kSpeedIntervalMs && sample != m_history.cend() && sample->ms / step == group);
        points.append({age / count, value / count});
    }
    return points;
}

void ModelSwitcher::setHistorySeconds(int seconds)
{
    seconds = qBound(1, seconds, int(kHistoryMs / 1000));
    if (seconds == m_historySeconds)
        return;
    m_historySeconds = seconds;
    emit speedChanged();
}

void ModelSwitcher::updateUsage()
{
    m_cpuPercent = readCpuPercent();
    m_gpuPercent = readGpuPercent();
    m_memoryPercent = readMemoryPercent();
    emit usageChanged();
}

void ModelSwitcher::closeJob()
{
    if (m_job) {
        TerminateJobObject(m_job, 0);
        CloseHandle(m_job);
        m_job = nullptr;
    }
}

// Replaces ${APP} with the folder that has logs and models, and ${NAME} with the environment variable NAME.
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

QString ModelSwitcher::shortLabel() const
{
    const QJsonObject config = m_configs.value(m_activeId);
    return QStringLiteral("%1 %2").arg(config[QStringLiteral("name")].toString(),
                                       contextLabel(config[QStringLiteral("context")].toInt()));
}
