import QtQuick

// A small label with a colored background. All three properties can be set by the user of the component.
Rectangle {
    id: root

    property alias text: label.text
    property color tone: Colors.accent

    implicitWidth: label.implicitWidth + 16
    implicitHeight: label.implicitHeight + 8
    radius: height / 2
    color: root.tone

    Text {
        id: label

        anchors.centerIn: parent
        color: "white"
        font.pixelSize: 13
        font.bold: true
    }
}
