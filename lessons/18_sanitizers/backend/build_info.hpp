#pragma once

// Tells which sanitizer this build uses. The compiler defines
// __SANITIZE_ADDRESS__ or __SANITIZE_THREAD__ when it is switched on.

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class BuildInfo : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString sanitizer READ sanitizer CONSTANT)
    Q_PROPERTY(bool demosEnabled READ demosEnabled CONSTANT)

public:
    explicit BuildInfo(QObject* parent = nullptr);

    QString sanitizer() const;
    bool demosEnabled() const;
};
