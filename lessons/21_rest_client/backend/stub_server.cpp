#include "backend/stub_server.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QTimer>

namespace {
constexpr int maxTitleLength = 100;
}

StubServer::StubServer(QObject* parent)
    : QObject{parent}
{
    m_books = {{m_nextId++, QStringLiteral("The Quiet Lake")},
               {m_nextId++, QStringLiteral("Maps of Nothing")},
               {m_nextId++, QStringLiteral("A Short History of Rain")}};
    connect(&m_server, &QTcpServer::newConnection, this, &StubServer::onNewConnection);
}

bool StubServer::listen()
{
    return m_server.isListening() || m_server.listen(QHostAddress::LocalHost, 0);
}

void StubServer::close()
{
    m_server.close();
    const QList<QTcpSocket*> sockets = m_clients.keys();
    for (QTcpSocket* socket : sockets) {
        socket->abort();
    }
}

bool StubServer::isListening() const
{
    return m_server.isListening();
}

quint16 StubServer::port() const
{
    return m_server.serverPort();
}

QUrl StubServer::baseUrl() const
{
    QUrl url;
    url.setScheme(QStringLiteral("http"));
    url.setHost(QStringLiteral("127.0.0.1"));
    url.setPort(port());
    return url;
}

void StubServer::onNewConnection()
{
    while (QTcpSocket* socket = m_server.nextPendingConnection()) {
        m_clients.insert(socket, http::RequestParser{});
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] { onReadyRead(socket); });
        connect(socket, &QTcpSocket::disconnected, this, [this, socket] {
            m_clients.remove(socket);
            socket->deleteLater();
        });
    }
}

void StubServer::onReadyRead(QTcpSocket* socket)
{
    const QByteArray bytes = socket->readAll();
    auto found = m_clients.find(socket);
    if (found == m_clients.end() || found->state() != http::RequestParser::State::NeedMore) {
        return;  // one request per connection: the rest is ignored
    }
    const auto state = found->feed(std::string_view{bytes.constData(), static_cast<std::size_t>(bytes.size())});
    if (state == http::RequestParser::State::Error) {
        respondError(socket, 400, QString::fromStdString(found->error()));
    } else if (state == http::RequestParser::State::Complete) {
        const http::Request request = found->request();  // a copy: route() may change the table
        route(socket, request);
    }
}

void StubServer::route(QTcpSocket* socket, const http::Request& request)
{
    ++m_requestCount;
    const QString method = QString::fromStdString(request.method);
    const QString path = QString::fromStdString(request.target).section(QLatin1Char('?'), 0, 0);

    if (path == QLatin1String("/books")) {
        if (method == QLatin1String("GET")) {
            QJsonArray list;
            for (const Book& book : m_books) {
                list.append(toJson(book));
            }
            respond(socket, 200, QJsonDocument{list}.toJson(QJsonDocument::Compact));
        } else if (method == QLatin1String("POST")) {
            QJsonParseError parseError;
            const QJsonDocument document = QJsonDocument::fromJson(QByteArray::fromStdString(request.body), &parseError);
            if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
                respondError(socket, 400, tr("The body is not a JSON object"));
                return;
            }
            const QString title = document.object().value(QLatin1String("title")).toString().trimmed();
            if (title.isEmpty() || title.size() > maxTitleLength) {
                respondError(socket, 400, tr("The title is missing or too long"));
                return;
            }
            m_books.push_back({m_nextId++, title});
            respond(socket, 201, QJsonDocument{toJson(m_books.back())}.toJson(QJsonDocument::Compact));
        } else {
            respondError(socket, 405, tr("This method is not allowed here"));
        }
    } else if (path.startsWith(QLatin1String("/books/")) && method == QLatin1String("GET")) {
        bool isNumber = false;
        const int id = path.mid(7).toInt(&isNumber);
        for (const Book& book : m_books) {
            if (isNumber && book.id == id) {
                respond(socket, 200, QJsonDocument{toJson(book)}.toJson(QJsonDocument::Compact));
                return;
            }
        }
        respondError(socket, 404, tr("There is no such book"));
    } else if (path == QLatin1String("/slow") && method == QLatin1String("GET")) {
        // The socket is the context of the timer: when the client gives up and the
        // socket is deleted, the timer is deleted with it and nothing is sent.
        QTimer::singleShot(m_slowDelay, socket, [this, socket] {
            respond(socket, 200, R"({"message":"finally"})");
        });
    } else if (path == QLatin1String("/fail") && method == QLatin1String("GET")) {
        respondError(socket, 500, tr("The stub failed on purpose"));
    } else if (path == QLatin1String("/garbage") && method == QLatin1String("GET")) {
        respond(socket, 200, "this is not json");
    } else {
        respondError(socket, 404, tr("Unknown path"));
    }
}

void StubServer::respond(QTcpSocket* socket, int status, const QByteArray& body, const QByteArray& contentType)
{
    const std::string text = http::buildResponse(status, contentType.toStdString(), body.toStdString());
    socket->write(text.data(), static_cast<qint64>(text.size()));
    socket->disconnectFromHost();  // closes after the data is sent
}

void StubServer::respondError(QTcpSocket* socket, int status, const QString& message)
{
    QJsonObject object;
    object.insert(QStringLiteral("error"), message);
    respond(socket, status, QJsonDocument{object}.toJson(QJsonDocument::Compact));
}

QJsonObject StubServer::toJson(const Book& book) const
{
    QJsonObject object;
    object.insert(QStringLiteral("id"), book.id);
    object.insert(QStringLiteral("title"), book.title);
    return object;
}
