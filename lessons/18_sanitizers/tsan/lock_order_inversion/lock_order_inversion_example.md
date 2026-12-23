# Lock order inversion

Tool: ThreadSanitizer. Run with the `tsan` preset.

## Command

```bash
cmake --preset tsan -DBUILD_SANITIZER_DEMOS=ON -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset tsan --target demo_lock_order_inversion_broken demo_lock_order_inversion_fixed
./build/tsan/sanitizer_demos/demo_lock_order_inversion_broken   # the report
./build/tsan/sanitizer_demos/demo_lock_order_inversion_fixed    # no report
```

## The bug

The first thread locks `a`, then `b`. The second locks `b`, then `a`. If both ran at the same time, each could hold one mutex and wait for the other forever: a deadlock. This program runs the threads one after the other, so it never hangs, but the two orders exist, and the bug will show up one day under different timing.

## The report (shortened)

```text
WARNING: ThreadSanitizer: lock-order-inversion (potential deadlock)
  Cycle in lock order graph: M0 (0x…) => M1 (0x…) => M0

  Mutex M1 acquired here while holding mutex M0 in thread T1:
    #0 operator() lock_order_inversion_broken.cpp:19

  Mutex M0 acquired here while holding mutex M1 in thread T2:
    #0 operator() lock_order_inversion_broken.cpp:26

  Thread T1 (finished) created by main thread at:
    #0 main lock_order_inversion_broken.cpp:21

  Thread T2 (running) created by main thread at:
    #0 main lock_order_inversion_broken.cpp:28

SUMMARY: ThreadSanitizer: lock-order-inversion (potential deadlock) in __gthread_mutex_lock(pthread_mutex_t*)
```

## How to read it

`WARNING: ThreadSanitizer: lock-order-inversion (potential deadlock)` says: "Cycle in lock order graph" and shows both mutexes with the stack where each was locked in each order. ThreadSanitizer remembers the orders it saw, so it can warn about a deadlock that did not happen in this run.

## The fix

Always lock several mutexes in the same order, or lock them together with `std::scoped_lock lock{a, b}`, which avoids deadlocks whatever the order of the names. Better still: hold as few locks as possible, for as short a time as possible.

## Source

#### `lock_order_inversion_broken.cpp`

```cpp
// Lock order inversion (broken)
//
// One thread locks A and then B. The other locks B and then A. If they run at
// the same time they can wait for each other forever (a deadlock).
// To keep this program from hanging, the threads run one after the other.
// ThreadSanitizer still sees the two orders and reports the danger.

#include <mutex>
#include <print>
#include <thread>

int main()
{
    std::mutex a;
    std::mutex b;

    std::thread first{[&] {
        std::lock_guard lockA{a};
        std::lock_guard lockB{b};
        std::println("first: A then B");
    }};
    first.join();

    std::thread second{[&] {
        std::lock_guard lockB{b};  // bug: the other order
        std::lock_guard lockA{a};
        std::println("second: B then A");
    }};
    second.join();
    return 0;
}
```

#### `lock_order_inversion_fixed.cpp`

```cpp
// Lock order inversion (fixed)
//
// std::scoped_lock takes several mutexes at once with a deadlock-free
// algorithm, so the order in which they are named does not matter.

#include <mutex>
#include <print>
#include <thread>

int main()
{
    std::mutex a;
    std::mutex b;

    std::thread first{[&] {
        std::scoped_lock lock{a, b};
        std::println("first: A and B");
    }};
    first.join();

    std::thread second{[&] {
        std::scoped_lock lock{b, a};
        std::println("second: B and A");
    }};
    second.join();
    return 0;
}
```
