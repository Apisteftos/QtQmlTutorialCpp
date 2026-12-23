// Running statistics test
//
// Compares the streaming result with values computed by hand.

#include "common/core/stats.hpp"
#include "common/core/test_support.hpp"

#include <cmath>

namespace {
bool near(double a, double b)
{
    return std::abs(a - b) < 1e-9;
}
}  // namespace

int main()
{
    tutorial::RunningStats stats;
    TUTORIAL_CHECK(stats.count() == 0);
    TUTORIAL_CHECK(near(stats.mean(), 0.0));
    TUTORIAL_CHECK(near(stats.min(), 0.0));

    for (const double value : {2.0, 4.0, 4.0, 4.0, 5.0, 5.0, 7.0, 9.0}) {
        stats.add(value);
    }
    TUTORIAL_CHECK(stats.count() == 8);
    TUTORIAL_CHECK(near(stats.mean(), 5.0));
    TUTORIAL_CHECK(near(stats.min(), 2.0));
    TUTORIAL_CHECK(near(stats.max(), 9.0));
    TUTORIAL_CHECK(near(stats.variance(), 32.0 / 7.0));
    TUTORIAL_CHECK(near(stats.stddev(), std::sqrt(32.0 / 7.0)));

    stats.reset();
    TUTORIAL_CHECK(stats.count() == 0);

    return tutorial::testResult();
}
