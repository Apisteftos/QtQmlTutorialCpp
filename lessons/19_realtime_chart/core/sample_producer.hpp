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
