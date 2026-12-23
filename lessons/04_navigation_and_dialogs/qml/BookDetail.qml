import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Item {
    id: root

    property string bookTitle
    signal back

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: root.bookTitle

        AppLabel {
            objectName: "detailText"
            text: qsTr("Details of \"%1\" would be shown here.").arg(root.bookTitle)
            muted: true
        }

        Item { Layout.fillHeight: true }

        AppButton {
            objectName: "backButton"
            text: qsTr("Back")
            onClicked: root.back()
        }
    }
}
