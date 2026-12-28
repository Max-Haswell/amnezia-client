#include "serversPingController.h"

#include <QTcpSocket>
#include <QTimer>

#include "core/controllers/serversController.h"
#include "core/models/containerConfig.h"
#include "core/models/protocolConfig.h"

namespace {
constexpr int probeIntervalMs = 1000;
constexpr int attemptTimeoutMs = 1000;
} // namespace

ServersPingController::ServersPingController(ServersController *serversController, QObject *parent)
    : QObject(parent), m_serversController(serversController)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(probeIntervalMs);
    connect(m_timer, &QTimer::timeout, this, &ServersPingController::probeServers);
}

void ServersPingController::start()
{
    ++m_activeRequests;

    if (m_timer->isActive()) {
        return;
    }

    m_timer->start();
    probeServers();
}

void ServersPingController::stop()
{
    if (m_activeRequests > 0) {
        --m_activeRequests;
    }
    if (m_activeRequests > 0) {
        return;
    }

    m_timer->stop();
    abortProbes();
}

void ServersPingController::probeServers()
{
    const QVector<ServerDescription> descriptions = m_serversController->buildServerDescriptions(false);

    for (const ServerDescription &description : descriptions) {
        if (m_probes.contains(description.serverId)) {
            continue;
        }

        QVector<quint16> ports;

        bool hasContainerPort = false;
        const int containerPort =
                m_serversController->getContainerConfig(description.serverId, description.defaultContainer)
                        .protocolConfig.port()
                        .toInt(&hasContainerPort);
        if (hasContainerPort && containerPort > 0) {
            ports.append(static_cast<quint16>(containerPort));
        }

        const ServerCredentials credentials = m_serversController->getServerCredentials(description.serverId);
        if (credentials.isValid() && !ports.contains(static_cast<quint16>(credentials.port))) {
            ports.append(static_cast<quint16>(credentials.port));
        }

        if (description.hostName.isEmpty() || ports.isEmpty()) {
            emit pingChanged(description.serverId, unavailable);
            continue;
        }

        startProbe(description.serverId, description.hostName, ports);
    }
}

void ServersPingController::startProbe(const QString &serverId, const QString &host, const QVector<quint16> &ports)
{
    Probe probe;
    probe.host = host;
    probe.ports = ports;

    m_probes.insert(serverId, probe);
    connectToNextPort(serverId);
}

void ServersPingController::connectToNextPort(const QString &serverId)
{
    const auto probe = m_probes.find(serverId);
    if (probe == m_probes.end()) {
        return;
    }

    auto *socket = new QTcpSocket(this);
    probe->socket = socket;
    probe->elapsed.start();

    auto *timeout = new QTimer(socket);
    timeout->setSingleShot(true);
    timeout->setInterval(attemptTimeoutMs);

    connect(socket, &QTcpSocket::connected, this, [this, serverId, socket]() {
        const auto current = m_probes.constFind(serverId);
        if (current == m_probes.constEnd() || current->socket != socket) {
            return;
        }
        finishProbe(serverId, qMax(1, static_cast<int>(current->elapsed.elapsed())));
    });
    connect(socket, &QAbstractSocket::errorOccurred, this, [this, serverId, socket](QAbstractSocket::SocketError) {
        const auto current = m_probes.constFind(serverId);
        if (current == m_probes.constEnd() || current->socket != socket) {
            return;
        }
        tryNextPort(serverId);
    });
    connect(timeout, &QTimer::timeout, this, [this, serverId, socket]() {
        const auto current = m_probes.constFind(serverId);
        if (current == m_probes.constEnd() || current->socket != socket) {
            return;
        }
        tryNextPort(serverId);
    });

    timeout->start();
    socket->connectToHost(probe->host, probe->ports.value(probe->nextPortIndex));
}

void ServersPingController::tryNextPort(const QString &serverId)
{
    const auto probe = m_probes.find(serverId);
    if (probe == m_probes.end()) {
        return;
    }

    dropProbeSocket(*probe);

    ++probe->nextPortIndex;
    if (probe->nextPortIndex >= probe->ports.size()) {
        finishProbe(serverId, unavailable);
        return;
    }

    connectToNextPort(serverId);
}

void ServersPingController::finishProbe(const QString &serverId, int pingMs)
{
    const auto probe = m_probes.find(serverId);
    if (probe == m_probes.end()) {
        return;
    }

    dropProbeSocket(*probe);
    m_probes.erase(probe);

    emit pingChanged(serverId, pingMs);
}

void ServersPingController::dropProbeSocket(Probe &probe)
{
    if (!probe.socket) {
        return;
    }

    QTcpSocket *socket = probe.socket;
    probe.socket = nullptr;

    socket->abort();
    socket->deleteLater();
}

void ServersPingController::abortProbes()
{
    for (auto probe = m_probes.begin(); probe != m_probes.end(); ++probe) {
        dropProbeSocket(*probe);
    }

    m_probes.clear();
}
