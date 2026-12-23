import QtQuick
import Tutorial.Ui

Window {
    width: 600
    height: 480
    visible: true
    title: qsTr("Keyboard and accessibility")
    color: Theme.background

    Workspace {
        anchors.fill: parent
        Component.onCompleted: addButton.forceActiveFocus(Qt.TabFocusReason)
    }
}
