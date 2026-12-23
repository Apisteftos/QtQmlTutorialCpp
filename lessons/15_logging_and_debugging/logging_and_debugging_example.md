# Lesson 15: Logging and debugging

## Goal

Use logging categories and levels, collect messages in the program, and learn how to start the QML debugger and the QML profiler.

## Screenshot

![Logging and debugging](../../docs/screenshots/15_logging_and_debugging.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_15_logging_and_debugging
./build/debug/bin/lesson_15_logging_and_debugging
```

## Explanation

**Why not only `qDebug()`.** A real program has hundreds of messages. You want the ones about one part, at one level,
without rebuilding. Qt's logging categories do exactly this.

**Levels.** `qCDebug`, `qCInfo`, `qCWarning`, `qCCritical` (and `qCFatal`, which ends the program). Use them like this: debug for
details of the work, info for events a person might want to see, warning for something that is wrong but handled, critical for failures.

**Categories.** `Q_LOGGING_CATEGORY(lcSensor, "lesson15.sensor", QtInfoMsg)` creates a category. The third argument is the lowest level
that is on by default, so debug output is off. In QML a `LoggingCategory { name: "lesson15.ui" }` does the same, and
`console.debug(uiLog, "...")` writes to it. Messages written with plain `console.log` belong to the categories `qml` and `js`.

**Rules.** Turn categories on and off while the program runs, from outside or from the code:

```bash
QT_LOGGING_RULES="lesson15.sensor.debug=true" ./build/debug/bin/lesson_15_logging_and_debugging
QT_LOGGING_RULES="*.debug=false;lesson15.*=true"  # patterns with * work too
```

`QLoggingCategory::setFilterRules()` does the same in code. The check boxes in the window call it. A new set of rules replaces
the old one, so the program sets all of its rules together. `QT_MESSAGE_PATTERN` changes how a line looks, for example with the
time and the file.

**A message handler.** `qInstallMessageHandler()` sends every message to your function. The function can be called from any thread, so
it does nothing but put the text into a queued call to the object that owns the list (`LogCenter`). The handler also calls the
previous handler, so the terminal still shows the output, and the destructor puts the old handler back. The test checks both.

**The QML debugger.** Build with the define `QT_QML_DEBUG` (the `CMakeLists.txt` sets it for debug builds), then start the program with an
argument and connect Qt Creator to the port:

```bash
./build/debug/bin/lesson_15_logging_and_debugging -qmljsdebugger=port:3768,block,services:DebugMessages,QmlDebugger
```

`block` makes the program wait for the debugger. In Qt Creator choose *Debug > Start Debugging > Attach to QML Port*. Then you can set breakpoints in
`.qml` files, step through bindings and handlers, and see the values of properties. The program opens the port only when you give this
argument. Do not enable it in a release that you give to other people.

**The QML profiler.** The profiler uses the same connection. In Qt Creator choose *Analyze > QML Profiler*. It shows, on a time line, when each
binding was evaluated, how long each handler ran, and the frame rate and the scene graph events. On the command line there is `qmlprofiler`, which starts
the program and writes a trace file:

```bash
qmlprofiler -o trace.qtd ./build/debug/bin/lesson_15_logging_and_debugging
```

Read a profile from the biggest numbers down: a binding that runs thousands of times, a handler that takes more than a few
milliseconds, a frame that takes longer than 16 ms.

**Test.** Qt Test checks the levels, the categories, a message from another thread, the limit of 200 lines and that the old handler is restored.
QML tests check that the window shows the warning and the message of the QML category. The debugger port and the profiler were tried by hand: the program with `-qmljsdebugger` listens on the port, and `qmlprofiler` writes a trace file. No test program checks them, and a connection from Qt Creator itself was not tried.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson15
    BACKEND_SOURCES backend/log_center.cpp backend/log_center.hpp
                    backend/processor.cpp backend/processor.hpp
    QML_FILES qml/Main.qml
    BACKEND_TESTS tests/logging_test.cpp
    QML_TEST_DIR tests)

# QT_QML_DEBUG lets the QML debugger and the QML profiler connect. It only has
# an effect when the program is started with -qmljsdebugger=..., so it is
# limited to debug builds here.
target_compile_definitions(lesson_15_logging_and_debugging PRIVATE
    $<$<CONFIG:Debug>:QT_QML_DEBUG>)
```

#### `main.cpp`

```cpp
// Lesson 15: Logging and debugging
//
// Writes log messages with categories and levels, collects them in a window and
// explains the QML debugger and the QML profiler.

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
    engine.loadFromModule("Lesson15", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `backend/log_center.cpp`

```cpp
#include "backend/log_center.hpp"

#include <QLoggingCategory>
#include <QMetaObject>

#include <atomic>

namespace {

// A message handler is called from whatever thread logs, and it is a plain
// function, so it needs a global pointer to its object.
std::atomic<LogCenter*> activeCenter{nullptr};
QtMessageHandler previousHandler = nullptr;

constexpr int maxMessages = 200;

const char* levelName(QtMsgType type)
{
    switch (type) {
    case QtDebugMsg:
        return "debug";
    case QtInfoMsg:
        return "info";
    case QtWarningMsg:
        return "warning";
    case QtCriticalMsg:
        return "critical";
    case QtFatalMsg:
        return "fatal";
    }
    return "?";
}

void handler(QtMsgType type, const QMessageLogContext& context, const QString& message)
{
    if (LogCenter* center = activeCenter.load()) {
        const QString line = QStringLiteral("[%1] %2: %3")
                                 .arg(QString::fromLatin1(context.category),
                                      QString::fromLatin1(levelName(type)), message);
        // Never touch the object directly: the message may come from another thread.
        // The object is the context of the call: if it is deleted first, the call is dropped.
        QMetaObject::invokeMethod(
            center, [center, line] { center->append(line); }, Qt::QueuedConnection);
    }
    if (previousHandler) {
        previousHandler(type, context, message);
    }
}

}  // namespace

LogCenter::LogCenter(QObject* parent)
    : QObject{parent}
{
    activeCenter.store(this);
    previousHandler = qInstallMessageHandler(handler);
    applyRules();
}

LogCenter::~LogCenter()
{
    activeCenter.store(nullptr);
    qInstallMessageHandler(previousHandler);
}

QStringList LogCenter::messages() const
{
    return m_messages;
}

void LogCenter::append(const QString& line)
{
    m_messages.append(line);
    if (m_messages.size() > maxMessages) {
        m_messages.removeFirst();
    }
    emit messagesChanged();
}

void LogCenter::clear()
{
    m_messages.clear();
    emit messagesChanged();
}

bool LogCenter::sensorDebug() const
{
    return m_sensorDebug;
}

void LogCenter::setSensorDebug(bool on)
{
    if (m_sensorDebug == on) {
        return;
    }
    m_sensorDebug = on;
    applyRules();
    emit rulesChanged();
}

bool LogCenter::uiDebug() const
{
    return m_uiDebug;
}

void LogCenter::setUiDebug(bool on)
{
    if (m_uiDebug == on) {
        return;
    }
    m_uiDebug = on;
    applyRules();
    emit rulesChanged();
}

void LogCenter::applyRules()
{
    // Filter rules replace each other, so both categories are set together.
    QLoggingCategory::setFilterRules(QStringLiteral("lesson15.sensor.debug=%1\nlesson15.ui.debug=%2")
                                         .arg(m_sensorDebug ? "true" : "false", m_uiDebug ? "true" : "false"));
}
```

#### `backend/log_center.hpp`

```cpp
#pragma once

// Collects every message of qDebug(), qInfo(), qWarning() and console.log()
// in a list that QML can show. It installs a message handler and passes each
// message on to the handler that was there before, so the terminal still
// gets its output.

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class LogCenter : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QStringList messages READ messages NOTIFY messagesChanged)
    Q_PROPERTY(bool sensorDebug READ sensorDebug WRITE setSensorDebug NOTIFY rulesChanged)
    Q_PROPERTY(bool uiDebug READ uiDebug WRITE setUiDebug NOTIFY rulesChanged)

public:
    explicit LogCenter(QObject* parent = nullptr);
    ~LogCenter() override;

    QStringList messages() const;
    bool sensorDebug() const;
    void setSensorDebug(bool on);
    bool uiDebug() const;
    void setUiDebug(bool on);

    Q_INVOKABLE void clear();
    // Adds one line. The message handler calls this on the thread of the object.
    void append(const QString& line);

signals:
    void messagesChanged();
    void rulesChanged();

private:
    void applyRules();

    QStringList m_messages;
    bool m_sensorDebug = false;
    bool m_uiDebug = false;
};
```

#### `backend/processor.cpp`

```cpp
#include "backend/processor.hpp"

#include <QLoggingCategory>

#include <cmath>

// One category per part of the program. Info is the lowest level that is on
// by default, so qCDebug() messages stay quiet until someone asks for them.
Q_LOGGING_CATEGORY(lcSensor, "lesson15.sensor", QtInfoMsg)

Processor::Processor(QObject* parent)
    : QObject{parent}
{
}

int Processor::processed() const
{
    return m_processed;
}

double Processor::limit() const
{
    return m_limit;
}

void Processor::setLimit(double limit)
{
    if (m_limit == limit) {
        return;
    }
    m_limit = limit;
    emit limitChanged();
}

void Processor::process(double value)
{
    qCDebug(lcSensor) << "processing" << value;
    if (!std::isfinite(value) || value < 0.0) {
        qCWarning(lcSensor) << "ignored invalid value" << value;
        return;
    }
    ++m_processed;
    emit processedChanged();
    if (value > m_limit) {
        qCInfo(lcSensor) << "value" << value << "is above the limit" << m_limit;
    }
}
```

#### `backend/processor.hpp`

```cpp
#pragma once

// Does some work on values and logs about it with a logging category.

#include <QObject>
#include <QtQml/qqmlregistration.h>

class Processor : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int processed READ processed NOTIFY processedChanged)
    Q_PROPERTY(double limit READ limit WRITE setLimit NOTIFY limitChanged)

public:
    explicit Processor(QObject* parent = nullptr);

    int processed() const;
    double limit() const;
    void setLimit(double limit);

    // Negative and non-finite values are refused with a warning.
    Q_INVOKABLE void process(double value);

signals:
    void processedChanged();
    void limitChanged();

private:
    int m_processed = 0;
    double m_limit = 50.0;
};
```

#### `qml/Main.qml`

```qml
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQml
import Tutorial.Ui

Window {
    id: root

    readonly property alias logCenter: logCenter

    width: 700
    height: 600
    visible: true
    title: qsTr("Logging and debugging")
    color: Theme.background

    LogCenter {
        id: logCenter
    }

    Processor {
        id: processor
    }

    // A logging category for the QML side of the program.
    LoggingCategory {
        id: uiLog

        name: "lesson15.ui"
        defaultLogLevel: LoggingCategory.Info
    }

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Logging")

        AppLabel {
            text: qsTr("Value to process (negative values are invalid)")
            muted: true
        }

        Slider {
            id: slider

            objectName: "slider"
            Layout.fillWidth: true
            from: -20
            to: 100
            value: 30
            onMoved: console.debug(uiLog, "slider moved to " + value.toFixed(1))
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "processButton"
                text: qsTr("Process")
                onClicked: processor.process(slider.value)
            }

            AppButton {
                objectName: "qmlLogButton"
                text: qsTr("Log from QML")
                onClicked: console.info(uiLog, "button pressed, processed so far: " + processor.processed)
            }

            AppButton {
                objectName: "clearButton"
                text: qsTr("Clear")
                onClicked: logCenter.clear()
            }
        }

        RowLayout {
            spacing: Theme.spacing

            CheckBox {
                objectName: "sensorDebugBox"
                text: qsTr("lesson15.sensor debug")
                checked: logCenter.sensorDebug
                onToggled: logCenter.sensorDebug = checked
            }

            CheckBox {
                objectName: "uiDebugBox"
                text: qsTr("lesson15.ui debug")
                checked: logCenter.uiDebug
                onToggled: logCenter.uiDebug = checked
            }
        }

        ListView {
            id: list

            objectName: "logList"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: logCenter.messages
            // Always show the newest line.
            onCountChanged: positionViewAtEnd()

            delegate: Text {
                required property string modelData

                width: list.width
                text: modelData
                font.family: "monospace"
                font.pixelSize: 13
                color: modelData.indexOf("warning") >= 0 ? Theme.warning : Theme.text
                elide: Text.ElideRight
            }
        }

        AppLabel {
            objectName: "processedLabel"
            text: qsTr("Processed: %1").arg(processor.processed)
            muted: true
        }
    }
}
```

#### `tests/logging_test.cpp`

```cpp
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
```

#### `tests/tst_logging.qml`

```qml
import QtQuick
import QtTest
import Lesson15

TestCase {
    id: testCase

    name: "LoggingAndDebugging"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_invalid_value_is_logged_and_shown() {
        const window = createTemporaryObject(windowComponent, testCase)
        const slider = findChild(window.contentItem, "slider")
        slider.value = -10
        ignoreWarning(new RegExp("ignored invalid value"))
        findChild(window.contentItem, "processButton").clicked()
        tryVerify(function () { return window.logCenter.messages.length >= 1 })
        verify(window.logCenter.messages[0].indexOf("[lesson15.sensor] warning: ignored invalid value") === 0)
        compare(findChild(window.contentItem, "processedLabel").text, "Processed: 0")
    }

    function test_valid_value_counts() {
        const window = createTemporaryObject(windowComponent, testCase)
        findChild(window.contentItem, "slider").value = 20
        findChild(window.contentItem, "processButton").clicked()
        compare(findChild(window.contentItem, "processedLabel").text, "Processed: 1")
    }

    function test_qml_category_follows_the_rules() {
        const window = createTemporaryObject(windowComponent, testCase)
        const center = window.logCenter
        findChild(window.contentItem, "qmlLogButton").clicked()
        tryVerify(function () { return center.messages.length >= 1 })
        verify(center.messages[0].indexOf("[lesson15.ui] info: button pressed") === 0)
    }
}
```

## Reference

- Headers: `<QLoggingCategory>`, `<QtMessageHandler>` (`qInstallMessageHandler`), `<QMetaObject>`, `<QtQml/qqmlregistration.h>`
- QML types: `LoggingCategory` (import `QtQml`), `console`
- Environment variables: `QT_LOGGING_RULES`, `QT_MESSAGE_PATTERN`
- Tools: Qt Creator QML debugger and QML profiler, `qmlprofiler`
- Qt modules: Qt Core, Qt Qml, Qt Quick, Qt Test
- C++ standard: C++23
