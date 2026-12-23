pragma ComponentBehavior: Bound
import QtQuick
import Lesson12.Components
import Tutorial.Ui

Window {
    id: root

    property int badgeCount: 0

    width: 560
    height: 520
    visible: true
    title: qsTr("QML modules and components")
    color: Theme.background

    // A component declared in the file. It is a recipe, not an object yet.
    Component {
        id: extraBadge

        Badge {
            tone: Colors.success
        }
    }

    Panel {
        anchors.centerIn: parent
        width: 440
        title: qsTr("Ingredients")

        Counter {
            id: eggs

            objectName: "eggs"
            label: qsTr("Eggs")
            maximum: 6
        }

        Counter {
            id: flour

            objectName: "flour"
            label: qsTr("Flour (100 g)")
            maximum: 5
            step: 1
        }

        Row {
            id: badges

            objectName: "badges"
            spacing: 8

            // Set from the signal of a component.
            Badge {
                objectName: "fullBadge"
                visible: eggs.value >= eggs.maximum
                text: qsTr("Eggs: full")
                tone: Colors.accent
            }
        }

        AppButton {
            objectName: "addBadgeButton"
            text: qsTr("Add a badge from code")
            // createObject() makes an object from a Component, at run time.
            onClicked: {
                root.badgeCount += 1
                extraBadge.createObject(badges, { text: qsTr("Badge %1").arg(root.badgeCount) })
            }
        }

        AppButton {
            objectName: "detailsButton"
            text: detailsLoader.active ? qsTr("Hide details") : qsTr("Show details")
            onClicked: detailsLoader.active = !detailsLoader.active
        }

        Loader {
            id: detailsLoader

            objectName: "detailsLoader"
            active: false
            source: "Details.qml"
        }
    }
}
