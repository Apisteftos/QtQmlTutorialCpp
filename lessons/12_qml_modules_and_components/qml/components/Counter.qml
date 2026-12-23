import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// A component with an interface: properties to configure it, a property that
// can be read and changed, a signal, and a function.
RowLayout {
    id: root

    // Configuration
    property alias label: title.text
    property int minimum: 0
    property int maximum: 10
    property int step: 1

    // State
    property int value: minimum

    // The component tells its user when someone tried to go beyond the maximum.
    signal limitReached

    function increment() {
        if (value + step > maximum) {
            value = maximum
            limitReached()
        } else {
            value += step
        }
    }

    function decrement() {
        value = Math.max(minimum, value - step)
    }

    spacing: 8

    Text {
        id: title

        Layout.preferredWidth: 90
        color: Colors.text
        font.pixelSize: 15
    }

    Button {
        objectName: "minusButton"
        text: "-"
        implicitWidth: 40
        onClicked: root.decrement()
        Accessible.name: qsTr("Decrease %1").arg(title.text)
    }

    Text {
        objectName: "valueText"
        Layout.preferredWidth: 32
        horizontalAlignment: Text.AlignHCenter
        color: Colors.text
        font.pixelSize: 15
        text: root.value
    }

    Button {
        objectName: "plusButton"
        text: "+"
        implicitWidth: 40
        onClicked: root.increment()
        Accessible.name: qsTr("Increase %1").arg(title.text)
    }
}
