#pragma once

// A small line chart without axes. It draws the list of numbers in `values`
// as one line strip in the scene graph, scaled to the smallest and the largest value.

#include <QColor>
#include <QList>
#include <QQuickItem>
#include <QtQml/qqmlregistration.h>

class Sparkline : public QQuickItem {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QList<qreal> values READ values WRITE setValues NOTIFY valuesChanged)
    Q_PROPERTY(QColor lineColor READ lineColor WRITE setLineColor NOTIFY lineColorChanged)

public:
    explicit Sparkline(QQuickItem* parent = nullptr);

    QList<qreal> values() const;
    void setValues(const QList<qreal>& values);
    QColor lineColor() const;
    void setLineColor(const QColor& color);

signals:
    void valuesChanged();
    void lineColorChanged();

protected:
    QSGNode* updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData* data) override;

private:
    QList<qreal> m_values;
    QColor m_color{0x1f, 0x5f, 0xbf};
};
