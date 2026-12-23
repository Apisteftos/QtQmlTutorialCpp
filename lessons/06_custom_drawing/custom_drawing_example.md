# Lesson 06: Custom drawing

## Goal

Draw one gauge with `Canvas`, Qt Quick Shapes and `QQuickPaintedItem`, and learn when to use which.

## Screenshot

![Custom drawing](../../docs/screenshots/06_custom_drawing.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_06_custom_drawing
./build/debug/bin/lesson_06_custom_drawing
```

## Explanation

Three ways to draw the same gauge: a grey ring and a blue arc whose length follows the value.
All three use the same geometry: start at the bottom left, sweep 270 degrees.

| | `Canvas` | Qt Quick Shapes | `QQuickPaintedItem` |
| --- | --- | --- | --- |
| Language | JavaScript | declarative QML | C++ with `QPainter` |
| Drawn by | 2D context into an image | GPU (scene graph geometry) | CPU into an image or framebuffer |
| Redraw | `requestPaint()` | automatic, from bindings | `update()` |
| Good for | quick drawings, ports of HTML canvas code | vector graphics that change with bindings, animation | complex drawing, text layout, code that already uses `QPainter` |
| Weak at | large areas, frequent redraws | very many or very complex paths | frequent redraws of large items |

**Canvas.** `onPaint` gets a 2D context. You must call `requestPaint()` when the data changes.
The drawing is done by JavaScript on every repaint, so keep it short.

**Shapes.** `ShapePath` and `PathAngleArc` describe the arcs. Because the arc is a binding on `value`,
there is no repaint code. `Shape.CurveRenderer` draws smooth curves on the GPU. Qt falls back to
another renderer if needed, for example with the software backend.

**QQuickPaintedItem.** A C++ class with `QML_ELEMENT` and a `paint(QPainter*)` override. The setter calls
`update()` to ask for a new paint. `QPainter` angles are in 1/16 degree and counter-clockwise, so the
gauge uses negative values.

**Which one?** Start with Shapes for vector graphics: it needs the least code and animates well. Use
`QQuickPaintedItem` when you need `QPainter` features. Use `Canvas` for small, simple or ported
drawings. For many thousands of moving elements or a chart with a lot of data, write a scene graph
item (lesson 19 does this for the real-time chart).

**Test.** The Qt Test program draws the painted item into a `QImage` and checks the pixels. The QML test
checks that all three gauges follow the slider value. Whether the three drawings look the same was
checked with the screenshot, by eye.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson06
    BACKEND_SOURCES backend/painted_gauge.cpp backend/painted_gauge.hpp
    QML_FILES qml/Main.qml qml/CanvasGauge.qml qml/ShapeGauge.qml
    BACKEND_TESTS tests/painted_gauge_test.cpp
    QML_TEST_DIR tests)
```

#### `main.cpp`

```cpp
// Lesson 06: Custom drawing
//
// Draws the same gauge three ways: with Canvas, with Qt Quick Shapes and with
// a C++ QQuickPaintedItem.

#include "common/ui/app_support.hpp"

#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <print>

int main(int argc, char* argv[])
{
    QGuiApplication app{argc, argv};
    tutorial::useBasicStyle();

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] {
            std::println(stderr, "The QML file could not be loaded");
            QCoreApplication::exit(1);
        },
        Qt::QueuedConnection);
    engine.loadFromModule("Lesson06", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `backend/painted_gauge.cpp`

```cpp
#include "backend/painted_gauge.hpp"

#include <QPainter>
#include <QPen>

#include <algorithm>

PaintedGauge::PaintedGauge(QQuickItem* parent)
    : QQuickPaintedItem{parent}
{
    setAntialiasing(true);
}

double PaintedGauge::value() const
{
    return m_value;
}

void PaintedGauge::setValue(double value)
{
    value = std::clamp(value, 0.0, 100.0);
    if (m_value == value) {
        return;
    }
    m_value = value;
    emit valueChanged();
    update();  // asks the scene graph to call paint() again
}

QColor PaintedGauge::color() const
{
    return m_color;
}

void PaintedGauge::setColor(const QColor& color)
{
    if (m_color == color) {
        return;
    }
    m_color = color;
    emit colorChanged();
    update();
}

void PaintedGauge::paint(QPainter* painter)
{
    constexpr double lineWidth = 16.0;
    const double side = std::min(width(), height()) - lineWidth;
    const QRectF rect{(width() - side) / 2.0, (height() - side) / 2.0, side, side};

    painter->setRenderHint(QPainter::Antialiasing);

    // QPainter counts angles in 1/16 degree, counter-clockwise from 3 o'clock.
    // The gauge starts at the bottom left (135 degrees clockwise) and sweeps 270 degrees.
    constexpr int start = -135 * 16;
    QPen pen{QColor{QStringLiteral("#d9e0e7")}, lineWidth};
    pen.setCapStyle(Qt::RoundCap);
    painter->setPen(pen);
    painter->drawArc(rect, start, -270 * 16);

    pen.setColor(m_color);
    painter->setPen(pen);
    painter->drawArc(rect, start, static_cast<int>(-270.0 * 16.0 * m_value / 100.0));

    QFont font = painter->font();
    font.setPixelSize(static_cast<int>(side / 5.0));
    font.setBold(true);
    painter->setFont(font);
    painter->setPen(QColor{QStringLiteral("#1c2733")});
    painter->drawText(rect, Qt::AlignCenter, QString::number(m_value, 'f', 0));
}
```

#### `backend/painted_gauge.hpp`

```cpp
#pragma once

// A round gauge drawn with QPainter. QQuickPaintedItem draws into an image
// (or a framebuffer) and the scene graph shows the result as a texture.

#include <QColor>
#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

class PaintedGauge : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(double value READ value WRITE setValue NOTIFY valueChanged)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY colorChanged)

public:
    explicit PaintedGauge(QQuickItem* parent = nullptr);

    double value() const;
    // The value is kept between 0 and 100.
    void setValue(double value);
    QColor color() const;
    void setColor(const QColor& color);

    void paint(QPainter* painter) override;

signals:
    void valueChanged();
    void colorChanged();

private:
    double m_value = 0.0;
    QColor m_color{QStringLiteral("#1f5fbf")};
};
```

#### `qml/CanvasGauge.qml`

```qml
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
```

#### `qml/Main.qml`

```qml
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
```

#### `qml/ShapeGauge.qml`

```qml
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
```

#### `tests/painted_gauge_test.cpp`

```cpp
// PaintedGauge test
//
// Checks the value limits and that paint() really draws something.

#include "backend/painted_gauge.hpp"

#include <QImage>
#include <QPainter>
#include <QSignalSpy>
#include <QTest>

class PaintedGaugeTest : public QObject {
    Q_OBJECT

private slots:
    void valueIsLimited()
    {
        PaintedGauge gauge;
        gauge.setValue(150.0);
        QCOMPARE(gauge.value(), 100.0);
        gauge.setValue(-5.0);
        QCOMPARE(gauge.value(), 0.0);
    }

    void signalOnlyOnChange()
    {
        PaintedGauge gauge;
        QSignalSpy spy{&gauge, &PaintedGauge::valueChanged};
        gauge.setValue(30.0);
        gauge.setValue(30.0);
        QCOMPARE(spy.count(), 1);
    }

    void paintDrawsPixels()
    {
        PaintedGauge gauge;
        gauge.setSize(QSizeF{200, 200});
        gauge.setValue(80.0);

        QImage image{200, 200, QImage::Format_ARGB32_Premultiplied};
        image.fill(Qt::transparent);
        QPainter painter{&image};
        gauge.paint(&painter);
        painter.end();

        int drawn = 0;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                drawn += qAlpha(image.pixel(x, y)) > 0 ? 1 : 0;
            }
        }
        QVERIFY(drawn > 1000);
        // The middle of the arc ring is at the top, so the top center is drawn.
        QVERIFY(qAlpha(image.pixel(100, 8)) > 0);
    }
};

QTEST_MAIN(PaintedGaugeTest)
#include "painted_gauge_test.moc"
```

#### `tests/tst_drawing.qml`

```qml
import QtQuick
import QtTest
import Lesson06

TestCase {
    id: testCase

    name: "CustomDrawing"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_all_gauges_follow_the_value() {
        const window = createTemporaryObject(windowComponent, testCase)
        window.value = 40
        compare(findChild(window.contentItem, "canvasGauge").value, 40)
        compare(findChild(window.contentItem, "shapeGauge").value, 40)
        compare(findChild(window.contentItem, "paintedGauge").value, 40)
    }

    function test_painted_gauge_limits_value() {
        const window = createTemporaryObject(windowComponent, testCase)
        window.value = 250
        compare(findChild(window.contentItem, "paintedGauge").value, 100)
    }
}
```

## Reference

- Headers: `<QQuickPaintedItem>`, `<QPainter>`, `<QPen>`, `<QtQml/qqmlregistration.h>`
- QML types: `Canvas`, `Shape`, `ShapePath`, `PathAngleArc`, `Slider`
- Qt modules: Qt Quick, Qt Quick Shapes, Qt Gui, Qt Test
- C++ standard: C++23
