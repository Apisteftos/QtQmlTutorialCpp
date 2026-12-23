import QtQuick
import Tutorial.Ui

Window {
    id: root

    property int clicks: 0

    width: 520
    height: 320
    visible: true
    title: qsTr("First window")
    color: Theme.background

    Card {
        anchors.centerIn: parent
        width: 400
        title: qsTr("Hello, Qt Quick")

        AppLabel {
            text: qsTr("This window is described in QML. The button below counts your clicks.")
            muted: true
        }

        AppLabel {
            objectName: "counterLabel"
            text: qsTr("Clicks: %1").arg(root.clicks)
        }

        AppButton {
            objectName: "clickButton"
            text: qsTr("Click me")
            onClicked: root.clicks += 1
        }
    }
}
