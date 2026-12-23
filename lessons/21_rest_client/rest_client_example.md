# Lesson 21: REST client

## Goal

Call a REST service with `QNetworkAccessManager`, read and write JSON, and handle timeouts, HTTP errors, a missing server, bad JSON and cancel. The service is a stub on 127.0.0.1.

## Screenshot

![REST client](../../docs/screenshots/21_rest_client.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_21_rest_client
./build/debug/bin/lesson_21_rest_client
```

## Explanation

A **REST client** talks to a web service with HTTP requests and JSON texts. The code of a client is easy; the work is in everything that can go wrong.
This lesson shows both: a client with `QNetworkAccessManager`, and a stub server, so that nothing needs the internet and every error can be made on purpose.

**The stub server** (`backend/stub_server.cpp`) is built on `QTcpServer`, like the server of lesson 20, and listens on 127.0.0.1 only. It keeps three books in memory and offers a few paths:
`GET /books`, `GET /books/<id>`, `POST /books`, and three that exist only for the tests and the buttons: `/slow` (answers after a delay), `/fail` (answers 500) and `/garbage` (answers text that is not JSON).
(Qt has an HTTP server module, but it is under the GPL, so this repository does not use it.) The HTTP part that has no Qt in it is in `core/http_message.cpp` and has its own test:
`RequestParser` reads the request line, the headers and a body with `Content-Length`, from pieces of any size, and refuses what it does not support or what is too large. The stub answers one request per connection (`Connection: close`).

**The client** (`backend/book_api.cpp`) has one `QNetworkAccessManager`. `get()` and `post()` build a `QNetworkRequest`, send it and return at once. The answer comes later through the signal `QNetworkReply::finished`,
and the UI never waits. Everything that can happen to a request ends in **one signal with one result**, `ApiResult`:

| What happened | `QNetworkReply::error()` | `ApiResult::kind` |
|---|---|---|
| The answer is fine | `NoError` | `Ok` |
| The server says 404, 500, ... | `ContentNotFoundError`, `InternalServerError`, ... | `HttpError`, with the status and the `error` text of the JSON answer |
| Nobody listens, no network | `ConnectionRefusedError`, ... | `NetworkError` |
| The time limit of the client is over | `OperationCanceledError`, because the client cancels | `Timeout` |
| The user cancelled | `OperationCanceledError` | `Cancelled` |
| Status 200, but the body is not JSON | `NoError` | `BadJson`, with the parse error |

**JSON.** `QJsonDocument::fromJson()` with a `QJsonParseError` tells whether the text is valid. The client never assumes that an answer has a shape: the view model reads values with `value(...)`, which gives a safe default for a missing key.

**Timeouts.** A server that accepts a connection and never answers would keep the request for ever. `BookApi` starts a `QTimer` with every request. When it fires, the client sets a flag and cancels the request. The flag is how the result
gets `Kind::Timeout` and not `Kind::Cancelled`, because Qt reports both as `OperationCanceledError`. (`QNetworkRequest::setTransferTimeout()` also exists. It limits the time without any data, and it gives the same error for its timeout, so it could not be told apart here.) The tests check that the request ends
long before the slow server would answer.

**Cancel.** `reply->abort()` ends a request at once. The reply still sends `finished`, with `OperationCanceledError`, so the result arrives through the same path as all others. `BookApi` works on one request at a time, and a new request cancels the running one. Each request has a `tag`
that the caller chooses, so a late result of an old request is never taken for the new one.

**Ownership.** A reply is never deleted inside its own `finished` signal: `deleteLater()` does it later. `m_reply` is a `QPointer`, so `busy()` is correct even after the reply is gone.
The destructor of the view model disconnects the client and cancels, so no signal reaches a half-destroyed object. The stub server declares its table of clients before the `QTcpServer`, because the sockets, which are children of the server, are deleted first.

**Test.** The core test feeds the parser one byte at a time and with all kinds of bad input. The backend test uses a real `QNetworkAccessManager` and the real stub over 127.0.0.1: success, POST, 400, 404, 500, bad JSON, timeout, cancel, a new request during a running one,
a closed server, and raw bad requests (not HTTP, a bad body, a wrong method, headers that never end). It never uses the internet.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson21
    CORE_SOURCES core/http_message.cpp core/http_message.hpp
    BACKEND_SOURCES
        backend/book_api.cpp backend/book_api.hpp
        backend/rest_view_model.cpp backend/rest_view_model.hpp
        backend/stub_server.cpp backend/stub_server.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/http_message_test.cpp
    BACKEND_TESTS tests/rest_test.cpp
    QML_TEST_DIR tests
    LINK_LIBRARIES Qt6::Network)
```

#### `main.cpp`

```cpp
// Lesson 21: REST client
//
// A REST client with QNetworkAccessManager, tested against a stub server on 127.0.0.1.
// Shows GET and POST, JSON, timeouts, errors and cancel.

#include "common/ui/app_support.hpp"

#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <print>

int main(int argc, char* argv[])
{
    QGuiApplication app{argc, argv};
    tutorial::useBasicStyle();

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] {
            std::println(stderr, "The QML file could not be loaded");
            QCoreApplication::exit(1);
        },
        Qt::QueuedConnection);
    engine.loadFromModule("Lesson21", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `backend/book_api.cpp`

```cpp
#include "backend/book_api.hpp"

#include <QJsonParseError>
#include <QNetworkReply>
#include <QNetworkRequest>

BookApi::BookApi(QObject* parent)
    : QObject{parent}
{
    qRegisterMetaType<ApiResult>();
    // Qt reports a timeout of its own as "cancelled", so the client keeps its own
    // timer and remembers that it was the reason.
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        m_timedOut = true;
        cancel();
    });
}

QNetworkRequest BookApi::makeRequest(const QString& path) const
{
    QUrl url = m_baseUrl;
    url.setPath(path);
    QNetworkRequest request{url};
    request.setRawHeader("Accept", "application/json");
    return request;
}

void BookApi::get(const QString& path, int tag)
{
    cancel();
    watch(m_manager.get(makeRequest(path)), tag);
}

void BookApi::post(const QString& path, const QJsonObject& body, int tag)
{
    cancel();
    QNetworkRequest request = makeRequest(path);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    watch(m_manager.post(request, QJsonDocument{body}.toJson(QJsonDocument::Compact)), tag);
}

void BookApi::cancel()
{
    if (m_reply) {
        m_reply->abort();  // finished() of the reply is sent at once
    }
}

void BookApi::watch(QNetworkReply* reply, int tag)
{
    m_reply = reply;
    m_timedOut = false;
    m_timer.start(m_timeoutMs);  // a server that never answers must not keep the request for ever
    connect(reply, &QNetworkReply::finished, this, [this, reply, tag] { onFinished(reply, tag); });
    emit busyChanged();
}

void BookApi::onFinished(QNetworkReply* reply, int tag)
{
    reply->deleteLater();  // never delete a reply inside its own signal
    if (m_reply == reply) {
        m_timer.stop();
        m_reply.clear();
        emit busyChanged();
    }

    ApiResult result;
    result.tag = tag;
    result.httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray body = reply->readAll();

    // An answer of the server may say what went wrong: {"error": "..."}.
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(body, &parseError);
    const bool jsonOk = parseError.error == QJsonParseError::NoError;

    switch (reply->error()) {
    case QNetworkReply::NoError:
        if (!jsonOk) {
            result.kind = ApiResult::Kind::BadJson;
            result.message = tr("The answer is not valid JSON (%1)").arg(parseError.errorString());
        } else {
            result.json = document;
        }
        break;
    case QNetworkReply::OperationCanceledError:
    case QNetworkReply::TimeoutError:
        if (m_timedOut) {
            result.kind = ApiResult::Kind::Timeout;
            result.message = tr("The server did not answer in time");
        } else {
            result.kind = ApiResult::Kind::Cancelled;
            result.message = tr("The request was cancelled");
        }
        break;
    default:
        if (result.httpStatus > 0) {
            result.kind = ApiResult::Kind::HttpError;
            const QString reason = jsonOk && document.isObject() ? document.object().value(QLatin1String("error")).toString()
                                                                 : QString{};
            result.message = tr("The server answered %1: %2")
                                 .arg(result.httpStatus)
                                 .arg(reason.isEmpty() ? reply->errorString() : reason);
        } else {
            result.kind = ApiResult::Kind::NetworkError;
            result.message = tr("Could not reach the server (%1)").arg(reply->errorString());
        }
        break;
    }
    emit finished(result);
}
```

#### `backend/book_api.hpp`

```cpp
#pragma once

// The REST client. One request at a time: a new request cancels the running one.
// Every way a request can end (success, HTTP error, no connection, timeout,
// cancel, bad JSON) arrives as one ApiResult in the signal finished().

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QUrl>

struct ApiResult {
    enum class Kind { Ok, HttpError, NetworkError, Timeout, Cancelled, BadJson };

    Kind kind = Kind::Ok;
    int tag = 0;          // the number the caller gave to the request
    int httpStatus = 0;   // 0 when there was no answer
    QString message;      // readable text for the user, empty on success
    QJsonDocument json;   // the answer, when it is valid JSON

    bool ok() const { return kind == Kind::Ok; }
};
Q_DECLARE_METATYPE(ApiResult)

class BookApi : public QObject {
    Q_OBJECT

public:
    explicit BookApi(QObject* parent = nullptr);

    void setBaseUrl(const QUrl& url) { m_baseUrl = url; }
    // The time for a whole request. After it, the request is cancelled as a timeout.
    void setTimeout(int milliseconds) { m_timeoutMs = milliseconds; }
    int timeout() const { return m_timeoutMs; }

    void get(const QString& path, int tag = 0);
    void post(const QString& path, const QJsonObject& body, int tag = 0);
    // Cancels the running request. Its result arrives as Kind::Cancelled.
    void cancel();
    bool busy() const { return !m_reply.isNull(); }

signals:
    void busyChanged();
    void finished(const ApiResult& result);

private:
    QNetworkRequest makeRequest(const QString& path) const;
    void watch(QNetworkReply* reply, int tag);
    void onFinished(QNetworkReply* reply, int tag);

    QNetworkAccessManager m_manager;
    QPointer<QNetworkReply> m_reply;
    QTimer m_timer;
    QUrl m_baseUrl;
    int m_timeoutMs = 1000;
    bool m_timedOut = false;
};
```

#### `backend/rest_view_model.cpp`

```cpp
#include "backend/rest_view_model.hpp"

#include <QJsonArray>

RestViewModel::RestViewModel(QObject* parent)
    : QObject{parent}
{
    m_server.setSlowDelay(m_slowDelay);
    startServer();
    m_api.setTimeout(1000);
    connect(&m_api, &BookApi::finished, this, &RestViewModel::onFinished);
    connect(&m_api, &BookApi::busyChanged, this, &RestViewModel::busyChanged);
    setStatus(tr("Ready"), false);
}

RestViewModel::~RestViewModel()
{
    // Cancelling sends signals. Nobody is listening to them any more.
    m_api.disconnect(this);
    m_api.cancel();
}

bool RestViewModel::busy() const
{
    return m_api.busy();
}

QString RestViewModel::status() const
{
    return m_status;
}

bool RestViewModel::failed() const
{
    return m_failed;
}

QStringList RestViewModel::books() const
{
    return m_books;
}

bool RestViewModel::serverRunning() const
{
    return m_server.isListening();
}

int RestViewModel::timeout() const
{
    return m_api.timeout();
}

void RestViewModel::setTimeout(int milliseconds)
{
    m_api.setTimeout(milliseconds);
    emit settingsChanged();
}

int RestViewModel::slowDelay() const
{
    return m_slowDelay;
}

void RestViewModel::setSlowDelay(int milliseconds)
{
    m_slowDelay = milliseconds;
    m_server.setSlowDelay(milliseconds);
    emit settingsChanged();
}

void RestViewModel::loadBooks()
{
    setStatus(tr("Loading the books..."), false);
    m_api.get(QStringLiteral("/books"), ListBooks);
}

void RestViewModel::addBook(const QString& title)
{
    setStatus(tr("Adding \"%1\"...").arg(title), false);
    QJsonObject body;
    body.insert(QStringLiteral("title"), title);
    m_api.post(QStringLiteral("/books"), body, AddBook);
}

void RestViewModel::loadMissingBook()
{
    setStatus(tr("Loading book 99..."), false);
    m_api.get(QStringLiteral("/books/99"), Other);
}

void RestViewModel::loadSlow()
{
    setStatus(tr("Waiting for a slow answer..."), false);
    m_api.get(QStringLiteral("/slow"), Other);
}

void RestViewModel::loadFailing()
{
    setStatus(tr("Asking for an error..."), false);
    m_api.get(QStringLiteral("/fail"), Other);
}

void RestViewModel::loadGarbage()
{
    setStatus(tr("Asking for an answer that is not JSON..."), false);
    m_api.get(QStringLiteral("/garbage"), Other);
}

void RestViewModel::cancel()
{
    m_api.cancel();
}

void RestViewModel::stopServer()
{
    m_server.close();
    emit serverChanged();
}

void RestViewModel::startServer()
{
    if (!m_server.listen()) {
        setStatus(tr("The stub server could not start"), true);
        return;
    }
    m_api.setBaseUrl(m_server.baseUrl());
    emit serverChanged();
}

void RestViewModel::onFinished(const ApiResult& result)
{
    if (!result.ok()) {
        // A cancelled request is the wish of the user, not an error to show in red.
        setStatus(result.message, result.kind != ApiResult::Kind::Cancelled);
        return;
    }

    switch (result.tag) {
    case ListBooks: {
        m_books.clear();
        const QJsonArray list = result.json.array();
        for (const QJsonValue& value : list) {
            m_books.append(describe(value.toObject()));
        }
        emit booksChanged();
        setStatus(tr("Loaded %n book(s)", nullptr, static_cast<int>(m_books.size())), false);
        break;
    }
    case AddBook: {
        const QJsonObject book = result.json.object();
        m_books.append(describe(book));
        emit booksChanged();
        setStatus(tr("Added: %1").arg(book.value(QLatin1String("title")).toString()), false);
        break;
    }
    default:
        setStatus(tr("The server answered %1").arg(result.httpStatus), false);
        break;
    }
}

void RestViewModel::setStatus(const QString& text, bool failed)
{
    m_status = text;
    m_failed = failed;
    emit statusChanged();
}

QString RestViewModel::describe(const QJsonObject& book)
{
    return QStringLiteral("%1: %2").arg(book.value(QLatin1String("id")).toInt()).arg(book.value(QLatin1String("title")).toString());
}
```

#### `backend/rest_view_model.hpp`

```cpp
#pragma once

// The view model of the REST lesson. It starts the stub server, connects the
// client to it and turns every ApiResult into a status text and a list of books.

#include "backend/book_api.hpp"
#include "backend/stub_server.hpp"

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class RestViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool failed READ failed NOTIFY statusChanged)
    Q_PROPERTY(QStringList books READ books NOTIFY booksChanged)
    Q_PROPERTY(bool serverRunning READ serverRunning NOTIFY serverChanged)
    Q_PROPERTY(int timeout READ timeout WRITE setTimeout NOTIFY settingsChanged)
    Q_PROPERTY(int slowDelay READ slowDelay WRITE setSlowDelay NOTIFY settingsChanged)

public:
    explicit RestViewModel(QObject* parent = nullptr);
    ~RestViewModel() override;

    bool busy() const;
    QString status() const;
    bool failed() const;
    QStringList books() const;
    bool serverRunning() const;
    int timeout() const;
    void setTimeout(int milliseconds);
    int slowDelay() const;
    void setSlowDelay(int milliseconds);

    Q_INVOKABLE void loadBooks();
    Q_INVOKABLE void addBook(const QString& title);
    Q_INVOKABLE void loadMissingBook();
    Q_INVOKABLE void loadSlow();
    Q_INVOKABLE void loadFailing();
    Q_INVOKABLE void loadGarbage();
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void stopServer();
    Q_INVOKABLE void startServer();

signals:
    void busyChanged();
    void statusChanged();
    void booksChanged();
    void serverChanged();
    void settingsChanged();

private:
    // What the answer of a request is used for.
    enum Tag { ListBooks = 1, AddBook, Other };

    void onFinished(const ApiResult& result);
    void setStatus(const QString& text, bool failed);
    static QString describe(const QJsonObject& book);

    QStringList m_books;
    QString m_status;
    bool m_failed = false;
    int m_slowDelay = 3000;
    StubServer m_server;
    BookApi m_api;
};
```

#### `backend/stub_server.cpp`

```cpp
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
```

#### `backend/stub_server.hpp`

```cpp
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
```

#### `core/http_message.cpp`

```cpp
#include "core/http_message.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <utility>

namespace http {

namespace {

std::string_view trim(std::string_view text)
{
    while (!text.empty() && (text.front() == ' ' || text.front() == '\t')) {
        text.remove_prefix(1);
    }
    while (!text.empty() && (text.back() == ' ' || text.back() == '\t')) {
        text.remove_suffix(1);
    }
    return text;
}

std::string lower(std::string_view text)
{
    std::string result{text};
    std::ranges::transform(result, result.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

}  // namespace

RequestParser::RequestParser(std::size_t maxHeaderBytes, std::size_t maxBodyBytes)
    : m_maxHeaderBytes{maxHeaderBytes}
    , m_maxBodyBytes{maxBodyBytes}
{
}

void RequestParser::fail(std::string message)
{
    m_state = State::Error;
    m_error = std::move(message);
    m_buffer.clear();
}

RequestParser::State RequestParser::feed(std::string_view bytes)
{
    if (m_state != State::NeedMore) {
        return m_state;
    }
    m_buffer.append(bytes);

    if (!m_headDone) {
        const std::size_t end = m_buffer.find("\r\n\r\n");
        if (end == std::string::npos || end > m_maxHeaderBytes) {
            if (m_buffer.size() > m_maxHeaderBytes) {
                fail("The headers are too large");
            }
            return m_state;
        }
        if (!parseHead(std::string_view{m_buffer}.substr(0, end))) {
            return m_state;
        }
        m_headDone = true;
        m_bodyStart = end + 4;
    }

    if (m_buffer.size() - m_bodyStart >= m_bodyLength) {
        m_request.body = m_buffer.substr(m_bodyStart, m_bodyLength);
        m_state = State::Complete;
    }
    return m_state;
}

bool RequestParser::parseHead(std::string_view head)
{
    // The request line: METHOD SP TARGET SP VERSION
    const std::size_t lineEnd = head.find("\r\n");
    const std::string_view line = head.substr(0, lineEnd);
    const std::size_t firstSpace = line.find(' ');
    const std::size_t secondSpace = firstSpace == std::string_view::npos ? firstSpace : line.find(' ', firstSpace + 1);
    if (secondSpace == std::string_view::npos) {
        fail("The request line is not valid");
        return false;
    }
    m_request.method = std::string{line.substr(0, firstSpace)};
    m_request.target = std::string{line.substr(firstSpace + 1, secondSpace - firstSpace - 1)};
    const std::string_view version = line.substr(secondSpace + 1);

    const bool methodOk = !m_request.method.empty()
        && std::ranges::all_of(m_request.method, [](unsigned char c) { return std::isupper(c) != 0; });
    if (!methodOk || m_request.target.empty() || m_request.target.front() != '/'
        || (version != "HTTP/1.1" && version != "HTTP/1.0")) {
        fail("The request line is not valid");
        return false;
    }

    // The header lines: Name: value
    std::size_t position = lineEnd == std::string_view::npos ? head.size() : lineEnd + 2;
    while (position < head.size()) {
        std::size_t next = head.find("\r\n", position);
        if (next == std::string_view::npos) {
            next = head.size();
        }
        const std::string_view header = head.substr(position, next - position);
        const std::size_t colon = header.find(':');
        if (colon == std::string_view::npos || colon == 0) {
            fail("A header line is not valid");
            return false;
        }
        m_request.headers[lower(header.substr(0, colon))] = std::string{trim(header.substr(colon + 1))};
        position = next + 2;
    }

    if (m_request.headers.contains("transfer-encoding")) {
        fail("Chunked bodies are not supported");
        return false;
    }
    if (const auto found = m_request.headers.find("content-length"); found != m_request.headers.end()) {
        const std::string& text = found->second;
        std::size_t length = 0;
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), length);
        if (error != std::errc{} || end != text.data() + text.size()) {
            fail("The Content-Length is not a number");
            return false;
        }
        if (length > m_maxBodyBytes) {
            fail("The body is too large");
            return false;
        }
        m_bodyLength = length;
    }
    return true;
}

std::string_view reasonPhrase(int status)
{
    switch (status) {
    case 200: return "OK";
    case 201: return "Created";
    case 400: return "Bad Request";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 500: return "Internal Server Error";
    default: return "Unknown";
    }
}

std::string buildResponse(int status, std::string_view contentType, std::string_view body)
{
    std::string response = "HTTP/1.1 " + std::to_string(status) + ' ' + std::string{reasonPhrase(status)} + "\r\n";
    response += "Content-Type: " + std::string{contentType} + "\r\n";
    response += "Content-Length: " + std::to_string(body.size()) + "\r\n";
    response += "Connection: close\r\n\r\n";
    response += body;
    return response;
}

}  // namespace http
```

#### `core/http_message.hpp`

```cpp
#pragma once

// A very small HTTP/1.1 request reader and response writer. Plain C++23, no Qt.
//
// It is only good enough for the stub server of this lesson: it reads the
// request line, the headers and a body with a Content-Length. It refuses
// everything else (for example chunked bodies) and limits every size.

#include <cstddef>
#include <map>
#include <string>
#include <string_view>

namespace http {

struct Request {
    std::string method;                         // "GET", "POST", ...
    std::string target;                         // "/books?x=1"
    std::map<std::string, std::string> headers; // names in lower case
    std::string body;
};

class RequestParser {
public:
    enum class State { NeedMore, Complete, Error };

    explicit RequestParser(std::size_t maxHeaderBytes = 8192, std::size_t maxBodyBytes = 65536);

    // Adds bytes. Call it every time data arrives, with pieces of any size.
    State feed(std::string_view bytes);

    State state() const { return m_state; }
    const Request& request() const { return m_request; }
    const std::string& error() const { return m_error; }

private:
    bool parseHead(std::string_view head);
    void fail(std::string message);

    std::string m_buffer;
    Request m_request;
    State m_state = State::NeedMore;
    std::string m_error;
    std::size_t m_maxHeaderBytes;
    std::size_t m_maxBodyBytes;
    std::size_t m_bodyStart = 0;
    std::size_t m_bodyLength = 0;
    bool m_headDone = false;
};

std::string_view reasonPhrase(int status);

// A complete response with Content-Length and "Connection: close".
std::string buildResponse(int status, std::string_view contentType, std::string_view body);

}  // namespace http
```

#### `qml/Main.qml`

```qml
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 760
    height: 700
    visible: true
    title: qsTr("REST client")
    color: Theme.background

    RestViewModel {
        id: rest
    }

    Component.onCompleted: rest.loadBooks()

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Books from a stub server")

        AppLabel {
            objectName: "statusLabel"
            text: rest.status
            color: rest.failed ? Theme.warning : Theme.text
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "#f8fafc"
            border.color: Theme.border
            clip: true

            ListView {
                objectName: "bookList"
                anchors.fill: parent
                anchors.margins: 8
                model: rest.books
                clip: true

                delegate: Text {
                    required property string modelData

                    width: ListView.view.width
                    text: modelData
                    color: Theme.text
                    font.pixelSize: Theme.fontSize
                }
            }
        }

        RowLayout {
            spacing: Theme.spacing

            TextField {
                id: titleInput

                objectName: "titleInput"
                Layout.fillWidth: true
                placeholderText: qsTr("The title of a new book")
                font.pixelSize: Theme.fontSize
                onAccepted: addButton.clicked()
            }

            AppButton {
                id: addButton

                objectName: "addButton"
                text: qsTr("Add")
                onClicked: {
                    rest.addBook(titleInput.text)
                    titleInput.clear()
                }
            }
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "loadButton"
                text: qsTr("Load books")
                onClicked: rest.loadBooks()
            }

            AppButton {
                objectName: "missingButton"
                text: qsTr("Missing book")
                onClicked: rest.loadMissingBook()
            }

            AppButton {
                objectName: "failButton"
                text: qsTr("Server error")
                onClicked: rest.loadFailing()
            }

            AppButton {
                objectName: "garbageButton"
                text: qsTr("Bad JSON")
                onClicked: rest.loadGarbage()
            }
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "slowButton"
                text: qsTr("Slow request")
                onClicked: rest.loadSlow()
            }

            AppButton {
                objectName: "cancelButton"
                text: qsTr("Cancel")
                enabled: rest.busy
                onClicked: rest.cancel()
            }

            AppButton {
                objectName: "serverButton"
                text: rest.serverRunning ? qsTr("Stop the server") : qsTr("Start the server")
                onClicked: rest.serverRunning ? rest.stopServer() : rest.startServer()
            }
        }

        AppLabel {
            text: qsTr("The server runs in this program on 127.0.0.1. The slow request waits 3 s, the client gives up after 1 s.")
            muted: true
        }
    }
}
```

#### `tests/http_message_test.cpp`

```cpp
// RequestParser and buildResponse test
//
// The request arrives in pieces, as it does from a socket.

#include "common/core/test_support.hpp"
#include "core/http_message.hpp"

#include <string>
#include <string_view>

namespace {

using State = http::RequestParser::State;

// Feeds the text one byte at a time, the hardest case for a parser.
State feedByByte(http::RequestParser& parser, std::string_view text)
{
    State state = State::NeedMore;
    for (const char c : text) {
        state = parser.feed(std::string_view{&c, 1});
    }
    return state;
}

}  // namespace

int main()
{
    // A simple GET with headers. Names are lower case, values are trimmed.
    {
        http::RequestParser parser;
        const auto state = parser.feed("GET /books?x=1 HTTP/1.1\r\nHost: 127.0.0.1\r\nAccept:  application/json \r\n\r\n");
        TUTORIAL_CHECK(state == State::Complete);
        TUTORIAL_CHECK(parser.request().method == "GET");
        TUTORIAL_CHECK(parser.request().target == "/books?x=1");
        TUTORIAL_CHECK(parser.request().headers.at("accept") == "application/json");
        TUTORIAL_CHECK(parser.request().body.empty());
    }

    // A POST with a body, in one piece and byte by byte.
    {
        const std::string text = "POST /books HTTP/1.1\r\nContent-Length: 15\r\n\r\n{\"title\":\"abc\"}";
        http::RequestParser whole;
        TUTORIAL_CHECK(whole.feed(text) == State::Complete);
        TUTORIAL_CHECK(whole.request().body == "{\"title\":\"abc\"}");

        http::RequestParser pieces;
        TUTORIAL_CHECK(feedByByte(pieces, text) == State::Complete);
        TUTORIAL_CHECK(pieces.request().body == "{\"title\":\"abc\"}");
    }

    // Not complete yet: the head, or the body, is missing a part.
    {
        http::RequestParser parser;
        TUTORIAL_CHECK(parser.feed("GET / HTTP/1.1\r\nHost: x") == State::NeedMore);
        TUTORIAL_CHECK(parser.feed("\r\n\r\n") == State::Complete);

        http::RequestParser body;
        TUTORIAL_CHECK(body.feed("POST / HTTP/1.1\r\nContent-Length: 4\r\n\r\nab") == State::NeedMore);
        TUTORIAL_CHECK(body.feed("cd") == State::Complete);
        TUTORIAL_CHECK(body.request().body == "abcd");
    }

    // Everything that is not valid is an error with a text, and it stays an error.
    {
        const char* bad[] = {
            "garbage\r\n\r\n",
            "get / HTTP/1.1\r\n\r\n",               // the method must be upper case
            "GET books HTTP/1.1\r\n\r\n",           // the target starts with a slash
            "GET / HTTP/2.0\r\n\r\n",
            "GET / HTTP/1.1\r\nno colon here\r\n\r\n",
            "POST / HTTP/1.1\r\nContent-Length: abc\r\n\r\n",
            "POST / HTTP/1.1\r\nContent-Length: -1\r\n\r\n",
            "POST / HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n",
        };
        for (const char* text : bad) {
            http::RequestParser parser;
            TUTORIAL_CHECK(parser.feed(text) == State::Error);
            TUTORIAL_CHECK(!parser.error().empty());
            TUTORIAL_CHECK(parser.feed("GET / HTTP/1.1\r\n\r\n") == State::Error);
        }
    }

    // The limits: a long head without the end, and a large body.
    {
        http::RequestParser head{64, 100};
        TUTORIAL_CHECK(head.feed("GET / HTTP/1.1\r\n") == State::NeedMore);
        TUTORIAL_CHECK(head.feed(std::string(100, 'a')) == State::Error);

        http::RequestParser body{64, 10};
        TUTORIAL_CHECK(body.feed("POST / HTTP/1.1\r\nContent-Length: 11\r\n\r\n") == State::Error);
        TUTORIAL_CHECK(body.error() == "The body is too large");

        http::RequestParser exact{64, 10};
        TUTORIAL_CHECK(exact.feed("POST / HTTP/1.1\r\nContent-Length: 10\r\n\r\n0123456789") == State::Complete);
    }

    // The response has the right length and the status text.
    {
        const std::string response = http::buildResponse(404, "application/json", "{}");
        TUTORIAL_CHECK(response.starts_with("HTTP/1.1 404 Not Found\r\n"));
        TUTORIAL_CHECK(response.find("Content-Length: 2\r\n") != std::string::npos);
        TUTORIAL_CHECK(response.find("Connection: close\r\n\r\n{}") != std::string::npos);
    }

    return tutorial::testResult();
}
```

#### `tests/rest_test.cpp`

```cpp
// StubServer, BookApi and RestViewModel test
//
// A real QNetworkAccessManager talks to the stub server over 127.0.0.1.

#include "backend/book_api.hpp"
#include "backend/rest_view_model.hpp"
#include "backend/stub_server.hpp"

#include <QElapsedTimer>
#include <QEventLoop>
#include <QJsonArray>
#include <QSignalSpy>
#include <QTcpSocket>
#include <QTest>
#include <QTimer>

namespace {

// Starts a request with `start` and waits for its result.
template <typename Start>
ApiResult run(BookApi& api, Start start)
{
    QSignalSpy spy{&api, &BookApi::finished};
    start();
    if (!spy.wait(5000)) {
        ApiResult timeout;
        timeout.message = QStringLiteral("the test timed out");
        timeout.kind = ApiResult::Kind::NetworkError;
        return timeout;
    }
    return qvariant_cast<ApiResult>(spy.takeFirst().at(0));
}

// Sends raw bytes and returns everything the server answers until it closes.
// The server runs in this process, so the wait must run the event loop.
QByteArray rawExchange(quint16 port, const QByteArray& request)
{
    QTcpSocket socket;
    QByteArray answer;
    QEventLoop loop;
    QTimer limit;
    limit.setSingleShot(true);
    QObject::connect(&socket, &QTcpSocket::connected, &socket, [&] { socket.write(request); });
    QObject::connect(&socket, &QTcpSocket::readyRead, &socket, [&] { answer += socket.readAll(); });
    QObject::connect(&socket, &QTcpSocket::disconnected, &loop, &QEventLoop::quit);
    QObject::connect(&limit, &QTimer::timeout, &loop, &QEventLoop::quit);
    socket.connectToHost(QHostAddress::LocalHost, port);
    limit.start(5000);
    loop.exec();
    return answer + socket.readAll();
}

}  // namespace

class RestTest : public QObject {
    Q_OBJECT

private:
    StubServer m_server;
    BookApi m_api;

private slots:
    void init()
    {
        m_server.close();
        m_server.setSlowDelay(2000);
        QVERIFY(m_server.listen());
        m_api.setBaseUrl(m_server.baseUrl());
        m_api.setTimeout(1000);
    }

    void theBaseUrlIsOnTheLoopbackAddress()
    {
        QCOMPARE(m_server.baseUrl().host(), QString{"127.0.0.1"});
        QVERIFY(m_server.port() != 0);
    }

    void getReturnsTheBooks()
    {
        const ApiResult result = run(m_api, [&] { m_api.get("/books", 7); });
        QVERIFY2(result.ok(), qPrintable(result.message));
        QCOMPARE(result.tag, 7);
        QCOMPARE(result.httpStatus, 200);
        QCOMPARE(result.json.array().size(), 3);
        QCOMPARE(result.json.array().at(0).toObject().value("title").toString(), QString{"The Quiet Lake"});
        QVERIFY(!m_api.busy());
    }

    void postAddsABook()
    {
        const ApiResult added = run(m_api, [&] { m_api.post("/books", QJsonObject{{"title", "New Title"}}); });
        QVERIFY2(added.ok(), qPrintable(added.message));
        QCOMPARE(added.httpStatus, 201);
        QCOMPARE(added.json.object().value("title").toString(), QString{"New Title"});

        const ApiResult list = run(m_api, [&] { m_api.get("/books"); });
        QCOMPARE(list.json.array().size(), 4);
    }

    void aBodyWithoutATitleIsRefused()
    {
        const ApiResult result = run(m_api, [&] { m_api.post("/books", QJsonObject{{"name", "x"}}); });
        QCOMPARE(result.kind, ApiResult::Kind::HttpError);
        QCOMPARE(result.httpStatus, 400);
        QVERIFY(result.message.contains("title is missing"));
    }

    void aMissingBookIs404WithTheMessageOfTheServer()
    {
        const ApiResult result = run(m_api, [&] { m_api.get("/books/99"); });
        QCOMPARE(result.kind, ApiResult::Kind::HttpError);
        QCOMPARE(result.httpStatus, 404);
        QVERIFY(result.message.contains("no such book"));
    }

    void aServerErrorIsReported()
    {
        const ApiResult result = run(m_api, [&] { m_api.get("/fail"); });
        QCOMPARE(result.kind, ApiResult::Kind::HttpError);
        QCOMPARE(result.httpStatus, 500);
        QVERIFY(result.message.contains("on purpose"));
    }

    void anAnswerThatIsNotJsonIsReported()
    {
        const ApiResult result = run(m_api, [&] { m_api.get("/garbage"); });
        QCOMPARE(result.kind, ApiResult::Kind::BadJson);
        QCOMPARE(result.httpStatus, 200);
        QVERIFY(result.message.contains("not valid JSON"));
    }

    void aSlowAnswerTimesOut()
    {
        m_api.setTimeout(300);
        QElapsedTimer clock;
        clock.start();
        const ApiResult result = run(m_api, [&] { m_api.get("/slow"); });
        QCOMPARE(result.kind, ApiResult::Kind::Timeout);
        // It ended because of the limit of 300 ms, not because the server answered after 2 s.
        QVERIFY(clock.elapsed() < 1800);
        QVERIFY(!m_api.busy());
    }

    void aRequestCanBeCancelled()
    {
        QSignalSpy spy{&m_api, &BookApi::finished};
        m_api.get("/slow", 3);
        QVERIFY(m_api.busy());
        m_api.cancel();
        QCOMPARE(spy.count(), 1);
        const ApiResult result = qvariant_cast<ApiResult>(spy.at(0).at(0));
        QCOMPARE(result.kind, ApiResult::Kind::Cancelled);
        QCOMPARE(result.tag, 3);
        QVERIFY(!m_api.busy());
    }

    void aNewRequestCancelsTheRunningOne()
    {
        QSignalSpy spy{&m_api, &BookApi::finished};
        m_api.get("/slow", 1);
        m_api.get("/books", 2);
        QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 2, 5000);
        QCOMPARE(qvariant_cast<ApiResult>(spy.at(0).at(0)).kind, ApiResult::Kind::Cancelled);
        const ApiResult second = qvariant_cast<ApiResult>(spy.at(1).at(0));
        QVERIFY(second.ok());
        QCOMPARE(second.tag, 2);
    }

    void noServerIsANetworkError()
    {
        m_server.close();
        const ApiResult result = run(m_api, [&] { m_api.get("/books"); });
        QCOMPARE(result.kind, ApiResult::Kind::NetworkError);
        QCOMPARE(result.httpStatus, 0);
        QVERIFY(result.message.contains("Could not reach"));
    }

    void theServerAnswersBadRequestsWithoutCrashing()
    {
        // Not an HTTP request at all.
        QVERIFY(rawExchange(m_server.port(), "this is not http\r\n\r\n").startsWith("HTTP/1.1 400"));
        // A body that is not JSON.
        const QByteArray body = "{oops";
        const QByteArray post = "POST /books HTTP/1.1\r\nContent-Length: " + QByteArray::number(body.size()) + "\r\n\r\n" + body;
        QVERIFY(rawExchange(m_server.port(), post).startsWith("HTTP/1.1 400"));
        // A method that the path does not know, and a path that does not exist.
        QVERIFY(rawExchange(m_server.port(), "DELETE /books HTTP/1.1\r\n\r\n").startsWith("HTTP/1.1 405"));
        QVERIFY(rawExchange(m_server.port(), "GET /nothing HTTP/1.1\r\n\r\n").startsWith("HTTP/1.1 404"));
        // Headers that never end.
        QVERIFY(rawExchange(m_server.port(), "GET / HTTP/1.1\r\n" + QByteArray(20000, 'h')).startsWith("HTTP/1.1 400"));
        // And it still works.
        QVERIFY(run(m_api, [&] { m_api.get("/books"); }).ok());
    }

    void theViewModelShowsTheResults()
    {
        RestViewModel model;
        model.setSlowDelay(2000);
        model.setTimeout(300);

        QSignalSpy status{&model, &RestViewModel::statusChanged};
        model.loadBooks();
        QVERIFY(model.busy());
        QTRY_COMPARE_WITH_TIMEOUT(model.books().size(), 3, 5000);
        QCOMPARE(model.status(), QString{"Loaded 3 book(s)"});
        QVERIFY(!model.failed());
        QCOMPARE(model.books().first(), QString{"1: The Quiet Lake"});

        model.addBook("Fresh Ink");
        QTRY_COMPARE_WITH_TIMEOUT(model.books().size(), 4, 5000);
        QCOMPARE(model.books().last(), QString{"4: Fresh Ink"});

        model.addBook("   ");
        QTRY_VERIFY_WITH_TIMEOUT(model.failed(), 5000);
        QVERIFY(model.status().contains("400"));
        QCOMPARE(model.books().size(), 4);

        model.loadMissingBook();
        QTRY_VERIFY_WITH_TIMEOUT(model.status().contains("404"), 5000);
        model.loadFailing();
        QTRY_VERIFY_WITH_TIMEOUT(model.status().contains("500"), 5000);
        model.loadGarbage();
        QTRY_VERIFY_WITH_TIMEOUT(model.status().contains("not valid JSON"), 5000);

        model.loadSlow();
        QTRY_VERIFY_WITH_TIMEOUT(model.status().contains("did not answer in time"), 5000);
        QVERIFY(model.failed());

        model.loadSlow();
        model.cancel();
        QCOMPARE(model.status(), QString{"The request was cancelled"});
        QVERIFY(!model.failed());  // a cancel is not an error

        model.stopServer();
        QVERIFY(!model.serverRunning());
        model.loadBooks();
        QTRY_VERIFY_WITH_TIMEOUT(model.status().contains("Could not reach"), 5000);
        model.startServer();
        QVERIFY(model.serverRunning());
        model.loadBooks();
        QTRY_VERIFY_WITH_TIMEOUT(!model.failed(), 5000);
    }

    void deletingTheViewModelWithARunningRequestIsSafe()
    {
        auto* model = new RestViewModel;
        model->setSlowDelay(2000);
        model->loadSlow();
        QVERIFY(model->busy());
        delete model;
        QTest::qWait(50);
    }
};

QTEST_GUILESS_MAIN(RestTest)
#include "rest_test.moc"
```

#### `tests/tst_rest_client.qml`

```qml
import QtQuick
import QtTest
import Lesson21

TestCase {
    id: testCase

    name: "RestClient"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_the_buttons_show_every_kind_of_result() {
        const window = createTemporaryObject(windowComponent, testCase)
        const content = window.contentItem
        const status = findChild(content, "statusLabel")
        const list = findChild(content, "bookList")

        // The first load starts by itself.
        tryCompare(status, "text", "Loaded 3 book(s)", 5000)
        compare(list.count, 3)

        findChild(content, "titleInput").text = "Added in a test"
        findChild(content, "addButton").clicked()
        tryCompare(status, "text", "Added: Added in a test", 5000)
        compare(list.count, 4)

        findChild(content, "missingButton").clicked()
        tryVerify(function () { return status.text.indexOf("404") >= 0 }, 5000)
        findChild(content, "failButton").clicked()
        tryVerify(function () { return status.text.indexOf("500") >= 0 }, 5000)
        findChild(content, "garbageButton").clicked()
        tryVerify(function () { return status.text.indexOf("not valid JSON") >= 0 }, 5000)

        // Cancel is only possible while a request runs.
        const cancel = findChild(content, "cancelButton")
        compare(cancel.enabled, false)
        findChild(content, "slowButton").clicked()
        tryCompare(cancel, "enabled", true, 2000)
        cancel.clicked()
        tryCompare(status, "text", "The request was cancelled", 2000)
        tryCompare(cancel, "enabled", false, 2000)

        findChild(content, "serverButton").clicked()
        findChild(content, "loadButton").clicked()
        tryVerify(function () { return status.text.indexOf("Could not reach") >= 0 }, 5000)
    }
}
```

## Reference

- Headers: `<QNetworkAccessManager>`, `<QNetworkRequest>`, `<QNetworkReply>`, `<QJsonDocument>`, `<QJsonObject>`, `<QJsonArray>`, `<QJsonParseError>`, `<QTcpServer>`, `<QTcpSocket>`, `<QPointer>`
- Types: `QNetworkReply::abort()`, `QTimer`, `QNetworkReply::errorOccurred`, `QJsonDocument::fromJson()`
- Qt modules: Qt Core, Qt Network, Qt Qml, Qt Quick, Qt Test
- C++ standard: C++23
