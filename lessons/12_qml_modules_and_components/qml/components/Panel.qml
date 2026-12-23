import QtQuick
import QtQuick.Layouts

// A container. Items written inside Panel { } go into the column, because
// "content" is the default property.
Rectangle {
    id: root

    property alias title: heading.text
    default property alias content: column.data

    implicitWidth: column.implicitWidth + 32
    implicitHeight: column.implicitHeight + 32
    color: Colors.surface
    radius: 8
    border.color: Colors.border

    ColumnLayout {
        id: column

        anchors.fill: parent
        anchors.margins: 16
        spacing: 10

        Text {
            id: heading

            color: Colors.text
            font.pixelSize: 22
            font.bold: true
        }
    }
}
