# Lesson 03: Layouts and controls

## Goal

Build a form with `GridLayout`, `RowLayout` and the standard controls, and read their values with bindings.

## Screenshot

![Layouts and controls](../../docs/screenshots/03_layouts_and_controls.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_03_layouts_and_controls
./build/debug/bin/lesson_03_layouts_and_controls
```

## Explanation

**Layouts place items.** Anchors and fixed `x`/`y` values break when text or window size
changes. Layouts from `QtQuick.Layouts` decide the position and the size for you.

- `ColumnLayout` and `RowLayout` stack their children in one direction. `Card` already
  contains a `ColumnLayout`, so the items of this lesson are stacked without extra code.
- `GridLayout` with `columns: 2` fills a grid row by row. It is the natural choice for a form:
  one label and one control per row.

**Attached properties.** `Layout.fillWidth: true` is set on a child and tells its layout
how to treat it. The text field takes the remaining width. An `Item { Layout.fillWidth: true }`
is a flexible spacer: in the last row it pushes the button to the right.

**Controls.** `TextField`, `ComboBox`, `SpinBox` and `CheckBox` come from Qt Quick Controls.
This repository imports `QtQuick.Controls.Basic`, which has the same look on every
system and can be restyled. Each control has a value property (`text`, `currentIndex`, `value`,
`checked`) that you read in bindings.

**Binding to controls.** `summary` is a `readonly property` that reads the five controls by id.
When any of them changes, the summary is calculated again and the label follows. There is no
"update" function.

**Test.** The test changes the control values from QML and compares the summary text.
It also checks that the clear button resets all controls.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson03
    QML_FILES qml/Main.qml
    QML_TEST_DIR tests)
```

#### `main.cpp`

```cpp
// Lesson 03: Layouts and controls
//
// Builds a small form with layouts and standard controls. Layouts position
// the items, so the form still works when the window or the texts change.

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
    engine.loadFromModule("Lesson03", "Main");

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

    readonly property string summary: {
        const pages = qsTr("%1 pages").arg(pagesBox.value)
        const state = readCheck.checked ? qsTr("read") : qsTr("not read yet")
        const title = titleField.text.length > 0 ? titleField.text : qsTr("(no title)")
        return qsTr("%1, %2, %3, %4, %5").arg(title).arg(authorField.text.length > 0 ? authorField.text : qsTr("(no author)"))
                                          .arg(genreBox.currentText).arg(pages).arg(state)
    }

    width: 600
    height: 460
    visible: true
    title: qsTr("Layouts and controls")
    color: Theme.background

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("New book")

        // A grid with two columns: a label and its control.
        GridLayout {
            columns: 2
            columnSpacing: Theme.spacing
            rowSpacing: Theme.spacing
            Layout.fillWidth: true

            AppLabel { text: qsTr("Title") }
            TextField {
                id: titleField

                objectName: "titleField"
                Layout.fillWidth: true
                placeholderText: qsTr("Book title")
            }

            AppLabel { text: qsTr("Author") }
            TextField {
                id: authorField

                objectName: "authorField"
                Layout.fillWidth: true
                placeholderText: qsTr("Author name")
            }

            AppLabel { text: qsTr("Genre") }
            ComboBox {
                id: genreBox

                objectName: "genreBox"
                Layout.fillWidth: true
                model: [qsTr("Novel"), qsTr("Science"), qsTr("History")]
            }

            AppLabel { text: qsTr("Pages") }
            SpinBox {
                id: pagesBox

                objectName: "pagesBox"
                from: 1
                to: 3000
                value: 200
                editable: true
            }

            AppLabel { text: qsTr("Status") }
            CheckBox {
                id: readCheck

                objectName: "readCheck"
                text: qsTr("I have read it")
            }
        }

        // A row: the free space between the items goes to the spacer.
        RowLayout {
            Layout.fillWidth: true

            AppLabel {
                objectName: "summaryLabel"
                text: root.summary
                muted: true
            }
        }

        Item { Layout.fillHeight: true }

        RowLayout {
            Layout.fillWidth: true

            Item { Layout.fillWidth: true }
            AppButton {
                objectName: "clearButton"
                text: qsTr("Clear")
                onClicked: {
                    titleField.clear()
                    authorField.clear()
                    genreBox.currentIndex = 0
                    pagesBox.value = 200
                    readCheck.checked = false
                }
            }
        }
    }
}
```

#### `tests/tst_layouts.qml`

```qml
import QtQuick
import QtTest
import Lesson03

TestCase {
    id: testCase

    name: "LayoutsAndControls"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_summary_follows_the_controls() {
        const window = createTemporaryObject(windowComponent, testCase)
        const label = findChild(window.contentItem, "summaryLabel")
        compare(label.text, "(no title), (no author), Novel, 200 pages, not read yet")

        findChild(window.contentItem, "titleField").text = "Dune"
        findChild(window.contentItem, "authorField").text = "Herbert"
        findChild(window.contentItem, "genreBox").currentIndex = 1
        findChild(window.contentItem, "pagesBox").value = 412
        findChild(window.contentItem, "readCheck").checked = true
        compare(label.text, "Dune, Herbert, Science, 412 pages, read")
    }

    function test_clear_resets_everything() {
        const window = createTemporaryObject(windowComponent, testCase)
        findChild(window.contentItem, "titleField").text = "Dune"
        findChild(window.contentItem, "readCheck").checked = true
        findChild(window.contentItem, "clearButton").clicked()
        compare(findChild(window.contentItem, "titleField").text, "")
        compare(findChild(window.contentItem, "readCheck").checked, false)
    }
}
```

## Reference

- QML types: `GridLayout`, `RowLayout`, `ColumnLayout`, `TextField`, `ComboBox`, `SpinBox`, `CheckBox`
- Attached properties: `Layout.fillWidth`, `Layout.fillHeight`
- Qt modules: Qt Quick, Qt Quick Controls (Basic style), Qt Quick Layouts, Qt Quick Test
- C++ standard: C++23 (only `main.cpp`)
