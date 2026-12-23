pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Item {
    id: root

    signal bookChosen(string title)

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Choose a book")

        Repeater {
            model: [qsTr("Dune"), qsTr("Cosmos"), qsTr("The Histories")]

            AppButton {
                required property string modelData

                objectName: "bookButton"
                text: modelData
                Layout.fillWidth: true
                onClicked: root.bookChosen(modelData)
            }
        }

        Item { Layout.fillHeight: true }
    }
}
