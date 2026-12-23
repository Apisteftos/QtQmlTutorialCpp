#include "backend/sensor_view_model.hpp"

SensorViewModel::SensorViewModel(QObject* parent)
    : QObject{parent}
{
    m_timer.setInterval(500);
    connect(&m_timer, &QTimer::timeout, this, &SensorViewModel::sampleNow);
}

double SensorViewModel::temperature() const
{
    // QML sees the value in the unit the user has chosen.
    return sensor::convert(m_celsius, m_unit == Celsius ? sensor::Unit::Celsius
                                                        : sensor::Unit::Fahrenheit);
}

int SensorViewModel::sampleCount() const
{
    return static_cast<int>(m_simulator.count());
}

SensorViewModel::Unit SensorViewModel::unit() const
{
    return m_unit;
}

void SensorViewModel::setUnit(Unit unit)
{
    if (m_unit == unit) {
        return;
    }
    m_unit = unit;
    emit unitChanged();
    emit temperatureChanged();
}

bool SensorViewModel::running() const
{
    return m_timer.isActive();
}

void SensorViewModel::setRunning(bool running)
{
    if (m_timer.isActive() == running) {
        return;
    }
    if (running) {
        m_timer.start();
    } else {
        m_timer.stop();
    }
    emit runningChanged();
}

int SensorViewModel::intervalMs() const
{
    return m_timer.interval();
}

void SensorViewModel::setIntervalMs(int intervalMs)
{
    if (intervalMs < 1 || m_timer.interval() == intervalMs) {
        return;
    }
    m_timer.setInterval(intervalMs);
    emit intervalMsChanged();
}

double SensorViewModel::limit() const
{
    return m_limit;
}

void SensorViewModel::setLimit(double limit)
{
    if (m_limit == limit) {
        return;
    }
    m_limit = limit;
    emit limitChanged();
}

void SensorViewModel::sampleNow()
{
    m_celsius = m_simulator.next();
    emit temperatureChanged();
    emit sampleCountChanged();
    if (m_celsius > m_limit) {
        emit limitExceeded(m_celsius);
    }
}

void SensorViewModel::reset()
{
    m_simulator.reset();
    m_celsius = 0.0;
    emit temperatureChanged();
    emit sampleCountChanged();
}
