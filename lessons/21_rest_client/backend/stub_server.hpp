#pragma once

// A stub of a REST service, built on QTcpServer. It listens on 127.0.0.1 only
// and keeps a list of books in memory. It exists so that the client can be
// tested and shown without any real server and without the internet.
//
//   GET  /books        the list of books
//   GET  /books/<id>   one book, or 404
//   POST /books        adds a book from {"title": "..."}, answers 201
//   GET  /slow         answers after a delay, to try timeouts and cancel
//   GET  /fail         answers 500
//   GET  /garbage      answers 200 with a text that is not JSON

#include "core/http_message.hpp"

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrl>

#include <vector>

class StubServer : public QObject {
    Q_OBJECT

public:
    explicit StubServer(QObject* parent = nullptr);

    bool listen();
    void close();
    bool isListening() const;
    quint16 port() const;
    QUrl baseUrl() const;
    int requestCount() const { return m_requestCount; }
    void setSlowDelay(int milliseconds) { m_slowDelay = milliseconds; }

private:
    struct Book {
        int id;
        QString title;
    };

    void onNewConnection();
    void onReadyRead(QTcpSocket* socket);
    void route(QTcpSocket* socket, const http::Request& request);
    void respond(QTcpSocket* socket, int status, const QByteArray& body,
                 const QByteArray& contentType = "application/json");
    void respondError(QTcpSocket* socket, int status, const QString& message);
    QJsonObject toJson(const Book& book) const;

    // m_clients is declared before m_server on purpose: the sockets are children of
    // m_server and are deleted with it, and their signals still use m_clients.
    QHash<QTcpSocket*, http::RequestParser> m_clients;
    QTcpServer m_server;
    std::vector<Book> m_books;
    int m_nextId = 1;
    int m_requestCount = 0;
    int m_slowDelay = 3000;
};
