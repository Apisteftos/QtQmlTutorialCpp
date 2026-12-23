// CountViewModel test
//
// Counts with Qt Concurrent and checks the result, the progress, the
// cancel and the end of the program while a task runs.

#include "backend/count_view_model.hpp"

#include <QSignalSpy>
#include <QTest>

class CountViewModelTest : public QObject {
    Q_OBJECT

private slots:
    void countsWithAllCores()
    {
        CountViewModel model;
        QSignalSpy finished{&model, &CountViewModel::finished};
        model.start(1'000'000, true);
        QVERIFY(model.busy());
        QVERIFY(finished.wait(20000));
        QVERIFY(!model.busy());
        QCOMPARE(model.result(), qulonglong{78498});  // known value: primes below one million
        QVERIFY(!model.canceled());
        QCOMPARE(model.progress(), 1.0);
    }

    void oneThreadGivesTheSameResult()
    {
        CountViewModel model;
        QSignalSpy finished{&model, &CountViewModel::finished};
        model.start(300'000, false);
        QVERIFY(finished.wait(20000));
        QCOMPARE(model.result(), qulonglong{25997});
    }

    void progressIsReported()
    {
        CountViewModel model;
        QSignalSpy progress{&model, &CountViewModel::progressChanged};
        QSignalSpy finished{&model, &CountViewModel::finished};
        model.start(2'000'000, false);
        QVERIFY(finished.wait(30000));
        QVERIFY(progress.count() > 2);
    }

    void cancelEndsEarly()
    {
        CountViewModel model;
        QSignalSpy finished{&model, &CountViewModel::finished};
        model.start(400'000'000, false);  // far too much for one thread
        QTest::qWait(30);
        model.cancel();
        QVERIFY(finished.wait(20000));
        QVERIFY(model.canceled());
        QVERIFY(model.progress() < 1.0);
        QVERIFY(!model.busy());
    }

    void secondStartWhileBusyIsIgnored()
    {
        CountViewModel model;
        QSignalSpy finished{&model, &CountViewModel::finished};
        model.start(1'000'000, true);
        model.start(5, true);
        QVERIFY(finished.wait(20000));
        QCOMPARE(finished.count(), 1);
        QCOMPARE(model.result(), qulonglong{78498});
    }

    void deletingWhileBusyIsSafe()
    {
        auto* model = new CountViewModel;
        model->start(400'000'000, true);
        QTest::qWait(30);
        delete model;
    }
};

QTEST_GUILESS_MAIN(CountViewModelTest)
#include "count_view_model_test.moc"
