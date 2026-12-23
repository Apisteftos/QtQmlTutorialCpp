// Logging test
//
// Checks the log center and the processor: levels, categories, other threads,
// the limit of the list and that the old message handler is restored.

#include "backend/log_center.hpp"
#include "backend/processor.hpp"

#include <QRegularExpression>
#include <QTest>

#include <thread>

class LoggingTest : public QObject {
    Q_OBJECT

    // Messages arrive through the event loop.
    static void settle() { QTest::qWait(20); }

    static bool contains(const LogCenter& center, const QString& text)
    {
        return center.messages().join(QLatin1Char('\n')).contains(text);
    }

private slots:
    void warningIsCollected()
    {
        LogCenter center;
        Processor processor;
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression{QStringLiteral("ignored invalid value")});
        processor.process(-5.0);
        settle();
        QVERIFY(contains(center, QStringLiteral("[lesson15.sensor] warning: ignored invalid value")));
        QCOMPARE(processor.processed(), 0);
    }

    void debugIsOffUntilEnabled()
    {
        LogCenter center;
        Processor processor;
        processor.process(10.0);
        settle();
        QVERIFY(!contains(center, QStringLiteral("processing")));

        center.setSensorDebug(true);
        processor.process(11.0);
        settle();
        QVERIFY(contains(center, QStringLiteral("[lesson15.sensor] debug: processing 11")));

        center.setSensorDebug(false);
        QCOMPARE(processor.processed(), 2);
    }

    void infoAboveTheLimit()
    {
        LogCenter center;
        Processor processor;
        processor.setLimit(5.0);
        processor.process(9.0);
        settle();
        QVERIFY(contains(center, QStringLiteral("is above the limit")));
    }

    void messagesFromAnotherThreadArrive()
    {
        LogCenter center;
        std::thread worker{[] { qInfo() << "hello from a worker thread"; }};
        worker.join();
        settle();
        QVERIFY(contains(center, QStringLiteral("hello from a worker thread")));
    }

    void listIsLimited()
    {
        LogCenter center;
        for (int i = 0; i < 250; ++i) {
            qInfo() << "line" << i;
        }
        settle();
        QCOMPARE(center.messages().size(), 200);
        QVERIFY(center.messages().last().contains(QStringLiteral("line 249")));
        center.clear();
        QVERIFY(center.messages().isEmpty());
    }

    void oldHandlerIsRestored()
    {
        const QtMessageHandler before = qInstallMessageHandler(nullptr);
        qInstallMessageHandler(before);
        {
            LogCenter center;
        }
        const QtMessageHandler after = qInstallMessageHandler(nullptr);
        qInstallMessageHandler(before);
        QVERIFY(before == after);
    }
};

QTEST_GUILESS_MAIN(LoggingTest)
#include "logging_test.moc"
