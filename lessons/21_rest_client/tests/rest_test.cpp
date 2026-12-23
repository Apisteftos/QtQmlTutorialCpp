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
