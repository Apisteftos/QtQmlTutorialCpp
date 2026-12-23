// Ring buffer test
//
// Checks the order, the drop counting and the use from two threads.

#include "common/core/ring_buffer.hpp"
#include "common/core/test_support.hpp"

#include <thread>
#include <vector>

int main()
{
    tutorial::RingBuffer<int> buffer{3};
    TUTORIAL_CHECK(buffer.capacity() == 3);
    TUTORIAL_CHECK(!buffer.pop().has_value());

    buffer.push(1);
    buffer.push(2);
    TUTORIAL_CHECK(buffer.size() == 2);
    TUTORIAL_CHECK(buffer.pop().value() == 1);
    TUTORIAL_CHECK(buffer.pop().value() == 2);
    TUTORIAL_CHECK(buffer.dropped() == 0);

    // Five pushes into three slots drop the two oldest items.
    for (int i = 1; i <= 5; ++i) {
        buffer.push(i);
    }
    TUTORIAL_CHECK(buffer.dropped() == 2);
    std::vector<int> items;
    TUTORIAL_CHECK(buffer.drain(items) == 3);
    TUTORIAL_CHECK((items == std::vector<int>{3, 4, 5}));
    TUTORIAL_CHECK(buffer.size() == 0);

    // One producer, one consumer: nothing is lost except what is counted as dropped.
    tutorial::RingBuffer<int> shared{16};
    constexpr int total = 5000;
    std::thread producer{[&shared] {
        for (int i = 0; i < total; ++i) {
            shared.push(i);
        }
    }};
    std::vector<int> received;
    while (received.size() + shared.dropped() < static_cast<std::size_t>(total)) {
        shared.drain(received);
    }
    producer.join();
    shared.drain(received);
    TUTORIAL_CHECK(received.size() + shared.dropped() == static_cast<std::size_t>(total));
    bool ascending = true;
    for (std::size_t i = 1; i < received.size(); ++i) {
        ascending = ascending && received[i - 1] < received[i];
    }
    TUTORIAL_CHECK(ascending);

    return tutorial::testResult();
}
