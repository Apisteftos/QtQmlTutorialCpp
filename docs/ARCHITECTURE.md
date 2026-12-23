# Architecture

## Layers

Every lesson with logic has up to three layers. Dependencies go in one direction only.

```mermaid
flowchart LR
    qml["qml/<br/>presentation only"] --> backend["backend/<br/>QObject view models"]
    backend --> core["core/<br/>plain C++23, no Qt"]
```

- **core** is plain C++23. It never includes a Qt header. It can be tested with an ordinary
  program, and it can be reused without Qt.
- **backend** has `QObject` classes that wrap core objects and expose them to QML. They are
  registered with `QML_ELEMENT` and `qt_add_qml_module`. Context properties are not used.
- **qml** holds presentation only: layout, colors, animations and the wiring of user input
  to view model calls.

A lesson with no logic has only the `qml` layer.

## Repository dependencies

```mermaid
flowchart TD
    lessons["lessons/NN_topic"] --> ui["common/ui<br/>QML module Tutorial.Ui"]
    lessons --> corelib["common/core<br/>ring buffer, worker, stats"]
    ui --> qt["Qt Quick, Qt Quick Controls"]
    corelib --> std["C++ standard library"]
```

Lessons do not depend on each other. Anything shared moves to `common/`.

## MVVM and MVC

Lessons that have a backend use **MVVM**: the view (QML) binds to the properties of a view
model and calls its methods. The view model never refers to a QML item. Lesson 11 builds
the same task list as MVC and as MVVM and compares them.

## Threads

Worker threads run plain C++ code from `core` and never touch QML objects or `QObject`
properties of the GUI thread. Their results reach the UI thread through queued calls
(`QMetaObject::invokeMethod` with `Qt::QueuedConnection`). Workers use `std::jthread` and
`std::stop_token`, and every thread stops when the window closes.

Lessons 19 and 20 are soft real time on desktop Linux. The UI is drawn at a fixed frame
rate and a producer thread fills a bounded buffer, but the operating system gives no hard
timing guarantee. A delayed frame or a dropped sample is possible, and the lessons measure
and show it.

## Build

```mermaid
flowchart LR
    root["CMakeLists.txt<br/>finds Qt 6.8.3 once"] --> fn["cmake/TutorialLesson.cmake<br/>tutorial_lesson()"]
    root --> common["common/"]
    root --> lessons["lessons/*/CMakeLists.txt"]
    fn --> targets["app, QML module,<br/>core library, tests"]
    lessons --> fn
```

`tutorial_lesson` creates, for a lesson folder `NN_topic`: the program `lesson_NN_topic`, the
QML module `lesson_NN_topic_qml`, the optional library `lesson_NN_topic_core`, and the tests.
