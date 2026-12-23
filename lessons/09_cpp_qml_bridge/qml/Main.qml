import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Window {
    id: root

    property int alarms: 0

    width: 560
    height: 400
    visible: true
    title: qsTr("C++ and QML bridge")
    color: Theme.background

    // A C++ class, created from QML like any other item.
    SensorViewModel {
        id: sensor

        running: true
        onLimitExceeded: root.alarms += 1
    }

    Card {
        anchors.centerIn: parent
        width: 440
        title: qsTr("Temperature sensor")

        AppLabel {
            objectName: "temperatureLabel"
            text: sensor.temperature.toFixed(1) + (sensor.unit === SensorViewModel.Celsius
                                                   ? " °C" : " °F")
            font.pixelSize: 44
            font.bold: true
        }

        AppLabel {
            objectName: "countLabel"
            text: qsTr("Readings: %1").arg(sensor.sampleCount)
            muted: true
        }

        AppLabel {
            objectName: "alarmLabel"
            text: qsTr("Above %1 °C: %2 times").arg(sensor.limit).arg(root.alarms)
            muted: true
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "unitButton"
                text: sensor.unit === SensorViewModel.Celsius ? qsTr("Show Fahrenheit")
                                                              : qsTr("Show Celsius")
                onClicked: sensor.unit = sensor.unit === SensorViewModel.Celsius
                           ? SensorViewModel.Fahrenheit : SensorViewModel.Celsius
            }

            AppButton {
                objectName: "runButton"
                text: sensor.running ? qsTr("Stop") : qsTr("Start")
                onClicked: sensor.running = !sensor.running
            }

            AppButton {
                objectName: "resetButton"
                text: qsTr("Reset")
                onClicked: {
                    sensor.reset()
                    root.alarms = 0
                }
            }
        }
    }
}
