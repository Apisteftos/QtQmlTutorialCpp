#include "backend/line_server.hpp"

#include <string>

LineServer::LineServer(QObject* parent)
    : QObject{parent}
{
    connect(&m_server, &QTcpServer::newConnection, this, &LineServer::onNewConnection);
}

LineServer::~LineServer()
{
    // The sockets are deleted by m_server, after the table m_clients is gone.
    // Their signals must not reach this object any more.
    const QList<QTcpSocket*> sockets = m_clients.keys();
    for (QTcpSocket* socket : sockets) {
        socket->disconnect(this);
    }
    m_clients.clear();
}

bool LineServer::listen(quint16 port)
{
    if (m_server.isListening()) {
        return true;
    }
    // QHostAddress::LocalHost is 127.0.0.1. Other computers cannot connect to it.
    if (!m_server.listen(QHostAddress::LocalHost, port)) {
        emit failed(m_server.errorString());
        return false;
    }
    emit listeningChanged();
    return true;
}

void LineServer::close()
{
    if (!m_server.isListening()) {
        return;
    }
    m_server.close();
    // The clients are children of the server object. Close each of them.
    const QList<QTcpSocket*> sockets = m_clients.keys();
    for (QTcpSocket* socket : sockets) {
        socket->disconnectFromHost();
    }
    emit listeningChanged();
}

bool LineServer::isListening() const
{
    return m_server.isListening();
}

quint16 LineServer::port() const
{
    return m_server.serverPort();
}

QHostAddress LineServer::address() const
{
    return m_server.serverAddress();
}

int LineServer::clientCount() const
{
    return static_cast<int>(m_clients.size());
}

void LineServer::onNewConnection()
{
    while (QTcpSocket* socket = m_server.nextPendingConnection()) {
        m_clients.insert(socket, wire::LineFramer{});
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] { onReadyRead(socket); });
        connect(socket, &QTcpSocket::disconnected, this, [this, socket] { onDisconnected(socket); });
        emit clientCountChanged();
    }
}

void LineServer::onReadyRead(QTcpSocket* socket)
{
    auto found = m_clients.find(socket);
    if (found == m_clients.end()) {
        return;
    }
    wire::LineFramer& framer = found.value();
    const QByteArray bytes = socket->readAll();
    framer.append(std::string_view{bytes.constData(), static_cast<std::size_t>(bytes.size())});

    while (const std::optional<std::string> line = framer.next()) {
        const QString text = QString::fromStdString(*line);
        emit lineReceived(text);
        socket->write(("echo: " + text.toUpper() + '\n').toUtf8());
    }

    if (framer.overflowed()) {
        emit failed(tr("A client sent a line that is too long and was disconnected"));
        socket->disconnectFromHost();
    }
}

void LineServer::onDisconnected(QTcpSocket* socket)
{
    if (m_clients.remove(socket) > 0) {
        emit clientCountChanged();
    }
    socket->deleteLater();
}
