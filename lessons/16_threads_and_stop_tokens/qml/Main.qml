import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 560
    height: 440
    visible: true
    title: qsTr("Threads and stop tokens")
    color: Theme.background

    PrimeViewModel {
        id: primes
    }

    Card {
        anchors.centerIn: parent
        width: 460
        title: qsTr("Prime search")

        AppLabel {
            objectName: "stateLabel"
            text: primes.running ? (primes.paused ? qsTr("Paused") : qsTr("Searching in a worker thread"))
                                 : qsTr("Stopped")
            muted: true
        }

        AppLabel {
            objectName: "checkedLabel"
            text: qsTr("Numbers tested: %1").arg(primes.checked)
        }

        AppLabel {
            objectName: "countLabel"
            text: qsTr("Primes found: %1, the last one is %2").arg(primes.primeCount).arg(primes.lastPrime)
        }

        AppLabel {
            objectName: "recentLabel"
            text: primes.recentPrimes.join(", ")
            muted: true
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "startButton"
                text: qsTr("Start")
                enabled: !primes.running
                onClicked: primes.start()
            }

            AppButton {
                objectName: "pauseButton"
                text: primes.paused ? qsTr("Resume") : qsTr("Pause")
                enabled: primes.running
                onClicked: primes.paused ? primes.resume() : primes.pause()
            }

            AppButton {
                objectName: "stopButton"
                text: qsTr("Stop")
                enabled: primes.running
                onClicked: primes.stop()
            }
        }
    }

    Component.onCompleted: primes.start()
}
