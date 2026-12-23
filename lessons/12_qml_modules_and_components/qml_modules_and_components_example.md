# Lesson 12: QML modules and components

## Goal

Write reusable QML components, put them in a module, and create items on demand with `Component` and `Loader`.

## Screenshot

![QML modules and components](../../docs/screenshots/12_qml_modules_and_components.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_12_qml_modules_and_components
./build/debug/bin/lesson_12_qml_modules_and_components
```

## Explanation

**A component is a QML file.** `Badge.qml`, `Counter.qml` and `Panel.qml` are types: the file name is the type name, and its root
item is the type it extends. Use them like any other item: `Counter { label: "Eggs"; maximum: 6 }`.

**The interface of a component.** Decide what the user may do and expose only that:

- `property` to configure (`maximum`, `step`) or to read and change the state (`value`)
- `property alias label: title.text` forwards a property of an inner item
- `signal limitReached` tells the user something happened, without the component knowing who listens
- `function increment()` is something the user may call
- inner items have an `id` and stay private to the file

**Default property.** `default property alias content: column.data` makes `Panel { ... }` put the items written inside it into the
column. This is how `Card` in `common/ui` works too.

**Modules.** Components that belong together are a *module* with a URI, here `Lesson12.Components`. `qt_add_qml_module` writes the
`qmldir` file and the type information, and the user writes `import Lesson12.Components`. Files in the same module need no import.
Files in other modules need one. The module has a version (`1.0`). Other lessons use the module `Tutorial.Ui` from `common/ui` the same way.

**Singletons.** `Colors.qml` starts with `pragma Singleton` and `CMakeLists.txt` marks it with `QT_QML_SINGLETON_TYPE`. There
is one shared object. It is good for the colors and for settings that every part of the program reads. Do not use it for
state that belongs to one screen.

**Component and Loader.** A `Component { }` is a recipe. Nothing exists until you call `createObject(parent, properties)`, as the
button "Add a badge from code" does. A `Loader` creates its item only when it is `active`, and destroys it when it becomes inactive,
so rarely used parts cost nothing until needed.

**Where components live.** Many small components with a clear interface beat one big file. A good size is: one idea,
one file, short enough to read at once. If a lesson needs a component, it goes in its own folder, and if two lessons need it,
it moves to `common/ui`.

**Test.** The counter is tested alone, with a `SignalSpy`, then the window is tested with the components in it, including
the singleton, the badge created from code and the loader.

## Full source

#### `CMakeLists.txt`

```cmake
# The reusable components are their own QML module with its own name and a
# qmldir file (made by CMake). The lesson module imports it like any other module.
set(component_files
    qml/components/Colors.qml
    qml/components/Badge.qml
    qml/components/Counter.qml
    qml/components/Panel.qml)

foreach(file IN LISTS component_files)
    get_filename_component(file_name "${file}" NAME)
    set_source_files_properties("${file}" PROPERTIES QT_RESOURCE_ALIAS "${file_name}")
endforeach()
set_source_files_properties(qml/components/Colors.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(lesson_12_components
    STATIC
    URI Lesson12.Components
    VERSION 1.0
    DEPENDENCIES QtQuick
    QML_FILES ${component_files})
target_link_libraries(lesson_12_components PUBLIC Qt6::Quick)

tutorial_lesson(
    URI Lesson12
    QML_FILES qml/Main.qml qml/Details.qml
    LINK_LIBRARIES lesson_12_components lesson_12_componentsplugin
    QML_TEST_DIR tests)
```

#### `main.cpp`

```cpp
// Lesson 12: QML modules and components
//
// Builds reusable QML components with a clear interface and puts them in their
// own QML module. Also shows a singleton, Component and Loader.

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
    engine.loadFromModule("Lesson12", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `qml/Details.qml`

```qml
import QtQuick
import Tutorial.Ui

// Loaded on demand. Nothing of this file exists until the Loader becomes active.
AppLabel {
    objectName: "detailsText"
    text: qsTr("Details are loaded only when you ask for them.")
    muted: true
}
```

#### `qml/Main.qml`

```qml
pragma ComponentBehavior: Bound
import QtQuick
import Lesson12.Components
import Tutorial.Ui

Window {
    id: root

    property int badgeCount: 0

    width: 560
    height: 520
    visible: true
    title: qsTr("QML modules and components")
    color: Theme.background

    // A component declared in the file. It is a recipe, not an object yet.
    Component {
        id: extraBadge

        Badge {
            tone: Colors.success
        }
    }

    Panel {
        anchors.centerIn: parent
        width: 440
        title: qsTr("Ingredients")

        Counter {
            id: eggs

            objectName: "eggs"
            label: qsTr("Eggs")
            maximum: 6
        }

        Counter {
            id: flour

            objectName: "flour"
            label: qsTr("Flour (100 g)")
            maximum: 5
            step: 1
        }

        Row {
            id: badges

            objectName: "badges"
            spacing: 8

            // Set from the signal of a component.
            Badge {
                objectName: "fullBadge"
                visible: eggs.value >= eggs.maximum
                text: qsTr("Eggs: full")
                tone: Colors.accent
            }
        }

        AppButton {
            objectName: "addBadgeButton"
            text: qsTr("Add a badge from code")
            // createObject() makes an object from a Component, at run time.
            onClicked: {
                root.badgeCount += 1
                extraBadge.createObject(badges, { text: qsTr("Badge %1").arg(root.badgeCount) })
            }
        }

        AppButton {
            objectName: "detailsButton"
            text: detailsLoader.active ? qsTr("Hide details") : qsTr("Show details")
            onClicked: detailsLoader.active = !detailsLoader.active
        }

        Loader {
            id: detailsLoader

            objectName: "detailsLoader"
            active: false
            source: "Details.qml"
        }
    }
}
```

#### `tests/tst_components.qml`

```qml
import QtQuick
import QtTest
import Lesson12
import Lesson12.Components

TestCase {
    id: testCase

    name: "ModulesAndComponents"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    Component {
        id: counterComponent

        Counter {
            maximum: 3
        }
    }

    function test_counter_interface() {
        const counter = createTemporaryObject(counterComponent, testCase)
        const spy = createTemporaryObject(spyComponent, testCase, { target: counter })
        compare(counter.value, 0)
        counter.increment()
        counter.increment()
        counter.increment()
        compare(counter.value, 3)
        compare(spy.count, 0)
        counter.increment()
        compare(counter.value, 3)
        compare(spy.count, 1)
        counter.decrement()
        compare(counter.value, 2)
    }

    Component {
        id: spyComponent

        SignalSpy {
            signalName: "limitReached"
        }
    }

    function test_singleton_is_shared() {
        compare(Colors.accent.toString(), "#1f5fbf")
    }

    function test_badge_appears_when_the_limit_is_reached() {
        const window = createTemporaryObject(windowComponent, testCase)
        const eggs = findChild(window.contentItem, "eggs")
        const badge = findChild(window.contentItem, "fullBadge")
        compare(badge.visible, false)
        eggs.value = 6
        compare(badge.visible, true)
    }

    function test_badges_created_from_code() {
        const window = createTemporaryObject(windowComponent, testCase)
        const row = findChild(window.contentItem, "badges")
        const before = row.children.length
        findChild(window.contentItem, "addBadgeButton").clicked()
        findChild(window.contentItem, "addBadgeButton").clicked()
        compare(row.children.length, before + 2)
    }

    function test_loader_creates_the_item_on_demand() {
        const window = createTemporaryObject(windowComponent, testCase)
        const loader = findChild(window.contentItem, "detailsLoader")
        compare(loader.item, null)
        findChild(window.contentItem, "detailsButton").clicked()
        verify(loader.item !== null)
        compare(loader.item.objectName, "detailsText")
        findChild(window.contentItem, "detailsButton").clicked()
        compare(loader.item, null)
    }
}
```

#### `qml/components/Badge.qml`

```qml
import QtQuick

// A small label with a colored background. All three properties can be set by the user of the component.
Rectangle {
    id: root

    property alias text: label.text
    property color tone: Colors.accent

    implicitWidth: label.implicitWidth + 16
    implicitHeight: label.implicitHeight + 8
    radius: height / 2
    color: root.tone

    Text {
        id: label

        anchors.centerIn: parent
        color: "white"
        font.pixelSize: 13
        font.bold: true
    }
}
```

#### `qml/components/Colors.qml`

```qml
pragma Singleton
import QtQuick

// A singleton: one shared object for the whole program. It is created on the
// first use, and every file that imports the module sees the same colors.
QtObject {
    readonly property color accent: "#1f5fbf"
    readonly property color success: "#1b7a43"
    readonly property color text: "#1c2733"
    readonly property color surface: "#ffffff"
    readonly property color border: "#ccd5de"
}
```

#### `qml/components/Counter.qml`

```qml
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// A component with an interface: properties to configure it, a property that
// can be read and changed, a signal, and a function.
RowLayout {
    id: root

    // Configuration
    property alias label: title.text
    property int minimum: 0
    property int maximum: 10
    property int step: 1

    // State
    property int value: minimum

    // The component tells its user when someone tried to go beyond the maximum.
    signal limitReached

    function increment() {
        if (value + step > maximum) {
            value = maximum
            limitReached()
        } else {
            value += step
        }
    }

    function decrement() {
        value = Math.max(minimum, value - step)
    }

    spacing: 8

    Text {
        id: title

        Layout.preferredWidth: 90
        color: Colors.text
        font.pixelSize: 15
    }

    Button {
        objectName: "minusButton"
        text: "-"
        implicitWidth: 40
        onClicked: root.decrement()
        Accessible.name: qsTr("Decrease %1").arg(title.text)
    }

    Text {
        objectName: "valueText"
        Layout.preferredWidth: 32
        horizontalAlignment: Text.AlignHCenter
        color: Colors.text
        font.pixelSize: 15
        text: root.value
    }

    Button {
        objectName: "plusButton"
        text: "+"
        implicitWidth: 40
        onClicked: root.increment()
        Accessible.name: qsTr("Increase %1").arg(title.text)
    }
}
```

#### `qml/components/Panel.qml`

```qml
import QtQuick
import QtQuick.Layouts

// A container. Items written inside Panel { } go into the column, because
// "content" is the default property.
Rectangle {
    id: root

    property alias title: heading.text
    default property alias content: column.data

    implicitWidth: column.implicitWidth + 32
    implicitHeight: column.implicitHeight + 32
    color: Colors.surface
    radius: 8
    border.color: Colors.border

    ColumnLayout {
        id: column

        anchors.fill: parent
        anchors.margins: 16
        spacing: 10

        Text {
            id: heading

            color: Colors.text
            font.pixelSize: 22
            font.bold: true
        }
    }
}
```

## Reference

- QML types: `Component`, `Loader`, `Row`, `RowLayout`, `Button`, `SignalSpy` (test)
- QML features: `property alias`, `default property`, `signal`, `pragma Singleton`, `createObject`
- Qt modules: Qt Quick, Qt Quick Controls, Qt Quick Test
- CMake: `qt_add_qml_module` (two modules in one lesson), `QT_QML_SINGLETON_TYPE`
- C++ standard: C++23 (only `main.cpp`)
