// SignalViewModel test
//
// The producer thread, the buffer and the frame timer working together.

#include "backend/signal_view_model.hpp"

#include <QSignalSpy>
#include <QTest>

class SignalViewModelTest : public QObject {
    Q_OBJECT

private slots:
    void samplesArriveFrameByFrame()
    {
        SignalViewModel model;
        QSignalSpy frames{&model, &SignalViewModel::frameReady};
        model.setRate(200);
        model.start();
        QVERIFY(model.running());
        QTRY_VERIFY_WITH_TIMEOUT(model.received() >= 20, 5000);
        QVERIFY(frames.count() > 2);
        QVERIFY(model.history().size() > 0);
        QVERIFY(model.history().size() <= model.history().capacity());
        // A sample cannot arrive before it was made. The upper limit is generous.
        QVERIFY(model.latencyMean() >= 0.0);
        QVERIFY(model.latencyMean() < 1000.0);
        QVERIFY(model.latencyMax() >= model.latencyMean());
        QVERIFY(model.framesPerSecond() > 5.0);

        model.stop();
        QVERIFY(!model.running());
        const qulonglong received = model.received();
        QTest::qWait(60);
        QCOMPARE(model.received(), received);
    }

    void aFrozenUiDropsSamples()
    {
        SignalViewModel model;
        model.setRate(1000);
        model.start();
        QTRY_VERIFY_WITH_TIMEOUT(model.received() >= 10, 5000);
        // 300 ms of 1000 samples per second are 300 samples, more than the 256 that fit.
        // A slow machine may produce less, so freeze again until some are lost.
        for (int attempt = 0; attempt < 10 && model.dropped() == 0; ++attempt) {
            model.stall(300);
            QTest::qWait(40);
        }
        QVERIFY(model.dropped() > 0);
        // The samples that waited were late: the worst latency shows it.
        QVERIFY(model.latencyMax() > 50.0);
        model.stop();
    }

    void startingAgainClearsTheNumbers()
    {
        SignalViewModel model;
        model.start();
        QTRY_VERIFY_WITH_TIMEOUT(model.received() >= 10, 5000);
        model.stop();
        model.start();
        QVERIFY(model.received() < 10);
        QCOMPARE(model.dropped(), qulonglong{0});
        QCOMPARE(model.latencyMax(), 0.0);
        model.stop();
    }

    void changingTheRateWhileRunningRestarts()
    {
        SignalViewModel model;
        model.start();
        model.setRate(50);
        QVERIFY(model.running());
        QCOMPARE(model.rate(), 50);
        QTRY_VERIFY_WITH_TIMEOUT(model.received() >= 5, 5000);
        model.setRate(100000);  // is limited to 10000
        QCOMPARE(model.rate(), 10000);
        model.stop();
    }

    void deletingWhileRunningIsSafe()
    {
        auto* model = new SignalViewModel;
        model->start();
        QTRY_VERIFY_WITH_TIMEOUT(model->received() > 0, 5000);
        delete model;
        QTest::qWait(50);
    }
};

QTEST_GUILESS_MAIN(SignalViewModelTest)
#include "signal_view_model_test.moc"
