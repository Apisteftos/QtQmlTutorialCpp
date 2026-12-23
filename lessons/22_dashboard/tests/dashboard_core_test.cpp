// SensorSource, Alarm and report test
//
// Runs the real sensor threads. Waits with a time limit, never with a fixed
// sleep for the result.

#include "common/core/test_support.hpp"
#include "core/alarm.hpp"
#include "core/report.hpp"
#include "core/sensor_source.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>

namespace {

using std::chrono::milliseconds;

template <typename Condition>
bool waitFor(Condition condition, milliseconds limit = milliseconds{5000})
{
    const auto end = std::chrono::steady_clock::now() + limit;
    while (!condition()) {
        if (std::chrono::steady_clock::now() > end) {
            return false;
        }
        std::this_thread::sleep_for(milliseconds{1});
    }
    return true;
}

std::string readFile(const std::filesystem::path& path)
{
    std::ifstream file{path, std::ios::binary};
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

}  // namespace

int main()
{
    // The simulated value is the same every time, and the wave comes back after one period.
    {
        const dash::SensorSpec spec{"Test", "u", 10.0, 2.0, 4.0, 0.0};
        const milliseconds period{100};
        TUTORIAL_CHECK(dash::simulatedValue(spec, 0, period) == 10.0);
        TUTORIAL_CHECK(dash::simulatedValue(spec, 7, period) == dash::simulatedValue(spec, 7, period));
        // 4 seconds are 40 readings of 100 ms.
        const double start = dash::simulatedValue(spec, 3, period);
        const double again = dash::simulatedValue(spec, 43, period);
        TUTORIAL_CHECK(std::abs(start - again) < 1.0e-9);
    }

    // The alarm has a margin, so it does not flicker around the limit.
    {
        dash::Alarm alarm{10.0, 1.0};
        TUTORIAL_CHECK(!alarm.update(9.9));
        TUTORIAL_CHECK(alarm.update(10.0));
        TUTORIAL_CHECK(alarm.update(9.5));   // below the limit, but not below limit - margin
        TUTORIAL_CHECK(alarm.update(9.0));   // exactly limit - margin: still on
        TUTORIAL_CHECK(!alarm.update(8.9));
        TUTORIAL_CHECK(!alarm.update(9.9));  // it needs the limit to come on again
        TUTORIAL_CHECK(alarm.update(10.5));
    }

    // A source makes readings without gaps, and stops at once.
    {
        dash::SensorSource source{{"Test", "u", 0.0, 1.0, 1.0, 0.0}, 1000};
        TUTORIAL_CHECK(!source.running());
        source.start(milliseconds{5});
        TUTORIAL_CHECK(source.running());
        TUTORIAL_CHECK(waitFor([&] { return source.produced() >= 10; }));
        source.stop();
        TUTORIAL_CHECK(!source.running());

        std::vector<dash::Reading> readings;
        source.drain(readings);
        TUTORIAL_CHECK(readings.size() == source.produced());
        bool consecutive = true;
        for (std::size_t i = 0; i < readings.size(); ++i) {
            consecutive = consecutive && readings[i].sequence == i;
        }
        TUTORIAL_CHECK(consecutive);
        TUTORIAL_CHECK(source.dropped() == 0);

        // It can be started again, from the beginning.
        source.start(milliseconds{5});
        TUTORIAL_CHECK(waitFor([&] { return source.produced() >= 3; }));
    }

    // A small buffer that nobody reads keeps the newest readings and counts the lost ones.
    {
        dash::SensorSource source{{"Test", "u", 0.0, 1.0, 1.0, 0.0}, 4};
        source.start(milliseconds{2});
        TUTORIAL_CHECK(waitFor([&] { return source.produced() >= 20; }));
        source.stop();
        std::vector<dash::Reading> readings;
        source.drain(readings);
        TUTORIAL_CHECK(readings.size() == 4);
        TUTORIAL_CHECK(readings.back().sequence == source.produced() - 1);
        TUTORIAL_CHECK(source.dropped() == source.produced() - 4);
    }

    // The CSV text, with a name that needs quotes.
    {
        const std::vector<dash::SensorSummary> summaries{
            {"Room", "C", 3, 21.5, 20.0, 23.0, false, 0},
            {"Light, \"main\"", "lux", 2, 400.0, 390.0, 410.0, true, 5},
        };
        const std::string csv = dash::toCsv(summaries);
        TUTORIAL_CHECK(csv.starts_with("name,unit,samples,mean,minimum,maximum,alarm,dropped\n"));
        TUTORIAL_CHECK(csv.find("Room,C,3,21.50,20.00,23.00,no,0\n") != std::string::npos);
        TUTORIAL_CHECK(csv.find("\"Light, \"\"main\"\"\",lux,2,400.00,390.00,410.00,yes,5\n") != std::string::npos);
    }

    // Writing the file: a new folder is created, an old file is replaced, and a bad folder is an error.
    {
        const auto base = std::filesystem::temp_directory_path() / "qtqml_dashboard_core_test";
        std::filesystem::remove_all(base);
        const std::vector<dash::SensorSummary> summaries{{"Room", "C", 1, 1.0, 1.0, 1.0, false, 0}};

        const auto written = dash::writeCsv(base / "new" / "folder", "report.csv", summaries);
        TUTORIAL_CHECK(written.has_value());
        if (written) {
            TUTORIAL_CHECK(readFile(*written) == dash::toCsv(summaries));
            TUTORIAL_CHECK(dash::writeCsv(base / "new" / "folder", "report.csv", {}).has_value());
            TUTORIAL_CHECK(readFile(*written) == dash::toCsv({}));
        }

        // A file where the folder should be.
        const auto blocker = base / "blocker";
        std::ofstream{blocker} << "x";
        const auto failed = dash::writeCsv(blocker / "inside", "report.csv", summaries);
        TUTORIAL_CHECK(!failed.has_value());
        if (!failed) {
            TUTORIAL_CHECK(!failed.error().empty());
        }
        // A folder where the file should be.
        std::filesystem::create_directories(base / "dir.csv");
        TUTORIAL_CHECK(!dash::writeCsv(base, "dir.csv", summaries).has_value());

        std::filesystem::remove_all(base);
    }

    return tutorial::testResult();
}
