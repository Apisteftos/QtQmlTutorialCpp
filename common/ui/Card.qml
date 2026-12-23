import QtQuick
import QtQuick.Layouts

// A white panel with an optional title. Items declared inside a Card are
// placed in a column below the title.
Rectangle {
    id: root

    property alias title: titleLabel.text
    default property alias content: body.data

    implicitWidth: layout.implicitWidth + 2 * Theme.padding
    implicitHeight: layout.implicitHeight + 2 * Theme.padding
    color: Theme.surface
    radius: Theme.radius
    border.color: Theme.border

    ColumnLayout {
        id: layout

        anchors.fill: parent
        anchors.margins: Theme.padding
        spacing: Theme.spacing

        AppLabel {
            id: titleLabel

            visible: text.length > 0
            heading: true
            Layout.fillWidth: true
        }

        ColumnLayout {
            id: body

            spacing: Theme.spacing
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
    }
}
