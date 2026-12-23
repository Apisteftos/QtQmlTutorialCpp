#pragma once

// Does some work on values and logs about it with a logging category.

#include <QObject>
#include <QtQml/qqmlregistration.h>

class Processor : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int processed READ processed NOTIFY processedChanged)
    Q_PROPERTY(double limit READ limit WRITE setLimit NOTIFY limitChanged)

public:
    explicit Processor(QObject* parent = nullptr);

    int processed() const;
    double limit() const;
    void setLimit(double limit);

    // Negative and non-finite values are refused with a warning.
    Q_INVOKABLE void process(double value);

signals:
    void processedChanged();
    void limitChanged();

private:
    int m_processed = 0;
    double m_limit = 50.0;
};
