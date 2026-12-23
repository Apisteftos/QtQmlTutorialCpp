#include "backend/processor.hpp"

#include <QLoggingCategory>

#include <cmath>

// One category per part of the program. Info is the lowest level that is on
// by default, so qCDebug() messages stay quiet until someone asks for them.
Q_LOGGING_CATEGORY(lcSensor, "lesson15.sensor", QtInfoMsg)

Processor::Processor(QObject* parent)
    : QObject{parent}
{
}

int Processor::processed() const
{
    return m_processed;
}

double Processor::limit() const
{
    return m_limit;
}

void Processor::setLimit(double limit)
{
    if (m_limit == limit) {
        return;
    }
    m_limit = limit;
    emit limitChanged();
}

void Processor::process(double value)
{
    qCDebug(lcSensor) << "processing" << value;
    if (!std::isfinite(value) || value < 0.0) {
        qCWarning(lcSensor) << "ignored invalid value" << value;
        return;
    }
    ++m_processed;
    emit processedChanged();
    if (value > m_limit) {
        qCInfo(lcSensor) << "value" << value << "is above the limit" << m_limit;
    }
}
