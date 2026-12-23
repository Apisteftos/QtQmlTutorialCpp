# Lesson 19: Real-time chart

## Goal

Show a live signal from a producer thread at a steady frame rate, with a bounded buffer, a counter for dropped samples and a measured latency, drawn by our own Qt Quick item.

## Screenshot

![Real-time chart](../../docs/screenshots/19_realtime_chart.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_19_realtime_chart
./build/debug/bin/lesson_19_realtime_chart
```

## Explanation

A real-time view has three parts: something that produces data on its own schedule, something that shows it at a steady frame rate, and a
queue between them that cannot grow without a limit. This lesson builds all three in a small program.

> **Soft real time, no guarantees.** This program runs on a normal desktop Linux system. The operating system may delay any thread at any time.
> The producer tries to keep its schedule and the UI tries to draw about 60 frames per second, but nothing here is guaranteed,
> and the lesson does not claim it. What it does is *measure*: it counts the samples that were lost and the time they waited.
> A system that must meet a deadline in every case needs a real-time operating system and a different design.

**The producer thread** (`core/sample_producer.cpp`) makes one sample at a fixed rate: 50, 200 or 1000 per second. It uses a `std::jthread` through the
`Worker` of `common/core`. Its wake-up times are counted from the start, `next += period`, and not from "now + period". If one wake-up is late,
the next ones are not moved, so the average rate stays right and the thread catches up. The wait is a
`std::condition_variable_any::wait_until` with a stop token, so a stop request ends it at once. The test checks that stopping takes much less than the period of 100 ms.
Each sample has a sequence number without gaps, the time it was made on the steady clock (`std::chrono::steady_clock`, which never goes back), and a value.

**The bounded ring buffer** (`common/core/ring_buffer.hpp`) sits between the two threads. It holds 256 samples. `push()` never blocks: when the buffer is full, the **oldest sample is dropped and counted**.
This is a decision: a producer that waits for a slow UI would also become slow, and it would be late for its own schedule.
Dropping old data, and showing how much was dropped, keeps the producer on time and the chart current. A short `std::mutex` with `std::scoped_lock` protects the buffer,
and the lock is held only to copy a few values.

**The fixed frame rate.** A `QTimer` with `Qt::PreciseTimer` fires every 16 ms on the GUI thread. In each frame `SignalViewModel::onFrame()` empties the buffer with one `drain()` call,
adds the values to a `History` of 400 points, and updates the numbers. The UI reads *per frame*, not per sample, so 1000 samples per second do not cause 1000 QML updates.
The producer rate and the UI rate are independent.

**The chart** (`backend/line_chart.cpp`) is a `QQuickItem` with `ItemHasContents`. Its `updatePaintNode()` creates a `QSGGeometryNode` with one `QSGGeometry` in `DrawLineStrip` mode
and a `QSGFlatColorMaterial`, and writes one point per history value. `update()` asks the scene graph to call it before the next frame.
This is the same idea as the `QQuickPaintedItem` of lesson 6, but it makes **geometry for the GPU** and no pixels on the CPU, so it stays fast with many points.
`updatePaintNode()` runs on the render thread while the GUI thread waits (the *synchronize* step), which is why it may read the history of the view model without a lock.
The chart is only an item. It takes a `source`, a `minimum` and a `maximum`, and does not know where the numbers come from. Qt Charts and Qt Graphs are not used: they are
not available under the LGPL for every part, and the item is short.
The width of a line is a hint. Some graphics drivers draw every line one pixel wide, and the *software* renderer of Qt Quick does not draw custom geometry at all, so the automatic tests
check the numbers and `pointCount` and not the pixels. Look at the screenshot, or run the program, to see the line.

**The numbers on the screen.**

- *Samples shown* counts the samples that reached a frame.
- *Dropped samples* is what the ring buffer dropped since the last start. Press **Freeze the UI for 0.4 s**: the GUI thread sleeps, the producer goes on, and at 1000 samples per second
  more than the 256 that fit are made. The counter goes up. At 50 or 200 samples per second, 0.4 s makes 20 or 80 samples, and nothing is lost.
- *Latency* is the time from `producedNs` to the frame that took the sample, as mean and worst case (`RunningStats` of `common/core`, which keeps no samples). It is measured, not assumed.
  After a freeze, the worst case jumps to about 400 ms, and it stays there until you start again.
- *UI frame rate* is a smoothed value of the time between two frames. It dips while the UI is frozen.

**Clean shutdown.** `SignalViewModel` declares the buffer before the producer, so the producer is destroyed first and joins its thread while the buffer still exists. The destructor also calls `stop()`.
The worker never touches a QML object: it only writes into the buffer. The GUI thread reads from it. The smoke test and the tests that delete the view model while the thread runs check the shutdown.

**Test.** The core test checks that the sequence has no gaps, that time only goes forward, that a small unread buffer keeps the *newest* samples and counts exactly what it dropped,
and that `stop()` is fast. The backend test freezes the GUI thread and repeats until samples are dropped, so a slow machine does not make it fail. It does not test exact timing. The `tsan` preset runs the core test under ThreadSanitizer.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson19
    CORE_SOURCES core/history.hpp core/sample_producer.cpp core/sample_producer.hpp
    BACKEND_SOURCES
        backend/line_chart.cpp backend/line_chart.hpp
        backend/signal_view_model.cpp backend/signal_view_model.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/sample_producer_test.cpp
    BACKEND_TESTS tests/signal_view_model_test.cpp
    QML_TEST_DIR tests)
```

#### `main.cpp`

```cpp
// Lesson 19: Real-time chart
//
// A producer thread, a bounded ring buffer and a chart that is drawn at a fixed frame rate.
// Shows dropped samples and measured latency. Soft real time on desktop Linux, no hard guarantees.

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
    engine.loadFromModule("Lesson19", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `backend/line_chart.cpp`

```cpp
#include "backend/line_chart.hpp"

#include <QSGFlatColorMaterial>
#include <QSGGeometry>
#include <QSGGeometryNode>

#include <algorithm>

LineChart::LineChart(QQuickItem* parent)
    : QQuickItem{parent}
{
    setFlag(ItemHasContents, true);
}

SignalViewModel* LineChart::source() const
{
    return m_source;
}

void LineChart::setSource(SignalViewModel* source)
{
    if (m_source == source) {
        return;
    }
    if (m_source) {
        disconnect(m_source, nullptr, this, nullptr);
    }
    m_source = source;
    if (m_source) {
        connect(m_source, &SignalViewModel::frameReady, this, [this] {
            emit pointCountChanged();
            update();  // asks for a new updatePaintNode() call before the next frame
        });
    }
    emit sourceChanged();
    emit pointCountChanged();
    update();
}

QColor LineChart::lineColor() const
{
    return m_color;
}

void LineChart::setLineColor(const QColor& color)
{
    if (m_color == color) {
        return;
    }
    m_color = color;
    emit lineColorChanged();
    update();
}

double LineChart::minimum() const
{
    return m_minimum;
}

void LineChart::setMinimum(double value)
{
    if (m_minimum == value) {
        return;
    }
    m_minimum = value;
    emit rangeChanged();
    update();
}

double LineChart::maximum() const
{
    return m_maximum;
}

void LineChart::setMaximum(double value)
{
    if (m_maximum == value) {
        return;
    }
    m_maximum = value;
    emit rangeChanged();
    update();
}

int LineChart::pointCount() const
{
    return m_source ? static_cast<int>(m_source->history().size()) : 0;
}

// Called on the render thread while the GUI thread waits, so the history of the
// view model cannot change during this call. That is why it may read it directly.
QSGNode* LineChart::updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData*)
{
    auto* node = static_cast<QSGGeometryNode*>(oldNode);
    const std::size_t count = m_source ? m_source->history().size() : 0;
    if (count < 2 || m_maximum <= m_minimum) {
        delete node;
        return nullptr;
    }

    QSGGeometry* geometry = nullptr;
    QSGFlatColorMaterial* material = nullptr;
    if (!node) {
        node = new QSGGeometryNode;
        geometry = new QSGGeometry{QSGGeometry::defaultAttributes_Point2D(), 0};
        geometry->setDrawingMode(QSGGeometry::DrawLineStrip);
        geometry->setLineWidth(2.0f);
        material = new QSGFlatColorMaterial;
        node->setGeometry(geometry);
        node->setMaterial(material);
        node->setFlag(QSGNode::OwnsGeometry);
        node->setFlag(QSGNode::OwnsMaterial);
    } else {
        geometry = node->geometry();
        material = static_cast<QSGFlatColorMaterial*>(node->material());
    }

    const live::History& history = m_source->history();
    geometry->allocate(static_cast<int>(count));
    QSGGeometry::Point2D* points = geometry->vertexDataAsPoint2D();
    // The chart always shows the whole history width. The newest point is on the right.
    const double step = width() / static_cast<double>(history.capacity() - 1);
    const double offset = width() - step * static_cast<double>(count - 1);
    for (std::size_t i = 0; i < count; ++i) {
        const double fraction = (history.at(i) - m_minimum) / (m_maximum - m_minimum);
        const double y = (1.0 - std::clamp(fraction, 0.0, 1.0)) * height();
        points[i].set(static_cast<float>(offset + step * static_cast<double>(i)), static_cast<float>(y));
    }
    material->setColor(m_color);

    node->markDirty(QSGNode::DirtyGeometry | QSGNode::DirtyMaterial);
    return node;
}
```

#### `backend/line_chart.hpp`

```cpp
#pragma once

// A line chart that is one item of the scene graph: no Qt Charts, no Qt Graphs.
// It reads the history of a SignalViewModel and draws it as one line strip.

#include "backend/signal_view_model.hpp"

#include <QColor>
#include <QPointer>
#include <QQuickItem>
#include <QtQml/qqmlregistration.h>

class LineChart : public QQuickItem {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(SignalViewModel* source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(QColor lineColor READ lineColor WRITE setLineColor NOTIFY lineColorChanged)
    Q_PROPERTY(double minimum READ minimum WRITE setMinimum NOTIFY rangeChanged)
    Q_PROPERTY(double maximum READ maximum WRITE setMaximum NOTIFY rangeChanged)
    Q_PROPERTY(int pointCount READ pointCount NOTIFY pointCountChanged)

public:
    explicit LineChart(QQuickItem* parent = nullptr);

    SignalViewModel* source() const;
    void setSource(SignalViewModel* source);
    QColor lineColor() const;
    void setLineColor(const QColor& color);
    double minimum() const;
    void setMinimum(double value);
    double maximum() const;
    void setMaximum(double value);
    int pointCount() const;

signals:
    void sourceChanged();
    void lineColorChanged();
    void rangeChanged();
    void pointCountChanged();

protected:
    QSGNode* updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData* data) override;

private:
    QPointer<SignalViewModel> m_source;
    QColor m_color{0x1f, 0x5f, 0xbf};
    double m_minimum = -1.5;
    double m_maximum = 1.5;
};
```

#### `backend/signal_view_model.cpp`

```cpp
#include "backend/signal_view_model.hpp"

#include <QThread>

#include <algorithm>

namespace {
constexpr std::size_t bufferSize = 256;   // samples between producer and UI
constexpr std::size_t historySize = 400;  // points of the chart
constexpr int frameMilliseconds = 16;     // about 60 frames per second
}  // namespace

SignalViewModel::SignalViewModel(QObject* parent)
    : QObject{parent}
    , m_buffer{bufferSize}
    , m_producer{m_buffer}
    , m_history{historySize}
{
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(frameMilliseconds);
    connect(&m_timer, &QTimer::timeout, this, &SignalViewModel::onFrame);
}

SignalViewModel::~SignalViewModel()
{
    m_producer.stop();
}

bool SignalViewModel::running() const
{
    return m_producer.running();
}

int SignalViewModel::rate() const
{
    return m_rate;
}

void SignalViewModel::setRate(int hertz)
{
    hertz = std::clamp(hertz, 1, 10000);
    if (hertz == m_rate) {
        return;
    }
    m_rate = hertz;
    if (running()) {
        start();  // starts again with the new rate
    }
    emit stateChanged();
}

int SignalViewModel::bufferCapacity() const
{
    return static_cast<int>(m_buffer.capacity());
}

qulonglong SignalViewModel::received() const
{
    return m_received;
}

qulonglong SignalViewModel::dropped() const
{
    return m_buffer.dropped() - m_droppedBefore;
}

double SignalViewModel::latencyMean() const
{
    return m_latency.mean();
}

double SignalViewModel::latencyMax() const
{
    return m_latency.max();
}

double SignalViewModel::framesPerSecond() const
{
    return 1000.0 / m_frameMs;
}

void SignalViewModel::start()
{
    m_producer.stop();
    m_batch.clear();
    m_buffer.drain(m_batch);  // old samples are not wanted
    m_batch.clear();
    m_history.clear();
    m_latency.reset();
    m_received = 0;
    m_droppedBefore = m_buffer.dropped();
    m_lastFrame = {};
    m_frameMs = frameMilliseconds;

    m_producer.start(m_rate);
    m_timer.start();
    emit stateChanged();
    emit statisticsChanged();
    emit frameReady();
}

void SignalViewModel::stop()
{
    m_producer.stop();
    m_timer.stop();
    onFrame();  // shows what was still in the buffer
    emit stateChanged();
}

void SignalViewModel::stall(int milliseconds)
{
    QThread::msleep(static_cast<unsigned long>(std::max(milliseconds, 0)));
}

void SignalViewModel::onFrame()
{
    const auto now = std::chrono::steady_clock::now();
    if (m_lastFrame.time_since_epoch().count() != 0) {
        const double elapsed = std::chrono::duration<double, std::milli>(now - m_lastFrame).count();
        m_frameMs = 0.9 * m_frameMs + 0.1 * elapsed;  // smoothed, so the number is readable
    }
    m_lastFrame = now;

    m_batch.clear();
    m_buffer.drain(m_batch);
    const std::int64_t nowNs = live::nowNs();
    for (const live::Sample& sample : m_batch) {
        m_history.push(sample.value);
        // How long the sample waited between the producer and this frame.
        m_latency.add(static_cast<double>(nowNs - sample.producedNs) / 1.0e6);
    }
    m_received += m_batch.size();

    emit statisticsChanged();
    emit frameReady();
}
```

#### `backend/signal_view_model.hpp`

```cpp
#pragma once

// The view model of the live chart. A producer thread fills a bounded ring
// buffer. A timer on the GUI thread empties it once per frame, so the UI
// runs at a fixed rate, whatever the rate of the producer is.
//
// The numbers it shows: how many samples arrived, how many were dropped
// because the UI was too slow, and how long a sample waited in the buffer.

#include "core/history.hpp"
#include "core/sample_producer.hpp"

#include "common/core/stats.hpp"

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <chrono>
#include <vector>

class SignalViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(int rate READ rate WRITE setRate NOTIFY stateChanged)
    Q_PROPERTY(int bufferCapacity READ bufferCapacity CONSTANT)
    Q_PROPERTY(qulonglong received READ received NOTIFY statisticsChanged)
    Q_PROPERTY(qulonglong dropped READ dropped NOTIFY statisticsChanged)
    Q_PROPERTY(double latencyMean READ latencyMean NOTIFY statisticsChanged)
    Q_PROPERTY(double latencyMax READ latencyMax NOTIFY statisticsChanged)
    Q_PROPERTY(double framesPerSecond READ framesPerSecond NOTIFY statisticsChanged)

public:
    explicit SignalViewModel(QObject* parent = nullptr);
    ~SignalViewModel() override;

    bool running() const;
    int rate() const;
    void setRate(int hertz);
    int bufferCapacity() const;
    qulonglong received() const;
    qulonglong dropped() const;
    double latencyMean() const;  // milliseconds
    double latencyMax() const;   // milliseconds
    double framesPerSecond() const;

    // The chart reads this while the GUI thread waits for the render thread.
    const live::History& history() const { return m_history; }

    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    // Blocks the GUI thread on purpose, to show what the buffer does then.
    Q_INVOKABLE void stall(int milliseconds);

signals:
    void stateChanged();
    void statisticsChanged();
    void frameReady();

private:
    void onFrame();

    // The producer works on the buffer, so the buffer is declared first and
    // destroyed last.
    live::SampleBuffer m_buffer;
    live::SampleProducer m_producer;
    live::History m_history;
    tutorial::RunningStats m_latency;
    std::vector<live::Sample> m_batch;
    QTimer m_timer;
    int m_rate = 200;
    qulonglong m_received = 0;
    std::uint64_t m_droppedBefore = 0;
    double m_frameMs = 16.0;
    std::chrono::steady_clock::time_point m_lastFrame;
};
```

#### `core/history.hpp`

```cpp
#pragma once

// The last N values of a signal. When it is full, a new value replaces the
// oldest one. Plain C++23, no Qt. Not thread safe: one thread owns it.

#include <cstddef>
#include <vector>

namespace live {

class History {
public:
    explicit History(std::size_t capacity)
        : m_values(capacity == 0 ? 1 : capacity)
    {
    }

    void push(double value)
    {
        m_values[(m_head + m_size) % m_values.size()] = value;
        if (m_size < m_values.size()) {
            ++m_size;
        } else {
            m_head = (m_head + 1) % m_values.size();
        }
    }

    void clear()
    {
        m_head = 0;
        m_size = 0;
    }

    std::size_t size() const { return m_size; }
    std::size_t capacity() const { return m_values.size(); }

    // Index 0 is the oldest value.
    double at(std::size_t index) const { return m_values[(m_head + index) % m_values.size()]; }

private:
    std::vector<double> m_values;
    std::size_t m_head = 0;
    std::size_t m_size = 0;
};

}  // namespace live
```

#### `core/sample_producer.cpp`

```cpp
#include "core/sample_producer.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <numbers>
#include <stop_token>

namespace live {

std::int64_t nowNs()
{
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::nanoseconds>(now).count();
}

double waveform(std::uint64_t sequence, double rateHz)
{
    const double seconds = static_cast<double>(sequence) / rateHz;
    constexpr double twoPi = 2.0 * std::numbers::pi;
    return std::sin(twoPi * 0.5 * seconds) + 0.3 * std::sin(twoPi * 4.0 * seconds);
}

SampleProducer::SampleProducer(SampleBuffer& buffer)
    : m_buffer{buffer}
{
}

SampleProducer::~SampleProducer()
{
    stop();
}

void SampleProducer::start(double rateHz)
{
    stop();
    rateHz = std::clamp(rateHz, 1.0, 10000.0);
    m_produced.store(0);

    using Clock = std::chrono::steady_clock;
    const auto period = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>{1.0 / rateHz});

    m_worker.emplace([this, rateHz, period](std::stop_token token) {
        std::mutex mutex;
        std::condition_variable_any wakeUp;
        // The wake-up times are counted from the start, not from the last wake-up.
        // A late wake-up does not move the later ones, so the rate stays right.
        auto next = Clock::now();
        std::uint64_t sequence = 0;
        while (!token.stop_requested()) {
            m_buffer.push(Sample{sequence, nowNs(), waveform(sequence, rateHz)});
            ++sequence;
            m_produced.store(sequence, std::memory_order_relaxed);

            next += period;
            std::unique_lock lock{mutex};
            // Waits until `next`, but a stop request ends the wait at once.
            // When `next` is already in the past, it returns at once: the thread catches up.
            wakeUp.wait_until(lock, token, next, [] { return false; });
        }
    });
}

void SampleProducer::stop()
{
    if (m_worker) {
        m_worker->stop();
        m_worker.reset();
    }
}

}  // namespace live
```

#### `core/sample_producer.hpp`

```cpp
#pragma once

// Produces samples at a fixed rate on a background thread and puts them into a
// bounded ring buffer. Plain C++23, no Qt.
//
// This is soft real time on a desktop Linux system: the thread tries to keep
// its schedule, but the operating system gives no guarantee. When it is late,
// it catches up. When the reader is late, the buffer drops the oldest samples.

#include "common/core/ring_buffer.hpp"
#include "common/core/worker.hpp"

#include <atomic>
#include <cstdint>
#include <optional>

namespace live {

struct Sample {
    std::uint64_t sequence = 0;  // 0, 1, 2, ... without gaps
    std::int64_t producedNs = 0; // when it was made, see nowNs()
    double value = 0.0;
};

using SampleBuffer = tutorial::RingBuffer<Sample>;

// Nanoseconds on the steady clock. Never goes back, unlike the wall clock.
std::int64_t nowNs();

// The test signal: a slow wave plus a faster one, between -1.3 and 1.3.
double waveform(std::uint64_t sequence, double rateHz);

class SampleProducer {
public:
    explicit SampleProducer(SampleBuffer& buffer);
    ~SampleProducer();

    SampleProducer(const SampleProducer&) = delete;
    SampleProducer& operator=(const SampleProducer&) = delete;

    // Starts the thread. When it already runs, it is stopped and started again.
    void start(double rateHz);
    // Asks the thread to end and waits for it. Returns quickly, also at low rates.
    void stop();

    bool running() const { return m_worker.has_value(); }
    std::uint64_t produced() const { return m_produced.load(std::memory_order_relaxed); }

private:
    SampleBuffer& m_buffer;
    std::atomic<std::uint64_t> m_produced{0};
    std::optional<tutorial::Worker> m_worker;
};

}  // namespace live
```

#### `qml/Main.qml`

```qml
import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 760
    height: 640
    visible: true
    title: qsTr("Real-time chart")
    color: Theme.background

    SignalViewModel {
        id: signal
    }

    Component.onCompleted: signal.start()

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Live signal")

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 240
            color: "#f8fafc"
            border.color: Theme.border
            clip: true

            // The line for zero.
            Rectangle {
                width: parent.width
                height: 1
                y: parent.height / 2
                color: Theme.border
            }

            LineChart {
                objectName: "chart"
                anchors.fill: parent
                source: signal
                minimum: -1.5
                maximum: 1.5
                lineColor: Theme.primary
            }
        }

        AppLabel {
            objectName: "stateLabel"
            text: signal.running ? qsTr("The producer thread runs at %1 samples per second").arg(signal.rate)
                                 : qsTr("Stopped")
            muted: true
        }

        AppLabel {
            objectName: "receivedLabel"
            text: qsTr("Samples shown: %1").arg(signal.received)
        }

        AppLabel {
            objectName: "droppedLabel"
            text: qsTr("Dropped samples: %1 (the buffer holds %2)").arg(signal.dropped).arg(signal.bufferCapacity)
            color: signal.dropped > 0 ? Theme.warning : Theme.text
        }

        AppLabel {
            objectName: "latencyLabel"
            text: qsTr("Latency from producer to screen: mean %1 ms, worst %2 ms")
                .arg(signal.latencyMean.toFixed(2)).arg(signal.latencyMax.toFixed(2))
        }

        AppLabel {
            objectName: "frameLabel"
            text: qsTr("UI frame rate: %1 frames per second").arg(signal.framesPerSecond.toFixed(0))
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "startStopButton"
                text: signal.running ? qsTr("Stop") : qsTr("Start")
                onClicked: signal.running ? signal.stop() : signal.start()
            }

            AppButton {
                objectName: "rate50Button"
                text: qsTr("50 Hz")
                font.bold: signal.rate === 50
                onClicked: signal.rate = 50
            }

            AppButton {
                objectName: "rate200Button"
                text: qsTr("200 Hz")
                font.bold: signal.rate === 200
                onClicked: signal.rate = 200
            }

            AppButton {
                objectName: "rate1000Button"
                text: qsTr("1000 Hz")
                font.bold: signal.rate === 1000
                onClicked: signal.rate = 1000
            }

            AppButton {
                objectName: "stallButton"
                text: qsTr("Freeze the UI for 0.4 s")
                onClicked: signal.stall(400)
            }
        }

        AppLabel {
            text: qsTr("This is soft real time on a desktop system. The numbers are measured, and nothing is guaranteed.")
            muted: true
        }
    }
}
```

#### `tests/sample_producer_test.cpp`

```cpp
// SampleProducer, History and waveform test
//
// Runs the real producer thread. Waits for conditions with a time limit and
// never depends on a fixed sleep for the result.

#include "common/core/test_support.hpp"
#include "core/history.hpp"
#include "core/sample_producer.hpp"

#include <chrono>
#include <cmath>
#include <thread>
#include <vector>

namespace {

using std::chrono::milliseconds;

template <typename Condition>
bool waitFor(Condition condition, milliseconds limit = milliseconds{5000})
{
    const auto end = std::chrono::steady_clock::now() + limit;
    while (!condition()) {
        if (std::chrono::steady_clock::now() > end) {
            return false;
        }
        std::this_thread::sleep_for(milliseconds{1});
    }
    return true;
}

}  // namespace

int main()
{
    // The signal is the same every time, and stays in its range.
    {
        TUTORIAL_CHECK(live::waveform(0, 100.0) == 0.0);
        TUTORIAL_CHECK(live::waveform(37, 100.0) == live::waveform(37, 100.0));
        for (std::uint64_t i = 0; i < 2000; ++i) {
            TUTORIAL_CHECK(std::abs(live::waveform(i, 200.0)) <= 1.3 + 1.0e-9);
        }
    }

    // The history keeps the newest values, oldest first.
    {
        live::History history{3};
        TUTORIAL_CHECK(history.size() == 0);
        history.push(1.0);
        history.push(2.0);
        TUTORIAL_CHECK(history.size() == 2);
        TUTORIAL_CHECK(history.at(0) == 1.0 && history.at(1) == 2.0);
        history.push(3.0);
        history.push(4.0);
        history.push(5.0);
        TUTORIAL_CHECK(history.size() == 3);
        TUTORIAL_CHECK(history.at(0) == 3.0 && history.at(1) == 4.0 && history.at(2) == 5.0);
        history.clear();
        TUTORIAL_CHECK(history.size() == 0);
        live::History empty{0};  // a size of 0 is changed to 1
        empty.push(7.0);
        TUTORIAL_CHECK(empty.at(0) == 7.0);
    }

    // With a large buffer nothing is lost: the sequence has no gaps, and time goes forward.
    {
        live::SampleBuffer buffer{100000};
        live::SampleProducer producer{buffer};
        TUTORIAL_CHECK(!producer.running());
        producer.start(500.0);
        TUTORIAL_CHECK(producer.running());
        TUTORIAL_CHECK(waitFor([&] { return producer.produced() >= 20; }));
        producer.stop();
        TUTORIAL_CHECK(!producer.running());

        const std::uint64_t produced = producer.produced();
        std::vector<live::Sample> samples;
        buffer.drain(samples);
        TUTORIAL_CHECK(samples.size() == produced);
        TUTORIAL_CHECK(buffer.dropped() == 0);
        bool consecutive = true;
        bool timeGoesForward = true;
        for (std::size_t i = 0; i < samples.size(); ++i) {
            consecutive = consecutive && samples[i].sequence == i;
            if (i > 0) {
                timeGoesForward = timeGoesForward && samples[i].producedNs >= samples[i - 1].producedNs;
            }
        }
        TUTORIAL_CHECK(consecutive);
        TUTORIAL_CHECK(timeGoesForward);

        // After stop() nothing more arrives.
        std::this_thread::sleep_for(milliseconds{30});
        TUTORIAL_CHECK(buffer.size() == 0);
        TUTORIAL_CHECK(producer.produced() == produced);
    }

    // A small buffer that nobody reads drops the oldest samples and keeps the newest.
    {
        live::SampleBuffer buffer{8};
        live::SampleProducer producer{buffer};
        producer.start(1000.0);
        TUTORIAL_CHECK(waitFor([&] { return producer.produced() >= 50; }));
        producer.stop();

        const std::uint64_t produced = producer.produced();
        TUTORIAL_CHECK(buffer.size() == 8);
        TUTORIAL_CHECK(buffer.dropped() == produced - 8);
        std::vector<live::Sample> samples;
        buffer.drain(samples);
        TUTORIAL_CHECK(samples.size() == 8);
        TUTORIAL_CHECK(samples.back().sequence == produced - 1);
        TUTORIAL_CHECK(samples.front().sequence == produced - 8);
    }

    // The thread ends at once, also when the period is long (10 samples per second).
    {
        live::SampleBuffer buffer{16};
        live::SampleProducer producer{buffer};
        producer.start(10.0);
        TUTORIAL_CHECK(waitFor([&] { return producer.produced() >= 1; }));
        const auto before = std::chrono::steady_clock::now();
        producer.stop();
        const auto took = std::chrono::steady_clock::now() - before;
        TUTORIAL_CHECK(took < milliseconds{80});
    }

    // Starting again, also while it runs, and destroying while it runs.
    {
        live::SampleBuffer buffer{64};
        live::SampleProducer producer{buffer};
        producer.start(100.0);
        TUTORIAL_CHECK(waitFor([&] { return producer.produced() >= 3; }));
        producer.start(200.0);
        TUTORIAL_CHECK(producer.running());
        TUTORIAL_CHECK(waitFor([&] { return producer.produced() >= 3; }));
    }

    return tutorial::testResult();
}
```

#### `tests/signal_view_model_test.cpp`

```cpp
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
```

#### `tests/tst_realtime_chart.qml`

```qml
import QtQuick
import QtTest
import Lesson19

TestCase {
    id: testCase

    name: "RealTimeChart"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function numberIn(label) {
        return parseInt(label.text.match(/\d+/)[0])
    }

    function test_the_chart_fills_and_the_buttons_work() {
        const window = createTemporaryObject(windowComponent, testCase)
        const content = window.contentItem
        const state = findChild(content, "stateLabel")
        const received = findChild(content, "receivedLabel")
        const chart = findChild(content, "chart")

        tryVerify(function () { return numberIn(received) > 20 }, 5000)
        tryVerify(function () { return chart.pointCount > 10 }, 5000)
        verify(state.text.indexOf("200") >= 0)

        findChild(content, "rate50Button").clicked()
        tryVerify(function () { return findChild(content, "stateLabel").text.indexOf("50 samples") >= 0 }, 2000)

        findChild(content, "startStopButton").clicked()
        tryCompare(state, "text", "Stopped", 2000)
        const frozen = numberIn(received)
        wait(60)
        compare(numberIn(received), frozen)

        findChild(content, "startStopButton").clicked()
        tryVerify(function () { return state.text !== "Stopped" }, 2000)
    }

    function test_a_frozen_ui_shows_dropped_samples() {
        const window = createTemporaryObject(windowComponent, testCase)
        const content = window.contentItem
        const dropped = findChild(content, "droppedLabel")
        findChild(content, "rate1000Button").clicked()
        tryVerify(function () { return numberIn(findChild(content, "receivedLabel")) > 10 }, 5000)
        compare(numberIn(dropped), 0)
        for (let attempt = 0; attempt < 10 && numberIn(dropped) === 0; ++attempt) {
            findChild(content, "stallButton").clicked()
            wait(40)
        }
        verify(numberIn(dropped) > 0)
    }
}
```

## Reference

- Headers: `<thread>`, `<stop_token>`, `<condition_variable>`, `<mutex>`, `<atomic>`, `<chrono>`, `<numbers>`, `<QQuickItem>`, `<QSGGeometryNode>`, `<QSGGeometry>`, `<QSGFlatColorMaterial>`, `<QTimer>`
- Types: `std::jthread`, `std::condition_variable_any`, `std::chrono::steady_clock`, `QQuickItem::updatePaintNode()`, `QSGGeometry::DrawLineStrip`, `Qt::PreciseTimer`
- Qt modules: Qt Core, Qt Qml, Qt Quick, Qt Test
- C++ standard: C++23
