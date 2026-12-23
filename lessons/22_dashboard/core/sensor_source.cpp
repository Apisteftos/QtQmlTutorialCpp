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
