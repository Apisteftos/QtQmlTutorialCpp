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
