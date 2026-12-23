import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 760
    height: 700
    visible: true
    title: qsTr("REST client")
    color: Theme.background

    RestViewModel {
        id: rest
    }

    Component.onCompleted: rest.loadBooks()

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Books from a stub server")

        AppLabel {
            objectName: "statusLabel"
            text: rest.status
            color: rest.failed ? Theme.warning : Theme.text
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "#f8fafc"
            border.color: Theme.border
            clip: true

            ListView {
                objectName: "bookList"
                anchors.fill: parent
                anchors.margins: 8
                model: rest.books
                clip: true

                delegate: Text {
                    required property string modelData

                    width: ListView.view.width
                    text: modelData
                    color: Theme.text
                    font.pixelSize: Theme.fontSize
                }
            }
        }

        RowLayout {
            spacing: Theme.spacing

            TextField {
                id: titleInput

                objectName: "titleInput"
                Layout.fillWidth: true
                placeholderText: qsTr("The title of a new book")
                font.pixelSize: Theme.fontSize
                onAccepted: addButton.clicked()
            }

            AppButton {
                id: addButton

                objectName: "addButton"
                text: qsTr("Add")
                onClicked: {
                    rest.addBook(titleInput.text)
                    titleInput.clear()
                }
            }
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "loadButton"
                text: qsTr("Load books")
                onClicked: rest.loadBooks()
            }

            AppButton {
                objectName: "missingButton"
                text: qsTr("Missing book")
                onClicked: rest.loadMissingBook()
            }

            AppButton {
                objectName: "failButton"
                text: qsTr("Server error")
                onClicked: rest.loadFailing()
            }

            AppButton {
                objectName: "garbageButton"
                text: qsTr("Bad JSON")
                onClicked: rest.loadGarbage()
            }
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "slowButton"
                text: qsTr("Slow request")
                onClicked: rest.loadSlow()
            }

            AppButton {
                objectName: "cancelButton"
                text: qsTr("Cancel")
                enabled: rest.busy
                onClicked: rest.cancel()
            }

            AppButton {
                objectName: "serverButton"
                text: rest.serverRunning ? qsTr("Stop the server") : qsTr("Start the server")
                onClicked: rest.serverRunning ? rest.stopServer() : rest.startServer()
            }
        }

        AppLabel {
            text: qsTr("The server runs in this program on 127.0.0.1. The slow request waits 3 s, the client gives up after 1 s.")
            muted: true
        }
    }
}
