#include "backend/sparkline.hpp"

#include <QSGFlatColorMaterial>
#include <QSGGeometry>
#include <QSGGeometryNode>

#include <algorithm>

Sparkline::Sparkline(QQuickItem* parent)
    : QQuickItem{parent}
{
    setFlag(ItemHasContents, true);
}

QList<qreal> Sparkline::values() const
{
    return m_values;
}

void Sparkline::setValues(const QList<qreal>& values)
{
    if (m_values == values) {
        return;
    }
    m_values = values;
    emit valuesChanged();
    update();
}

QColor Sparkline::lineColor() const
{
    return m_color;
}

void Sparkline::setLineColor(const QColor& color)
{
    if (m_color == color) {
        return;
    }
    m_color = color;
    emit lineColorChanged();
    update();
}

// Runs on the render thread while the GUI thread waits, so `m_values` is stable here.
QSGNode* Sparkline::updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData*)
{
    auto* node = static_cast<QSGGeometryNode*>(oldNode);
    const qsizetype count = m_values.size();
    if (count < 2) {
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

    const auto [lowest, highest] = std::ranges::minmax(m_values);
    const qreal span = std::max(highest - lowest, 1.0e-9);
    geometry->allocate(static_cast<int>(count));
    QSGGeometry::Point2D* points = geometry->vertexDataAsPoint2D();
    for (qsizetype i = 0; i < count; ++i) {
        const qreal x = width() * static_cast<qreal>(i) / static_cast<qreal>(count - 1);
        const qreal y = height() * (1.0 - (m_values[i] - lowest) / span);
        points[i].set(static_cast<float>(x), static_cast<float>(y));
    }
    material->setColor(m_color);
    node->markDirty(QSGNode::DirtyGeometry | QSGNode::DirtyMaterial);
    return node;
}
