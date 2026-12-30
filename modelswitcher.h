#pragma once

#include <QElapsedTimer>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QVariantList>
#include <functional>

// Runs at most one model server at a time. The servers and their settings are listed in config/models.json.
class ModelSwitcher : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList models READ models CONSTANT)
    Q_PROPERTY(QString activeId READ activeId NOTIFY changed)
    Q_PROPERTY(State state READ state NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)

public:
    enum State { Idle, Ejecting, Loading, Ready, Failed };
    Q_ENUM(State)

    explicit ModelSwitcher(QObject *parent = nullptr);
    ~ModelSwitcher() override;

    QVariantList models() const { return m_models; }
    QString activeId() const { return m_activeId; }
    State state() const { return m_state; }
    QString message() const { return m_message; }

    Q_INVOKABLE void activate(const QString &id);
    Q_INVOKABLE void eject();

signals:
    void changed();

private:
    void set(State state, const QString &message);
    void fail(const QString &message);
    void freeMemory();
    void unloadOllama();
    void waitUntilFree();
    void startServer();
    void checkHealth();
    void serverStopped();
    void closeJob();
    QString expand(QString text) const;
    QString label() const;
    QString logPath() const;
    QString lastLogLine() const;

    QString m_root;
    QVariantList m_models;
    QHash<QString, QJsonObject> m_configs;
    QString m_activeId;     // the model being loaded or running
    QString m_nextId;       // the model to load once the memory is free; empty when ejecting
    State m_state = Idle;
    QString m_message;
    QProcess *m_process = nullptr;
    void *m_job = nullptr;  // Windows job object: closing it stops the server and every process it started
    QNetworkAccessManager m_network;
    QTimer m_timer;
    std::function<void()> m_tick;
    QElapsedTimer m_since;
};
