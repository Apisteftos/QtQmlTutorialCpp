#pragma once

// Running statistics for a stream of numbers (Welford's method).
// It keeps no samples, so memory use stays constant.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>

namespace tutorial {

class RunningStats {
public:
    void add(double value)
    {
        ++m_count;
        const double delta = value - m_mean;
        m_mean += delta / static_cast<double>(m_count);
        m_squares += delta * (value - m_mean);
        m_min = std::min(m_min, value);
        m_max = std::max(m_max, value);
    }

    void reset() { *this = RunningStats{}; }

    std::size_t count() const { return m_count; }
    double mean() const { return m_count == 0 ? 0.0 : m_mean; }
    double min() const { return m_count == 0 ? 0.0 : m_min; }
    double max() const { return m_count == 0 ? 0.0 : m_max; }

    // Sample variance. Needs at least two values.
    double variance() const
    {
        return m_count < 2 ? 0.0 : m_squares / static_cast<double>(m_count - 1);
    }

    double stddev() const { return std::sqrt(variance()); }

private:
    std::size_t m_count = 0;
    double m_mean = 0.0;
    double m_squares = 0.0;
    double m_min = std::numeric_limits<double>::max();
    double m_max = std::numeric_limits<double>::lowest();
};

}  // namespace tutorial
