#pragma once

// The "Reverse" plugin.

#include "backend/text_filter_interface.hpp"

#include <QObject>

class ReverseFilter : public QObject, public TextFilterInterface {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID TextFilterInterface_iid FILE "reverse_filter.json")
    Q_INTERFACES(TextFilterInterface)

public:
    QString name() const override;
    QString apply(const QString& text) const override;
};
