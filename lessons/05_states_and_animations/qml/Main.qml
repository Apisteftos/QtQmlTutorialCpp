import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Window {
    id: root

    property bool expanded: false

    width: 560
    height: 420
    visible: true
    title: qsTr("States and animations")
    color: Theme.background

    Card {
        anchors.centerIn: parent
        width: 460
        title: qsTr("Panel")

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 190

            Rectangle {
                id: panel

                objectName: "panel"
                radius: Theme.radius
                width: 120
                height: 60
                color: Theme.primary
                // A Behavior animates every change of this property, whatever the cause.
                Behavior on opacity {
                    NumberAnimation { duration: 200 }
                }

                AppLabel {
                    anchors.centerIn: parent
                    text: root.expanded ? qsTr("Expanded") : qsTr("Collapsed")
                    color: Theme.primaryText
                }

                // The panel is always in one of these states.
                states: [
                    State {
                        name: "expanded"
                        when: root.expanded
                        PropertyChanges {
                            panel.width: 400
                            panel.height: 180
                            panel.color: Theme.primaryPressed
                        }
                    }
                ]

                // A Transition describes how to get from one state to the other.
                transitions: Transition {
                    NumberAnimation { properties: "width,height"; duration: 250; easing.type: Easing.InOutQuad }
                    ColorAnimation { duration: 250 }
                }
            }
        }

        AppLabel {
            objectName: "stateLabel"
            text: qsTr("State: %1").arg(panel.state === "" ? qsTr("default") : panel.state)
            muted: true
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "toggleButton"
                text: root.expanded ? qsTr("Collapse") : qsTr("Expand")
                onClicked: root.expanded = !root.expanded
            }

            AppButton {
                objectName: "fadeButton"
                text: qsTr("Fade")
                onClicked: panel.opacity = panel.opacity > 0.5 ? 0.3 : 1.0
            }
        }
    }
}
