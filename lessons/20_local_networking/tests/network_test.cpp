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
