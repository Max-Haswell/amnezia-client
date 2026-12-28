#ifndef SERVERSPINGCONTROLLER_H
#define SERVERSPINGCONTROLLER_H

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QString>
#include <QVector>

class QTcpSocket;
class ServersController;
class QTimer;

class ServersPingController : public QObject
{
    Q_OBJECT

public:
    static constexpr int unavailable = -1;

    explicit ServersPingController(ServersController *serversController, QObject *parent = nullptr);

public slots:
    void start();
    void stop();

signals:
    void pingChanged(const QString &serverId, int pingMs);

private:
    struct Probe
    {
        QTcpSocket *socket = nullptr;
        QElapsedTimer elapsed;
        QString host;
        QVector<quint16> ports;
        int nextPortIndex = 0;
    };

    void probeServers();
    void startProbe(const QString &serverId, const QString &host, const QVector<quint16> &ports);
    void connectToNextPort(const QString &serverId);
    void tryNextPort(const QString &serverId);
    void finishProbe(const QString &serverId, int pingMs);
    void dropProbeSocket(Probe &probe);
    void abortProbes();

    ServersController *m_serversController = nullptr;
    QTimer *m_timer = nullptr;
    QHash<QString, Probe> m_probes;
    int m_activeRequests = 0;
};

#endif // SERVERSPINGCONTROLLER_H
