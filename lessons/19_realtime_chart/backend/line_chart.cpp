#include "backend/line_chart.hpp"

#include <QSGFlatColorMaterial>
#include <QSGGeometry>
#include <QSGGeometryNode>

#include <algorithm>

LineChart::LineChart(QQuickItem* parent)
    : QQuickItem{parent}
{
    setFlag(ItemHasContents, true);
}

SignalViewModel* LineChart::source() const
{
    return m_source;
}

void LineChart::setSource(SignalViewModel* source)
{
    if (m_source == source) {
        return;
    }
    if (m_source) {
        disconnect(m_source, nullptr, this, nullptr);
    }
    m_source = source;
    if (m_source) {
        connect(m_source, &SignalViewModel::frameReady, this, [this] {
            emit pointCountChanged();
            update();  // asks for a new updatePaintNode() call before the next frame
        });
    }
    emit sourceChanged();
    emit pointCountChanged();
    update();
}

QColor LineChart::lineColor() const
{
    return m_color;
}

void LineChart::setLineColor(const QColor& color)
{
    if (m_color == color) {
        return;
    }
    m_color = color;
    emit lineColorChanged();
    update();
}

double LineChart::minimum() const
{
    return m_minimum;
}

void LineChart::setMinimum(double value)
{
    if (m_minimum == value) {
        return;
    }
    m_minimum = value;
    emit rangeChanged();
    update();
}

double LineChart::maximum() const
{
    return m_maximum;
}

void LineChart::setMaximum(double value)
{
    if (m_maximum == value) {
        return;
    }
    m_maximum = value;
    emit rangeChanged();
    update();
}

int LineChart::pointCount() const
{
    return m_source ? static_cast<int>(m_source->history().size()) : 0;
}

// Called on the render thread while the GUI thread waits, so the history of the
// view model cannot change during this call. That is why it may read it directly.
QSGNode* LineChart::updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData*)
{
    auto* node = static_cast<QSGGeometryNode*>(oldNode);
    const std::size_t count = m_source ? m_source->history().size() : 0;
    if (count < 2 || m_maximum <= m_minimum) {
        delete node;
        return nullptr;
    }

    QSGGeometry* geometry = nullptr;
    QSGFlatColorMaterial* material = nullptr;
    if (!node) {
        node = new QSGGeometryNode;
        geometry = new QSGGeometry{QSGGeometry::defaultAttributes_Point2D(), 0};
        geometry->setDrawingMode(QSGGeometry::DrawLineStrip);
        geometry->setLineWidth(2.0f);
        material = new QSGFlatColorMaterial;
        node->setGeometry(geometry);
        node->setMaterial(material);
        node->setFlag(QSGNode::OwnsGeometry);
        node->setFlag(QSGNode::OwnsMaterial);
    } else {
        geometry = node->geometry();
        material = static_cast<QSGFlatColorMaterial*>(node->material());
    }

    const live::History& history = m_source->history();
    geometry->allocate(static_cast<int>(count));
    QSGGeometry::Point2D* points = geometry->vertexDataAsPoint2D();
    // The chart always shows the whole history width. The newest point is on the right.
    const double step = width() / static_cast<double>(history.capacity() - 1);
    const double offset = width() - step * static_cast<double>(count - 1);
    for (std::size_t i = 0; i < count; ++i) {
        const double fraction = (history.at(i) - m_minimum) / (m_maximum - m_minimum);
        const double y = (1.0 - std::clamp(fraction, 0.0, 1.0)) * height();
        points[i].set(static_cast<float>(offset + step * static_cast<double>(i)), static_cast<float>(y));
    }
    material->setColor(m_color);

    node->markDirty(QSGNode::DirtyGeometry | QSGNode::DirtyMaterial);
    return node;
}
