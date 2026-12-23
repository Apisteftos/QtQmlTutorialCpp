# Lesson 04: Navigation and dialogs

## Goal

Navigate with `StackView` and tabs, and show popups, dialogs and a file dialog.

## Screenshot

![Navigation and dialogs](../../docs/screenshots/04_navigation_and_dialogs.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_04_navigation_and_dialogs
./build/debug/bin/lesson_04_navigation_and_dialogs
```

## Explanation

**Tabs.** `TabBar` with `TabButton` items is the header. A `StackLayout` shows one of its
children, selected by `currentIndex`. The tab bar and the layout are connected by one binding:
`currentIndex: tabs.currentIndex`.

**StackView.** A `StackView` keeps a stack of pages. `stack.push(component, properties)` puts a
new page on top and `stack.pop()` goes back. Each page is its own QML file. A page does not
know the stack: `BookList` only emits `bookChosen(title)` and `BookDetail` only emits `back()`.
`Main.qml` connects the signals to `push` and `pop`. This keeps the pages reusable.

**Popup and Dialog.** A `Popup` places any content over the window. With `modal: true` the rest
of the window is blocked. `anchors.centerIn: Overlay.overlay` centers it in the window.
A `Dialog` is a popup with a title and `standardButtons`. It emits `accepted` or `rejected`.

**File dialog.** `FileDialog` from `QtQuick.Dialogs` opens the dialog of the desktop when there
is one. Without a desktop dialog, for example under Xvfb, Qt shows a dialog written in QML. The
chosen file arrives in `selectedFile` as a URL. The lesson only shows the file name and never
reads or writes the file. Saving data is lesson 14.

**Test.** The test pushes and pops a page, switches the tab, answers the dialog and checks the
file name text by calling `fileChosen()`, the function that the file dialog calls when it is accepted.
The real file dialog window is not opened by the tests, and no test of the dialog window itself was done.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson04
    QML_FILES qml/Main.qml qml/BookList.qml qml/BookDetail.qml qml/DialogsPage.qml
    QML_TEST_DIR tests)
```

#### `main.cpp`

```cpp
// Lesson 04: Navigation and dialogs
//
// Moves between pages with StackView and tabs, and shows popups, a dialog
// and a file dialog.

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
    engine.loadFromModule("Lesson04", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `qml/BookDetail.qml`

```qml
import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Item {
    id: root

    property string bookTitle
    signal back

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: root.bookTitle

        AppLabel {
            objectName: "detailText"
            text: qsTr("Details of \"%1\" would be shown here.").arg(root.bookTitle)
            muted: true
        }

        Item { Layout.fillHeight: true }

        AppButton {
            objectName: "backButton"
            text: qsTr("Back")
            onClicked: root.back()
        }
    }
}
```

#### `qml/BookList.qml`

```qml
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Item {
    id: root

    signal bookChosen(string title)

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Choose a book")

        Repeater {
            model: [qsTr("Dune"), qsTr("Cosmos"), qsTr("The Histories")]

            AppButton {
                required property string modelData

                objectName: "bookButton"
                text: modelData
                Layout.fillWidth: true
                onClicked: root.bookChosen(modelData)
            }
        }

        Item { Layout.fillHeight: true }
    }
}
```

#### `qml/DialogsPage.qml`

```qml
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts
import Tutorial.Ui

Item {
    id: root

    property string result: qsTr("Nothing chosen yet.")
    readonly property alias fileDialog: fileDialog

    function fileChosen(url) {
        root.result = qsTr("File: %1").arg(url.toString().split("/").pop())
    }
    readonly property alias confirmDialog: confirmDialog

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Popups and dialogs")

        AppLabel {
            objectName: "resultLabel"
            text: root.result
            muted: true
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "infoButton"
                text: qsTr("Popup")
                onClicked: infoPopup.open()
            }

            AppButton {
                objectName: "confirmButton"
                text: qsTr("Confirm")
                onClicked: confirmDialog.open()
            }

            AppButton {
                objectName: "fileButton"
                text: qsTr("Choose file")
                onClicked: fileDialog.open()
            }
        }

        Item { Layout.fillHeight: true }
    }

    // A Popup is any content you place over the window.
    Popup {
        id: infoPopup

        objectName: "infoPopup"
        anchors.centerIn: Overlay.overlay
        modal: true
        padding: Theme.padding
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        background: Rectangle {
            color: Theme.surface
            radius: Theme.radius
            border.color: Theme.border
        }

        contentItem: ColumnLayout {
            spacing: Theme.spacing

            AppLabel { text: qsTr("A popup closes with Escape or a click outside.") }
            AppButton {
                text: qsTr("Close")
                onClicked: infoPopup.close()
            }
        }
    }

    // A Dialog is a Popup with a title and standard buttons.
    Dialog {
        id: confirmDialog

        objectName: "confirmDialog"
        anchors.centerIn: Overlay.overlay
        modal: true
        title: qsTr("Delete the book?")
        standardButtons: Dialog.Yes | Dialog.No
        onAccepted: root.result = qsTr("You chose Yes.")
        onRejected: root.result = qsTr("You chose No.")

        AppLabel { text: qsTr("This cannot be undone.") }
    }

    // The file dialog uses the system dialog when there is one. Otherwise Qt
    // shows a dialog written in QML.
    FileDialog {
        id: fileDialog

        objectName: "fileDialog"
        title: qsTr("Choose a file")
        onAccepted: root.fileChosen(selectedFile)
        onRejected: root.result = qsTr("No file chosen.")
    }
}
```

#### `qml/Main.qml`

```qml
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

ApplicationWindow {
    id: root

    width: 600
    height: 460
    visible: true
    title: qsTr("Navigation and dialogs")
    color: Theme.background

    header: TabBar {
        id: tabs

        objectName: "tabBar"

        TabButton {
            text: qsTr("Books")
        }
        TabButton {
            text: qsTr("Dialogs")
        }
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: tabs.currentIndex

        // Tab 1: a StackView. Pages are pushed on top and popped again.
        StackView {
            id: stack

            objectName: "stack"
            initialItem: BookList {
                onBookChosen: title => stack.push(detailComponent, { bookTitle: title })
            }
        }

        // Tab 2: popups and dialogs.
        DialogsPage {
            objectName: "dialogsPage"
        }
    }

    Component {
        id: detailComponent

        BookDetail {
            onBack: stack.pop()
        }
    }
}
```

#### `tests/tst_navigation.qml`

```qml
import QtQuick
import QtTest
import Lesson04

TestCase {
    id: testCase

    name: "NavigationAndDialogs"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_stack_push_and_pop() {
        const window = createTemporaryObject(windowComponent, testCase)
        const stack = findChild(window.contentItem, "stack")
        compare(stack.depth, 1)

        findChild(stack, "bookButton").clicked()
        compare(stack.depth, 2)
        tryCompare(findChild(stack, "detailText"), "visible", true)

        findChild(stack, "backButton").clicked()
        tryCompare(stack, "depth", 1)
    }

    function test_tabs_switch_pages() {
        const window = createTemporaryObject(windowComponent, testCase)
        const tabs = window.header
        compare(tabs.currentIndex, 0)
        tabs.currentIndex = 1
        verify(findChild(window.contentItem, "confirmButton").visible)
    }

    function test_confirm_dialog_reports_the_answer() {
        const window = createTemporaryObject(windowComponent, testCase)
        window.header.currentIndex = 1
        const label = findChild(window.contentItem, "resultLabel")
        findChild(window.contentItem, "confirmButton").clicked()
        const dialog = findChild(window.contentItem, "dialogsPage").confirmDialog
        tryCompare(dialog, "opened", true)
        dialog.accept()
        compare(label.text, "You chose Yes.")
    }

    function test_file_dialog_result_is_shown() {
        const window = createTemporaryObject(windowComponent, testCase)
        window.header.currentIndex = 1
        const label = findChild(window.contentItem, "resultLabel")
        findChild(window.contentItem, "dialogsPage").fileChosen("file:///tmp/example.txt")
        compare(label.text, "File: example.txt")
    }
}
```

## Reference

- QML types: `ApplicationWindow`, `TabBar`, `TabButton`, `StackLayout`, `StackView`, `Popup`, `Dialog`, `FileDialog`, `Repeater`
- QML imports: `QtQuick.Controls.Basic`, `QtQuick.Layouts`, `QtQuick.Dialogs`
- Qt modules: Qt Quick, Qt Quick Controls, Qt Quick Dialogs, Qt Quick Layouts
- C++ standard: C++23 (only `main.cpp`)
