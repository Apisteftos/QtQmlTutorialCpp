pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 900
    height: 660
    visible: true
    title: qsTr("Sensor dashboard")
    color: Theme.background

    DashboardViewModel {
        id: dashboard
    }

    Component.onCompleted: dashboard.start()

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.padding
        spacing: Theme.spacing

        AppLabel {
            text: qsTr("Sensor dashboard")
            heading: true
        }

        GridLayout {
            columns: 2
            columnSpacing: Theme.spacing
            rowSpacing: Theme.spacing
            Layout.fillWidth: true
            Layout.fillHeight: true

            Repeater {
                model: dashboard.sensors

                delegate: Card {
                    id: card

                    required property string sensorName
                    required property string unit
                    required property double reading
                    required property double minimum
                    required property double maximum
                    required property double mean
                    required property bool alarm
                    required property var history

                    objectName: "sensorCard"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 1
                    border.color: alarm ? Theme.warning : Theme.border
                    border.width: alarm ? 2 : 1
                    title: sensorName

                    AppLabel {
                        objectName: "readingLabel"
                        text: qsTr("%1 %2").arg(card.reading.toFixed(1)).arg(card.unit)
                        font.pixelSize: 30
                        font.bold: true
                        color: card.alarm ? Theme.warning : Theme.text
                    }

                    Sparkline {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 60
                        values: card.history
                        lineColor: card.alarm ? Theme.warning : Theme.primary
                    }

                    AppLabel {
                        text: qsTr("min %1   mean %2   max %3")
                            .arg(card.minimum.toFixed(1)).arg(card.mean.toFixed(1)).arg(card.maximum.toFixed(1))
                        muted: true
                    }

                    AppLabel {
                        objectName: "alarmLabel"
                        text: card.alarm ? qsTr("Alarm: above the limit") : qsTr("Normal")
                        color: card.alarm ? Theme.warning : Theme.mutedText
                        font.bold: card.alarm
                    }
                }
            }
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "runButton"
                text: dashboard.running ? qsTr("Pause") : qsTr("Resume")
                onClicked: dashboard.running ? dashboard.stop() : dashboard.start()
            }

            AppButton {
                objectName: "exportButton"
                text: qsTr("Save report")
                enabled: !dashboard.exporting
                onClicked: dashboard.exportReport()
            }

            AppLabel {
                objectName: "reportLabel"
                text: dashboard.reportStatus
                muted: true
            }
        }

        AppLabel {
            objectName: "summaryLabel"
            text: qsTr("Alarms: %1   Dropped readings: %2   UI: %3 frames per second")
                .arg(dashboard.alarmCount).arg(dashboard.dropped).arg(dashboard.framesPerSecond.toFixed(0))
            muted: true
        }
    }
}
