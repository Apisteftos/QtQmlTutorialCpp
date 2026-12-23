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
