import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// A small page that uses the usual kinds of controls and texts, so that a theme can be judged on it.
Rectangle {
    id: pane

    objectName: "card"
    color: ThemeManager.surface
    radius: 10
    border.color: ThemeManager.border

    // A change of theme fades instead of jumping.
    Behavior on color {
        ColorAnimation {
            duration: 200
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14

        Label {
            objectName: "themeName"
            text: ThemeManager.name
            font.pixelSize: 28
            font.bold: true
        }

        Label {
            objectName: "contrastLabel"
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("%1 theme. The contrast of the text on the background is %2 to 1. Text should have at least 4.5.")
                .arg(ThemeManager.dark ? qsTr("Dark") : qsTr("Light")).arg(ThemeManager.textContrast.toFixed(1))
            color: ThemeManager.mutedText
        }

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("This is normal text. It uses the text color of the theme.")
        }

        Label {
            objectName: "warningLabel"
            text: qsTr("This is a warning text.")
            color: ThemeManager.warning
            font.bold: true
        }

        TextField {
            Layout.fillWidth: true
            placeholderText: qsTr("A text field")
        }

        RowLayout {
            spacing: 16

            Button {
                text: qsTr("A button")
            }

            CheckBox {
                text: qsTr("A check box")
                checked: true
            }

            Switch {
                text: qsTr("A switch")
                checked: true
            }
        }

        Slider {
            Layout.fillWidth: true
            value: 0.6
        }

        ProgressBar {
            Layout.fillWidth: true
            value: 0.6
        }

        Item {
            Layout.fillHeight: true
        }
    }
}
