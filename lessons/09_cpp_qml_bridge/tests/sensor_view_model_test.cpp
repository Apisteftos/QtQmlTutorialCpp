// SensorViewModel test
//
// Qt Test checks the view model without any QML: properties, signals and
// the timer.

#include "backend/sensor_view_model.hpp"

#include <QSignalSpy>
#include <QTest>

class SensorViewModelTest : public QObject {
    Q_OBJECT

private slots:
    void startsIdle()
    {
        SensorViewModel model;
        QCOMPARE(model.sampleCount(), 0);
        QVERIFY(!model.running());
        QCOMPARE(model.unit(), SensorViewModel::Celsius);
    }

    void sampleNowUpdatesValueAndCount()
    {
        SensorViewModel model;
        QSignalSpy temperature{&model, &SensorViewModel::temperatureChanged};
        QSignalSpy count{&model, &SensorViewModel::sampleCountChanged};
        model.sampleNow();
        QCOMPARE(model.sampleCount(), 1);
        QCOMPARE(temperature.count(), 1);
        QCOMPARE(count.count(), 1);
        QVERIFY(model.temperature() > 18.0 && model.temperature() < 26.0);
    }

    void unitChangesTheValue()
    {
        SensorViewModel model;
        model.sampleNow();
        const double celsius = model.temperature();
        QSignalSpy unit{&model, &SensorViewModel::unitChanged};
        model.setUnit(SensorViewModel::Fahrenheit);
        model.setUnit(SensorViewModel::Fahrenheit);  // no change, no signal
        QCOMPARE(unit.count(), 1);
        QCOMPARE(model.temperature(), celsius * 9.0 / 5.0 + 32.0);
    }

    void timerTakesReadings()
    {
        SensorViewModel model;
        model.setIntervalMs(5);
        QSignalSpy count{&model, &SensorViewModel::sampleCountChanged};
        model.setRunning(true);
        QVERIFY(count.wait(1000));
        QVERIFY(model.running());
        model.setRunning(false);
        QVERIFY(!model.running());
    }

    void reportsLimitExceeded()
    {
        SensorViewModel model;
        model.setLimit(-100.0);  // every reading is above this
        QSignalSpy exceeded{&model, &SensorViewModel::limitExceeded};
        model.sampleNow();
        QCOMPARE(exceeded.count(), 1);
        model.setLimit(100.0);
        model.sampleNow();
        QCOMPARE(exceeded.count(), 1);
    }

    void resetStartsOver()
    {
        SensorViewModel model;
        model.sampleNow();
        model.sampleNow();
        model.reset();
        QCOMPARE(model.sampleCount(), 0);
    }
};

QTEST_GUILESS_MAIN(SensorViewModelTest)
#include "sensor_view_model_test.moc"
