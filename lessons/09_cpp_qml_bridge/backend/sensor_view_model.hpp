#pragma once

// The view model for the sensor view. It owns a core::Simulator, turns its
// readings into properties and tells QML about changes with signals.

#include "core/sensor.hpp"

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class SensorViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(double temperature READ temperature NOTIFY temperatureChanged)
    Q_PROPERTY(int sampleCount READ sampleCount NOTIFY sampleCountChanged)
    Q_PROPERTY(Unit unit READ unit WRITE setUnit NOTIFY unitChanged)
    Q_PROPERTY(bool running READ running WRITE setRunning NOTIFY runningChanged)
    Q_PROPERTY(int intervalMs READ intervalMs WRITE setIntervalMs NOTIFY intervalMsChanged)
    Q_PROPERTY(double limit READ limit WRITE setLimit NOTIFY limitChanged)

public:
    enum Unit { Celsius, Fahrenheit };
    Q_ENUM(Unit)

    explicit SensorViewModel(QObject* parent = nullptr);

    double temperature() const;
    int sampleCount() const;
    Unit unit() const;
    void setUnit(Unit unit);
    bool running() const;
    void setRunning(bool running);
    int intervalMs() const;
    void setIntervalMs(int intervalMs);
    double limit() const;
    void setLimit(double limit);

    // Takes one reading now, whether or not the timer runs.
    Q_INVOKABLE void sampleNow();
    Q_INVOKABLE void reset();

signals:
    void temperatureChanged();
    void sampleCountChanged();
    void unitChanged();
    void runningChanged();
    void intervalMsChanged();
    void limitChanged();
    // Emitted when a reading is above the limit. The value is in Celsius.
    void limitExceeded(double celsius);

private:
    sensor::Simulator m_simulator;
    QTimer m_timer;
    double m_celsius = 0.0;
    Unit m_unit = Celsius;
    double m_limit = 24.0;
};
