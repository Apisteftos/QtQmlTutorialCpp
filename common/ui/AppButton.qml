import QtQuick
import QtQuick.Controls.Basic

// A push button that follows the theme and shows a clear focus ring.
// Space presses it like any button, and Enter does too.
Button {
    id: control

    implicitHeight: 40
    implicitWidth: Math.max(96, contentItem.implicitWidth + leftPadding + rightPadding)
    leftPadding: 16
    rightPadding: 16
    font.pixelSize: Theme.fontSize

    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()

    contentItem: Text {
        text: control.text
        font: control.font
        color: Theme.primaryText
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        radius: Theme.radius
        color: control.down ? Theme.primaryPressed
                            : control.hovered ? Theme.primaryHover : Theme.primary
        border.width: control.visualFocus ? 3 : 0
        border.color: Theme.focusRing
    }
}
