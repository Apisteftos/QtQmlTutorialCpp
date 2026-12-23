import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    id: root

    property real value: 65

    width: 760
    height: 440
    visible: true
    title: qsTr("Custom drawing")
    color: Theme.background

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.padding
        spacing: Theme.spacing

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.spacing

            Card {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: qsTr("Canvas")

                CanvasGauge {
                    objectName: "canvasGauge"
                    Layout.alignment: Qt.AlignHCenter
                    value: root.value
                }
            }

            Card {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: qsTr("Shapes")

                ShapeGauge {
                    objectName: "shapeGauge"
                    Layout.alignment: Qt.AlignHCenter
                    value: root.value
                }
            }

            Card {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: qsTr("Painted item")

                PaintedGauge {
                    objectName: "paintedGauge"
                    Layout.alignment: Qt.AlignHCenter
                    implicitWidth: 200
                    implicitHeight: 200
                    value: root.value
                }
            }
        }

        Slider {
            objectName: "slider"
            Layout.fillWidth: true
            from: 0
            to: 100
            value: root.value
            onMoved: root.value = value
        }
    }
}
