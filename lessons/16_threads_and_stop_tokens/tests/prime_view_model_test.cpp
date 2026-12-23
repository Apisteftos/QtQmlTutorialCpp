// PrimeViewModel test
//
// The numbers of the worker reach the view model through the event loop.

#include "backend/prime_view_model.hpp"

#include <QSignalSpy>
#include <QTest>

class PrimeViewModelTest : public QObject {
    Q_OBJECT

private slots:
    void progressArrivesInTheGuiThread()
    {
        PrimeViewModel model;
        QSignalSpy progress{&model, &PrimeViewModel::progressChanged};
        model.start();
        QVERIFY(model.running());
        QTRY_VERIFY_WITH_TIMEOUT(model.primeCount() >= 5, 5000);
        QVERIFY(progress.count() > 0);
        QTRY_VERIFY_WITH_TIMEOUT(model.recentPrimes().size() >= 5, 5000);
        // At most 8 are kept, and they arrive in order.
        const QStringList recent = model.recentPrimes();
        QVERIFY(recent.size() <= 8);
        for (qsizetype i = 1; i < recent.size(); ++i) {
            QVERIFY(recent.at(i).toULongLong() > recent.at(i - 1).toULongLong());
        }
        model.stop();
        QVERIFY(!model.running());
    }

    void pauseAndResume()
    {
        PrimeViewModel model;
        model.start();
        QTRY_VERIFY_WITH_TIMEOUT(model.checked() > 10, 5000);
        model.pause();
        QVERIFY(model.paused());
        model.resume();
        QVERIFY(!model.paused());
        model.stop();
    }

    void deletingWhileRunningIsSafe()
    {
        auto* model = new PrimeViewModel;
        model->start();
        QTRY_VERIFY_WITH_TIMEOUT(model->primeCount() > 0, 5000);
        delete model;
        // Queued calls for the deleted object must be dropped, not delivered.
        QTest::qWait(50);
    }
};

QTEST_GUILESS_MAIN(PrimeViewModelTest)
#include "prime_view_model_test.moc"
