// Sensor core test
//
// The core code has no Qt, so this test is a plain C++ program.

#include "common/core/test_support.hpp"
#include "core/sensor.hpp"

#include <cmath>

int main()
{
    // The same seed gives the same readings.
    sensor::Simulator first{7};
    sensor::Simulator second{7};
    for (int i = 0; i < 50; ++i) {
        TUTORIAL_CHECK(first.next() == second.next());
    }
    TUTORIAL_CHECK(first.count() == 50);

    // Readings stay in a sensible range.
    sensor::Simulator simulator;
    for (int i = 0; i < 1000; ++i) {
        const double value = simulator.next();
        TUTORIAL_CHECK(value > 18.0 && value < 26.0);
    }

    // reset() starts the sequence again.
    sensor::Simulator again;
    const double firstValue = again.next();
    again.next();
    again.reset();
    TUTORIAL_CHECK(again.count() == 0);
    TUTORIAL_CHECK(again.next() == firstValue);

    TUTORIAL_CHECK(std::abs(sensor::convert(100.0, sensor::Unit::Fahrenheit) - 212.0) < 1e-9);
    TUTORIAL_CHECK(std::abs(sensor::convert(-40.0, sensor::Unit::Fahrenheit) + 40.0) < 1e-9);
    TUTORIAL_CHECK(sensor::convert(21.5, sensor::Unit::Celsius) == 21.5);

    return tutorial::testResult();
}
