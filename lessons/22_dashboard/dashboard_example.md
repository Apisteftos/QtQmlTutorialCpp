# Lesson 22: Sensor dashboard

## Goal

Put threads, ring buffers, a list model, a scene graph item and a background export together in one small app that can be packaged.

## Screenshot

![Sensor dashboard](../../docs/screenshots/22_dashboard.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_22_dashboard
./build/debug/bin/lesson_22_dashboard
```

## Explanation

This lesson puts the ideas of lessons 9 to 21 into one program that is a bit larger and can be packaged: **a dashboard for four simulated sensors**.
It shows a number, a sparkline, the lowest, mean and highest value and an alarm for each sensor, and it can save a report. It adds no new Qt class. The point is how the parts fit, and where each thread stops.

> **Soft real time, no guarantees.** The sensor threads wake up every 50 ms and the UI draws about 30 frames per second, but this is a desktop Linux system, and the operating system may delay any thread. The program counts what it loses
> (*Dropped readings*) and does not promise more.

**The layers.** As in `docs/ARCHITECTURE.md`, the dependencies go one way: QML to backend to core.

- `core/` is plain C++23 with no Qt header: `SensorSource` (a thread and a bounded ring buffer), `Alarm` (a limit with a margin, so it does not flicker), `writeCsv()` (a report that returns `std::expected`). It is tested without Qt.
- `backend/` connects the core to Qt: `SensorModel` is a `QAbstractListModel` (lesson 10), `DashboardViewModel` is the view model (lessons 9 and 11), `Sparkline` is a scene graph item (lesson 19).
- `qml/Main.qml` only shows things. It knows no thread, no buffer and no file.

**The threads.**

| Thread | What it does | How it talks to the GUI |
|---|---|---|
| 4 sensor threads (`std::jthread` through `Worker::periodic`) | make a reading every 50 ms | write into a `RingBuffer`; they never touch Qt |
| GUI thread | `QTimer` every 33 ms: `SensorModel::pull()` empties the buffers, updates statistics, alarms and history | it is the only thread that changes the model |
| a thread of the global pool (`QtConcurrent::run`) | writes `report.csv` | returns a `std::expected` through a `QFutureWatcher`, whose `finished` signal runs on the GUI thread |

The report task gets a **copy** of the summaries, made on the GUI thread. It never reads the model, so no lock is needed, and a reading that arrives during the export cannot make the report inconsistent. A second click while the first export runs is ignored.

**Clean shutdown.** `~DashboardViewModel()` stops the timer, stops the sensor threads (the destructor of `SensorSource` joins them) and waits for a running report with `waitForFinished()`. The tests delete the view model while all of this runs.
The `asan` and `tsan` presets run these tests too.

**Error handling.** A report that cannot be written (a file in the place of the folder, or a folder in the place of the file) comes back as an error text and is shown in the status line. The tests check both cases.

**The package.** This is the app that the `.deb` package contains. The file `cmake/PackageDashboard.cmake` installs the app, and it uses `qt_generate_deploy_qml_app_script()` to copy the Qt libraries, plugins and QML modules that the app needs next to it, so the package does not need Qt from the system.
Qt is under the LGPL, and the package carries the notices that this needs. How to build and check the package is in `docs/PACKAGING.md`.

**Test.** The core test runs the real threads, the ring buffer overflow, the alarm margin and the CSV output. The backend test runs the model with `QAbstractItemModelTester`, the real timer and the real background task, with the report in a temporary folder. The QML test uses the
buttons and reads the labels.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson22
    CORE_SOURCES
        core/alarm.hpp
        core/report.cpp core/report.hpp
        core/sensor_source.cpp core/sensor_source.hpp
    BACKEND_SOURCES
        backend/dashboard_view_model.cpp backend/dashboard_view_model.hpp
        backend/sensor_model.cpp backend/sensor_model.hpp
        backend/sparkline.cpp backend/sparkline.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/dashboard_core_test.cpp
    BACKEND_TESTS tests/dashboard_test.cpp
    QML_TEST_DIR tests
    LINK_LIBRARIES Qt6::Concurrent)
```

#### `main.cpp`

```cpp
// Lesson 22: Sensor dashboard
//
// A dashboard with four sensor threads, ring buffers, a list model, sparklines and an export in a background task.
// This is the app that the Debian package contains. Soft real time on desktop Linux, no hard guarantees.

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
    engine.loadFromModule("Lesson22", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `backend/dashboard_view_model.cpp`

```cpp
#include "backend/dashboard_view_model.hpp"

#include <QDir>
#include <QtConcurrent>

namespace {
constexpr std::chrono::milliseconds sensorPeriod{50};  // 20 readings per second per sensor
constexpr int frameMilliseconds = 33;                  // about 30 frames per second
}  // namespace

DashboardViewModel::DashboardViewModel(QObject* parent)
    : QObject{parent}
    , m_reportStatus{tr("No report yet")}
    , m_reportFolder{QDir::tempPath() + QStringLiteral("/qt_qml_tutorial_dashboard")}
{
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(frameMilliseconds);
    connect(&m_timer, &QTimer::timeout, this, &DashboardViewModel::onFrame);
    connect(&m_reportWatcher, &QFutureWatcher<ReportResult>::finished, this, &DashboardViewModel::onReportFinished);
}

DashboardViewModel::~DashboardViewModel()
{
    m_timer.stop();
    m_sensors.stop();
    // A report that is being written must finish before its data is gone.
    m_reportWatcher.disconnect(this);
    m_reportWatcher.waitForFinished();
}

SensorModel* DashboardViewModel::sensors()
{
    return &m_sensors;
}

bool DashboardViewModel::running() const
{
    return m_sensors.running();
}

int DashboardViewModel::alarmCount() const
{
    return m_sensors.alarmCount();
}

qulonglong DashboardViewModel::dropped() const
{
    return m_sensors.droppedTotal();
}

double DashboardViewModel::framesPerSecond() const
{
    return 1000.0 / m_frameMs;
}

QString DashboardViewModel::reportStatus() const
{
    return m_reportStatus;
}

bool DashboardViewModel::exporting() const
{
    return m_reportWatcher.isRunning();
}

QString DashboardViewModel::reportFolder() const
{
    return m_reportFolder;
}

void DashboardViewModel::setReportFolder(const QString& folder)
{
    if (m_reportFolder == folder) {
        return;
    }
    m_reportFolder = folder;
    emit reportChanged();
}

void DashboardViewModel::start()
{
    m_lastFrame = {};
    m_frameMs = frameMilliseconds;
    m_sensors.start(sensorPeriod);
    m_timer.start();
    emit stateChanged();
}

void DashboardViewModel::stop()
{
    m_sensors.stop();
    m_timer.stop();
    onFrame();  // shows the readings that were still waiting
    emit stateChanged();
}

void DashboardViewModel::exportReport()
{
    if (m_reportWatcher.isRunning()) {
        return;
    }
    // The data is copied here, on the GUI thread. The task gets its own copy and
    // never reads the model, so there is nothing to lock.
    const std::filesystem::path folder = m_reportFolder.toStdString();
    const auto summaries = m_sensors.summaries();
    m_reportStatus = tr("Writing the report...");
    m_reportWatcher.setFuture(QtConcurrent::run([folder, summaries] { return dash::writeCsv(folder, "report.csv", summaries); }));
    emit reportChanged();
}

void DashboardViewModel::onFrame()
{
    const auto now = std::chrono::steady_clock::now();
    if (m_lastFrame.time_since_epoch().count() != 0) {
        const double elapsed = std::chrono::duration<double, std::milli>(now - m_lastFrame).count();
        m_frameMs = 0.9 * m_frameMs + 0.1 * elapsed;
    }
    m_lastFrame = now;
    m_sensors.pull();
    emit frameReady();
}

void DashboardViewModel::onReportFinished()
{
    const ReportResult result = m_reportWatcher.result();
    if (result) {
        // Only the name of the file is shown, not the whole path.
        m_reportStatus = tr("Report saved as %1").arg(QString::fromStdString(result->filename().string()));
    } else {
        m_reportStatus = tr("The report failed: %1").arg(QString::fromStdString(result.error()));
    }
    emit reportChanged();
}
```

#### `backend/dashboard_view_model.hpp`

```cpp
#pragma once

// The view model of the dashboard. It starts the sensor threads, takes their
// readings once per frame, and writes a report in a background task.
//
// Threads: every sensor has its own thread and only writes into a buffer.
// The report is written by QtConcurrent on a thread of the global pool. Both
// give their result back to the GUI thread. No QML object is touched from them.

#include "backend/sensor_model.hpp"

#include <QFutureWatcher>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <chrono>
#include <expected>
#include <filesystem>
#include <string>

class DashboardViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(SensorModel* sensors READ sensors CONSTANT)
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(int alarmCount READ alarmCount NOTIFY frameReady)
    Q_PROPERTY(qulonglong dropped READ dropped NOTIFY frameReady)
    Q_PROPERTY(double framesPerSecond READ framesPerSecond NOTIFY frameReady)
    Q_PROPERTY(QString reportStatus READ reportStatus NOTIFY reportChanged)
    Q_PROPERTY(bool exporting READ exporting NOTIFY reportChanged)
    Q_PROPERTY(QString reportFolder READ reportFolder WRITE setReportFolder NOTIFY reportChanged)

public:
    explicit DashboardViewModel(QObject* parent = nullptr);
    ~DashboardViewModel() override;

    SensorModel* sensors();
    bool running() const;
    int alarmCount() const;
    qulonglong dropped() const;
    double framesPerSecond() const;
    QString reportStatus() const;
    bool exporting() const;
    QString reportFolder() const;
    void setReportFolder(const QString& folder);

    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void exportReport();

signals:
    void stateChanged();
    void frameReady();
    void reportChanged();

private:
    using ReportResult = std::expected<std::filesystem::path, std::string>;

    void onFrame();
    void onReportFinished();

    SensorModel m_sensors;
    QTimer m_timer;
    QFutureWatcher<ReportResult> m_reportWatcher;
    QString m_reportStatus;
    QString m_reportFolder;
    double m_frameMs = 33.0;
    std::chrono::steady_clock::time_point m_lastFrame;
};
```

#### `backend/sensor_model.cpp`

```cpp
#include "backend/sensor_model.hpp"

#include <algorithm>

namespace {

constexpr qsizetype historySize = 120;  // 6 seconds at 20 readings per second

std::vector<dash::SensorSpec> defaultSensors()
{
    return {
        {"Room temperature", "°C", 21.0, 3.0, 6.0, 23.5},
        {"Air pressure", "hPa", 1013.0, 6.0, 10.0, 1017.0},
        {"Humidity", "%", 45.0, 10.0, 8.0, 52.0},
        {"Light", "lux", 400.0, 150.0, 5.0, 520.0},
    };
}

}  // namespace

SensorModel::Channel::Channel(dash::SensorSpec spec)
    : source{spec}
    , alarm{spec.alarmHigh, std::abs(spec.alarmHigh) * 0.02}
{
}

SensorModel::SensorModel(QObject* parent)
    : QAbstractListModel{parent}
{
    for (dash::SensorSpec& spec : defaultSensors()) {
        m_channels.push_back(std::make_unique<Channel>(std::move(spec)));
    }
}

SensorModel::~SensorModel()
{
    stop();
}

int SensorModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_channels.size());
}

QVariant SensorModel::data(const QModelIndex& index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const Channel& channel = *m_channels[static_cast<std::size_t>(index.row())];
    switch (role) {
    case Qt::DisplayRole:
    case NameRole: return QString::fromStdString(channel.source.spec().name);
    case UnitRole: return QString::fromStdString(channel.source.spec().unit);
    case ReadingRole: return channel.last;
    case MinimumRole: return channel.stats.min();
    case MaximumRole: return channel.stats.max();
    case MeanRole: return channel.stats.mean();
    case AlarmRole: return channel.alarm.active();
    case HistoryRole: return QVariant::fromValue(channel.history);
    case DroppedRole: return static_cast<qulonglong>(channel.source.dropped());
    default: return {};
    }
}

QHash<int, QByteArray> SensorModel::roleNames() const
{
    return {
        {NameRole, "sensorName"}, {UnitRole, "unit"},       {ReadingRole, "reading"},
        {MinimumRole, "minimum"}, {MaximumRole, "maximum"}, {MeanRole, "mean"},
        {AlarmRole, "alarm"},     {HistoryRole, "history"}, {DroppedRole, "dropped"},
    };
}

bool SensorModel::running() const
{
    return m_running;
}

void SensorModel::start(std::chrono::milliseconds period)
{
    stop();
    for (auto& channel : m_channels) {
        channel->stats.reset();
        channel->history.clear();
        channel->alarm = dash::Alarm{channel->source.spec().alarmHigh, std::abs(channel->source.spec().alarmHigh) * 0.02};
        channel->last = 0.0;
    }
    emit dataChanged(index(0), index(rowCount() - 1));
    for (auto& channel : m_channels) {
        channel->source.start(period);
    }
    m_running = true;
}

void SensorModel::stop()
{
    for (auto& channel : m_channels) {
        channel->source.stop();
    }
    m_running = false;
}

std::size_t SensorModel::pull()
{
    std::size_t total = 0;
    for (std::size_t row = 0; row < m_channels.size(); ++row) {
        Channel& channel = *m_channels[row];
        m_batch.clear();
        if (channel.source.drain(m_batch) == 0) {
            continue;
        }
        for (const dash::Reading& reading : m_batch) {
            channel.stats.add(reading.value);
            channel.alarm.update(reading.value);
            channel.history.append(reading.value);
            channel.last = reading.value;
        }
        if (channel.history.size() > historySize) {
            channel.history.remove(0, channel.history.size() - historySize);
        }
        total += m_batch.size();
        const QModelIndex changed = index(static_cast<int>(row));
        emit dataChanged(changed, changed);
    }
    return total;
}

int SensorModel::alarmCount() const
{
    return static_cast<int>(std::ranges::count_if(m_channels, [](const auto& c) { return c->alarm.active(); }));
}

std::uint64_t SensorModel::droppedTotal() const
{
    std::uint64_t total = 0;
    for (const auto& channel : m_channels) {
        total += channel->source.dropped();
    }
    return total;
}

std::vector<dash::SensorSummary> SensorModel::summaries() const
{
    std::vector<dash::SensorSummary> result;
    for (const auto& channel : m_channels) {
        result.push_back({channel->source.spec().name, channel->source.spec().unit, channel->stats.count(),
                          channel->stats.mean(), channel->stats.min(), channel->stats.max(), channel->alarm.active(),
                          channel->source.dropped()});
    }
    return result;
}
```

#### `backend/sensor_model.hpp`

```cpp
#pragma once

// A list model with one row per sensor. Each row has its own thread (through a
// SensorSource), statistics, an alarm and a short history for a sparkline.
//
// pull() runs on the GUI thread once per frame. It takes the readings that the
// threads have left in their buffers and updates the rows.

#include "core/alarm.hpp"
#include "core/report.hpp"
#include "core/sensor_source.hpp"

#include "common/core/stats.hpp"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

#include <chrono>
#include <memory>
#include <vector>

class SensorModel : public QAbstractListModel {
    Q_OBJECT
    QML_ANONYMOUS

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        UnitRole,
        ReadingRole,
        MinimumRole,
        MaximumRole,
        MeanRole,
        AlarmRole,
        HistoryRole,
        DroppedRole,
    };

    explicit SensorModel(QObject* parent = nullptr);
    ~SensorModel() override;

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool running() const;
    void start(std::chrono::milliseconds period);
    void stop();
    // Takes the new readings. Returns how many there were.
    std::size_t pull();

    int alarmCount() const;
    std::uint64_t droppedTotal() const;
    std::vector<dash::SensorSummary> summaries() const;

private:
    struct Channel {
        explicit Channel(dash::SensorSpec spec);

        dash::SensorSource source;
        dash::Alarm alarm;
        tutorial::RunningStats stats;
        QList<qreal> history;
        double last = 0.0;
    };

    std::vector<std::unique_ptr<Channel>> m_channels;
    std::vector<dash::Reading> m_batch;
    bool m_running = false;
};
```

#### `backend/sparkline.cpp`

```cpp
#include "backend/sparkline.hpp"

#include <QSGFlatColorMaterial>
#include <QSGGeometry>
#include <QSGGeometryNode>

#include <algorithm>

Sparkline::Sparkline(QQuickItem* parent)
    : QQuickItem{parent}
{
    setFlag(ItemHasContents, true);
}

QList<qreal> Sparkline::values() const
{
    return m_values;
}

void Sparkline::setValues(const QList<qreal>& values)
{
    if (m_values == values) {
        return;
    }
    m_values = values;
    emit valuesChanged();
    update();
}

QColor Sparkline::lineColor() const
{
    return m_color;
}

void Sparkline::setLineColor(const QColor& color)
{
    if (m_color == color) {
        return;
    }
    m_color = color;
    emit lineColorChanged();
    update();
}

// Runs on the render thread while the GUI thread waits, so `m_values` is stable here.
QSGNode* Sparkline::updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData*)
{
    auto* node = static_cast<QSGGeometryNode*>(oldNode);
    const qsizetype count = m_values.size();
    if (count < 2) {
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

    const auto [lowest, highest] = std::ranges::minmax(m_values);
    const qreal span = std::max(highest - lowest, 1.0e-9);
    geometry->allocate(static_cast<int>(count));
    QSGGeometry::Point2D* points = geometry->vertexDataAsPoint2D();
    for (qsizetype i = 0; i < count; ++i) {
        const qreal x = width() * static_cast<qreal>(i) / static_cast<qreal>(count - 1);
        const qreal y = height() * (1.0 - (m_values[i] - lowest) / span);
        points[i].set(static_cast<float>(x), static_cast<float>(y));
    }
    material->setColor(m_color);
    node->markDirty(QSGNode::DirtyGeometry | QSGNode::DirtyMaterial);
    return node;
}
```

#### `backend/sparkline.hpp`

```cpp
#pragma once

// A small line chart without axes. It draws the list of numbers in `values`
// as one line strip in the scene graph, scaled to the smallest and the largest value.

#include <QColor>
#include <QList>
#include <QQuickItem>
#include <QtQml/qqmlregistration.h>

class Sparkline : public QQuickItem {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QList<qreal> values READ values WRITE setValues NOTIFY valuesChanged)
    Q_PROPERTY(QColor lineColor READ lineColor WRITE setLineColor NOTIFY lineColorChanged)

public:
    explicit Sparkline(QQuickItem* parent = nullptr);

    QList<qreal> values() const;
    void setValues(const QList<qreal>& values);
    QColor lineColor() const;
    void setLineColor(const QColor& color);

signals:
    void valuesChanged();
    void lineColorChanged();

protected:
    QSGNode* updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData* data) override;

private:
    QList<qreal> m_values;
    QColor m_color{0x1f, 0x5f, 0xbf};
};
```

#### `core/alarm.hpp`

```cpp
#pragma once

// An alarm with hysteresis. Plain C++23, no Qt.
//
// It switches on when the value reaches `high`, and switches off only when the
// value falls below `high - margin`. Without the margin, a value that moves
// around the limit would switch the alarm on and off all the time.

namespace dash {

class Alarm {
public:
    Alarm(double high, double margin)
        : m_high{high}
        , m_margin{margin}
    {
    }

    // Feeds a value and returns the state of the alarm after it.
    bool update(double value)
    {
        if (!m_active && value >= m_high) {
            m_active = true;
        } else if (m_active && value < m_high - m_margin) {
            m_active = false;
        }
        return m_active;
    }

    bool active() const { return m_active; }
    double high() const { return m_high; }

private:
    double m_high;
    double m_margin;
    bool m_active = false;
};

}  // namespace dash
```

#### `core/report.cpp`

```cpp
#include "core/report.hpp"

#include <format>
#include <fstream>
#include <system_error>

namespace dash {

namespace {

std::string quoted(const std::string& text)
{
    if (text.find_first_of(",\"\n") == std::string::npos) {
        return text;
    }
    std::string result = "\"";
    for (const char c : text) {
        result += c;
        if (c == '"') {
            result += '"';  // a quote inside quotes is written twice
        }
    }
    return result + '"';
}

}  // namespace

std::string toCsv(const std::vector<SensorSummary>& summaries)
{
    std::string text = "name,unit,samples,mean,minimum,maximum,alarm,dropped\n";
    for (const SensorSummary& s : summaries) {
        text += std::format("{},{},{},{:.2f},{:.2f},{:.2f},{},{}\n", quoted(s.name), quoted(s.unit), s.samples, s.mean,
                            s.minimum, s.maximum, s.alarm ? "yes" : "no", s.dropped);
    }
    return text;
}

std::expected<std::filesystem::path, std::string> writeCsv(const std::filesystem::path& folder,
                                                           std::string_view fileName,
                                                           const std::vector<SensorSummary>& summaries)
{
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    if (error) {
        return std::unexpected{"The folder could not be created: " + error.message()};
    }

    const std::filesystem::path path = folder / fileName;
    std::ofstream file{path, std::ios::binary | std::ios::trunc};
    if (!file) {
        return std::unexpected{"The file could not be opened for writing"};
    }
    file << toCsv(summaries);
    file.close();
    if (!file) {
        return std::unexpected{"The file could not be written"};
    }
    return path;
}

}  // namespace dash
```

#### `core/report.hpp`

```cpp
#pragma once

// The report of the dashboard as a CSV file. Plain C++23, no Qt.

#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace dash {

struct SensorSummary {
    std::string name;
    std::string unit;
    std::size_t samples = 0;
    double mean = 0.0;
    double minimum = 0.0;
    double maximum = 0.0;
    bool alarm = false;
    std::uint64_t dropped = 0;
};

// The text of the file: a header line and one line per sensor. A name with a
// comma or a quote is put in quotes, as CSV requires.
std::string toCsv(const std::vector<SensorSummary>& summaries);

// Creates the folder when needed and writes the file. Returns the path of the
// file, or a readable error. It blocks, so call it from a worker thread.
std::expected<std::filesystem::path, std::string> writeCsv(const std::filesystem::path& folder,
                                                           std::string_view fileName,
                                                           const std::vector<SensorSummary>& summaries);

}  // namespace dash
```

#### `core/sensor_source.cpp`

```cpp
#include "core/sensor_source.hpp"

#include <cmath>
#include <numbers>
#include <utility>

namespace dash {

double simulatedValue(const SensorSpec& spec, std::uint64_t sequence, std::chrono::milliseconds period)
{
    const double seconds = static_cast<double>(sequence) * std::chrono::duration<double>{period}.count();
    constexpr double twoPi = 2.0 * std::numbers::pi;
    const double phase = twoPi * seconds / spec.periodSeconds;
    return spec.base + spec.amplitude * (std::sin(phase) + 0.2 * std::sin(5.0 * phase));
}

SensorSource::SensorSource(SensorSpec spec, std::size_t bufferSize)
    : m_spec{std::move(spec)}
    , m_buffer{bufferSize}
{
}

SensorSource::~SensorSource()
{
    stop();
}

void SensorSource::start(std::chrono::milliseconds period)
{
    stop();
    m_produced.store(0);
    // The action runs on the worker thread. The sequence number belongs to that
    // thread only, so it needs no lock.
    m_worker.emplace(tutorial::Worker::periodic(period, [this, period, sequence = std::uint64_t{0}]() mutable {
        m_buffer.push(Reading{sequence, simulatedValue(m_spec, sequence, period)});
        ++sequence;
        m_produced.store(sequence, std::memory_order_relaxed);
    }));
}

void SensorSource::stop()
{
    if (m_worker) {
        m_worker->stop();
        m_worker.reset();
    }
}

}  // namespace dash
```

#### `core/sensor_source.hpp`

```cpp
#pragma once

// A simulated sensor. A thread makes a reading every period and puts it into a
// bounded ring buffer. Plain C++23, no Qt.
//
// Soft real time on desktop Linux: the period is a wish, not a guarantee.

#include "common/core/ring_buffer.hpp"
#include "common/core/worker.hpp"

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace dash {

struct SensorSpec {
    std::string name;
    std::string unit;
    double base = 0.0;           // the middle of the wave
    double amplitude = 1.0;
    double periodSeconds = 10.0; // the time of one wave
    double alarmHigh = 0.0;
};

struct Reading {
    std::uint64_t sequence = 0;
    double value = 0.0;
};

// The value of the simulated sensor at reading number `sequence`. The same input always gives the same value.
double simulatedValue(const SensorSpec& spec, std::uint64_t sequence, std::chrono::milliseconds period);

class SensorSource {
public:
    explicit SensorSource(SensorSpec spec, std::size_t bufferSize = 64);
    ~SensorSource();

    SensorSource(const SensorSource&) = delete;
    SensorSource& operator=(const SensorSource&) = delete;

    void start(std::chrono::milliseconds period);
    void stop();
    bool running() const { return m_worker.has_value(); }

    // Moves the waiting readings to the end of `out`, oldest first.
    std::size_t drain(std::vector<Reading>& out) { return m_buffer.drain(out); }
    std::uint64_t dropped() const { return m_buffer.dropped(); }
    std::uint64_t produced() const { return m_produced.load(std::memory_order_relaxed); }
    const SensorSpec& spec() const { return m_spec; }

private:
    SensorSpec m_spec;
    tutorial::RingBuffer<Reading> m_buffer;
    std::atomic<std::uint64_t> m_produced{0};
    std::optional<tutorial::Worker> m_worker;
};

}  // namespace dash
```

#### `qml/Main.qml`

```qml
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 900
    height: 660
    visible: true
    title: qsTr("Sensor dashboard")
    color: Theme.background

    DashboardViewModel {
        id: dashboard
    }

    Component.onCompleted: dashboard.start()

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.padding
        spacing: Theme.spacing

        AppLabel {
            text: qsTr("Sensor dashboard")
            heading: true
        }

        GridLayout {
            columns: 2
            columnSpacing: Theme.spacing
            rowSpacing: Theme.spacing
            Layout.fillWidth: true
            Layout.fillHeight: true

            Repeater {
                model: dashboard.sensors

                delegate: Card {
                    id: card

                    required property string sensorName
                    required property string unit
                    required property double reading
                    required property double minimum
                    required property double maximum
                    required property double mean
                    required property bool alarm
                    required property var history

                    objectName: "sensorCard"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 1
                    border.color: alarm ? Theme.warning : Theme.border
                    border.width: alarm ? 2 : 1
                    title: sensorName

                    AppLabel {
                        objectName: "readingLabel"
                        text: qsTr("%1 %2").arg(card.reading.toFixed(1)).arg(card.unit)
                        font.pixelSize: 30
                        font.bold: true
                        color: card.alarm ? Theme.warning : Theme.text
                    }

                    Sparkline {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 60
                        values: card.history
                        lineColor: card.alarm ? Theme.warning : Theme.primary
                    }

                    AppLabel {
                        text: qsTr("min %1   mean %2   max %3")
                            .arg(card.minimum.toFixed(1)).arg(card.mean.toFixed(1)).arg(card.maximum.toFixed(1))
                        muted: true
                    }

                    AppLabel {
                        objectName: "alarmLabel"
                        text: card.alarm ? qsTr("Alarm: above the limit") : qsTr("Normal")
                        color: card.alarm ? Theme.warning : Theme.mutedText
                        font.bold: card.alarm
                    }
                }
            }
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "runButton"
                text: dashboard.running ? qsTr("Pause") : qsTr("Resume")
                onClicked: dashboard.running ? dashboard.stop() : dashboard.start()
            }

            AppButton {
                objectName: "exportButton"
                text: qsTr("Save report")
                enabled: !dashboard.exporting
                onClicked: dashboard.exportReport()
            }

            AppLabel {
                objectName: "reportLabel"
                text: dashboard.reportStatus
                muted: true
            }
        }

        AppLabel {
            objectName: "summaryLabel"
            text: qsTr("Alarms: %1   Dropped readings: %2   UI: %3 frames per second")
                .arg(dashboard.alarmCount).arg(dashboard.dropped).arg(dashboard.framesPerSecond.toFixed(0))
            muted: true
        }
    }
}
```

#### `tests/dashboard_core_test.cpp`

```cpp
// SensorSource, Alarm and report test
//
// Runs the real sensor threads. Waits with a time limit, never with a fixed
// sleep for the result.

#include "common/core/test_support.hpp"
#include "core/alarm.hpp"
#include "core/report.hpp"
#include "core/sensor_source.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>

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

std::string readFile(const std::filesystem::path& path)
{
    std::ifstream file{path, std::ios::binary};
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

}  // namespace

int main()
{
    // The simulated value is the same every time, and the wave comes back after one period.
    {
        const dash::SensorSpec spec{"Test", "u", 10.0, 2.0, 4.0, 0.0};
        const milliseconds period{100};
        TUTORIAL_CHECK(dash::simulatedValue(spec, 0, period) == 10.0);
        TUTORIAL_CHECK(dash::simulatedValue(spec, 7, period) == dash::simulatedValue(spec, 7, period));
        // 4 seconds are 40 readings of 100 ms.
        const double start = dash::simulatedValue(spec, 3, period);
        const double again = dash::simulatedValue(spec, 43, period);
        TUTORIAL_CHECK(std::abs(start - again) < 1.0e-9);
    }

    // The alarm has a margin, so it does not flicker around the limit.
    {
        dash::Alarm alarm{10.0, 1.0};
        TUTORIAL_CHECK(!alarm.update(9.9));
        TUTORIAL_CHECK(alarm.update(10.0));
        TUTORIAL_CHECK(alarm.update(9.5));   // below the limit, but not below limit - margin
        TUTORIAL_CHECK(alarm.update(9.0));   // exactly limit - margin: still on
        TUTORIAL_CHECK(!alarm.update(8.9));
        TUTORIAL_CHECK(!alarm.update(9.9));  // it needs the limit to come on again
        TUTORIAL_CHECK(alarm.update(10.5));
    }

    // A source makes readings without gaps, and stops at once.
    {
        dash::SensorSource source{{"Test", "u", 0.0, 1.0, 1.0, 0.0}, 1000};
        TUTORIAL_CHECK(!source.running());
        source.start(milliseconds{5});
        TUTORIAL_CHECK(source.running());
        TUTORIAL_CHECK(waitFor([&] { return source.produced() >= 10; }));
        source.stop();
        TUTORIAL_CHECK(!source.running());

        std::vector<dash::Reading> readings;
        source.drain(readings);
        TUTORIAL_CHECK(readings.size() == source.produced());
        bool consecutive = true;
        for (std::size_t i = 0; i < readings.size(); ++i) {
            consecutive = consecutive && readings[i].sequence == i;
        }
        TUTORIAL_CHECK(consecutive);
        TUTORIAL_CHECK(source.dropped() == 0);

        // It can be started again, from the beginning.
        source.start(milliseconds{5});
        TUTORIAL_CHECK(waitFor([&] { return source.produced() >= 3; }));
    }

    // A small buffer that nobody reads keeps the newest readings and counts the lost ones.
    {
        dash::SensorSource source{{"Test", "u", 0.0, 1.0, 1.0, 0.0}, 4};
        source.start(milliseconds{2});
        TUTORIAL_CHECK(waitFor([&] { return source.produced() >= 20; }));
        source.stop();
        std::vector<dash::Reading> readings;
        source.drain(readings);
        TUTORIAL_CHECK(readings.size() == 4);
        TUTORIAL_CHECK(readings.back().sequence == source.produced() - 1);
        TUTORIAL_CHECK(source.dropped() == source.produced() - 4);
    }

    // The CSV text, with a name that needs quotes.
    {
        const std::vector<dash::SensorSummary> summaries{
            {"Room", "C", 3, 21.5, 20.0, 23.0, false, 0},
            {"Light, \"main\"", "lux", 2, 400.0, 390.0, 410.0, true, 5},
        };
        const std::string csv = dash::toCsv(summaries);
        TUTORIAL_CHECK(csv.starts_with("name,unit,samples,mean,minimum,maximum,alarm,dropped\n"));
        TUTORIAL_CHECK(csv.find("Room,C,3,21.50,20.00,23.00,no,0\n") != std::string::npos);
        TUTORIAL_CHECK(csv.find("\"Light, \"\"main\"\"\",lux,2,400.00,390.00,410.00,yes,5\n") != std::string::npos);
    }

    // Writing the file: a new folder is created, an old file is replaced, and a bad folder is an error.
    {
        const auto base = std::filesystem::temp_directory_path() / "qtqml_dashboard_core_test";
        std::filesystem::remove_all(base);
        const std::vector<dash::SensorSummary> summaries{{"Room", "C", 1, 1.0, 1.0, 1.0, false, 0}};

        const auto written = dash::writeCsv(base / "new" / "folder", "report.csv", summaries);
        TUTORIAL_CHECK(written.has_value());
        if (written) {
            TUTORIAL_CHECK(readFile(*written) == dash::toCsv(summaries));
            TUTORIAL_CHECK(dash::writeCsv(base / "new" / "folder", "report.csv", {}).has_value());
            TUTORIAL_CHECK(readFile(*written) == dash::toCsv({}));
        }

        // A file where the folder should be.
        const auto blocker = base / "blocker";
        std::ofstream{blocker} << "x";
        const auto failed = dash::writeCsv(blocker / "inside", "report.csv", summaries);
        TUTORIAL_CHECK(!failed.has_value());
        if (!failed) {
            TUTORIAL_CHECK(!failed.error().empty());
        }
        // A folder where the file should be.
        std::filesystem::create_directories(base / "dir.csv");
        TUTORIAL_CHECK(!dash::writeCsv(base, "dir.csv", summaries).has_value());

        std::filesystem::remove_all(base);
    }

    return tutorial::testResult();
}
```

#### `tests/dashboard_test.cpp`

```cpp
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
```

#### `tests/tst_dashboard.qml`

```qml
import QtQuick
import QtTest
import Lesson22

TestCase {
    id: testCase

    name: "Dashboard"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    // Finds all items with the given objectName below `parent`.
    function findAll(parent, name) {
        let result = []
        for (let i = 0; i < parent.children.length; ++i) {
            const child = parent.children[i]
            if (child.objectName === name) {
                result.push(child)
            }
            result = result.concat(findAll(child, name))
        }
        return result
    }

    function test_the_cards_show_values_and_the_buttons_work() {
        const window = createTemporaryObject(windowComponent, testCase)
        const content = window.contentItem

        tryVerify(function () { return findAll(content, "sensorCard").length === 4 }, 5000)
        const readings = findAll(content, "readingLabel")
        compare(readings.length, 4)
        tryVerify(function () { return readings[1].text.indexOf("hPa") > 0 && parseFloat(readings[1].text) > 900 }, 5000)

        const summary = findChild(content, "summaryLabel")
        verify(summary.text.indexOf("Alarms:") === 0)

        const run = findChild(content, "runButton")
        compare(run.text, "Pause")
        run.clicked()
        tryCompare(run, "text", "Resume", 2000)
        const frozen = readings[0].text
        wait(120)
        compare(readings[0].text, frozen)
        run.clicked()
        tryCompare(run, "text", "Pause", 2000)
        tryVerify(function () { return readings[0].text !== frozen }, 5000)
    }

    function test_the_report_button_writes_a_report() {
        const window = createTemporaryObject(windowComponent, testCase)
        const content = window.contentItem
        const report = findChild(content, "reportLabel")
        compare(report.text, "No report yet")
        findChild(content, "exportButton").clicked()
        tryCompare(report, "text", "Report saved as report.csv", 5000)
    }
}
```

## Reference

- Headers: `<QAbstractListModel>`, `<QtConcurrent>`, `<QFutureWatcher>`, `<QTimer>`, `<QQuickItem>`, `<expected>`, `<filesystem>`, `<format>`, `<jthread>`
- Types: `QtConcurrent::run()`, `QFutureWatcher`, `std::expected`, `std::jthread`, `QSGGeometryNode`, `qt_generate_deploy_qml_app_script()`
- Qt modules: Qt Core, Qt Concurrent, Qt Qml, Qt Quick, Qt Quick Controls, Qt Test
- C++ standard: C++23
