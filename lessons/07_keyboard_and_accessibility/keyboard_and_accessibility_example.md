# Lesson 07: Keyboard and accessibility

## Goal

Handle focus, the tab order, keys and shortcuts, and describe your own control with `Accessible` properties.

## Screenshot

![Keyboard and accessibility](../../docs/screenshots/07_keyboard_and_accessibility.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_07_keyboard_and_accessibility
./build/debug/bin/lesson_07_keyboard_and_accessibility
```

## Explanation

**Test method and limits.** The test sends key events with `keyClick` and checks the result.
**No screen reader test was done.** The `Accessible` properties are set and their values are checked
in a test, but nobody has listened to the program with a screen reader such as Orca.

**Focus.** The item that gets the key events has the *active focus*. Standard controls take focus with
Tab. A custom item must say `activeFocusOnTab: true`. `forceActiveFocus(Qt.TabFocusReason)` moves
the focus in code; the reason decides whether `AppButton` shows its focus ring (`visualFocus`).

**Tab order.** By default, Tab visits the items in the order of the file. `KeyNavigation.tab: addButton`
on the rating bar closes the loop. `KeyNavigation` also has `backtab`, `left`, `right`, `up` and `down`.

**Keys.** A standard button reacts to Space and Enter. For your own items use the handlers
`Keys.onLeftPressed`, or `Keys.onPressed` with `event.accepted = true` for keys without a handler.

**Shortcuts.** `Shortcut { sequence: "Ctrl+N" }` works wherever the focus is in the active window. A
shortcut is not a replacement for a button: every action should also be reachable with Tab.

**Accessible.** The attached property `Accessible` tells assistive technology what an item is.
Standard controls fill it in. For your own control set `role`, `name` and `description`, and implement
actions such as `onIncreaseAction`. A field without a visible label needs `Accessible.name`.

**Do not rely on color.** The rating shows filled and empty circles, so the value is readable without color.
The focus ring is thick, not just a different color.

**Test.** `Workspace` is an `Item`, not a `Window`, because `keyClick` sends the events to the window of
the test case. The tests press Space, Enter, Ctrl+N, Ctrl+D, Tab, Shift+Tab and the arrow keys.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson07
    QML_FILES qml/Main.qml qml/Workspace.qml qml/RatingBar.qml
    QML_TEST_DIR tests)
```

#### `main.cpp`

```cpp
// Lesson 07: Keyboard and accessibility
//
// Makes a window usable without a mouse: focus, tab order, key handling,
// shortcuts and the Accessible properties for assistive technology.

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
    engine.loadFromModule("Lesson07", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `qml/Main.qml`

```qml
import QtQuick
import Tutorial.Ui

Window {
    width: 600
    height: 480
    visible: true
    title: qsTr("Keyboard and accessibility")
    color: Theme.background

    Workspace {
        anchors.fill: parent
        Component.onCompleted: addButton.forceActiveFocus(Qt.TabFocusReason)
    }
}
```

#### `qml/RatingBar.qml`

```qml
pragma ComponentBehavior: Bound
import QtQuick
import Tutorial.Ui

// A custom control made from plain items. It has to do by hand what a standard
// control does for you: take the focus, show the focus, handle keys, and tell
// assistive technology what it is.
Item {
    id: root

    property int rating: 0
    readonly property int maximum: 5
    readonly property string accessibleName: Accessible.name

    implicitWidth: row.implicitWidth + 16
    implicitHeight: 48

    activeFocusOnTab: true

    Accessible.role: Accessible.Slider
    Accessible.name: qsTr("Rating, %1 of %2").arg(rating).arg(maximum)
    Accessible.description: qsTr("Use the left and right arrow keys to change the rating.")
    Accessible.onIncreaseAction: rating = Math.min(maximum, rating + 1)
    Accessible.onDecreaseAction: rating = Math.max(0, rating - 1)

    Keys.onLeftPressed: rating = Math.max(0, rating - 1)
    Keys.onRightPressed: rating = Math.min(maximum, rating + 1)
    Keys.onPressed: event => {
        if (event.key === Qt.Key_Home) {
            rating = 0
            event.accepted = true
        } else if (event.key === Qt.Key_End) {
            rating = maximum
            event.accepted = true
        }
    }

    // The focus ring. Color alone is not enough, so the ring is also thick.
    Rectangle {
        anchors.fill: parent
        radius: Theme.radius
        color: "transparent"
        border.width: root.activeFocus ? 3 : 0
        border.color: Theme.focusRing
    }

    Row {
        id: row

        anchors.centerIn: parent
        spacing: 8

        Repeater {
            model: root.maximum

            Rectangle {
                id: dot

                required property int index

                width: 24
                height: 24
                radius: 12
                // Filled or empty: the value can be read without color.
                color: dot.index < root.rating ? Theme.primary : "transparent"
                border.width: 2
                border.color: Theme.primary

                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        root.rating = dot.index + 1
                        root.forceActiveFocus(Qt.MouseFocusReason)
                    }
                }
            }
        }
    }
}
```

#### `qml/Workspace.qml`

```qml
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Item {
    id: root

    property int items: 0
    readonly property alias addButton: addButton
    readonly property alias ratingBar: ratingBar

    function add() {
        items += 1
    }

    function remove() {
        items = Math.max(0, items - 1)
    }

    function reset() {
        items = 0
        nameField.clear()
        ratingBar.rating = 0
    }

    // Shortcuts work whichever item has the focus, as long as the window is active.
    Shortcut {
        sequence: "Ctrl+N"
        onActivated: root.add()
    }

    Shortcut {
        sequence: "Ctrl+D"
        onActivated: root.remove()
    }

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Keyboard and accessibility")

        AppLabel {
            objectName: "countLabel"
            text: qsTr("Items: %1").arg(root.items)
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                id: addButton

                objectName: "addButton"
                text: qsTr("Add")
                Accessible.description: qsTr("Adds one item. Shortcut Control+N.")
                onClicked: root.add()
            }

            AppButton {
                objectName: "removeButton"
                text: qsTr("Remove")
                Accessible.description: qsTr("Removes one item. Shortcut Control+D.")
                onClicked: root.remove()
            }

            AppButton {
                objectName: "resetButton"
                text: qsTr("Reset")
                onClicked: root.reset()
            }
        }

        TextField {
            id: nameField

            objectName: "nameField"
            Layout.fillWidth: true
            placeholderText: qsTr("Name")
            // A text field has no visible label, so a screen reader needs one.
            Accessible.name: qsTr("Name of the collection")
        }

        AppLabel {
            text: qsTr("Rating")
            muted: true
        }

        RatingBar {
            id: ratingBar

            objectName: "ratingBar"
            // Tab leaves the last control and returns to the first one.
            KeyNavigation.tab: addButton
        }

        Item { Layout.fillHeight: true }

        AppLabel {
            text: qsTr("Tab and Shift+Tab move the focus. Space or Enter presses a button. "
                       + "Ctrl+N adds, Ctrl+D removes. Left, Right, Home and End change the rating.")
            muted: true
        }
    }
}
```

#### `tests/tst_keyboard.qml`

```qml
import QtQuick
import QtTest
import Lesson07

TestCase {
    id: testCase

    name: "KeyboardAndAccessibility"
    width: 600
    height: 480
    visible: true
    when: windowShown

    Component {
        id: workspaceComponent

        Workspace {
            width: 600
            height: 480
        }
    }

    function create() {
        const workspace = createTemporaryObject(workspaceComponent, testCase)
        workspace.addButton.forceActiveFocus(Qt.TabFocusReason)
        verify(workspace.addButton.activeFocus)
        return workspace
    }

    function test_space_presses_the_focused_button() {
        const workspace = create()
        keyClick(Qt.Key_Space)
        compare(workspace.items, 1)
        keyClick(Qt.Key_Return)
        compare(workspace.items, 2)
    }

    function test_shortcuts() {
        const workspace = create()
        keyClick(Qt.Key_N, Qt.ControlModifier)
        keyClick(Qt.Key_N, Qt.ControlModifier)
        compare(workspace.items, 2)
        keyClick(Qt.Key_D, Qt.ControlModifier)
        compare(workspace.items, 1)
    }

    function test_tab_order() {
        const workspace = create()
        const remove = findChild(workspace, "removeButton")
        const reset = findChild(workspace, "resetButton")
        const field = findChild(workspace, "nameField")

        keyClick(Qt.Key_Tab)
        verify(remove.activeFocus)
        keyClick(Qt.Key_Tab)
        verify(reset.activeFocus)
        keyClick(Qt.Key_Tab)
        verify(field.activeFocus)
        keyClick(Qt.Key_Tab)
        verify(workspace.ratingBar.activeFocus)
        // The last control hands the focus back to the first one.
        keyClick(Qt.Key_Tab)
        verify(workspace.addButton.activeFocus)
        // Shift+Tab goes backwards.
        keyClick(Qt.Key_Tab, Qt.ShiftModifier)
        verify(workspace.ratingBar.activeFocus)
    }

    function test_rating_bar_keys() {
        const workspace = create()
        const bar = workspace.ratingBar
        bar.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Right)
        keyClick(Qt.Key_Right)
        keyClick(Qt.Key_Right)
        compare(bar.rating, 3)
        keyClick(Qt.Key_Left)
        compare(bar.rating, 2)
        keyClick(Qt.Key_End)
        compare(bar.rating, 5)
        keyClick(Qt.Key_Right)
        compare(bar.rating, 5)
        keyClick(Qt.Key_Home)
        compare(bar.rating, 0)
    }

    function test_accessible_name_follows_the_value() {
        const workspace = create()
        const bar = workspace.ratingBar
        compare(bar.accessibleName, "Rating, 0 of 5")
        bar.rating = 4
        compare(bar.accessibleName, "Rating, 4 of 5")
    }
}
```

## Reference

- QML types: `Shortcut`, `Keys`, `KeyNavigation`, `Accessible`, `TextField`, `Repeater`, `MouseArea`
- Qt modules: Qt Quick, Qt Quick Controls, Qt Quick Test
- Qt accessibility: `Accessible.role`, `Accessible.name`, `Accessible.description`
- C++ standard: C++23 (only `main.cpp`)
