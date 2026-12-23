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
