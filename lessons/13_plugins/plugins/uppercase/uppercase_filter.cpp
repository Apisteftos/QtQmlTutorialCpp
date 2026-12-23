#include "plugins/uppercase/uppercase_filter.hpp"

QString UppercaseFilter::name() const
{
    return QStringLiteral("Uppercase");
}

QString UppercaseFilter::apply(const QString& text) const
{
    return text.toUpper();
}
