import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    id: root

    readonly property var limits: [1000000, 3000000, 10000000]

    width: 600
    height: 460
    visible: true
    title: qsTr("Async tasks")
    color: Theme.background

    CountViewModel {
        id: counter
    }

    Card {
        anchors.centerIn: parent
        width: 500
        title: qsTr("Count the primes")

        RowLayout {
            spacing: Theme.spacing

            AppLabel {
                text: qsTr("Numbers below")
            }

            ComboBox {
                id: limitBox

                objectName: "limitBox"
                model: root.limits
                currentIndex: 1
                enabled: !counter.busy
            }

            CheckBox {
                id: coresBox

                objectName: "coresBox"
                text: qsTr("All %1 cores").arg(counter.threadCount)
                checked: true
                enabled: !counter.busy
            }
        }

        ProgressBar {
            objectName: "progressBar"
            Layout.fillWidth: true
            value: counter.progress
        }

        AppLabel {
            objectName: "resultLabel"
            text: counter.busy ? qsTr("Counting ...")
                               : counter.canceled ? qsTr("Canceled")
                                                  : qsTr("%1 primes in %2 ms").arg(counter.result).arg(counter.elapsedMs)
            font.bold: true
        }

        AppLabel {
            text: qsTr("The window stays responsive while the numbers are counted.")
            muted: true
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "startButton"
                text: qsTr("Count")
                enabled: !counter.busy
                onClicked: counter.start(root.limits[limitBox.currentIndex], coresBox.checked)
            }

            AppButton {
                objectName: "cancelButton"
                text: qsTr("Cancel")
                enabled: counter.busy
                onClicked: counter.cancel()
            }
        }
    }

    Component.onCompleted: counter.start(root.limits[limitBox.currentIndex], coresBox.checked)
}
