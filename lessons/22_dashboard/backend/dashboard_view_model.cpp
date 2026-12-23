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
