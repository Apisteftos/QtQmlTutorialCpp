pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

// MVVM. The view binds to properties of one view model and calls its
// commands. There is no logic here: "canAdd" and "summary" come from the view model.
Item {
    id: root

    TaskViewModel {
        id: viewModel
    }

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Tasks (MVVM)")

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing

            TextField {
                objectName: "input"
                Layout.fillWidth: true
                placeholderText: qsTr("New task")
                text: viewModel.newTitle
                onTextEdited: viewModel.newTitle = text
                onAccepted: viewModel.add()
            }

            AppButton {
                objectName: "addButton"
                text: qsTr("Add")
                enabled: viewModel.canAdd
                onClicked: viewModel.add()
            }
        }

        ListView {
            id: list

            objectName: "list"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 4
            model: viewModel.tasks

            delegate: RowLayout {
                id: row

                required property int index
                required property string title
                required property bool done

                width: list.width

                CheckBox {
                    objectName: "doneBox"
                    text: row.title
                    checked: row.done
                    Layout.fillWidth: true
                    onToggled: viewModel.toggle(row.index)
                }

                AppButton {
                    objectName: "removeButton"
                    text: qsTr("Remove")
                    onClicked: viewModel.remove(row.index)
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            AppLabel {
                objectName: "summaryLabel"
                text: viewModel.summary
                muted: true
                Layout.fillWidth: true
            }

            AppButton {
                objectName: "clearButton"
                text: qsTr("Clear done")
                onClicked: viewModel.clearDone()
            }
        }
    }
}
