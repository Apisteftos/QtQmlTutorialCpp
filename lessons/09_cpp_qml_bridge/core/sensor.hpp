#pragma once

// A simulated temperature sensor in plain C++23. It knows nothing about Qt.
// The values are generated: a slow wave plus a little repeatable noise.

#include <cstddef>
#include <cstdint>

namespace sensor {

enum class Unit { Celsius, Fahrenheit };

double convert(double celsius, Unit unit);

class Simulator {
public:
    explicit Simulator(std::uint32_t seed = 1);

    // Returns the next reading in degrees Celsius.
    double next();
    void reset();
    std::size_t count() const;

private:
    std::uint32_t m_seed;
    std::uint32_t m_state;
    std::size_t m_count = 0;
};

}  // namespace sensor
