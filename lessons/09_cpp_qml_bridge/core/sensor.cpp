#include "core/sensor.hpp"

#include <cmath>

namespace sensor {

double convert(double celsius, Unit unit)
{
    return unit == Unit::Celsius ? celsius : celsius * 9.0 / 5.0 + 32.0;
}

Simulator::Simulator(std::uint32_t seed)
    : m_seed{seed}
    , m_state{seed}
{
}

double Simulator::next()
{
    // A small linear congruential generator gives noise between -0.5 and 0.5.
    m_state = m_state * 1664525u + 1013904223u;
    const double noise = static_cast<double>(m_state >> 8) / 16777216.0 - 0.5;

    const double wave = std::sin(static_cast<double>(m_count) * 0.2);
    ++m_count;
    return 22.0 + 3.0 * wave + noise;
}

void Simulator::reset()
{
    m_state = m_seed;
    m_count = 0;
}

std::size_t Simulator::count() const
{
    return m_count;
}

}  // namespace sensor
