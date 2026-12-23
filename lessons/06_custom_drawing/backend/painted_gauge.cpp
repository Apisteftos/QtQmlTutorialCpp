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
