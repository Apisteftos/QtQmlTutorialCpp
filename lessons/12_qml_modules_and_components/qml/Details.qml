import QtQuick
import Tutorial.Ui

// Loaded on demand. Nothing of this file exists until the Loader becomes active.
AppLabel {
    objectName: "detailsText"
    text: qsTr("Details are loaded only when you ask for them.")
    muted: true
}
