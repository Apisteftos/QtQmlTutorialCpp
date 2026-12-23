#pragma once

// A small TCP server that listens on 127.0.0.1 only. A client sends lines of
// text. For every line, the server answers with the same line in upper case,
// after the word "echo:".
//
// Nothing here blocks: QTcpServer and QTcpSocket work with signals and the
// event loop of the GUI thread.

#include "core/line_framer.hpp"

#include <QHash>
#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>

class LineServer : public QObject {
    Q_OBJECT

public:
    explicit LineServer(QObject* parent = nullptr);
    ~LineServer() override;

    // Port 0 lets the system choose a free port. Use port() to read it.
    bool listen(quint16 port = 0);
    void close();

    bool isListening() const;
    quint16 port() const;
    QHostAddress address() const;
    int clientCount() const;

signals:
    void listeningChanged();
    void clientCountChanged();
    void lineReceived(const QString& line);
    void failed(const QString& message);

private:
    void onNewConnection();
    void onReadyRead(QTcpSocket* socket);
    void onDisconnected(QTcpSocket* socket);

    QTcpServer m_server;
    QHash<QTcpSocket*, wire::LineFramer> m_clients;
};
