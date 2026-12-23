import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 760
    height: 640
    visible: true
    title: qsTr("Real-time chart")
    color: Theme.background

    SignalViewModel {
        id: signal
    }

    Component.onCompleted: signal.start()

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Live signal")

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 240
            color: "#f8fafc"
            border.color: Theme.border
            clip: true

            // The line for zero.
            Rectangle {
                width: parent.width
                height: 1
                y: parent.height / 2
                color: Theme.border
            }

            LineChart {
                objectName: "chart"
                anchors.fill: parent
                source: signal
                minimum: -1.5
                maximum: 1.5
                lineColor: Theme.primary
            }
        }

        AppLabel {
            objectName: "stateLabel"
            text: signal.running ? qsTr("The producer thread runs at %1 samples per second").arg(signal.rate)
                                 : qsTr("Stopped")
            muted: true
        }

        AppLabel {
            objectName: "receivedLabel"
            text: qsTr("Samples shown: %1").arg(signal.received)
        }

        AppLabel {
            objectName: "droppedLabel"
            text: qsTr("Dropped samples: %1 (the buffer holds %2)").arg(signal.dropped).arg(signal.bufferCapacity)
            color: signal.dropped > 0 ? Theme.warning : Theme.text
        }

        AppLabel {
            objectName: "latencyLabel"
            text: qsTr("Latency from producer to screen: mean %1 ms, worst %2 ms")
                .arg(signal.latencyMean.toFixed(2)).arg(signal.latencyMax.toFixed(2))
        }

        AppLabel {
            objectName: "frameLabel"
            text: qsTr("UI frame rate: %1 frames per second").arg(signal.framesPerSecond.toFixed(0))
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "startStopButton"
                text: signal.running ? qsTr("Stop") : qsTr("Start")
                onClicked: signal.running ? signal.stop() : signal.start()
            }

            AppButton {
                objectName: "rate50Button"
                text: qsTr("50 Hz")
                font.bold: signal.rate === 50
                onClicked: signal.rate = 50
            }

            AppButton {
                objectName: "rate200Button"
                text: qsTr("200 Hz")
                font.bold: signal.rate === 200
                onClicked: signal.rate = 200
            }

            AppButton {
                objectName: "rate1000Button"
                text: qsTr("1000 Hz")
                font.bold: signal.rate === 1000
                onClicked: signal.rate = 1000
            }

            AppButton {
                objectName: "stallButton"
                text: qsTr("Freeze the UI for 0.4 s")
                onClicked: signal.stall(400)
            }
        }

        AppLabel {
            text: qsTr("This is soft real time on a desktop system. The numbers are measured, and nothing is guaranteed.")
            muted: true
        }
    }
}
