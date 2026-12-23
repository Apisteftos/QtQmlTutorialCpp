#pragma once

// A line chart that is one item of the scene graph: no Qt Charts, no Qt Graphs.
// It reads the history of a SignalViewModel and draws it as one line strip.

#include "backend/signal_view_model.hpp"

#include <QColor>
#include <QPointer>
#include <QQuickItem>
#include <QtQml/qqmlregistration.h>

class LineChart : public QQuickItem {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(SignalViewModel* source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(QColor lineColor READ lineColor WRITE setLineColor NOTIFY lineColorChanged)
    Q_PROPERTY(double minimum READ minimum WRITE setMinimum NOTIFY rangeChanged)
    Q_PROPERTY(double maximum READ maximum WRITE setMaximum NOTIFY rangeChanged)
    Q_PROPERTY(int pointCount READ pointCount NOTIFY pointCountChanged)

public:
    explicit LineChart(QQuickItem* parent = nullptr);

    SignalViewModel* source() const;
    void setSource(SignalViewModel* source);
    QColor lineColor() const;
    void setLineColor(const QColor& color);
    double minimum() const;
    void setMinimum(double value);
    double maximum() const;
    void setMaximum(double value);
    int pointCount() const;

signals:
    void sourceChanged();
    void lineColorChanged();
    void rangeChanged();
    void pointCountChanged();

protected:
    QSGNode* updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData* data) override;

private:
    QPointer<SignalViewModel> m_source;
    QColor m_color{0x1f, 0x5f, 0xbf};
    double m_minimum = -1.5;
    double m_maximum = 1.5;
};
