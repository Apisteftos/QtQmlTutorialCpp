import QtQuick
import Tutorial.Ui

// The gauge drawn with the Canvas item: JavaScript and a 2D drawing context.
Canvas {
    id: root

    property real value: 0

    implicitWidth: 200
    implicitHeight: 200
    onValueChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const lineWidth = 16
        const radius = Math.min(width, height) / 2 - lineWidth / 2
        const cx = width / 2
        const cy = height / 2
        // Canvas angles are radians, clockwise from 3 o'clock.
        const start = 0.75 * Math.PI
        const sweep = 1.5 * Math.PI

        ctx.lineWidth = lineWidth
        ctx.lineCap = "round"
        ctx.strokeStyle = "#d9e0e7"
        ctx.beginPath()
        ctx.arc(cx, cy, radius, start, start + sweep)
        ctx.stroke()

        ctx.strokeStyle = Theme.primary
        ctx.beginPath()
        ctx.arc(cx, cy, radius, start, start + sweep * root.value / 100)
        ctx.stroke()
    }

    AppLabel {
        anchors.centerIn: parent
        text: Math.round(root.value)
        font.pixelSize: root.height / 5
        font.bold: true
    }
}
