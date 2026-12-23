# Lesson 17: Async tasks

## Goal

Move long work off the GUI thread with Qt Concurrent and `std::async`, show progress and cancel it.

## Screenshot

![Async tasks](../../docs/screenshots/17_async_tasks.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_17_async_tasks
./build/debug/bin/lesson_17_async_tasks
```

## Explanation

Some work takes long: reading a big file, counting, converting. If the GUI thread does it, the window freezes. Asynchronous tasks move the work to other threads
and give the result back.

**Qt Concurrent.** The module `QtConcurrent` runs functions on the global `QThreadPool` and returns a `QFuture`, a handle for a result that does not exist yet.
It knows three tools that matter here:

- `QtConcurrent::run(function)` runs one function in the pool.
- `QtConcurrent::mapped(sequence, function)` runs a function for every element and collects the results.
- `QtConcurrent::mappedReduced(sequence, mapFunction, reduceFunction)` does the same and combines the results one by one into a single value. Qt calls the reduce
  function for one result at a time, so the sum needs no lock.

The view model cuts the numbers into chunks (`primecount::splitRange`), counts each chunk in a pool thread (`primecount::countPrimes`) and adds the counts.
The functions in `core` have no shared state, which is what makes them safe to call from many threads.

**QFutureWatcher.** A `QFutureWatcher` turns what happens to a future into signals: `progressValueChanged` and `finished`. They are delivered in the thread of the
watcher (the GUI thread), so the slots can touch the view model and QML without a mutex and without handwritten queued calls.

**Cancel.** `future.cancel()` tells Qt not to start the chunks that have not started yet. Chunks that run are not interrupted: they finish. This is why the work is cut into
chunks: the smaller the chunk, the sooner a cancel takes effect. A single long function can not be stopped this way. For that, use a stop token (lesson 16).

**A pool of one.** With "All cores" off, the same code runs in a `QThreadPool` that has one thread, so you can compare the time. The speedup is below the number of
cores because of the thread start, the reduce step and other programs.

**`std::async`.** `core/prime_count.hpp` has the same work with `std::async(std::launch::async, ...)` and `std::future`. It is plain C++ and needs no Qt. The differences:

| | `std::async` | Qt Concurrent |
| --- | --- | --- |
| Progress | no | `progressValue()` and signals |
| Cancel | no | `cancel()` |
| Result in the GUI thread | `get()` blocks, so never call it there | signals of `QFutureWatcher` |
| Thread pool | none (one thread per call) | shared pool, limited number of threads |
| Needs Qt | no | yes |
| Surprise | the destructor of the future waits for the task | `waitForFinished()` is needed before the data is gone |

Use plain C++ in `core` when the logic has to stay free of Qt, and Qt Concurrent in `backend` when the result goes to the screen.

**Shutdown.** The destructor of the view model cancels and waits, so no task outlives the objects it uses.

**Test.** A core test checks known prime counts, the chunks and the `std::async` version. The Qt Test program checks the result (78498 primes below one million),
the single thread, the progress signals, the cancel, a second start while busy, and deletion while tasks run. Timing was not measured by a test: the speed difference
shows in the window only.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson17
    CORE_SOURCES core/prime_count.cpp core/prime_count.hpp
    BACKEND_SOURCES backend/count_view_model.cpp backend/count_view_model.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/prime_count_test.cpp
    BACKEND_TESTS tests/count_view_model_test.cpp
    LINK_LIBRARIES Qt6::Concurrent
    QML_TEST_DIR tests)
```

#### `main.cpp`

```cpp
// Lesson 17: Async tasks
//
// Runs long work on a thread pool with Qt Concurrent, shows progress, allows cancel,
// and compares it with std::async.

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
    engine.loadFromModule("Lesson17", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `backend/count_view_model.cpp`

```cpp
#include "backend/count_view_model.hpp"

#include "core/prime_count.hpp"

#include <QtConcurrent>

namespace {
constexpr std::uint64_t chunkSize = 50'000;
}

CountViewModel::CountViewModel(QObject* parent)
    : QObject{parent}
{
    m_singleThread.setMaxThreadCount(1);
    connect(&m_watcher, &QFutureWatcherBase::progressValueChanged, this, &CountViewModel::progressChanged);
    connect(&m_watcher, &QFutureWatcherBase::finished, this, &CountViewModel::onFinished);
}

CountViewModel::~CountViewModel()
{
    // The tasks use nothing of this object, but the pool and the future must not
    // be destroyed while tasks are queued. Cancel the rest and wait for the running ones.
    m_watcher.cancel();
    m_watcher.waitForFinished();
}

bool CountViewModel::busy() const
{
    return m_watcher.isRunning();
}

double CountViewModel::progress() const
{
    const int maximum = m_watcher.progressMaximum();
    return maximum > 0 ? static_cast<double>(m_watcher.progressValue()) / maximum : 0.0;
}

qulonglong CountViewModel::result() const
{
    return m_result;
}

int CountViewModel::elapsedMs() const
{
    return m_elapsedMs;
}

bool CountViewModel::canceled() const
{
    return m_canceled;
}

int CountViewModel::threadCount() const
{
    return QThreadPool::globalInstance()->maxThreadCount();
}

void CountViewModel::start(qulonglong limit, bool allCores)
{
    if (busy()) {
        return;
    }
    const auto ranges = primecount::splitRange(limit, chunkSize);
    const QList<primecount::Range> chunks{ranges.begin(), ranges.end()};

    m_canceled = false;
    m_timer.start();

    // "mapped": call the first function for every chunk, on pool threads.
    // "reduced": add the partial results one by one. Qt calls the second function
    // for one result at a time, so the sum needs no lock.
    QThreadPool* pool = allCores ? QThreadPool::globalInstance() : &m_singleThread;
    QFuture<quint64> future = QtConcurrent::mappedReduced<quint64>(
        pool, chunks,
        [](const primecount::Range& range) -> quint64 { return primecount::countPrimes(range); },
        [](quint64& sum, quint64 part) { sum += part; });

    m_watcher.setFuture(future);
    emit busyChanged();
    emit progressChanged();
}

void CountViewModel::cancel()
{
    if (busy()) {
        // Chunks that have not started will not start. Running chunks end normally.
        m_watcher.cancel();
    }
}

void CountViewModel::onFinished()
{
    m_elapsedMs = static_cast<int>(m_timer.elapsed());
    m_canceled = m_watcher.isCanceled();
    if (!m_canceled) {
        m_result = m_watcher.result();
    }
    emit busyChanged();
    emit progressChanged();
    emit finished();
}
```

#### `backend/count_view_model.hpp`

```cpp
#pragma once

// Counts primes with Qt Concurrent. The work is cut into chunks and spread
// over a thread pool. QFutureWatcher reports progress and the end as signals
// in the GUI thread, so no mutex and no queued call is written by hand.

#include <QElapsedTimer>
#include <QFuture>
#include <QFutureWatcher>
#include <QObject>
#include <QThreadPool>
#include <QtQml/qqmlregistration.h>

class CountViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(qulonglong result READ result NOTIFY finished)
    Q_PROPERTY(int elapsedMs READ elapsedMs NOTIFY finished)
    Q_PROPERTY(bool canceled READ canceled NOTIFY finished)
    Q_PROPERTY(int threadCount READ threadCount CONSTANT)

public:
    explicit CountViewModel(QObject* parent = nullptr);
    ~CountViewModel() override;

    bool busy() const;
    double progress() const;
    qulonglong result() const;
    int elapsedMs() const;
    bool canceled() const;
    int threadCount() const;

    // Counts the primes below limit. With allCores false, one thread does everything.
    // Does nothing while a count is running.
    Q_INVOKABLE void start(qulonglong limit, bool allCores);
    Q_INVOKABLE void cancel();

signals:
    void busyChanged();
    void progressChanged();
    void finished();

private:
    void onFinished();

    QThreadPool m_singleThread;
    QFutureWatcher<quint64> m_watcher;
    QElapsedTimer m_timer;
    qulonglong m_result = 0;
    int m_elapsedMs = 0;
    bool m_canceled = false;
};
```

#### `core/prime_count.cpp`

```cpp
#include "core/prime_count.hpp"

#include <algorithm>

namespace primecount {

namespace {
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
}  // namespace

std::vector<Range> splitRange(std::uint64_t limit, std::uint64_t chunkSize)
{
    std::vector<Range> result;
    if (chunkSize == 0) {
        return result;
    }
    for (std::uint64_t begin = 0; begin < limit; begin += chunkSize) {
        result.push_back({begin, std::min(begin + chunkSize, limit)});
    }
    return result;
}

std::uint64_t countPrimes(Range range)
{
    std::uint64_t count = 0;
    for (std::uint64_t n = range.begin; n < range.end; ++n) {
        count += isPrime(n) ? 1 : 0;
    }
    return count;
}

std::future<std::uint64_t> countPrimesAsync(Range range)
{
    // launch::async starts a thread at once. Without it, the system may run
    // the function later, only when get() is called.
    return std::async(std::launch::async, [range] { return countPrimes(range); });
}

}  // namespace primecount
```

#### `core/prime_count.hpp`

```cpp
#pragma once

// Counting primes in a range. Plain C++23, no Qt. The functions only read their
// arguments and have no shared state, so any number of threads can call them at
// the same time.

#include <cstdint>
#include <future>
#include <vector>

namespace primecount {

struct Range {
    std::uint64_t begin = 0;  // included
    std::uint64_t end = 0;    // not included
};

// Cuts [0, limit) into pieces of at most chunkSize numbers.
std::vector<Range> splitRange(std::uint64_t limit, std::uint64_t chunkSize);

std::uint64_t countPrimes(Range range);

// The same work with std::async. The future gives the result with get(). It
// can not report progress and it can not be canceled.
std::future<std::uint64_t> countPrimesAsync(Range range);

}  // namespace primecount
```

#### `qml/Main.qml`

```qml
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    id: root

    readonly property var limits: [1000000, 3000000, 10000000]

    width: 600
    height: 460
    visible: true
    title: qsTr("Async tasks")
    color: Theme.background

    CountViewModel {
        id: counter
    }

    Card {
        anchors.centerIn: parent
        width: 500
        title: qsTr("Count the primes")

        RowLayout {
            spacing: Theme.spacing

            AppLabel {
                text: qsTr("Numbers below")
            }

            ComboBox {
                id: limitBox

                objectName: "limitBox"
                model: root.limits
                currentIndex: 1
                enabled: !counter.busy
            }

            CheckBox {
                id: coresBox

                objectName: "coresBox"
                text: qsTr("All %1 cores").arg(counter.threadCount)
                checked: true
                enabled: !counter.busy
            }
        }

        ProgressBar {
            objectName: "progressBar"
            Layout.fillWidth: true
            value: counter.progress
        }

        AppLabel {
            objectName: "resultLabel"
            text: counter.busy ? qsTr("Counting ...")
                               : counter.canceled ? qsTr("Canceled")
                                                  : qsTr("%1 primes in %2 ms").arg(counter.result).arg(counter.elapsedMs)
            font.bold: true
        }

        AppLabel {
            text: qsTr("The window stays responsive while the numbers are counted.")
            muted: true
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "startButton"
                text: qsTr("Count")
                enabled: !counter.busy
                onClicked: counter.start(root.limits[limitBox.currentIndex], coresBox.checked)
            }

            AppButton {
                objectName: "cancelButton"
                text: qsTr("Cancel")
                enabled: counter.busy
                onClicked: counter.cancel()
            }
        }
    }

    Component.onCompleted: counter.start(root.limits[limitBox.currentIndex], coresBox.checked)
}
```

#### `tests/count_view_model_test.cpp`

```cpp
// CountViewModel test
//
// Counts with Qt Concurrent and checks the result, the progress, the
// cancel and the end of the program while a task runs.

#include "backend/count_view_model.hpp"

#include <QSignalSpy>
#include <QTest>

class CountViewModelTest : public QObject {
    Q_OBJECT

private slots:
    void countsWithAllCores()
    {
        CountViewModel model;
        QSignalSpy finished{&model, &CountViewModel::finished};
        model.start(1'000'000, true);
        QVERIFY(model.busy());
        QVERIFY(finished.wait(20000));
        QVERIFY(!model.busy());
        QCOMPARE(model.result(), qulonglong{78498});  // known value: primes below one million
        QVERIFY(!model.canceled());
        QCOMPARE(model.progress(), 1.0);
    }

    void oneThreadGivesTheSameResult()
    {
        CountViewModel model;
        QSignalSpy finished{&model, &CountViewModel::finished};
        model.start(300'000, false);
        QVERIFY(finished.wait(20000));
        QCOMPARE(model.result(), qulonglong{25997});
    }

    void progressIsReported()
    {
        CountViewModel model;
        QSignalSpy progress{&model, &CountViewModel::progressChanged};
        QSignalSpy finished{&model, &CountViewModel::finished};
        model.start(2'000'000, false);
        QVERIFY(finished.wait(30000));
        QVERIFY(progress.count() > 2);
    }

    void cancelEndsEarly()
    {
        CountViewModel model;
        QSignalSpy finished{&model, &CountViewModel::finished};
        model.start(400'000'000, false);  // far too much for one thread
        QTest::qWait(30);
        model.cancel();
        QVERIFY(finished.wait(20000));
        QVERIFY(model.canceled());
        QVERIFY(model.progress() < 1.0);
        QVERIFY(!model.busy());
    }

    void secondStartWhileBusyIsIgnored()
    {
        CountViewModel model;
        QSignalSpy finished{&model, &CountViewModel::finished};
        model.start(1'000'000, true);
        model.start(5, true);
        QVERIFY(finished.wait(20000));
        QCOMPARE(finished.count(), 1);
        QCOMPARE(model.result(), qulonglong{78498});
    }

    void deletingWhileBusyIsSafe()
    {
        auto* model = new CountViewModel;
        model->start(400'000'000, true);
        QTest::qWait(30);
        delete model;
    }
};

QTEST_GUILESS_MAIN(CountViewModelTest)
#include "count_view_model_test.moc"
```

#### `tests/prime_count_test.cpp`

```cpp
// Prime count test
//
// Checks the pure functions and the std::async version.

#include "common/core/test_support.hpp"
#include "core/prime_count.hpp"

#include <future>
#include <numeric>

int main()
{
    // Known values: there are 25 primes below 100 and 1229 below 10000.
    TUTORIAL_CHECK(primecount::countPrimes({0, 100}) == 25);
    TUTORIAL_CHECK(primecount::countPrimes({0, 10000}) == 1229);
    TUTORIAL_CHECK(primecount::countPrimes({50, 50}) == 0);

    // The chunks cover the range without a gap and without overlap.
    const auto chunks = primecount::splitRange(10001, 3000);
    TUTORIAL_CHECK(chunks.size() == 4);
    TUTORIAL_CHECK(chunks.front().begin == 0);
    TUTORIAL_CHECK(chunks.back().end == 10001);
    for (std::size_t i = 1; i < chunks.size(); ++i) {
        TUTORIAL_CHECK(chunks[i].begin == chunks[i - 1].end);
    }
    TUTORIAL_CHECK(primecount::splitRange(10, 0).empty());
    TUTORIAL_CHECK(primecount::splitRange(0, 10).empty());

    // The sum of the chunks equals the whole.
    const std::uint64_t sum = std::accumulate(chunks.begin(), chunks.end(), std::uint64_t{0},
                                              [](std::uint64_t total, primecount::Range range) {
                                                  return total + primecount::countPrimes(range);
                                              });
    TUTORIAL_CHECK(sum == primecount::countPrimes({0, 10001}));

    // The same chunks with std::async, one future per chunk.
    std::vector<std::future<std::uint64_t>> futures;
    for (const primecount::Range range : chunks) {
        futures.push_back(primecount::countPrimesAsync(range));
    }
    std::uint64_t asyncSum = 0;
    for (auto& future : futures) {
        asyncSum += future.get();
    }
    TUTORIAL_CHECK(asyncSum == sum);

    return tutorial::testResult();
}
```

#### `tests/tst_async.qml`

```qml
import QtQuick
import QtTest
import Lesson17

TestCase {
    id: testCase

    name: "AsyncTasks"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_result_is_shown_when_the_count_ends() {
        const window = createTemporaryObject(windowComponent, testCase)
        const label = findChild(window.contentItem, "resultLabel")
        // The window starts a count of three million numbers at once.
        tryVerify(function () { return label.text.indexOf("216816 primes in") === 0 }, 30000)
        verify(findChild(window.contentItem, "startButton").enabled)
        compare(findChild(window.contentItem, "progressBar").value, 1)
    }

    function test_cancel() {
        const window = createTemporaryObject(windowComponent, testCase)
        const label = findChild(window.contentItem, "resultLabel")
        tryVerify(function () { return findChild(window.contentItem, "startButton").enabled }, 30000)

        // One thread and ten million numbers take long enough to cancel.
        findChild(window.contentItem, "coresBox").checked = false
        findChild(window.contentItem, "limitBox").currentIndex = 2
        findChild(window.contentItem, "startButton").clicked()
        tryVerify(function () { return findChild(window.contentItem, "cancelButton").enabled }, 2000)
        findChild(window.contentItem, "cancelButton").clicked()
        tryCompare(label, "text", "Canceled", 20000)
    }
}
```

## Reference

- Headers: `<QtConcurrent>`, `<QFuture>`, `<QFutureWatcher>`, `<QThreadPool>`, `<future>`
- Types: `QtConcurrent::mappedReduced`, `QFutureWatcher`, `QThreadPool`, `std::async`, `std::future`
- Qt modules: Qt Core, Qt Concurrent, Qt Qml, Qt Quick, Qt Test
- C++ standard: C++23
