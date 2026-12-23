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
