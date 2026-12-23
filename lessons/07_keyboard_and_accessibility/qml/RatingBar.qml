pragma ComponentBehavior: Bound
import QtQuick
import Tutorial.Ui

// A custom control made from plain items. It has to do by hand what a standard
// control does for you: take the focus, show the focus, handle keys, and tell
// assistive technology what it is.
Item {
    id: root

    property int rating: 0
    readonly property int maximum: 5
    readonly property string accessibleName: Accessible.name

    implicitWidth: row.implicitWidth + 16
    implicitHeight: 48

    activeFocusOnTab: true

    Accessible.role: Accessible.Slider
    Accessible.name: qsTr("Rating, %1 of %2").arg(rating).arg(maximum)
    Accessible.description: qsTr("Use the left and right arrow keys to change the rating.")
    Accessible.onIncreaseAction: rating = Math.min(maximum, rating + 1)
    Accessible.onDecreaseAction: rating = Math.max(0, rating - 1)

    Keys.onLeftPressed: rating = Math.max(0, rating - 1)
    Keys.onRightPressed: rating = Math.min(maximum, rating + 1)
    Keys.onPressed: event => {
        if (event.key === Qt.Key_Home) {
            rating = 0
            event.accepted = true
        } else if (event.key === Qt.Key_End) {
            rating = maximum
            event.accepted = true
        }
    }

    // The focus ring. Color alone is not enough, so the ring is also thick.
    Rectangle {
        anchors.fill: parent
        radius: Theme.radius
        color: "transparent"
        border.width: root.activeFocus ? 3 : 0
        border.color: Theme.focusRing
    }

    Row {
        id: row

        anchors.centerIn: parent
        spacing: 8

        Repeater {
            model: root.maximum

            Rectangle {
                id: dot

                required property int index

                width: 24
                height: 24
                radius: 12
                // Filled or empty: the value can be read without color.
                color: dot.index < root.rating ? Theme.primary : "transparent"
                border.width: 2
                border.color: Theme.primary

                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        root.rating = dot.index + 1
                        root.forceActiveFocus(Qt.MouseFocusReason)
                    }
                }
            }
        }
    }
}
