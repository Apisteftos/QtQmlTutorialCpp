# Lesson 09: The C++ / QML bridge

## Goal

Move logic into C++ and use it from QML. You learn how a C++ class becomes a QML type,
and how properties, methods, signals and enums cross the boundary.

## Screenshot

![C++ and QML bridge](../../docs/screenshots/09_cpp_qml_bridge.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_09_cpp_qml_bridge
./build/debug/bin/lesson_09_cpp_qml_bridge
```

## Explanation

**Three layers.** The lesson follows the dependency rule of the repository:
`qml → backend → core`.

- `core/` is plain C++23. `sensor::Simulator` generates temperature readings and
  `sensor::convert` changes the unit. There is no Qt include, so the logic is tested with
  an ordinary program (`tests/sensor_test.cpp`).
- `backend/` holds `SensorViewModel`, a `QObject` that wraps the simulator and shows it to
  QML. It is a view model: the view binds to its properties and calls its methods, and it
  knows nothing about QML items (see lesson 11).
- `qml/Main.qml` only presents the data.

**Making the class a QML type.** `QML_ELEMENT` in the class and the `SOURCES` list in
`qt_add_qml_module` are all that is needed. The build runs a tool that generates the
registration code. QML then writes `SensorViewModel { }` like any other item. No context
properties are used, so every type has a name and a version that tools such as `qmllint`
can check.

**Properties.** `Q_PROPERTY(double temperature READ temperature NOTIFY temperatureChanged)`
tells QML how to read a value and which signal announces a change. A binding such as
`sensor.temperature.toFixed(1)` is evaluated again each time the signal fires.
`temperature` is read-only. `unit`, `running`, `intervalMs` and `limit` also have `WRITE`,
so QML can assign them (`running: true`).

**Methods.** `Q_INVOKABLE` makes `sampleNow()` and `reset()` callable from QML. The
buttons call them in `onClicked`.

**Signals.** `limitExceeded(double celsius)` is an ordinary C++ signal. QML receives it
with the handler `onLimitExceeded`, here inside the `SensorViewModel { }` object.

**Enums.** `Q_ENUM(Unit)` makes `SensorViewModel.Celsius` and `SensorViewModel.Fahrenheit`
available in QML. The view model keeps its own enum and maps it to the core enum, so
the core does not need Qt's meta-object system.

**Change only when different.** Each setter returns early if the value is the same, and
only then emits its signal. Without this, bindings would run for nothing, and two
properties that depend on each other could loop.

**Threads.** Everything here runs in the GUI thread, driven by a `QTimer`. Lessons 16 to 19
move work to other threads.

**Tests.** Three kinds of test cover the three layers: a plain C++ program for `core`,
Qt Test (`tests/sensor_view_model_test.cpp`) for the view model, and Qt Quick Test
(`tests/tst_bridge.qml`) for the QML.


## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson09
    CORE_SOURCES core/sensor.cpp core/sensor.hpp
    BACKEND_SOURCES backend/sensor_view_model.cpp backend/sensor_view_model.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/sensor_test.cpp
    BACKEND_TESTS tests/sensor_view_model_test.cpp
    QML_TEST_DIR tests)
```

#### `main.cpp`

```cpp
// Lesson 09: The C++ / QML bridge
//
// Shows how a C++ class becomes a QML type. SensorViewModel is declared with
// QML_ELEMENT, so qt_add_qml_module registers it and QML can create it like
// any other item. No context properties are used.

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
    engine.loadFromModule("Lesson09", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `backend/sensor_view_model.cpp`

```cpp
#include "backend/sensor_view_model.hpp"

SensorViewModel::SensorViewModel(QObject* parent)
    : QObject{parent}
{
    m_timer.setInterval(500);
    connect(&m_timer, &QTimer::timeout, this, &SensorViewModel::sampleNow);
}

double SensorViewModel::temperature() const
{
    // QML sees the value in the unit the user has chosen.
    return sensor::convert(m_celsius, m_unit == Celsius ? sensor::Unit::Celsius
                                                        : sensor::Unit::Fahrenheit);
}

int SensorViewModel::sampleCount() const
{
    return static_cast<int>(m_simulator.count());
}

SensorViewModel::Unit SensorViewModel::unit() const
{
    return m_unit;
}

void SensorViewModel::setUnit(Unit unit)
{
    if (m_unit == unit) {
        return;
    }
    m_unit = unit;
    emit unitChanged();
    emit temperatureChanged();
}

bool SensorViewModel::running() const
{
    return m_timer.isActive();
}

void SensorViewModel::setRunning(bool running)
{
    if (m_timer.isActive() == running) {
        return;
    }
    if (running) {
        m_timer.start();
    } else {
        m_timer.stop();
    }
    emit runningChanged();
}

int SensorViewModel::intervalMs() const
{
    return m_timer.interval();
}

void SensorViewModel::setIntervalMs(int intervalMs)
{
    if (intervalMs < 1 || m_timer.interval() == intervalMs) {
        return;
    }
    m_timer.setInterval(intervalMs);
    emit intervalMsChanged();
}

double SensorViewModel::limit() const
{
    return m_limit;
}

void SensorViewModel::setLimit(double limit)
{
    if (m_limit == limit) {
        return;
    }
    m_limit = limit;
    emit limitChanged();
}

void SensorViewModel::sampleNow()
{
    m_celsius = m_simulator.next();
    emit temperatureChanged();
    emit sampleCountChanged();
    if (m_celsius > m_limit) {
        emit limitExceeded(m_celsius);
    }
}

void SensorViewModel::reset()
{
    m_simulator.reset();
    m_celsius = 0.0;
    emit temperatureChanged();
    emit sampleCountChanged();
}
```

#### `backend/sensor_view_model.hpp`

```cpp
#pragma once

// The view model for the sensor view. It owns a core::Simulator, turns its
// readings into properties and tells QML about changes with signals.

#include "core/sensor.hpp"

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class SensorViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(double temperature READ temperature NOTIFY temperatureChanged)
    Q_PROPERTY(int sampleCount READ sampleCount NOTIFY sampleCountChanged)
    Q_PROPERTY(Unit unit READ unit WRITE setUnit NOTIFY unitChanged)
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)
    Q_PROPERTY(int intervalMs READ intervalMs WRITE setIntervalMs NOTIFY intervalMsChanged)
    Q_PROPERTY(double limit READ limit WRITE setLimit NOTIFY limitChanged)

public:
    enum Unit { Celsius, Fahrenheit };
    Q_ENUM(Unit)

    explicit SensorViewModel(QObject* parent = nullptr);

    double temperature() const;
    int sampleCount() const;
    Unit unit() const;
    void setUnit(Unit unit);
    bool running() const;
    void setRunning(bool running);
    int intervalMs() const;
    void setIntervalMs(int intervalMs);
    double limit() const;
    void setLimit(double limit);

    // Takes one reading now, whether or not the timer runs.
    Q_INVOKABLE void sampleNow();
    Q_INVOKABLE void reset();

signals:
    void temperatureChanged();
    void sampleCountChanged();
    void unitChanged();
    void runningChanged();
    void intervalMsChanged();
    void limitChanged();
    // Emitted when a reading is above the limit. The value is in Celsius.
    void limitExceeded(double celsius);

private:
    sensor::Simulator m_simulator;
    QTimer m_timer;
    double m_celsius = 0.0;
    Unit m_unit = Celsius;
    double m_limit = 24.0;
};
```

#### `core/sensor.cpp`

```cpp
#include "core/sensor.hpp"

#include <cmath>

namespace sensor {

double convert(double celsius, Unit unit)
{
    return unit == Unit::Celsius ? celsius : celsius * 9.0 / 5.0 + 32.0;
}

Simulator::Simulator(std::uint32_t seed)
    : m_seed{seed}
    , m_state{seed}
{
}

double Simulator::next()
{
    // A small linear congruential generator gives noise between -0.5 and 0.5.
    m_state = m_state * 1664525u + 1013904223u;
    const double noise = static_cast<double>(m_state >> 8) / 16777216.0 - 0.5;

    const double wave = std::sin(static_cast<double>(m_count) * 0.2);
    ++m_count;
    return 22.0 + 3.0 * wave + noise;
}

void Simulator::reset()
{
    m_state = m_seed;
    m_count = 0;
}

std::size_t Simulator::count() const
{
    return m_count;
}

}  // namespace sensor
```

#### `core/sensor.hpp`

```cpp
#pragma once

// A simulated temperature sensor in plain C++23. It knows nothing about Qt.
// The values are generated: a slow wave plus a little repeatable noise.

#include <cstddef>
#include <cstdint>

namespace sensor {

enum class Unit { Celsius, Fahrenheit };

double convert(double celsius, Unit unit);

class Simulator {
public:
    explicit Simulator(std::uint32_t seed = 1);

    // Returns the next reading in degrees Celsius.
    double next();
    void reset();
    std::size_t count() const;

private:
    std::uint32_t m_seed;
    std::uint32_t m_state;
    std::size_t m_count = 0;
};

}  // namespace sensor
```

#### `qml/Main.qml`

```qml
import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Window {
    id: root

    property int alarms: 0

    width: 560
    height: 400
    visible: true
    title: qsTr("C++ and QML bridge")
    color: Theme.background

    // A C++ class, created from QML like any other item.
    SensorViewModel {
        id: sensor

        running: true
        onLimitExceeded: root.alarms += 1
    }

    Card {
        anchors.centerIn: parent
        width: 440
        title: qsTr("Temperature sensor")

        AppLabel {
            objectName: "temperatureLabel"
            text: sensor.temperature.toFixed(1) + (sensor.unit === SensorViewModel.Celsius
                                                   ? " °C" : " °F")
            font.pixelSize: 44
            font.bold: true
        }

        AppLabel {
            objectName: "countLabel"
            text: qsTr("Readings: %1").arg(sensor.sampleCount)
            muted: true
        }

        AppLabel {
            objectName: "alarmLabel"
            text: qsTr("Above %1 °C: %2 times").arg(sensor.limit).arg(root.alarms)
            muted: true
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "unitButton"
                text: sensor.unit === SensorViewModel.Celsius ? qsTr("Show Fahrenheit")
                                                              : qsTr("Show Celsius")
                onClicked: sensor.unit = sensor.unit === SensorViewModel.Celsius
                           ? SensorViewModel.Fahrenheit : SensorViewModel.Celsius
            }

            AppButton {
                objectName: "runButton"
                text: sensor.running ? qsTr("Stop") : qsTr("Start")
                onClicked: sensor.running = !sensor.running
            }

            AppButton {
                objectName: "resetButton"
                text: qsTr("Reset")
                onClicked: {
                    sensor.reset()
                    root.alarms = 0
                }
            }
        }
    }
}
```

#### `tests/sensor_test.cpp`

```cpp
// Sensor core test
//
// The core code has no Qt, so this test is a plain C++ program.

#include "common/core/test_support.hpp"
#include "core/sensor.hpp"

#include <cmath>

int main()
{
    // The same seed gives the same readings.
    sensor::Simulator first{7};
    sensor::Simulator second{7};
    for (int i = 0; i < 50; ++i) {
        TUTORIAL_CHECK(first.next() == second.next());
    }
    TUTORIAL_CHECK(first.count() == 50);

    // Readings stay in a sensible range.
    sensor::Simulator simulator;
    for (int i = 0; i < 1000; ++i) {
        const double value = simulator.next();
        TUTORIAL_CHECK(value > 18.0 && value < 26.0);
    }

    // reset() starts the sequence again.
    sensor::Simulator again;
    const double firstValue = again.next();
    again.next();
    again.reset();
    TUTORIAL_CHECK(again.count() == 0);
    TUTORIAL_CHECK(again.next() == firstValue);

    TUTORIAL_CHECK(std::abs(sensor::convert(100.0, sensor::Unit::Fahrenheit) - 212.0) < 1e-9);
    TUTORIAL_CHECK(std::abs(sensor::convert(-40.0, sensor::Unit::Fahrenheit) + 40.0) < 1e-9);
    TUTORIAL_CHECK(sensor::convert(21.5, sensor::Unit::Celsius) == 21.5);

    return tutorial::testResult();
}
```

#### `tests/sensor_view_model_test.cpp`

```cpp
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
```

#### `tests/tst_bridge.qml`

```qml
import QtQuick
import QtTest
import Lesson09

TestCase {
    id: testCase

    name: "Bridge"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    Component {
        id: modelComponent

        SensorViewModel {}
    }

    function test_cpp_type_can_be_created_in_qml() {
        const model = createTemporaryObject(modelComponent, testCase)
        verify(model !== null)
        compare(model.sampleCount, 0)
        model.sampleNow()
        compare(model.sampleCount, 1)
        compare(SensorViewModel.Fahrenheit, 1)
    }

    function test_unit_button_switches_the_text() {
        const window = createTemporaryObject(windowComponent, testCase)
        const label = findChild(window.contentItem, "temperatureLabel")
        const button = findChild(window.contentItem, "unitButton")
        verify(label.text.endsWith("°C"))
        button.clicked()
        verify(label.text.endsWith("°F"))
        button.clicked()
        verify(label.text.endsWith("°C"))
    }

    function test_run_button_toggles_running() {
        const window = createTemporaryObject(windowComponent, testCase)
        const button = findChild(window.contentItem, "runButton")
        compare(button.text, "Stop")
        button.clicked()
        compare(button.text, "Start")
    }
}
```

## Reference

- Headers: `<QObject>`, `<QTimer>`, `<QtQml/qqmlregistration.h>`, `<QSignalSpy>`, `<QTest>`, `<cmath>`, `<cstdint>`
- Qt modules: Qt Core, Qt Qml, Qt Quick, Qt Test, Qt Quick Test
- Macros: `Q_OBJECT`, `QML_ELEMENT`, `Q_PROPERTY`, `Q_ENUM`, `Q_INVOKABLE`
- CMake: `qt_add_qml_module` with `SOURCES` and `QML_FILES`
- C++ standard: C++23
