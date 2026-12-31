#pragma once

#include <QElapsedTimer>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointF>
#include <QProcess>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <qqmlintegration.h>

#include <functional>

// Runs at most one model server at a time; "Switcher" in QML. The servers and their settings are listed in models.<computer name>.json or models.json.
class ModelSwitcher : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Switcher)
    QML_SINGLETON
    Q_PROPERTY(QVariantList models READ models CONSTANT)
    Q_PROPERTY(QStringList contextColumns READ contextColumns CONSTANT)
    Q_PROPERTY(bool needsSetup READ needsSetup CONSTANT)
    Q_PROPERTY(QString configPath READ configPath CONSTANT)
    Q_PROPERTY(QString qtVersion READ qtVersion CONSTANT)
    Q_PROPERTY(QString activeId READ activeId NOTIFY changed)
    Q_PROPERTY(QString activeLabel READ label NOTIFY changed)
    Q_PROPERTY(QString lastUsedId READ lastUsedId NOTIFY changed)
    Q_PROPERTY(State state READ state NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(bool loaded READ loaded NOTIFY changed)
    Q_PROPERTY(double speed READ speed NOTIFY speedChanged)
    Q_PROPERTY(double averageSpeed READ averageSpeed NOTIFY speedChanged)
    Q_PROPERTY(QList<QPointF> speedHistory READ speedHistory NOTIFY speedChanged)
    Q_PROPERTY(int historySeconds READ historySeconds WRITE setHistorySeconds NOTIFY speedChanged)
    Q_PROPERTY(QVariantMap recordedSpeeds READ recordedSpeeds NOTIFY recordedSpeedsChanged)
    Q_PROPERTY(int cpuPercent READ cpuPercent NOTIFY usageChanged)
    Q_PROPERTY(int gpuPercent READ gpuPercent NOTIFY usageChanged)
    Q_PROPERTY(int memoryPercent READ memoryPercent NOTIFY usageChanged)

public:
    enum State { Idle, Ejecting, Loading, Ready, Failed };
    Q_ENUM(State)

    explicit ModelSwitcher(QObject *parent = nullptr);
    ~ModelSwitcher() override;

    QVariantList models() const { return m_models; }                        // as in the list, plus "columns": the setup in each column, or null
    QStringList contextColumns() const { return m_contextColumns; }         // the context sizes of all models, such as 128K, smallest first
    bool needsSetup() const { return m_needsSetup; }                        // there is no model list yet, or it is empty
    QString qtVersion() const { return QString::fromLatin1(qVersion()); }
    QString configPath() const { return m_configPath; }                     // the model list, relative to the folder of the program
    QString activeId() const { return m_activeId; }
    QString label() const;                                                  // full name of the active model
    QString lastUsedId() const { return m_lastUsedId; }                     // the last model that was ready, also after a restart
    State state() const { return m_state; }
    QString message() const { return m_message; }
    bool loaded() const { return m_state == Loading || m_state == Ready; }  // there is a model to eject
    double speed() const { return m_speed; }                                // tokens per second right now
    double averageSpeed() const { return averageSpeedOver(m_historySeconds); }
    double averageSpeedOver(int seconds) const;                             // over the time spent writing in the last seconds
    QList<QPointF> speedHistory() const;                                    // x: seconds ago, y: tokens per second
    int historySeconds() const { return m_historySeconds; }                 // time frame of the graph and the average
    void setHistorySeconds(int seconds);
    QVariantMap recordedSpeeds() const { return m_recordedSpeeds; }         // setup id: average tokens per second in its last session
    // Usage of the whole computer by all programs; -1 when there is no reading.
    int cpuPercent() const { return m_cpuPercent; }
    int gpuPercent() const { return m_gpuPercent; }
    int memoryPercent() const { return m_memoryPercent; }
    QString logsPath() const { return m_root + QStringLiteral("/logs"); }

    Q_INVOKABLE void activate(const QString &id);
    Q_INVOKABLE void eject();
    Q_INVOKABLE void copySetupPrompt() const;                               // to the clipboard: tells an AI how to set up the app
    Q_INVOKABLE void openFolder(const QString &name) const;                 // next to the program: docs or licenses
    Q_INVOKABLE QString computerSpecs() const;                              // processor, graphics card and its memory, on one line

signals:
    void changed();
    void speedChanged();
    void usageChanged();
    void recordedSpeedsChanged();

private:
    struct Sample { qint64 ms; double value; };

    void set(State state, const QString &message);
    void fail(const QString &message);
    QString shortLabel() const;     // fits the status line
    void freeMemory();
    void unloadOllama();
    void waitUntilFree();
    void startServer();
    void checkHealth();
    void serverStopped();
    void startSpeed();
    void stopSpeed();
    void updateSpeed();
    void readSpeed(const QByteArray &answer);
    void arrangeColumns();
    void loadRecordedSpeeds();
    void recordSpeed();
    void saveRecordedSpeeds();
    QString recordedSpeedsPath() const;
    void loadLastUsed();
    void saveLastUsed();
    QString lastUsedPath() const;
    QList<Sample>::const_iterator historyBegin(int seconds) const;
    void updateUsage();
    void closeJob();
    QString expand(QString text) const;
    QString logPath() const;
    QString lastLogLine() const;

    QString m_root;
    QString m_configPath;
    QVariantList m_models;
    QStringList m_contextColumns;
    bool m_needsSetup = false;
    QHash<QString, QJsonObject> m_configs;
    QStringList m_engines{QStringLiteral("llama-server.exe")};   // programs that hold a model; the old cmd files used this one
    QString m_activeId;     // the model being loaded or running
    QString m_lastUsedId;
    QString m_nextId;       // the model to load once the memory is free; empty when ejecting
    State m_state = Idle;
    QString m_message;
    QProcess *m_process = nullptr;
    void *m_job = nullptr;  // Windows job object: closing it stops the server and every process it started
    QNetworkAccessManager m_network;
    QTimer m_timer;
    std::function<void()> m_tick;
    QElapsedTimer m_since;

    QTimer m_usageTimer;
    int m_cpuPercent = -1;
    int m_gpuPercent = -1;
    int m_memoryPercent = -1;

    QTimer m_speedTimer;
    QElapsedTimer m_clock;
    QNetworkReply *m_speedReply = nullptr;
    qint64 m_askedAt = 0;
    double m_speed = 0;
    QList<Sample> m_history;    // tokens per second, oldest first; always the longest time frame
    int m_historySeconds = 180;
    QList<Sample> m_written;    // token counts of the current reply (llama-server)
    int m_task = -1;            // the reply that m_written belongs to
    double m_sessionSum = 0;    // speeds since the model was loaded, one per second of writing
    int m_sessionSamples = 0;
    bool m_speedsUnsaved = false;
    QVariantMap m_recordedSpeeds;
};
