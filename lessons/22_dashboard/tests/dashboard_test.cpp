// SensorModel and DashboardViewModel test
//
// Real threads, real timer, real background task. Time limits only.

#include "backend/dashboard_view_model.hpp"
#include "backend/sensor_model.hpp"

#include <QAbstractItemModelTester>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

class DashboardTest : public QObject {
    Q_OBJECT

private slots:
    void theModelHasOneRowPerSensor()
    {
        SensorModel model;
        QAbstractItemModelTester tester{&model, QAbstractItemModelTester::FailureReportingMode::QtTest};
        QCOMPARE(model.rowCount(), 4);
        QCOMPARE(model.data(model.index(0), SensorModel::NameRole).toString(), QString{"Room temperature"});
        QVERIFY(!model.data(model.index(0), SensorModel::AlarmRole).toBool());
        QVERIFY(!model.data(model.index(9), SensorModel::NameRole).isValid());
        QCOMPARE(model.roleNames().value(SensorModel::ReadingRole), QByteArray{"reading"});
    }

    void pullingTakesTheReadingsOfTheThreads()
    {
        SensorModel model;
        QSignalSpy changed{&model, &QAbstractItemModel::dataChanged};
        model.start(std::chrono::milliseconds{5});
        QVERIFY(model.running());
        std::size_t total = 0;
        QTRY_VERIFY_WITH_TIMEOUT((total += model.pull()) >= 40, 5000);
        QVERIFY(changed.count() > 0);
        const QModelIndex first = model.index(0);
        QVERIFY(model.data(first, SensorModel::HistoryRole).value<QList<qreal>>().size() > 3);
        QVERIFY(model.data(first, SensorModel::MaximumRole).toDouble() >= model.data(first, SensorModel::MinimumRole).toDouble());
        model.stop();
        QVERIFY(!model.running());
        QCOMPARE(model.summaries().size(), std::size_t{4});
    }

    void theViewModelRunsAndPauses()
    {
        DashboardViewModel dashboard;
        QSignalSpy frames{&dashboard, &DashboardViewModel::frameReady};
        dashboard.start();
        QVERIFY(dashboard.running());
        QTRY_VERIFY_WITH_TIMEOUT(frames.count() > 5, 5000);
        QTRY_VERIFY_WITH_TIMEOUT(dashboard.sensors()->data(dashboard.sensors()->index(1), SensorModel::MeanRole).toDouble() > 900.0, 5000);
        QVERIFY(dashboard.framesPerSecond() > 5.0);
        dashboard.stop();
        QVERIFY(!dashboard.running());
        const int framesAfterStop = static_cast<int>(frames.count());
        QTest::qWait(100);
        QCOMPARE(frames.count(), framesAfterStop);  // no frames while paused
    }

    void theReportIsWrittenInTheBackground()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        DashboardViewModel dashboard;
        dashboard.setReportFolder(folder.path() + "/reports");
        dashboard.start();
        QTRY_VERIFY_WITH_TIMEOUT(dashboard.sensors()->data(dashboard.sensors()->index(0), SensorModel::MeanRole).toDouble() > 10.0, 5000);

        dashboard.exportReport();
        QVERIFY(dashboard.exporting());
        QCOMPARE(dashboard.reportStatus(), QString{"Writing the report..."});
        QTRY_VERIFY_WITH_TIMEOUT(!dashboard.exporting(), 5000);
        QCOMPARE(dashboard.reportStatus(), QString{"Report saved as report.csv"});

        QFile file{folder.path() + "/reports/report.csv"};
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QStringList lines = QString::fromUtf8(file.readAll()).split('\n', Qt::SkipEmptyParts);
        QCOMPARE(lines.size(), 5);  // the header and four sensors
        QVERIFY(lines.at(1).startsWith("Room temperature,"));
    }

    void aReportThatCannotBeWrittenShowsAnError()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        QFile blocker{folder.path() + "/blocker"};
        QVERIFY(blocker.open(QIODevice::WriteOnly));
        blocker.close();

        DashboardViewModel dashboard;
        dashboard.setReportFolder(folder.path() + "/blocker/inside");
        dashboard.exportReport();
        QTRY_VERIFY_WITH_TIMEOUT(!dashboard.exporting(), 5000);
        QVERIFY(dashboard.reportStatus().startsWith("The report failed"));
    }

    void deletingWhileEverythingRunsIsSafe()
    {
        QTemporaryDir folder;
        auto* dashboard = new DashboardViewModel;
        dashboard->setReportFolder(folder.path());
        dashboard->start();
        QTRY_VERIFY_WITH_TIMEOUT(dashboard->framesPerSecond() > 0.0 && dashboard->sensors()->rowCount() == 4, 5000);
        dashboard->exportReport();
        delete dashboard;  // with the sensor threads and the report task running
        QTest::qWait(50);
    }
};

QTEST_GUILESS_MAIN(DashboardTest)
#include "dashboard_test.moc"
