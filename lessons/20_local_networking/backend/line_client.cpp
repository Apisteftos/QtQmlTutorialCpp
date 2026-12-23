#include "backend/line_client.hpp"

#include <QHostAddress>

#include <string>

LineClient::LineClient(QObject* parent)
    : QObject{parent}
{
    m_timeout.setSingleShot(true);
    m_timeout.setInterval(2000);

    connect(&m_socket, &QTcpSocket::connected, this, [this] {
        m_timeout.stop();
        m_wasConnected = true;
        emit connectedChanged();
    });
    connect(&m_socket, &QTcpSocket::disconnected, this, [this] {
        if (m_wasConnected) {
            m_wasConnected = false;
            emit connectedChanged();
        }
    });
    connect(&m_socket, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError error) {
        m_timeout.stop();
        // A normal close by the other side is not an error for the user.
        if (error != QAbstractSocket::RemoteHostClosedError) {
            emit failed(m_socket.errorString());
        }
    });
    connect(&m_socket, &QTcpSocket::readyRead, this, &LineClient::onReadyRead);
    connect(&m_timeout, &QTimer::timeout, this, [this] {
        m_socket.abort();
        emit failed(tr("The connection timed out"));
    });
}

void LineClient::connectToServer(quint16 port)
{
    m_socket.abort();
    m_framer = wire::LineFramer{};
    m_socket.connectToHost(QHostAddress::LocalHost, port);
    m_timeout.start();
}

void LineClient::disconnectFromServer()
{
    m_timeout.stop();
    m_socket.disconnectFromHost();
}

bool LineClient::send(const QString& line)
{
    if (!isConnected() || line.contains(QLatin1Char('\n'))) {
        return false;
    }
    return m_socket.write((line + QLatin1Char('\n')).toUtf8()) > 0;
}

bool LineClient::isConnected() const
{
    return m_socket.state() == QAbstractSocket::ConnectedState;
}

void LineClient::onReadyRead()
{
    const QByteArray bytes = m_socket.readAll();
    m_framer.append(std::string_view{bytes.constData(), static_cast<std::size_t>(bytes.size())});
    while (const std::optional<std::string> line = m_framer.next()) {
        emit lineReceived(QString::fromStdString(*line));
    }
    if (m_framer.overflowed()) {
        emit failed(tr("The server sent a line that is too long"));
        m_socket.abort();
    }
}
