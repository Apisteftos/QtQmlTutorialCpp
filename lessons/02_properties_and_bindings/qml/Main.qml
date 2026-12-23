import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    id: root

    // A property that other items can change and bind to.
    property real side: 120
    // Calculated from other properties. It cannot be assigned from outside.
    readonly property real area: side * side
    property bool frozen: false

    width: 520
    height: 560
    visible: true
    title: qsTr("Properties and bindings")
    color: Theme.background

    Card {
        anchors.centerIn: parent
        width: 440
        title: qsTr("A square")

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 200

            Rectangle {
                objectName: "square"
                width: root.side
                height: root.side
                color: root.side > 160 ? Theme.warning : Theme.primary
            }
        }

        Slider {
            objectName: "slider"
            Layout.fillWidth: true
            from: 40
            to: 200
            value: root.side
            onMoved: root.side = value
        }

        AppLabel {
            id: areaLabel

            objectName: "areaLabel"
            text: qsTr("Side %1, area %2").arg(root.side.toFixed(0)).arg(root.area.toFixed(0))
        }

        AppLabel {
            objectName: "frozenNote"
            muted: true
            text: root.frozen ? qsTr("The label above is frozen: its binding was replaced by a fixed text.")
                              : qsTr("The label above follows the slider through a binding.")
        }

        AppButton {
            objectName: "freezeButton"
            text: root.frozen ? qsTr("Restore binding") : qsTr("Freeze label")
            onClicked: {
                if (root.frozen) {
                    // Qt.binding() puts a binding back.
                    areaLabel.text = Qt.binding(function () {
                        return qsTr("Side %1, area %2").arg(root.side.toFixed(0)).arg(root.area.toFixed(0))
                    })
                } else {
                    // A plain assignment removes the binding.
                    areaLabel.text = qsTr("Frozen")
                }
                root.frozen = !root.frozen
            }
        }
    }
}
