import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 640
    height: 560
    visible: true
    title: qsTr("MVC and MVVM")
    color: Theme.background

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TabBar {
            id: tabs

            Layout.fillWidth: true

            TabButton { text: qsTr("MVC") }
            TabButton { text: qsTr("MVVM") }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: tabs.currentIndex

            MvcView {}
            MvvmView {}
        }
    }
}
