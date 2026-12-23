import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 560
    height: 440
    visible: true
    title: qsTr("Plugins")
    color: Theme.background

    PluginManager {
        id: plugins
    }

    Card {
        anchors.centerIn: parent
        width: 460
        title: qsTr("Text filters")

        AppLabel {
            objectName: "countLabel"
            text: qsTr("%1 plugins found").arg(plugins.names.length)
            muted: true
        }

        TextField {
            id: input

            objectName: "input"
            Layout.fillWidth: true
            text: qsTr("Hello, plugins")
        }

        ComboBox {
            id: filterBox

            objectName: "filterBox"
            Layout.fillWidth: true
            model: plugins.names
        }

        AppLabel {
            objectName: "resultLabel"
            // The program does not know what the plugin does. It only calls it.
            text: plugins.apply(filterBox.currentText, input.text)
            font.pixelSize: 22
            font.bold: true
        }

        AppLabel {
            objectName: "errorLabel"
            visible: plugins.errors.length > 0
            text: plugins.errors.join(", ")
            color: Theme.warning
        }
    }
}
