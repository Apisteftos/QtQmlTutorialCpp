pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

// MVC. The view reads from the model and sends every action to the controller.
// The view itself decides when "Add" is enabled and when the input is cleared.
Item {
    id: root

    TaskModel {
        id: model
    }

    TaskController {
        id: controller

        model: model
    }

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Tasks (MVC)")

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing

            TextField {
                id: input

                objectName: "input"
                Layout.fillWidth: true
                placeholderText: qsTr("New task")
                onAccepted: addButton.clicked()
            }

            AppButton {
                id: addButton

                objectName: "addButton"
                text: qsTr("Add")
                enabled: input.text.trim().length > 0
                onClicked: {
                    controller.addTask(input.text)
                    input.clear()
                }
            }
        }

        ListView {
            id: list

            objectName: "list"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 4
            model: model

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
                    onToggled: controller.toggleTask(row.index)
                }

                AppButton {
                    objectName: "removeButton"
                    text: qsTr("Remove")
                    onClicked: controller.removeTask(row.index)
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            AppLabel {
                objectName: "summaryLabel"
                text: qsTr("%1 of %2 tasks open").arg(model.openCount).arg(model.count)
                muted: true
                Layout.fillWidth: true
            }

            AppButton {
                objectName: "clearButton"
                text: qsTr("Clear done")
                onClicked: controller.clearDone()
            }
        }
    }
}
