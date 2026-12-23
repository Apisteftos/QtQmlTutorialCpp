# Lesson 20: Local networking

## Goal

Send lines of text over a TCP connection on 127.0.0.1, without blocking the UI, and handle partial data, errors and too long lines.

## Screenshot

![Local networking](../../docs/screenshots/20_local_networking.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_20_local_networking
./build/debug/bin/lesson_20_local_networking
```

## Explanation

Two programs on one computer can talk through a **TCP connection**. This lesson builds a small server and a client for lines of text. Both
run in one process, and both use **127.0.0.1** only, the address of the own computer. Other computers cannot reach it, and the program never connects to anything else.

**Server.** `QTcpServer::listen(QHostAddress::LocalHost, 0)` listens on 127.0.0.1. Port 0 means "any free port", and `serverPort()` tells which one was chosen, so the lesson never fights with
another program over a port number. The signal `newConnection` fires for each client, and `nextPendingConnection()` gives a `QTcpSocket`. The server answers every line with `echo: ` and the line in upper case.

**Client.** `QTcpSocket::connectToHost()` returns at once. The result comes later as a signal: `connected` or `errorOccurred`. A `QTimer` gives up after two seconds, so a connection that never
opens cannot leave the program waiting. A refused connection (the "Try a closed port" button) arrives as an `errorOccurred` signal with a readable text.

**No blocking.** All of this runs on the event loop of the GUI thread. There are no `waitFor...()` calls in the program, only signals and slots, so the window stays alive while the network works.
(The test uses `waitForConnected()` in two places on a plain socket. That is fine in a test and not in an application.)

**TCP is a stream.** TCP does not keep message boundaries. One `readyRead` may deliver half a line, one line, or five. The protocol here is "one message is one line that ends with a newline". The class `LineFramer`
(in `core/`, plain C++ without Qt, so it can be tested without a network) collects the bytes and gives back only whole lines. A `\r\n` ending is accepted too.

**Limits.** A peer can send bytes and never a newline. Without a limit the buffer would grow until the program runs out of memory. `LineFramer` has a maximum line length (1024 bytes here). When it is exceeded,
the server reports an error and closes that connection. The client refuses to send a text with a newline inside, because that would be two messages.

**Ownership.** The client sockets are children of the `QTcpServer`. When a client disconnects, the server removes it from its table and calls `deleteLater()`. It does not use `delete` inside the signal
of the socket, which is not safe. `close()` on the server closes all of its clients.

**Test.** The core test feeds the framer in pieces. The backend test runs the real server and clients over 127.0.0.1: one answer, two clients at once, a line in pieces, a line that is too long, a closed port
and a stopped server. The tests wait with `QTRY_*` and a time limit, never with a fixed sleep for the result. Lesson 21 builds a REST client on top of the same ideas.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson20
    CORE_SOURCES core/line_framer.cpp core/line_framer.hpp
    BACKEND_SOURCES
        backend/line_client.cpp backend/line_client.hpp
        backend/line_server.cpp backend/line_server.hpp
        backend/network_view_model.cpp backend/network_view_model.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/line_framer_test.cpp
    BACKEND_TESTS tests/network_test.cpp
    QML_TEST_DIR tests
    LINK_LIBRARIES Qt6::Network)
```

#### `main.cpp`

```cpp
// Lesson 20: Local networking
//
// A TCP server and a client for lines of text, both on 127.0.0.1.
// Shows QTcpServer, QTcpSocket, a framer for the byte stream, timeouts and limits.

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
    engine.loadFromModule("Lesson20", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `backend/line_client.cpp`

```cpp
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
```

#### `backend/line_client.hpp`

```cpp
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
```

#### `backend/line_server.cpp`

```cpp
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
```

#### `backend/line_server.hpp`

```cpp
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
```

#### `backend/network_view_model.cpp`

```cpp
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
```

#### `backend/network_view_model.hpp`

```cpp
#pragma once

// The view model for the network lesson. It owns one server and one client,
// both on 127.0.0.1, and keeps a short log of what happens.

#include "backend/line_client.hpp"
#include "backend/line_server.hpp"

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class NetworkViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool serverListening READ serverListening NOTIFY serverChanged)
    Q_PROPERTY(int serverPort READ serverPort NOTIFY serverChanged)
    Q_PROPERTY(int serverClients READ serverClients NOTIFY serverChanged)
    Q_PROPERTY(bool clientConnected READ clientConnected NOTIFY clientChanged)
    Q_PROPERTY(QStringList log READ log NOTIFY logChanged)

public:
    explicit NetworkViewModel(QObject* parent = nullptr);
    ~NetworkViewModel() override;

    bool serverListening() const;
    int serverPort() const;
    int serverClients() const;
    bool clientConnected() const;
    QStringList log() const;

    Q_INVOKABLE void startServer();
    Q_INVOKABLE void stopServer();
    Q_INVOKABLE void connectClient();
    // Connects to a port where nobody listens, to show how an error arrives.
    Q_INVOKABLE void connectToClosedPort();
    Q_INVOKABLE void disconnectClient();
    Q_INVOKABLE void send(const QString& text);

signals:
    void serverChanged();
    void clientChanged();
    void logChanged();

private:
    void addLog(const QString& line);

    // Members are destroyed in the opposite order. The log is declared first, so it
    // is destroyed last, and the server and the client never see a missing log.
    QStringList m_log;
    LineServer m_server;
    LineClient m_client;
};
```

#### `core/line_framer.cpp`

```cpp
#include "core/line_framer.hpp"

namespace wire {

LineFramer::LineFramer(std::size_t maxLineLength)
    : m_maxLineLength{maxLineLength}
{
}

void LineFramer::append(std::string_view bytes)
{
    if (m_overflowed) {
        return;
    }
    m_buffer.append(bytes);

    // Every piece between two newlines, and the unfinished piece at the end, must fit.
    std::size_t start = 0;
    while (true) {
        const std::size_t end = m_buffer.find('\n', start);
        const std::size_t length = (end == std::string::npos ? m_buffer.size() : end) - start;
        if (length > m_maxLineLength) {
            m_overflowed = true;
            m_buffer.clear();
            return;
        }
        if (end == std::string::npos) {
            return;
        }
        start = end + 1;
    }
}

std::optional<std::string> LineFramer::next()
{
    const std::size_t end = m_buffer.find('\n');
    if (end == std::string::npos) {
        return std::nullopt;
    }
    std::string line = m_buffer.substr(0, end);
    m_buffer.erase(0, end + 1);
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

}  // namespace wire
```

#### `core/line_framer.hpp`

```cpp
#pragma once

// Cuts a stream of bytes into lines. Plain C++23, no Qt.
//
// TCP is a stream, not a list of messages. One read can hold half a line, one
// line, or five lines. This class collects the bytes and hands out whole lines.

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace wire {

class LineFramer {
public:
    // A line longer than `maxLineLength` bytes is an error, so a peer that never
    // sends a newline cannot make the buffer grow without a limit.
    explicit LineFramer(std::size_t maxLineLength = 1024);

    void append(std::string_view bytes);

    // The next complete line without its "\n" or "\r\n", or nothing if there is none.
    std::optional<std::string> next();

    // True after a line was too long. The buffer is empty then, and the owner
    // should close the connection.
    bool overflowed() const { return m_overflowed; }

private:
    std::string m_buffer;
    std::size_t m_maxLineLength;
    bool m_overflowed = false;
};

}  // namespace wire
```

#### `qml/Main.qml`

```qml
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 760
    height: 640
    visible: true
    title: qsTr("Local networking")
    color: Theme.background

    NetworkViewModel {
        id: network
    }

    // Start everything once, so the log shows a complete conversation.
    Component.onCompleted: {
        network.startServer()
        network.connectClient()
    }

    Connections {
        target: network

        function onClientConnectedChanged() {
            if (network.clientConnected && !hello.sent) {
                hello.sent = true
                network.send(qsTr("hello from the client"))
            }
        }
    }

    QtObject {
        id: hello

        property bool sent: false
    }

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Server and client on 127.0.0.1")

        AppLabel {
            objectName: "serverLabel"
            text: network.serverListening
                  ? qsTr("Server: listening on port %1, %2 client(s)").arg(network.serverPort).arg(network.serverClients)
                  : qsTr("Server: not listening")
        }

        AppLabel {
            objectName: "clientLabel"
            text: network.clientConnected ? qsTr("Client: connected") : qsTr("Client: not connected")
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "#f8fafc"
            border.color: Theme.border
            clip: true

            ListView {
                id: logView

                objectName: "logView"
                anchors.fill: parent
                anchors.margins: 8
                model: network.log
                clip: true
                // The newest line is at the bottom.
                onCountChanged: positionViewAtEnd()

                delegate: Text {
                    required property string modelData

                    width: ListView.view.width
                    text: modelData
                    color: Theme.text
                    font.pixelSize: 14
                    wrapMode: Text.WordWrap
                }
            }
        }

        RowLayout {
            spacing: Theme.spacing

            TextField {
                id: input

                objectName: "input"
                Layout.fillWidth: true
                placeholderText: qsTr("A line to send")
                font.pixelSize: Theme.fontSize
                onAccepted: sendButton.clicked()
            }

            AppButton {
                id: sendButton

                objectName: "sendButton"
                text: qsTr("Send")
                onClicked: {
                    network.send(input.text)
                    input.clear()
                }
            }
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "startServerButton"
                text: network.serverListening ? qsTr("Stop server") : qsTr("Start server")
                onClicked: network.serverListening ? network.stopServer() : network.startServer()
            }

            AppButton {
                objectName: "connectButton"
                text: network.clientConnected ? qsTr("Disconnect") : qsTr("Connect")
                onClicked: network.clientConnected ? network.disconnectClient() : network.connectClient()
            }

            AppButton {
                objectName: "closedPortButton"
                text: qsTr("Try a closed port")
                onClicked: network.connectToClosedPort()
            }
        }

        AppLabel {
            text: qsTr("Only 127.0.0.1 is used. Other computers cannot reach this server.")
            muted: true
        }
    }
}
```

#### `tests/line_framer_test.cpp`

```cpp
// LineFramer test
//
// A stream of bytes arrives in pieces. The framer must give back whole lines.

#include "common/core/test_support.hpp"
#include "core/line_framer.hpp"

#include <string>
#include <vector>

namespace {

std::vector<std::string> allLines(wire::LineFramer& framer)
{
    std::vector<std::string> lines;
    while (auto line = framer.next()) {
        lines.push_back(*line);
    }
    return lines;
}

}  // namespace

int main()
{
    // One line in one piece.
    {
        wire::LineFramer framer;
        framer.append("hello\n");
        TUTORIAL_CHECK(allLines(framer) == std::vector<std::string>{"hello"});
        TUTORIAL_CHECK(!framer.next().has_value());
    }

    // A line that arrives in three pieces is given back only when it is complete.
    {
        wire::LineFramer framer;
        framer.append("he");
        TUTORIAL_CHECK(!framer.next().has_value());
        framer.append("llo wor");
        TUTORIAL_CHECK(!framer.next().has_value());
        framer.append("ld\n");
        TUTORIAL_CHECK(allLines(framer) == std::vector<std::string>{"hello world"});
    }

    // Several lines in one piece, and a start of the next one.
    {
        wire::LineFramer framer;
        framer.append("one\ntwo\r\n\nthr");
        TUTORIAL_CHECK((allLines(framer) == std::vector<std::string>{"one", "two", ""}));
        framer.append("ee\n");
        TUTORIAL_CHECK(allLines(framer) == std::vector<std::string>{"three"});
    }

    // A line may be exactly as long as the limit, but not longer.
    {
        wire::LineFramer framer{5};
        framer.append("12345\n");
        TUTORIAL_CHECK(!framer.overflowed());
        TUTORIAL_CHECK(allLines(framer) == std::vector<std::string>{"12345"});
        framer.append("123456\n");
        TUTORIAL_CHECK(framer.overflowed());
        TUTORIAL_CHECK(!framer.next().has_value());
    }

    // Bytes without a newline are an error too, as soon as they are too many.
    {
        wire::LineFramer framer{4};
        framer.append("abc");
        TUTORIAL_CHECK(!framer.overflowed());
        framer.append("de");
        TUTORIAL_CHECK(framer.overflowed());
        framer.append("more\n");
        TUTORIAL_CHECK(!framer.next().has_value());
    }

    return tutorial::testResult();
}
```

#### `tests/network_test.cpp`

```cpp
// LineServer, LineClient and NetworkViewModel test
//
// Everything runs on 127.0.0.1 inside the test process.

#include "backend/line_client.hpp"
#include "backend/line_server.hpp"
#include "backend/network_view_model.hpp"

#include <QSignalSpy>
#include <QTcpSocket>
#include <QTest>

class NetworkTest : public QObject {
    Q_OBJECT

private slots:
    void theServerListensOnTheLoopbackAddressOnly()
    {
        LineServer server;
        QVERIFY(!server.isListening());
        QVERIFY(server.listen());
        QVERIFY(server.isListening());
        QVERIFY(server.port() != 0);
        QCOMPARE(server.address(), QHostAddress{QHostAddress::LocalHost});
        server.close();
        QVERIFY(!server.isListening());
    }

    void aLineGetsAnAnswer()
    {
        LineServer server;
        QVERIFY(server.listen());
        LineClient client;
        QSignalSpy connected{&client, &LineClient::connectedChanged};
        QSignalSpy answers{&client, &LineClient::lineReceived};
        QSignalSpy received{&server, &LineServer::lineReceived};

        QVERIFY(!client.send("too early"));  // not connected yet
        client.connectToServer(server.port());
        QTRY_VERIFY_WITH_TIMEOUT(client.isConnected(), 5000);
        QTRY_COMPARE_WITH_TIMEOUT(server.clientCount(), 1, 5000);

        QVERIFY(client.send("hello"));
        QTRY_COMPARE_WITH_TIMEOUT(answers.count(), 1, 5000);
        QCOMPARE(received.takeFirst().at(0).toString(), QString{"hello"});
        QCOMPARE(answers.takeFirst().at(0).toString(), QString{"echo: HELLO"});

        // A line with a newline inside would be two messages. It is refused.
        QVERIFY(!client.send("one\ntwo"));

        client.disconnectFromServer();
        QTRY_COMPARE_WITH_TIMEOUT(server.clientCount(), 0, 5000);
        QVERIFY(!client.isConnected());
    }

    void severalClientsAreServedAtTheSameTime()
    {
        LineServer server;
        QVERIFY(server.listen());
        LineClient first;
        LineClient second;
        QSignalSpy firstAnswers{&first, &LineClient::lineReceived};
        QSignalSpy secondAnswers{&second, &LineClient::lineReceived};
        first.connectToServer(server.port());
        second.connectToServer(server.port());
        QTRY_VERIFY_WITH_TIMEOUT(first.isConnected() && second.isConnected(), 5000);
        QTRY_COMPARE_WITH_TIMEOUT(server.clientCount(), 2, 5000);

        QVERIFY(first.send("a"));
        QVERIFY(second.send("b"));
        QTRY_COMPARE_WITH_TIMEOUT(firstAnswers.count(), 1, 5000);
        QTRY_COMPARE_WITH_TIMEOUT(secondAnswers.count(), 1, 5000);
        QCOMPARE(firstAnswers.at(0).at(0).toString(), QString{"echo: A"});
        QCOMPARE(secondAnswers.at(0).at(0).toString(), QString{"echo: B"});
    }

    void aLineInPiecesIsAssembled()
    {
        LineServer server;
        QVERIFY(server.listen());
        QSignalSpy received{&server, &LineServer::lineReceived};

        QTcpSocket raw;
        raw.connectToHost(QHostAddress::LocalHost, server.port());
        QVERIFY(raw.waitForConnected(5000));
        raw.write("par");
        QVERIFY(raw.waitForBytesWritten(5000));
        QTest::qWait(30);
        QCOMPARE(received.count(), 0);  // the line is not complete
        raw.write("tial\nsecond\n");
        QTRY_COMPARE_WITH_TIMEOUT(received.count(), 2, 5000);
        QCOMPARE(received.at(0).at(0).toString(), QString{"partial"});
        QCOMPARE(received.at(1).at(0).toString(), QString{"second"});
    }

    void aTooLongLineDisconnectsTheClient()
    {
        LineServer server;
        QVERIFY(server.listen());
        QSignalSpy failures{&server, &LineServer::failed};
        QTcpSocket raw;
        raw.connectToHost(QHostAddress::LocalHost, server.port());
        QVERIFY(raw.waitForConnected(5000));
        raw.write(QByteArray(5000, 'x'));  // no newline, more than the limit of 1024
        QVERIFY(raw.waitForBytesWritten(5000));
        QTRY_COMPARE_WITH_TIMEOUT(failures.count(), 1, 5000);
        QTRY_COMPARE_WITH_TIMEOUT(server.clientCount(), 0, 5000);
    }

    void aClosedPortGivesAnError()
    {
        // Ask for a free port, close it, and connect to it.
        quint16 closedPort = 0;
        {
            LineServer probe;
            QVERIFY(probe.listen());
            closedPort = probe.port();
        }
        LineClient client;
        QSignalSpy failures{&client, &LineClient::failed};
        client.connectToServer(closedPort);
        QTRY_COMPARE_WITH_TIMEOUT(failures.count(), 1, 5000);
        QVERIFY(!client.isConnected());
        QVERIFY(!failures.at(0).at(0).toString().isEmpty());
    }

    void stoppingTheServerClosesTheClients()
    {
        LineServer server;
        QVERIFY(server.listen());
        LineClient client;
        client.connectToServer(server.port());
        QTRY_VERIFY_WITH_TIMEOUT(client.isConnected(), 5000);
        server.close();
        QTRY_VERIFY_WITH_TIMEOUT(!client.isConnected(), 5000);
    }

    void theViewModelTellsTheStory()
    {
        NetworkViewModel model;
        model.connectClient();  // the server is not started yet
        QVERIFY(model.log().last().contains("start the server first"));

        model.startServer();
        QVERIFY(model.serverListening());
        model.connectClient();
        QTRY_VERIFY_WITH_TIMEOUT(model.clientConnected(), 5000);
        model.send("ping");
        QTRY_VERIFY_WITH_TIMEOUT(model.log().join('\n').contains("Client received: echo: PING"), 5000);

        model.connectToClosedPort();
        QTRY_VERIFY_WITH_TIMEOUT(model.log().join('\n').contains("Client error"), 5000);
        QVERIFY(!model.clientConnected());

        model.send("nobody listens");
        QVERIFY(model.log().last().contains("not connected"));
    }
};

QTEST_GUILESS_MAIN(NetworkTest)
#include "network_test.moc"
```

#### `tests/tst_local_networking.qml`

```qml
import QtQuick
import QtTest
import Lesson20

TestCase {
    id: testCase

    name: "LocalNetworking"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function logText(content) {
        const view = findChild(content, "logView")
        const lines = []
        for (let i = 0; i < view.model.length; ++i) {
            lines.push(view.model[i])
        }
        return lines.join("\n")
    }

    function test_the_conversation_and_the_buttons() {
        const window = createTemporaryObject(windowComponent, testCase)
        const content = window.contentItem
        const client = findChild(content, "clientLabel")

        // The window starts the server and the client by itself and sends a first line.
        tryCompare(client, "text", "Client: connected", 5000)
        tryVerify(function () { return logText(content).indexOf("Client received: echo: HELLO FROM THE CLIENT") >= 0 }, 5000)

        const input = findChild(content, "input")
        input.text = "second line"
        findChild(content, "sendButton").clicked()
        tryVerify(function () { return logText(content).indexOf("echo: SECOND LINE") >= 0 }, 5000)
        compare(input.text, "")

        findChild(content, "connectButton").clicked()
        tryCompare(client, "text", "Client: not connected", 5000)

        findChild(content, "closedPortButton").clicked()
        tryVerify(function () { return logText(content).indexOf("Client error") >= 0 }, 5000)

        findChild(content, "startServerButton").clicked()
        tryCompare(findChild(content, "serverLabel"), "text", "Server: not listening", 5000)
    }
}
```

## Reference

- Headers: `<QTcpServer>`, `<QTcpSocket>`, `<QHostAddress>`, `<QTimer>`, `<QHash>`
- Types: `QTcpServer::listen()`, `QTcpServer::nextPendingConnection()`, `QTcpSocket::connectToHost()`, `QAbstractSocket::errorOccurred`, `QHostAddress::LocalHost`
- Qt modules: Qt Core, Qt Network, Qt Qml, Qt Quick, Qt Test
- C++ standard: C++23
