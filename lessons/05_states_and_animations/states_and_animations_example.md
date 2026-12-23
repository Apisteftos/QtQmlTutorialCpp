# Lesson 05: States and animations

## Goal

Describe the states of an item, animate between them with transitions, and animate one property with a behavior.

## Screenshot

![States and animations](../../docs/screenshots/05_states_and_animations.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_05_states_and_animations
./build/debug/bin/lesson_05_states_and_animations
```

## Explanation

**States.** A `State` is a named set of property changes. `PropertyChanges` lists the
properties and their values in that state. With `when: root.expanded` the item switches to the state
by itself whenever the condition is true. The default state has the empty name `""` and holds the
values written in the item.

**Transitions.** Without a transition, a state change jumps. A `Transition` lists animations that run
while the state changes. Here `NumberAnimation` moves `width` and `height`, and `ColorAnimation` fades
the color. A transition without `from` and `to` applies to every change, in both directions.

**Behaviors.** `Behavior on opacity` is simpler: whenever `opacity` is set, from any code, it moves
there with the animation. Use a behavior for one property that should always animate. Use states and
transitions when several properties change together.

**Animation values are real values.** During the animation, `panel.width` really has the values in
between. That is why bindings that depend on it update too, and why the test can see the width on its
way.

**Test.** The test checks the state name, then checks that the width is still smaller than the end
value directly after the change, and finally waits for the end value with `tryCompare`.

**Cost.** Animations need frames. Keep them short, animate `x`, `y`, `width`, `height`, `opacity` and
`scale`, and avoid animations that make the layout recalculate many items on every frame.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson05
    QML_FILES qml/Main.qml
    QML_TEST_DIR tests)
```

#### `main.cpp`

```cpp
// Lesson 05: States and animations
//
// Changes an item between named states, animates the change with a transition
// and animates a single property with a behavior.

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
    engine.loadFromModule("Lesson05", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `qml/Main.qml`

```qml
import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Window {
    id: root

    property bool expanded: false

    width: 560
    height: 420
    visible: true
    title: qsTr("States and animations")
    color: Theme.background

    Card {
        anchors.centerIn: parent
        width: 460
        title: qsTr("Panel")

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 190

            Rectangle {
                id: panel

                objectName: "panel"
                radius: Theme.radius
                width: 120
                height: 60
                color: Theme.primary
                // A Behavior animates every change of this property, whatever the cause.
                Behavior on opacity {
                    NumberAnimation { duration: 200 }
                }

                AppLabel {
                    anchors.centerIn: parent
                    text: root.expanded ? qsTr("Expanded") : qsTr("Collapsed")
                    color: Theme.primaryText
                }

                // The panel is always in one of these states.
                states: [
                    State {
                        name: "expanded"
                        when: root.expanded
                        PropertyChanges {
                            panel.width: 400
                            panel.height: 180
                            panel.color: Theme.primaryPressed
                        }
                    }
                ]

                // A Transition describes how to get from one state to the other.
                transitions: Transition {
                    NumberAnimation { properties: "width,height"; duration: 250; easing.type: Easing.InOutQuad }
                    ColorAnimation { duration: 250 }
                }
            }
        }

        AppLabel {
            objectName: "stateLabel"
            text: qsTr("State: %1").arg(panel.state === "" ? qsTr("default") : panel.state)
            muted: true
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "toggleButton"
                text: root.expanded ? qsTr("Collapse") : qsTr("Expand")
                onClicked: root.expanded = !root.expanded
            }

            AppButton {
                objectName: "fadeButton"
                text: qsTr("Fade")
                onClicked: panel.opacity = panel.opacity > 0.5 ? 0.3 : 1.0
            }
        }
    }
}
```

#### `tests/tst_states.qml`

```qml
import QtQuick
import QtTest
import Lesson05

TestCase {
    id: testCase

    name: "StatesAndAnimations"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_state_follows_the_condition() {
        const window = createTemporaryObject(windowComponent, testCase)
        const panel = findChild(window.contentItem, "panel")
        compare(panel.state, "")
        window.expanded = true
        compare(panel.state, "expanded")
        window.expanded = false
        compare(panel.state, "")
    }

    function test_transition_animates_the_size() {
        const window = createTemporaryObject(windowComponent, testCase)
        const panel = findChild(window.contentItem, "panel")
        compare(panel.width, 120)
        window.expanded = true
        // The size is still on its way right after the change.
        verify(panel.width < 400)
        tryCompare(panel, "width", 400, 3000)
        tryCompare(panel, "height", 180, 3000)
    }

    function test_behavior_animates_opacity() {
        const window = createTemporaryObject(windowComponent, testCase)
        const panel = findChild(window.contentItem, "panel")
        findChild(window.contentItem, "fadeButton").clicked()
        verify(panel.opacity > 0.3)
        tryCompare(panel, "opacity", 0.3, 3000)
    }
}
```

## Reference

- QML types: `State`, `PropertyChanges`, `Transition`, `NumberAnimation`, `ColorAnimation`, `Behavior`
- QML features: `states`, `transitions`, `when`, `easing.type`
- Qt modules: Qt Quick, Qt Quick Layouts, Qt Quick Test
- C++ standard: C++23 (only `main.cpp`)
