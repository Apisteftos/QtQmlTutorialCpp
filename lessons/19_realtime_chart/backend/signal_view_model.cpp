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
