# Lesson 02: Properties and bindings

## Goal

Learn how properties and bindings work, and why an assignment can remove a binding.

## Screenshot

![Properties and bindings](../../docs/screenshots/02_properties_and_bindings.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_02_properties_and_bindings
./build/debug/bin/lesson_02_properties_and_bindings
```

## Explanation

**Properties.** A QML object has properties such as `width` or `color`. You can add your own:
`property real side: 120`. The type comes first (`int`, `real`, `bool`, `string`, `color`,
`var`, or the name of an object type). `readonly property real area` can only get its value
from its own definition.

**Bindings.** When the right side of a property is an expression, QML builds a *binding*.
`width: root.side` is evaluated again every time `root.side` changes. Nobody calls
a function. Chains work too: the slider changes `side`, `side` changes `area`, `area` changes
the label.

**Assignment breaks a binding.** In a handler, `areaLabel.text = qsTr("Frozen")` is a plain
assignment. It replaces the binding, so the label no longer follows `side`. The button shows this.
`Qt.binding(function () { ... })` creates a binding in imperative code and puts it back.
Prefer declarative bindings. Assign in handlers only for state that comes from the user.

**Two-way data.** `Slider` is bound to `value: root.side`. When the user drags it, the
control sets its own `value`. `onMoved` copies it to `root.side`, which keeps the model
(`side`) as the single source of truth, and the slider is updated back through its binding.

**Conditions.** `color: root.side > 160 ? Theme.warning : Theme.primary` shows that
bindings can contain any JavaScript expression.

**Test.** The test changes `side` and checks the square, the label and the area. It also
checks that the frozen label stays frozen and follows again after `Qt.binding`.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson02
    QML_FILES qml/Main.qml
    QML_TEST_DIR tests)
```

#### `main.cpp`

```cpp
// Lesson 02: Properties and bindings
//
// Shows how QML properties and bindings keep the interface up to date without
// update code, and how a plain assignment breaks a binding.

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
    engine.loadFromModule("Lesson02", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `qml/Main.qml`

```qml
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    id: root

    // A property that other items can change and bind to.
    property real side: 120
    // Calculated from other properties. It cannot be assigned from outside.
    readonly property real area: side * side
    property bool frozen: false

    width: 520
    height: 560
    visible: true
    title: qsTr("Properties and bindings")
    color: Theme.background

    Card {
        anchors.centerIn: parent
        width: 440
        title: qsTr("A square")

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 200

            Rectangle {
                objectName: "square"
                width: root.side
                height: root.side
                color: root.side > 160 ? Theme.warning : Theme.primary
            }
        }

        Slider {
            objectName: "slider"
            Layout.fillWidth: true
            from: 40
            to: 200
            value: root.side
            onMoved: root.side = value
        }

        AppLabel {
            id: areaLabel

            objectName: "areaLabel"
            text: qsTr("Side %1, area %2").arg(root.side.toFixed(0)).arg(root.area.toFixed(0))
        }

        AppLabel {
            objectName: "frozenNote"
            muted: true
            text: root.frozen ? qsTr("The label above is frozen: its binding was replaced by a fixed text.")
                              : qsTr("The label above follows the slider through a binding.")
        }

        AppButton {
            objectName: "freezeButton"
            text: root.frozen ? qsTr("Restore binding") : qsTr("Freeze label")
            onClicked: {
                if (root.frozen) {
                    // Qt.binding() puts a binding back.
                    areaLabel.text = Qt.binding(function () {
                        return qsTr("Side %1, area %2").arg(root.side.toFixed(0)).arg(root.area.toFixed(0))
                    })
                } else {
                    // A plain assignment removes the binding.
                    areaLabel.text = qsTr("Frozen")
                }
                root.frozen = !root.frozen
            }
        }
    }
}
```

#### `tests/tst_properties.qml`

```qml
import QtQuick
import QtTest
import Lesson02

TestCase {
    id: testCase

    name: "PropertiesAndBindings"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_square_follows_side() {
        const window = createTemporaryObject(windowComponent, testCase)
        const square = findChild(window.contentItem, "square")
        const label = findChild(window.contentItem, "areaLabel")
        window.side = 100
        compare(square.width, 100)
        compare(square.height, 100)
        compare(label.text, "Side 100, area 10000")
        window.side = 180
        compare(window.area, 32400)
    }

    function test_assignment_breaks_and_qt_binding_restores() {
        const window = createTemporaryObject(windowComponent, testCase)
        const label = findChild(window.contentItem, "areaLabel")
        const button = findChild(window.contentItem, "freezeButton")

        button.clicked()
        compare(label.text, "Frozen")
        window.side = 50
        compare(label.text, "Frozen")

        button.clicked()
        compare(label.text, "Side 50, area 2500")
        window.side = 60
        compare(label.text, "Side 60, area 3600")
    }
}
```

## Reference

- QML types: `Window`, `Rectangle`, `Item`, `Slider` (Qt Quick Controls, Basic style), `ColumnLayout`
- QML features: `property`, `readonly property`, `id`, `Qt.binding`, `onMoved`
- Qt modules: Qt Quick, Qt Quick Controls, Qt Quick Layouts
- C++ standard: C++23 (only `main.cpp`)
