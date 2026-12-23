# Lesson 16: Threads and stop tokens

## Goal

Run work on a `std::jthread`, stop it with a `std::stop_token`, protect shared data, and send results to the GUI thread.

## Screenshot

![Threads and stop tokens](../../docs/screenshots/16_threads_and_stop_tokens.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_16_threads_and_stop_tokens
./build/debug/bin/lesson_16_threads_and_stop_tokens
```

## Explanation

A thread runs code at the same time as the rest of the program. Two rules keep it correct: **data that two threads use must be protected**, and
**a thread must always be able to end**. This lesson shows both with a search for prime numbers.

**`std::jthread`.** Unlike `std::thread`, its destructor requests a stop and joins. A forgotten `join()` can no longer terminate the program.
It passes a `std::stop_token` to the function when the first parameter has that type.

**Stop tokens.** Stopping is a *request*. `request_stop()` sets a flag that the thread reads with `token.stop_requested()`, and the thread
decides when to end. The worker checks the token in its loop. Everything it waits for must accept a token too:

- `sleepFor(token, 2 ms)` (in `common/core/worker.hpp`) is a sleep that ends early on a stop request.
- `condition_variable_any::wait(lock, token, predicate)` waits for a condition, and a stop request wakes it up. That is why `stop()` works even when
  the search is paused.
- `std::stop_callback` registers a function that runs the moment a stop is requested, on the thread that requested it. Here it sets a flag
  that shows in the snapshot.

**Protecting data.** `primeCount` and `lastPrime` must be read together, so they are protected by a `std::mutex`, always locked with
`std::scoped_lock`, which unlocks at the end of the scope even if an exception is thrown. The lock is held for a few lines only. The callback
`m_onFound` runs *outside* the lock, so a slow callback never blocks the other thread. `checked` is one number that the worker writes and
others read, so a `std::atomic` is enough.

**One consistent copy.** `snapshot()` locks, copies and returns a `Snapshot` by value. The UI never reads the fields one by one while the worker changes them.

**Queued calls into the GUI thread.** The rule of this repository is: *worker threads never touch QML objects or QObjects of the GUI thread.*
`PrimeViewModel` gets prime numbers through a callback on the worker thread and uses `QMetaObject::invokeMethod(this, ..., Qt::QueuedConnection)`.
The call is put into the event queue of the view model's thread and runs there. The object is the *context* of the call, so if the view model is deleted first, the call is dropped.
A 100 ms `QTimer` reads the `snapshot()` for the numbers that change all the time. Pushing every number would flood the queue.

**Clean shutdown.** The `PrimeSearch` member is declared last in the view model, so it is destroyed first and joins its thread before anything else it uses
is gone. The destructor also calls `stop()` explicitly. The program stops its thread when the window closes, and the smoke test checks that
a program with a running worker exits.

**Test.** The core test runs the real thread: it waits for conditions with a time limit and never depends on a fixed sleep for correctness.
It checks pause, resume, stop, stop while paused, destruction while running and a restart. The backend test checks the queued calls, including
deleting the view model while the worker is running. Lesson 18 shows how ThreadSanitizer finds data races, and the `tsan` preset runs these
core tests under it.

**Limits.** This is soft real time on desktop Linux. Sleeps may take longer than asked. The test does not assume exact timing.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson16
    CORE_SOURCES core/prime_search.cpp core/prime_search.hpp
    BACKEND_SOURCES backend/prime_view_model.cpp backend/prime_view_model.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/prime_search_test.cpp
    BACKEND_TESTS tests/prime_view_model_test.cpp
    QML_TEST_DIR tests)
```

#### `main.cpp`

```cpp
// Lesson 16: Threads and stop tokens
//
// Runs a search on a background thread that can be paused and stopped at any time.
// Shows std::jthread, std::stop_token, mutex, condition variable and atomics.

#include "common/ui/app_support.hpp"

#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <print>

int main(int argc, char* argv[])
{
    QGuiApplication app{argc, argv};
    tutorial::useBasicStyle();

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] {
            std::println(stderr, "The QML file could not be loaded");
            QCoreApplication::exit(1);
        },
        Qt::QueuedConnection);
    engine.loadFromModule("Lesson16", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `backend/prime_view_model.cpp`

```cpp
#include "backend/prime_view_model.hpp"

#include <QMetaObject>

namespace {
constexpr int recentCount = 8;
}

PrimeViewModel::PrimeViewModel(QObject* parent)
    : QObject{parent}
    , m_search{[this](std::uint64_t prime) {
        // This runs on the worker thread. The queued call runs later on the thread
        // of this object. The object is the "context": if it is deleted first, the
        // call is dropped and never runs.
        QMetaObject::invokeMethod(
            this, [this, prime] { onPrimeFound(prime); }, Qt::QueuedConnection);
    }}
{
    m_timer.setInterval(100);
    connect(&m_timer, &QTimer::timeout, this, &PrimeViewModel::refresh);
    m_timer.start();
}

PrimeViewModel::~PrimeViewModel()
{
    m_search.stop();
}

bool PrimeViewModel::running() const
{
    return m_snapshot.running;
}

bool PrimeViewModel::paused() const
{
    return m_snapshot.paused;
}

qulonglong PrimeViewModel::checked() const
{
    return m_snapshot.checked;
}

qulonglong PrimeViewModel::primeCount() const
{
    return m_snapshot.primeCount;
}

qulonglong PrimeViewModel::lastPrime() const
{
    return m_snapshot.lastPrime;
}

QStringList PrimeViewModel::recentPrimes() const
{
    return m_recent;
}

void PrimeViewModel::start()
{
    m_recent.clear();
    m_search.start();
    refresh();
}

void PrimeViewModel::stop()
{
    m_search.stop();
    refresh();
}

void PrimeViewModel::pause()
{
    m_search.pause();
    refresh();
}

void PrimeViewModel::resume()
{
    m_search.resume();
    refresh();
}

void PrimeViewModel::onPrimeFound(quint64 prime)
{
    m_recent.append(QString::number(prime));
    while (m_recent.size() > recentCount) {
        m_recent.removeFirst();
    }
}

void PrimeViewModel::refresh()
{
    const primes::Snapshot now = m_search.snapshot();
    const bool stateChangedNow = now.running != m_snapshot.running || now.paused != m_snapshot.paused;
    const bool progressChangedNow = now.checked != m_snapshot.checked || now.primeCount != m_snapshot.primeCount;
    m_snapshot = now;
    if (stateChangedNow) {
        emit stateChanged();
    }
    if (progressChangedNow) {
        emit progressChanged();
    }
}
```

#### `backend/prime_view_model.hpp`

```cpp
#pragma once

// The view model for the prime search. The worker thread never touches this
// object directly. It only posts a queued call, which runs on the thread of the
// view model (the GUI thread). A timer reads the numbers of the search.

#include "core/prime_search.hpp"

#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class PrimeViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY stateChanged)
    Q_PROPERTY(qulonglong checked READ checked NOTIFY progressChanged)
    Q_PROPERTY(qulonglong primeCount READ primeCount NOTIFY progressChanged)
    Q_PROPERTY(qulonglong lastPrime READ lastPrime NOTIFY progressChanged)
    Q_PROPERTY(QStringList recentPrimes READ recentPrimes NOTIFY progressChanged)

public:
    explicit PrimeViewModel(QObject* parent = nullptr);
    ~PrimeViewModel() override;

    bool running() const;
    bool paused() const;
    qulonglong checked() const;
    qulonglong primeCount() const;
    qulonglong lastPrime() const;
    QStringList recentPrimes() const;

    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void resume();

signals:
    void stateChanged();
    void progressChanged();

private:
    void refresh();
    void onPrimeFound(quint64 prime);

    QTimer m_timer;
    QStringList m_recent;
    primes::Snapshot m_snapshot;
    primes::PrimeSearch m_search;  // declared last: stopped first when destroyed
};
```

#### `core/prime_search.cpp`

```cpp
#include "core/prime_search.hpp"

#include "common/core/worker.hpp"

#include <chrono>

namespace primes {

bool isPrime(std::uint64_t n)
{
    if (n < 2) {
        return false;
    }
    if (n % 2 == 0) {
        return n == 2;
    }
    for (std::uint64_t divisor = 3; divisor * divisor <= n; divisor += 2) {
        if (n % divisor == 0) {
            return false;
        }
    }
    return true;
}

PrimeSearch::PrimeSearch(FoundCallback onFound)
    : m_onFound{std::move(onFound)}
{
}

PrimeSearch::~PrimeSearch()
{
    stop();
}

void PrimeSearch::start()
{
    if (m_running.load()) {
        return;
    }
    stop();  // joins a thread that has already finished
    {
        std::scoped_lock lock{m_mutex};
        m_paused = false;
        m_primeCount = 0;
        m_lastPrime = 0;
    }
    m_checked.store(0);
    m_stopRequested.store(false);
    m_running.store(true);
    m_thread = std::jthread{[this](std::stop_token token) { run(token); }};
}

void PrimeSearch::stop()
{
    if (m_thread.joinable()) {
        m_thread.request_stop();  // also wakes the thread if it waits while paused
        m_thread.join();
    }
}

void PrimeSearch::pause()
{
    std::scoped_lock lock{m_mutex};
    m_paused = true;
}

void PrimeSearch::resume()
{
    {
        std::scoped_lock lock{m_mutex};
        m_paused = false;
    }
    m_resumed.notify_all();
}

Snapshot PrimeSearch::snapshot() const
{
    Snapshot result;
    {
        std::scoped_lock lock{m_mutex};
        result.primeCount = m_primeCount;
        result.lastPrime = m_lastPrime;
        result.paused = m_paused;
    }
    result.checked = m_checked.load();
    result.running = m_running.load();
    result.stopRequested = m_stopRequested.load();
    return result;
}

void PrimeSearch::run(std::stop_token token)
{
    // Runs at once when a stop is requested, in the thread that asks for it.
    std::stop_callback onStop{token, [this] { m_stopRequested.store(true); }};

    for (std::uint64_t n = 2; !token.stop_requested(); ++n) {
        {
            std::unique_lock lock{m_mutex};
            // Waits until resumed, or until a stop is requested (then it returns false).
            if (!m_resumed.wait(lock, token, [this] { return !m_paused; })) {
                break;
            }
        }

        const bool prime = isPrime(n);
        m_checked.store(n);
        if (prime) {
            {
                std::scoped_lock lock{m_mutex};
                ++m_primeCount;
                m_lastPrime = n;
            }
            if (m_onFound) {
                m_onFound(n);
            }
        }

        // A short sleep keeps the numbers readable and the CPU free. It ends
        // early when a stop is requested.
        if (n % 20 == 0 && !tutorial::sleepFor(token, std::chrono::milliseconds{2})) {
            break;
        }
    }
    m_running.store(false);
}

}  // namespace primes
```

#### `core/prime_search.hpp`

```cpp
#pragma once

// Searches for prime numbers on a background thread. Plain C++23, no Qt.
//
// Shows: std::jthread, std::stop_token, std::stop_callback, std::mutex with
// std::scoped_lock, std::condition_variable_any and std::atomic.

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <stop_token>
#include <thread>

namespace primes {

struct Snapshot {
    std::uint64_t checked = 0;      // the highest number tested so far
    std::uint64_t primeCount = 0;
    std::uint64_t lastPrime = 0;
    bool running = false;
    bool paused = false;
    bool stopRequested = false;
};

bool isPrime(std::uint64_t n);

class PrimeSearch {
public:
    // Called on the worker thread for every prime found. It must be quick and
    // must not touch anything that belongs to another thread.
    using FoundCallback = std::function<void(std::uint64_t prime)>;

    explicit PrimeSearch(FoundCallback onFound = {});
    // Stops the thread and waits for it.
    ~PrimeSearch();
    PrimeSearch(const PrimeSearch&) = delete;
    PrimeSearch& operator=(const PrimeSearch&) = delete;

    // Starts again from 2. Does nothing while the search is running.
    void start();
    // Requests the stop and waits until the thread has ended.
    void stop();
    void pause();
    void resume();

    // A consistent copy of the state. Safe to call from any thread.
    Snapshot snapshot() const;

private:
    void run(std::stop_token token);

    FoundCallback m_onFound;

    // The mutex protects the fields that must change together.
    mutable std::mutex m_mutex;
    std::condition_variable_any m_resumed;
    bool m_paused = false;
    std::uint64_t m_primeCount = 0;
    std::uint64_t m_lastPrime = 0;

    // Single values that are read often are atomic. No lock is needed.
    std::atomic<std::uint64_t> m_checked{0};
    std::atomic<bool> m_running{false};
    std::atomic<bool> m_stopRequested{false};

    std::jthread m_thread;  // last member: it is destroyed (and joined) first
};

}  // namespace primes
```

#### `qml/Main.qml`

```qml
import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 560
    height: 440
    visible: true
    title: qsTr("Threads and stop tokens")
    color: Theme.background

    PrimeViewModel {
        id: primes
    }

    Card {
        anchors.centerIn: parent
        width: 460
        title: qsTr("Prime search")

        AppLabel {
            objectName: "stateLabel"
            text: primes.running ? (primes.paused ? qsTr("Paused") : qsTr("Searching in a worker thread"))
                                 : qsTr("Stopped")
            muted: true
        }

        AppLabel {
            objectName: "checkedLabel"
            text: qsTr("Numbers tested: %1").arg(primes.checked)
        }

        AppLabel {
            objectName: "countLabel"
            text: qsTr("Primes found: %1, the last one is %2").arg(primes.primeCount).arg(primes.lastPrime)
        }

        AppLabel {
            objectName: "recentLabel"
            text: primes.recentPrimes.join(", ")
            muted: true
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "startButton"
                text: qsTr("Start")
                enabled: !primes.running
                onClicked: primes.start()
            }

            AppButton {
                objectName: "pauseButton"
                text: primes.paused ? qsTr("Resume") : qsTr("Pause")
                enabled: primes.running
                onClicked: primes.paused ? primes.resume() : primes.pause()
            }

            AppButton {
                objectName: "stopButton"
                text: qsTr("Stop")
                enabled: primes.running
                onClicked: primes.stop()
            }
        }
    }

    Component.onCompleted: primes.start()
}
```

#### `tests/prime_search_test.cpp`

```cpp
// PrimeSearch test
//
// Runs the real thread. Waits with a time limit, never with a fixed sleep that
// the result depends on.

#include "common/core/test_support.hpp"
#include "core/prime_search.hpp"

#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>
#include <vector>

namespace {

using std::chrono::milliseconds;

// Waits until the condition is true, or the time is over. Returns the condition.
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
    TUTORIAL_CHECK(primes::isPrime(2));
    TUTORIAL_CHECK(primes::isPrime(97));
    TUTORIAL_CHECK(!primes::isPrime(1));
    TUTORIAL_CHECK(!primes::isPrime(91));  // 7 * 13

    // The callback runs on the worker thread. A mutex protects the vector that both threads use.
    std::mutex foundMutex;
    std::vector<std::uint64_t> found;
    {
        primes::PrimeSearch search{[&](std::uint64_t prime) {
            std::scoped_lock lock{foundMutex};
            found.push_back(prime);
        }};
        search.start();
        TUTORIAL_CHECK(waitFor([&] { return search.snapshot().primeCount >= 10; }));
        TUTORIAL_CHECK(search.snapshot().running);

        // Paused: the numbers must stop moving.
        search.pause();
        TUTORIAL_CHECK(waitFor([&] { return search.snapshot().paused; }));
        std::this_thread::sleep_for(milliseconds{30});  // let a number that was in flight finish
        const auto frozen = search.snapshot().checked;
        std::this_thread::sleep_for(milliseconds{50});
        TUTORIAL_CHECK(search.snapshot().checked == frozen);

        search.resume();
        TUTORIAL_CHECK(waitFor([&] { return search.snapshot().checked > frozen; }));

        // stop() returns only after the thread has ended.
        search.stop();
        const auto afterStop = search.snapshot();
        TUTORIAL_CHECK(!afterStop.running);
        TUTORIAL_CHECK(afterStop.stopRequested);  // set by the stop_callback
        std::this_thread::sleep_for(milliseconds{30});
        TUTORIAL_CHECK(search.snapshot().checked == afterStop.checked);
    }
    {
        std::scoped_lock lock{foundMutex};
        TUTORIAL_CHECK(found.size() >= 10);
        TUTORIAL_CHECK((std::vector<std::uint64_t>(found.begin(), found.begin() + 5)
                        == std::vector<std::uint64_t>{2, 3, 5, 7, 11}));
    }

    // A stop request must also end a search that is paused.
    {
        primes::PrimeSearch search;
        search.start();
        TUTORIAL_CHECK(waitFor([&] { return search.snapshot().checked > 50; }));
        search.pause();
        const auto begin = std::chrono::steady_clock::now();
        search.stop();
        TUTORIAL_CHECK(std::chrono::steady_clock::now() - begin < std::chrono::seconds{2});
        TUTORIAL_CHECK(!search.snapshot().running);
    }

    // Destroying a running search must not hang.
    {
        primes::PrimeSearch search;
        search.start();
        TUTORIAL_CHECK(waitFor([&] { return search.snapshot().checked > 20; }));
    }

    // It can be started again, from the beginning.
    {
        primes::PrimeSearch search;
        search.start();
        TUTORIAL_CHECK(waitFor([&] { return search.snapshot().primeCount >= 5; }));
        search.stop();
        search.start();
        TUTORIAL_CHECK(waitFor([&] { return search.snapshot().running; }));
        TUTORIAL_CHECK(waitFor([&] { return search.snapshot().primeCount >= 3; }));
    }

    return tutorial::testResult();
}
```

#### `tests/prime_view_model_test.cpp`

```cpp
// PrimeViewModel test
//
// The numbers of the worker reach the view model through the event loop.

#include "backend/prime_view_model.hpp"

#include <QSignalSpy>
#include <QTest>

class PrimeViewModelTest : public QObject {
    Q_OBJECT

private slots:
    void progressArrivesInTheGuiThread()
    {
        PrimeViewModel model;
        QSignalSpy progress{&model, &PrimeViewModel::progressChanged};
        model.start();
        QVERIFY(model.running());
        QTRY_VERIFY_WITH_TIMEOUT(model.primeCount() >= 5, 5000);
        QVERIFY(progress.count() > 0);
        QTRY_VERIFY_WITH_TIMEOUT(model.recentPrimes().size() >= 5, 5000);
        // At most 8 are kept, and they arrive in order.
        const QStringList recent = model.recentPrimes();
        QVERIFY(recent.size() <= 8);
        for (qsizetype i = 1; i < recent.size(); ++i) {
            QVERIFY(recent.at(i).toULongLong() > recent.at(i - 1).toULongLong());
        }
        model.stop();
        QVERIFY(!model.running());
    }

    void pauseAndResume()
    {
        PrimeViewModel model;
        model.start();
        QTRY_VERIFY_WITH_TIMEOUT(model.checked() > 10, 5000);
        model.pause();
        QVERIFY(model.paused());
        model.resume();
        QVERIFY(!model.paused());
        model.stop();
    }

    void deletingWhileRunningIsSafe()
    {
        auto* model = new PrimeViewModel;
        model->start();
        QTRY_VERIFY_WITH_TIMEOUT(model->primeCount() > 0, 5000);
        delete model;
        // Queued calls for the deleted object must be dropped, not delivered.
        QTest::qWait(50);
    }
};

QTEST_GUILESS_MAIN(PrimeViewModelTest)
#include "prime_view_model_test.moc"
```

#### `tests/tst_threads.qml`

```qml
import QtQuick
import QtTest
import Lesson16

TestCase {
    id: testCase

    name: "Threads"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_search_runs_and_stops_with_the_buttons() {
        const window = createTemporaryObject(windowComponent, testCase)
        const count = findChild(window.contentItem, "countLabel")
        const state = findChild(window.contentItem, "stateLabel")
        tryVerify(function () { return count.text.indexOf("Primes found: 0") !== 0 }, 5000)
        compare(state.text, "Searching in a worker thread")

        findChild(window.contentItem, "pauseButton").clicked()
        tryCompare(state, "text", "Paused", 2000)

        findChild(window.contentItem, "stopButton").clicked()
        tryCompare(state, "text", "Stopped", 2000)
        verify(findChild(window.contentItem, "startButton").enabled)
    }
}
```

## Reference

- Headers: `<thread>`, `<stop_token>`, `<mutex>`, `<condition_variable>`, `<atomic>`, `<functional>`, `<QMetaObject>`, `<QTimer>`
- Types: `std::jthread`, `std::stop_token`, `std::stop_callback`, `std::scoped_lock`, `std::condition_variable_any`, `std::atomic`
- Qt modules: Qt Core, Qt Qml, Qt Quick, Qt Test
- C++ standard: C++20 and C++23 (`std::jthread` and stop tokens are C++20)
