#pragma once

// A TCP client for the line protocol of LineServer. It connects to 127.0.0.1.
// A connection that does not open within a time limit is given up.

#include "core/line_framer.hpp"

#include <QObject>
#include <QTcpSocket>
#include <QTimer>

class LineClient : public QObject {
    Q_OBJECT

public:
    explicit LineClient(QObject* parent = nullptr);

    void connectToServer(quint16 port);
    void disconnectFromServer();
    // Returns false when there is no connection. Nothing is queued for later.
    bool send(const QString& line);

    bool isConnected() const;
    void setConnectTimeout(int milliseconds) { m_timeout.setInterval(milliseconds); }

signals:
    void connectedChanged();
    void lineReceived(const QString& line);
    void failed(const QString& message);

private:
    void onReadyRead();

    QTcpSocket m_socket;
    QTimer m_timeout;
    wire::LineFramer m_framer;
    bool m_wasConnected = false;
};
