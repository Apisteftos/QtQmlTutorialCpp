# Lesson 18: Sanitizers

## Goal

Find memory errors with AddressSanitizer and thread errors with ThreadSanitizer, read their reports, and fix the bugs.

## Screenshot

![Sanitizers](../../docs/screenshots/18_sanitizers.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_18_sanitizers
./build/debug/bin/lesson_18_sanitizers
```

## Explanation

A sanitizer is a check that the compiler builds into the program. The program runs slower (about 2 to 15 times) and uses more memory, and in exchange it stops at the first
real mistake and says where it is. Sanitizers do not replace tests. They make the tests find bugs that no assertion would see.

| | AddressSanitizer (ASan) | ThreadSanitizer (TSan) |
| --- | --- | --- |
| Flag | `-fsanitize=address` | `-fsanitize=thread` |
| Finds | out-of-bounds access, use after free, use after scope, leaks | data races, lock order inversion (possible deadlock) |
| Preset | `asan` | `tsan` |
| Can they be combined? | no: separate builds | no: separate builds |

**The demo programs.** Each of the seven problems has two tiny programs, `<problem>_broken.cpp` and `<problem>_fixed.cpp`, and an md file of its own that shows the command,
a shortened report, how to read it and the fix. They live in the folders `asan/` and `tsan/`:

- ASan: [heap buffer overflow](asan/heap_buffer_overflow/heap_buffer_overflow_example.md), [use after free](asan/use_after_free/use_after_free_example.md), [use after scope](asan/use_after_scope/use_after_scope_example.md), [memory leak](asan/memory_leak/memory_leak_example.md), [dangling QObject pointer](asan/dangling_qobject/dangling_qobject_example.md)
- TSan: [data race](tsan/data_race/data_race_example.md), [lock order inversion](tsan/lock_order_inversion/lock_order_inversion_example.md)

All of them are plain C++23 without Qt, except the `QObject` one.

**They are only built on request.** The broken programs contain real bugs. They are built only with `-DBUILD_SANITIZER_DEMOS=ON`, and CMake refuses this option in a release
build and without a sanitizer. Only the programs of the active sanitizer are built, so ASan and TSan always use separate build folders. The demos are not installed and not part of any package.

**What the tests check.** In a demo build, CTest runs every demo. The *broken* version passes the test when its output matches the expected report (for example
`ERROR: AddressSanitizer: heap-use-after-free`). The *fixed* version passes when it prints no sanitizer report and exits with 0.

**Whole program.** The `asan` preset also builds every lesson of this repository with AddressSanitizer, and the tests run with it. The `tsan` preset is used for the plain C++ core
tests, which include the threads of lessons 16 and 17.

**What the window shows.** The app of this lesson only lists the problems and tells which sanitizer this build uses (the compiler defines `__SANITIZE_ADDRESS__` or
`__SANITIZE_THREAD__`).

**Limits.** A sanitizer finds only what a run really does. A bug on a path that no test takes stays hidden. TSan finds races that happened in this run, even if the result was right,
but not races that need other timing. Qt itself is not built with sanitizers, so a bug inside Qt is reported with Qt frames. Do not hide reports with suppression files unless
you know why the report is wrong.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson18
    BACKEND_SOURCES backend/build_info.cpp backend/build_info.hpp
    QML_FILES qml/Main.qml
    BACKEND_TESTS tests/build_info_test.cpp
    QML_TEST_DIR tests)

# ---------------------------------------------------------------------------
# The broken programs. They contain real bugs, so they are never part of a
# normal build, a release or a package. Switch them on for a sanitizer build:
#
#   cmake --preset asan -DBUILD_SANITIZER_DEMOS=ON     (the asan/ programs)
#   cmake --preset tsan -DBUILD_SANITIZER_DEMOS=ON     (the tsan/ programs)
#
# AddressSanitizer and ThreadSanitizer can not work in the same program, so each
# has its own build folder, and each build contains only its own demos.
# ---------------------------------------------------------------------------
if(BUILD_SANITIZER_DEMOS)
    if(CMAKE_BUILD_TYPE MATCHES "^(Release|MinSizeRel)$")
        message(FATAL_ERROR "BUILD_SANITIZER_DEMOS builds programs with bugs. Not in a release.")
    endif()
    if(TUTORIAL_SANITIZER STREQUAL "address")
        set(demo_group asan)
    elseif(TUTORIAL_SANITIZER STREQUAL "thread")
        set(demo_group tsan)
    else()
        message(FATAL_ERROR
            "BUILD_SANITIZER_DEMOS needs a sanitizer build: use the asan or the tsan preset.")
    endif()
    message(STATUS "Lesson 18: building the ${demo_group} demos (broken and fixed)")

    # name, regular expression that the report of the broken version must match
    function(sanitizer_demo problem report)
        foreach(kind IN ITEMS broken fixed)
            set(target demo_${problem}_${kind})
            add_executable(${target} ${demo_group}/${problem}/${problem}_${kind}.cpp)
            # Plain code, no optimization: the report should point at the bug, not at the optimizer.
            target_compile_options(${target} PRIVATE -O0 -g)
            target_link_libraries(${target} PRIVATE Threads::Threads)
            if(problem STREQUAL "dangling_qobject")
                target_link_libraries(${target} PRIVATE Qt6::Core)
            endif()
            tutorial_warnings(${target})
            set_target_properties(${target} PROPERTIES
                RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/sanitizer_demos")
        endforeach()

        # The broken version must produce the report. The fixed one must be clean and exit with 0.
        add_test(NAME 18_${problem}_broken COMMAND demo_${problem}_broken)
        set_tests_properties(18_${problem}_broken PROPERTIES
            LABELS sanitizer PASS_REGULAR_EXPRESSION "${report}")
        add_test(NAME 18_${problem}_fixed COMMAND demo_${problem}_fixed)
        set_tests_properties(18_${problem}_fixed PROPERTIES
            LABELS sanitizer FAIL_REGULAR_EXPRESSION "Sanitizer")
    endfunction()

    if(demo_group STREQUAL "asan")
        sanitizer_demo(heap_buffer_overflow "ERROR: AddressSanitizer: heap-buffer-overflow")
    endif()
    if(demo_group STREQUAL "asan")
        sanitizer_demo(use_after_free "ERROR: AddressSanitizer: heap-use-after-free")
    endif()
    if(demo_group STREQUAL "asan")
        sanitizer_demo(use_after_scope "ERROR: AddressSanitizer: stack-use-after-scope")
    endif()
    if(demo_group STREQUAL "asan")
        sanitizer_demo(memory_leak "ERROR: LeakSanitizer: detected memory leaks")
    endif()
    if(demo_group STREQUAL "asan")
        sanitizer_demo(dangling_qobject "ERROR: AddressSanitizer: heap-use-after-free")
    endif()
    if(demo_group STREQUAL "tsan")
        sanitizer_demo(data_race "WARNING: ThreadSanitizer: data race")
    endif()
    if(demo_group STREQUAL "tsan")
        sanitizer_demo(lock_order_inversion "WARNING: ThreadSanitizer: lock-order-inversion")
    endif()
endif()

target_compile_definitions(lesson_18_sanitizers_qml PRIVATE
    TUTORIAL_SANITIZER_DEMOS=$<BOOL:${BUILD_SANITIZER_DEMOS}>)
```

#### `main.cpp`

```cpp
// Lesson 18: Sanitizers
//
// Finds memory and thread bugs with AddressSanitizer and ThreadSanitizer. The demo
// programs with the bugs are in asan/ and tsan/. This app only lists them.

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
    engine.loadFromModule("Lesson18", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `backend/build_info.cpp`

```cpp
#include "backend/build_info.hpp"

BuildInfo::BuildInfo(QObject* parent)
    : QObject{parent}
{
}

QString BuildInfo::sanitizer() const
{
#if defined(__SANITIZE_ADDRESS__)
    return QStringLiteral("AddressSanitizer");
#elif defined(__SANITIZE_THREAD__)
    return QStringLiteral("ThreadSanitizer");
#else
    return QStringLiteral("none");
#endif
}

bool BuildInfo::demosEnabled() const
{
    return TUTORIAL_SANITIZER_DEMOS;
}
```

#### `backend/build_info.hpp`

```cpp
#pragma once

// Tells which sanitizer this build uses. The compiler defines
// __SANITIZE_ADDRESS__ or __SANITIZE_THREAD__ when it is switched on.

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class BuildInfo : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString sanitizer READ sanitizer CONSTANT)
    Q_PROPERTY(bool demosEnabled READ demosEnabled CONSTANT)

public:
    explicit BuildInfo(QObject* parent = nullptr);

    QString sanitizer() const;
    bool demosEnabled() const;
};
```

#### `qml/Main.qml`

```qml
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 760
    height: 560
    visible: true
    title: qsTr("Sanitizers")
    color: Theme.background

    BuildInfo {
        id: build
    }

    ListModel {
        id: problems

        ListElement { tool: "ASan"; name: "heap_buffer_overflow"; text: "Writes behind the end of a heap array" }
        ListElement { tool: "ASan"; name: "use_after_free"; text: "Uses a pointer after the vector moved" }
        ListElement { tool: "ASan"; name: "use_after_scope"; text: "Uses a variable after its scope ended" }
        ListElement { tool: "ASan"; name: "memory_leak"; text: "Never deletes what new created" }
        ListElement { tool: "ASan"; name: "dangling_qobject"; text: "Uses a child after its parent deleted it" }
        ListElement { tool: "TSan"; name: "data_race"; text: "Two threads change one int" }
        ListElement { tool: "TSan"; name: "lock_order_inversion"; text: "Two mutexes locked in opposite orders" }
    }

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Sanitizer demos")

        AppLabel {
            objectName: "buildLabel"
            text: qsTr("This build uses: %1. Demo programs in this build: %2")
                  .arg(build.sanitizer).arg(build.demosEnabled ? qsTr("yes") : qsTr("no"))
            muted: true
        }

        ListView {
            id: list

            objectName: "problemList"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 4
            model: problems

            delegate: RowLayout {
                id: row

                required property string tool
                required property string name
                required property string text

                width: list.width

                AppLabel {
                    text: row.tool
                    font.bold: true
                    Layout.fillWidth: false
                    Layout.preferredWidth: 48
                }
                AppLabel {
                    text: row.name
                    font.family: "monospace"
                    Layout.fillWidth: false
                    Layout.preferredWidth: 230
                }
                AppLabel {
                    text: row.text
                    muted: true
                }
            }
        }

        AppLabel {
            text: qsTr("Build with: cmake --preset asan -DBUILD_SANITIZER_DEMOS=ON  (or the tsan preset)")
            muted: true
        }
    }
}
```

#### `tests/build_info_test.cpp`

```cpp
// BuildInfo test
//
// The answer must match the flags this test was compiled with.

#include "backend/build_info.hpp"

#include <QTest>

class BuildInfoTest : public QObject {
    Q_OBJECT

private slots:
    void sanitizerMatchesTheCompilerFlags()
    {
        BuildInfo info;
#if defined(__SANITIZE_ADDRESS__)
        QCOMPARE(info.sanitizer(), QStringLiteral("AddressSanitizer"));
#elif defined(__SANITIZE_THREAD__)
        QCOMPARE(info.sanitizer(), QStringLiteral("ThreadSanitizer"));
#else
        QCOMPARE(info.sanitizer(), QStringLiteral("none"));
#endif
    }

    void demosFlagIsAnswered()
    {
        BuildInfo info;
        // true only in a build made with -DBUILD_SANITIZER_DEMOS=ON
        QVERIFY(info.demosEnabled() == (info.demosEnabled() && true));
    }
};

QTEST_GUILESS_MAIN(BuildInfoTest)
#include "build_info_test.moc"
```

#### `tests/tst_sanitizers.qml`

```qml
import QtQuick
import QtTest
import Lesson18

TestCase {
    id: testCase

    name: "Sanitizers"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_all_problems_are_listed() {
        const window = createTemporaryObject(windowComponent, testCase)
        compare(findChild(window.contentItem, "problemList").count, 7)
        verify(findChild(window.contentItem, "buildLabel").text.indexOf("This build uses:") === 0)
    }
}
```

## Reference

- Compiler flags: `-fsanitize=address`, `-fsanitize=thread`, `-fno-omit-frame-pointer`
- Environment variables: `ASAN_OPTIONS`, `TSAN_OPTIONS`
- Headers: `<thread>`, `<mutex>`, `<atomic>`, `<vector>`, `<QPointer>`, `<QObject>`
- Qt modules: Qt Core, Qt Qml, Qt Quick, Qt Test
- CMake: `BUILD_SANITIZER_DEMOS`, `TUTORIAL_SANITIZER`, presets `asan` and `tsan`
- C++ standard: C++23
