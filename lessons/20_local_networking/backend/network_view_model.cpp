#include "backend/network_view_model.hpp"

#include <QTcpServer>

namespace {
constexpr int maxLogLines = 100;

// Asks the system for a free port and gives it back at once.
quint16 findUnusedPort()
{
    QTcpServer probe;
    return probe.listen(QHostAddress::LocalHost, 0) ? probe.serverPort() : quint16{1};
}
}  // namespace

NetworkViewModel::NetworkViewModel(QObject* parent)
    : QObject{parent}
{
    connect(&m_server, &LineServer::listeningChanged, this, [this] {
        addLog(m_server.isListening() ? tr("Server: listening on 127.0.0.1, port %1").arg(m_server.port())
                                      : tr("Server: closed"));
        emit serverChanged();
    });
    connect(&m_server, &LineServer::clientCountChanged, this, [this] {
        addLog(tr("Server: %1 client(s) connected").arg(m_server.clientCount()));
        emit serverChanged();
    });
    connect(&m_server, &LineServer::lineReceived, this, [this](const QString& line) {
        addLog(tr("Server received: %1").arg(line));
    });
    connect(&m_server, &LineServer::failed, this, [this](const QString& message) {
        addLog(tr("Server error: %1").arg(message));
    });

    connect(&m_client, &LineClient::connectedChanged, this, [this] {
        addLog(m_client.isConnected() ? tr("Client: connected") : tr("Client: disconnected"));
        emit clientChanged();
    });
    connect(&m_client, &LineClient::lineReceived, this, [this](const QString& line) {
        addLog(tr("Client received: %1").arg(line));
    });
    connect(&m_client, &LineClient::failed, this, [this](const QString& message) {
        addLog(tr("Client error: %1").arg(message));
        emit clientChanged();
    });
}

NetworkViewModel::~NetworkViewModel()
{
    // Closing a socket sends signals. Nobody is listening to them any more.
    m_server.disconnect(this);
    m_client.disconnect(this);
}

bool NetworkViewModel::serverListening() const
{
    return m_server.isListening();
}

int NetworkViewModel::serverPort() const
{
    return m_server.port();
}

int NetworkViewModel::serverClients() const
{
    return m_server.clientCount();
}

bool NetworkViewModel::clientConnected() const
{
    return m_client.isConnected();
}

QStringList NetworkViewModel::log() const
{
    return m_log;
}

void NetworkViewModel::startServer()
{
    m_server.listen();
}

void NetworkViewModel::stopServer()
{
    m_server.close();
}

void NetworkViewModel::connectClient()
{
    if (!m_server.isListening()) {
        addLog(tr("Client: start the server first"));
        return;
    }
    m_client.connectToServer(m_server.port());
}

void NetworkViewModel::connectToClosedPort()
{
    m_client.connectToServer(findUnusedPort());
}

void NetworkViewModel::disconnectClient()
{
    m_client.disconnectFromServer();
}

void NetworkViewModel::send(const QString& text)
{
    if (text.trimmed().isEmpty()) {
        return;
    }
    if (m_client.send(text)) {
        addLog(tr("Client sent: %1").arg(text));
    } else {
        addLog(tr("Client: not connected, nothing was sent"));
    }
}

void NetworkViewModel::addLog(const QString& line)
{
    m_log.append(line);
    while (m_log.size() > maxLogLines) {
        m_log.removeFirst();
    }
    emit logChanged();
}
