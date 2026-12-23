# Lesson 01: First window

## Goal

Start a Qt Quick application and show one window described in QML. You learn what
`main()` has to do, where the QML lives, and how a button changes what the window shows.

## Screenshot

![First window](../../docs/screenshots/01_first_window.png)

## How to run

From the repository root, with `CMAKE_PREFIX_PATH` pointing to your Qt 6.8.3:

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_01_first_window
./build/debug/bin/lesson_01_first_window
```

## Explanation

**Two parts.** A Qt Quick program has a C++ part and a QML part. The C++ part,
`main.cpp`, is the same in nearly every lesson: create a `QGuiApplication`, create a
`QQmlApplicationEngine`, tell the engine which QML type to load, and start the event
loop with `app.exec()`.

**Loading by module.** `engine.loadFromModule("Lesson01", "Main")` loads the QML type
`Main` from the module `Lesson01`. `CMakeLists.txt` creates that module with
`qt_add_qml_module` (the repository function `tutorial_lesson` calls it for you), so the
QML files are compiled into the program. There are no paths to files on disk.

**Failing loudly.** If the QML has an error, the engine emits `objectCreationFailed`.
The lambda prints a message and ends the program with exit code 1, so a broken lesson
never looks like a window that just did not appear.

**The window.** `Main.qml` is a tree of objects. The root is a `Window`. Its properties
(`width`, `height`, `title`, `color`) are set with `name: value`. `visible: true`
shows it.

**Properties and ids.** `property int clicks: 0` adds a new property to the window.
`id: root` gives the window a name that other items in the same file can use.

**Signals and handlers.** `AppButton` emits `clicked` when the user presses it.
`onClicked: root.clicks += 1` is the handler. The text `qsTr("Clicks: %1").arg(root.clicks)`
is a binding: it is calculated again whenever `root.clicks` changes, so the label updates
without any extra code.

**Shared components.** `Card`, `AppLabel`, `AppButton` and `Theme` come from the module
`Tutorial.Ui` in `common/ui`. Every lesson uses them, so the lessons look alike and the
lesson code stays short.

**The test.** `tests/tst_first_window.qml` runs with Qt Quick Test. It creates the
window, checks the title and calls the button's `clicked` signal twice.
`objectName` makes an item findable from the test.

**The app helper.** `tutorial::installAutomation` reads two environment variables:
`TUTORIAL_QUIT_AFTER_MS` closes the app after a delay, and `TUTORIAL_SCREENSHOT` saves
the window to a PNG file. The scripts in `scripts/` use them to start every lesson without
a person at the keyboard. They are not needed for a normal run.


## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson01
    QML_FILES qml/Main.qml
    QML_TEST_DIR tests)
```

#### `main.cpp`

```cpp
// Lesson 01: First window
//
// Starts a Qt Quick application and shows one window written in QML.
// main() only creates the application and the QML engine. Everything the
// user sees is defined in qml/Main.qml.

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
    engine.loadFromModule("Lesson01", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `qml/Main.qml`

```qml
import QtQuick
import Tutorial.Ui

Window {
    id: root

    property int clicks: 0

    width: 520
    height: 320
    visible: true
    title: qsTr("First window")
    color: Theme.background

    Card {
        anchors.centerIn: parent
        width: 400
        title: qsTr("Hello, Qt Quick")

        AppLabel {
            text: qsTr("This window is described in QML. The button below counts your clicks.")
            muted: true
        }

        AppLabel {
            objectName: "counterLabel"
            text: qsTr("Clicks: %1").arg(root.clicks)
        }

        AppButton {
            objectName: "clickButton"
            text: qsTr("Click me")
            onClicked: root.clicks += 1
        }
    }
}
```

#### `tests/tst_first_window.qml`

```qml
import QtQuick
import QtTest
import Lesson01

TestCase {
    id: testCase

    name: "FirstWindow"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_window_is_visible_with_title() {
        const window = createTemporaryObject(windowComponent, testCase)
        verify(window !== null)
        compare(window.title, "First window")
        compare(window.visible, true)
    }

    function test_button_counts_clicks() {
        const window = createTemporaryObject(windowComponent, testCase)
        const button = findChild(window.contentItem, "clickButton")
        const label = findChild(window.contentItem, "counterLabel")
        compare(label.text, "Clicks: 0")

        button.clicked()
        button.clicked()
        compare(window.clicks, 2)
        compare(label.text, "Clicks: 2")
    }
}
```

## Reference

- Headers: `<QGuiApplication>`, `<QQmlApplicationEngine>`, `<print>`
- Qt modules: Qt Core, Qt Gui, Qt Qml, Qt Quick, Qt Quick Controls (Basic style), Qt Quick Test
- QML imports: `QtQuick`, `Tutorial.Ui` (this repository)
- CMake: `qt_add_qml_module`, `qt_add_executable`, `tutorial_lesson`
- C++ standard: C++23 (`std::println`)
