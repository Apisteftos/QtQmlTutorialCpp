pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

ApplicationWindow {
    id: root

    width: 600
    height: 460
    visible: true
    title: qsTr("Navigation and dialogs")
    color: Theme.background

    header: TabBar {
        id: tabs

        objectName: "tabBar"

        TabButton {
            text: qsTr("Books")
        }
        TabButton {
            text: qsTr("Dialogs")
        }
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: tabs.currentIndex

        // Tab 1: a StackView. Pages are pushed on top and popped again.
        StackView {
            id: stack

            objectName: "stack"
            initialItem: BookList {
                onBookChosen: title => stack.push(detailComponent, { bookTitle: title })
            }
        }

        // Tab 2: popups and dialogs.
        DialogsPage {
            objectName: "dialogsPage"
        }
    }

    Component {
        id: detailComponent

        BookDetail {
            onBack: stack.pop()
        }
    }
}
