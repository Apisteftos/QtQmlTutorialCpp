#include "plugins/reverse/reverse_filter.hpp"

#include <algorithm>

QString ReverseFilter::name() const
{
    return QStringLiteral("Reverse");
}

QString ReverseFilter::apply(const QString& text) const
{
    // Reverse by code points, so characters outside the basic plane stay intact.
    std::u32string codePoints = text.toStdU32String();
    std::ranges::reverse(codePoints);
    return QString::fromStdU32String(codePoints);
}
