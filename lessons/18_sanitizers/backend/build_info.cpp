#include "backend/build_info.hpp"

BuildInfo::BuildInfo(QObject* parent)
    : QObject{parent}
{
}

QString BuildInfo::sanitizer() const
{
#if defined(__SANITIZE_ADDRESS__)
    return QStringLiteral("AddressSanitizer");
#elif defined(__SANITIZE_THREAD__)
    return QStringLiteral("ThreadSanitizer");
#else
    return QStringLiteral("none");
#endif
}

bool BuildInfo::demosEnabled() const
{
    return TUTORIAL_SANITIZER_DEMOS;
}
