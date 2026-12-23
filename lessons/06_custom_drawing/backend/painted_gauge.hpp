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
