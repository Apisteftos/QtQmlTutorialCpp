import QtQuick
import QtQuick.Shapes
import Tutorial.Ui

// The gauge drawn with Qt Quick Shapes: the arcs are declared as paths.
Item {
    id: root

    property real value: 0
    readonly property real lineWidth: 16
    readonly property real radius: Math.min(width, height) / 2 - lineWidth / 2

    implicitWidth: 200
    implicitHeight: 200

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: "#d9e0e7"
            strokeWidth: root.lineWidth
            capStyle: ShapePath.RoundCap
            fillColor: "transparent"

            PathAngleArc {
                centerX: root.width / 2
                centerY: root.height / 2
                radiusX: root.radius
                radiusY: root.radius
                startAngle: 135
                sweepAngle: 270
            }
        }

        ShapePath {
            strokeColor: Theme.primary
            strokeWidth: root.lineWidth
            capStyle: ShapePath.RoundCap
            fillColor: "transparent"

            PathAngleArc {
                centerX: root.width / 2
                centerY: root.height / 2
                radiusX: root.radius
                radiusY: root.radius
                startAngle: 135
                sweepAngle: 270 * root.value / 100
            }
        }
    }

    AppLabel {
        anchors.centerIn: parent
        text: Math.round(root.value)
        font.pixelSize: root.height / 5
        font.bold: true
    }
}
