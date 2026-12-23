// SampleProducer, History and waveform test
//
// Runs the real producer thread. Waits for conditions with a time limit and
// never depends on a fixed sleep for the result.

#include "common/core/test_support.hpp"
#include "core/history.hpp"
#include "core/sample_producer.hpp"

#include <chrono>
#include <cmath>
#include <thread>
#include <vector>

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

}  // namespace

int main()
{
    // The signal is the same every time, and stays in its range.
    {
        TUTORIAL_CHECK(live::waveform(0, 100.0) == 0.0);
        TUTORIAL_CHECK(live::waveform(37, 100.0) == live::waveform(37, 100.0));
        for (std::uint64_t i = 0; i < 2000; ++i) {
            TUTORIAL_CHECK(std::abs(live::waveform(i, 200.0)) <= 1.3 + 1.0e-9);
        }
    }

    // The history keeps the newest values, oldest first.
    {
        live::History history{3};
        TUTORIAL_CHECK(history.size() == 0);
        history.push(1.0);
        history.push(2.0);
        TUTORIAL_CHECK(history.size() == 2);
        TUTORIAL_CHECK(history.at(0) == 1.0 && history.at(1) == 2.0);
        history.push(3.0);
        history.push(4.0);
        history.push(5.0);
        TUTORIAL_CHECK(history.size() == 3);
        TUTORIAL_CHECK(history.at(0) == 3.0 && history.at(1) == 4.0 && history.at(2) == 5.0);
        history.clear();
        TUTORIAL_CHECK(history.size() == 0);
        live::History empty{0};  // a size of 0 is changed to 1
        empty.push(7.0);
        TUTORIAL_CHECK(empty.at(0) == 7.0);
    }

    // With a large buffer nothing is lost: the sequence has no gaps, and time goes forward.
    {
        live::SampleBuffer buffer{100000};
        live::SampleProducer producer{buffer};
        TUTORIAL_CHECK(!producer.running());
        producer.start(500.0);
        TUTORIAL_CHECK(producer.running());
        TUTORIAL_CHECK(waitFor([&] { return producer.produced() >= 20; }));
        producer.stop();
        TUTORIAL_CHECK(!producer.running());

        const std::uint64_t produced = producer.produced();
        std::vector<live::Sample> samples;
        buffer.drain(samples);
        TUTORIAL_CHECK(samples.size() == produced);
        TUTORIAL_CHECK(buffer.dropped() == 0);
        bool consecutive = true;
        bool timeGoesForward = true;
        for (std::size_t i = 0; i < samples.size(); ++i) {
            consecutive = consecutive && samples[i].sequence == i;
            if (i > 0) {
                timeGoesForward = timeGoesForward && samples[i].producedNs >= samples[i - 1].producedNs;
            }
        }
        TUTORIAL_CHECK(consecutive);
        TUTORIAL_CHECK(timeGoesForward);

        // After stop() nothing more arrives.
        std::this_thread::sleep_for(milliseconds{30});
        TUTORIAL_CHECK(buffer.size() == 0);
        TUTORIAL_CHECK(producer.produced() == produced);
    }

    // A small buffer that nobody reads drops the oldest samples and keeps the newest.
    {
        live::SampleBuffer buffer{8};
        live::SampleProducer producer{buffer};
        producer.start(1000.0);
        TUTORIAL_CHECK(waitFor([&] { return producer.produced() >= 50; }));
        producer.stop();

        const std::uint64_t produced = producer.produced();
        TUTORIAL_CHECK(buffer.size() == 8);
        TUTORIAL_CHECK(buffer.dropped() == produced - 8);
        std::vector<live::Sample> samples;
        buffer.drain(samples);
        TUTORIAL_CHECK(samples.size() == 8);
        TUTORIAL_CHECK(samples.back().sequence == produced - 1);
        TUTORIAL_CHECK(samples.front().sequence == produced - 8);
    }

    // The thread ends at once, also when the period is long (10 samples per second).
    {
        live::SampleBuffer buffer{16};
        live::SampleProducer producer{buffer};
        producer.start(10.0);
        TUTORIAL_CHECK(waitFor([&] { return producer.produced() >= 1; }));
        const auto before = std::chrono::steady_clock::now();
        producer.stop();
        const auto took = std::chrono::steady_clock::now() - before;
        TUTORIAL_CHECK(took < milliseconds{80});
    }

    // Starting again, also while it runs, and destroying while it runs.
    {
        live::SampleBuffer buffer{64};
        live::SampleProducer producer{buffer};
        producer.start(100.0);
        TUTORIAL_CHECK(waitFor([&] { return producer.produced() >= 3; }));
        producer.start(200.0);
        TUTORIAL_CHECK(producer.running());
        TUTORIAL_CHECK(waitFor([&] { return producer.produced() >= 3; }));
    }

    return tutorial::testResult();
}
