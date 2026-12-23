pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 680
    height: 620
    visible: true
    title: qsTr("Saving data")
    color: Theme.background

    NotesViewModel {
        id: viewModel
    }

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Notes")

        TextField {
            id: titleField

            objectName: "titleField"
            Layout.fillWidth: true
            placeholderText: qsTr("Title")
        }

        TextField {
            id: bodyField

            objectName: "bodyField"
            Layout.fillWidth: true
            placeholderText: qsTr("Text")
        }

        RowLayout {
            Layout.fillWidth: true

            AppButton {
                objectName: "addButton"
                text: qsTr("Add note")
                onClicked: {
                    if (viewModel.addNote(titleField.text, bodyField.text)) {
                        titleField.clear()
                        bodyField.clear()
                    }
                }
            }

            CheckBox {
                objectName: "newestBox"
                text: qsTr("Newest first")
                checked: viewModel.newestFirst
                onToggled: viewModel.newestFirst = checked
            }
        }

        ListView {
            id: list

            objectName: "list"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 6
            model: viewModel.notes

            delegate: Rectangle {
                id: row

                required property var modelData

                width: list.width
                height: 60
                radius: Theme.radius
                color: Theme.background

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 8

                    ColumnLayout {
                        spacing: 0
                        Layout.fillWidth: true

                        AppLabel {
                            text: row.modelData.title
                            font.bold: true
                        }
                        AppLabel {
                            text: row.modelData.created + "  " + row.modelData.body
                            muted: true
                            elide: Text.ElideRight
                            wrapMode: Text.NoWrap
                        }
                    }

                    AppButton {
                        objectName: "removeButton"
                        text: qsTr("Remove")
                        onClicked: viewModel.removeNote(row.modelData.id)
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            AppButton {
                objectName: "exportButton"
                text: qsTr("Export JSON")
                onClicked: viewModel.exportJson()
            }

            AppButton {
                objectName: "importButton"
                text: qsTr("Import JSON")
                onClicked: viewModel.importJson()
            }
        }

        AppLabel {
            objectName: "statusLabel"
            text: viewModel.status
            color: viewModel.hasError ? Theme.warning : Theme.mutedText
        }
    }
}
