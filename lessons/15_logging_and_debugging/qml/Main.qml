pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQml
import Tutorial.Ui

Window {
    id: root

    readonly property alias logCenter: logCenter

    width: 700
    height: 600
    visible: true
    title: qsTr("Logging and debugging")
    color: Theme.background

    LogCenter {
        id: logCenter
    }

    Processor {
        id: processor
    }

    // A logging category for the QML side of the program.
    LoggingCategory {
        id: uiLog

        name: "lesson15.ui"
        defaultLogLevel: LoggingCategory.Info
    }

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Logging")

        AppLabel {
            text: qsTr("Value to process (negative values are invalid)")
            muted: true
        }

        Slider {
            id: slider

            objectName: "slider"
            Layout.fillWidth: true
            from: -20
            to: 100
            value: 30
            onMoved: console.debug(uiLog, "slider moved to " + value.toFixed(1))
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "processButton"
                text: qsTr("Process")
                onClicked: processor.process(slider.value)
            }

            AppButton {
                objectName: "qmlLogButton"
                text: qsTr("Log from QML")
                onClicked: console.info(uiLog, "button pressed, processed so far: " + processor.processed)
            }

            AppButton {
                objectName: "clearButton"
                text: qsTr("Clear")
                onClicked: logCenter.clear()
            }
        }

        RowLayout {
            spacing: Theme.spacing

            CheckBox {
                objectName: "sensorDebugBox"
                text: qsTr("lesson15.sensor debug")
                checked: logCenter.sensorDebug
                onToggled: logCenter.sensorDebug = checked
            }

            CheckBox {
                objectName: "uiDebugBox"
                text: qsTr("lesson15.ui debug")
                checked: logCenter.uiDebug
                onToggled: logCenter.uiDebug = checked
            }
        }

        ListView {
            id: list

            objectName: "logList"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: logCenter.messages
            // Always show the newest line.
            onCountChanged: positionViewAtEnd()

            delegate: Text {
                required property string modelData

                width: list.width
                text: modelData
                font.family: "monospace"
                font.pixelSize: 13
                color: modelData.indexOf("warning") >= 0 ? Theme.warning : Theme.text
                elide: Text.ElideRight
            }
        }

        AppLabel {
            objectName: "processedLabel"
            text: qsTr("Processed: %1").arg(processor.processed)
            muted: true
        }
    }
}
