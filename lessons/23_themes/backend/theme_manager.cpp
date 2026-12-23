#include "backend/theme_manager.hpp"

#include "core/color.hpp"

#include <QtGlobal>

ThemeManager::ThemeManager(QObject* parent)
    : QAbstractListModel{parent}
{
    // The program can start with a theme of your choice. Tests and the screenshots use it.
    const QString wanted = qEnvironmentVariable("TUTORIAL_THEME");
    if (!wanted.isEmpty()) {
        selectByName(wanted);
    }
}

int ThemeManager::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(themes::allThemes().size());
}

QVariant ThemeManager::data(const QModelIndex& index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const themes::Theme& theme = themes::allThemes()[static_cast<std::size_t>(index.row())];
    switch (role) {
    case Qt::DisplayRole:
    case NameRole: return QString::fromStdString(theme.name);
    case DarkRole: return theme.dark;
    case BackgroundRole: return color(theme.background);
    case SurfaceRole: return color(theme.surface);
    case PrimaryRole: return color(theme.primary);
    case TextRole: return color(theme.text);
    default: return {};
    }
}

QHash<int, QByteArray> ThemeManager::roleNames() const
{
    return {
        {NameRole, "themeName"},
        {DarkRole, "isDark"},
        {BackgroundRole, "swatchBackground"},
        {SurfaceRole, "swatchSurface"},
        {PrimaryRole, "swatchPrimary"},
        {TextRole, "swatchText"},
    };
}

int ThemeManager::currentIndex() const
{
    return m_current;
}

void ThemeManager::setCurrentIndex(int index)
{
    if (index < 0 || index >= rowCount() || index == m_current) {
        return;
    }
    m_current = index;
    emit themeChanged();  // one signal: every color property changes at once
}

QString ThemeManager::name() const
{
    return QString::fromStdString(current().name);
}

bool ThemeManager::dark() const
{
    return current().dark;
}

QColor ThemeManager::background() const
{
    return color(current().background);
}

QColor ThemeManager::surface() const
{
    return color(current().surface);
}

QColor ThemeManager::border() const
{
    return color(current().border);
}

QColor ThemeManager::text() const
{
    return color(current().text);
}

QColor ThemeManager::mutedText() const
{
    return color(current().mutedText);
}

QColor ThemeManager::primary() const
{
    return color(current().primary);
}

QColor ThemeManager::primaryText() const
{
    return color(current().primaryText);
}

QColor ThemeManager::warning() const
{
    return color(current().warning);
}

double ThemeManager::textContrast() const
{
    return themes::contrastRatio(current().text, current().background);
}

void ThemeManager::next()
{
    setCurrentIndex((m_current + 1) % rowCount());
}

void ThemeManager::previous()
{
    setCurrentIndex((m_current + rowCount() - 1) % rowCount());
}

bool ThemeManager::selectByName(const QString& name)
{
    for (int i = 0; i < rowCount(); ++i) {
        if (QString::fromStdString(themes::allThemes()[static_cast<std::size_t>(i)].name).compare(name, Qt::CaseInsensitive) == 0) {
            setCurrentIndex(i);
            return true;
        }
    }
    return false;
}

const themes::Theme& ThemeManager::current() const
{
    return themes::allThemes()[static_cast<std::size_t>(m_current)];
}

QColor ThemeManager::color(const std::string& hex)
{
    return QColor{QString::fromStdString(hex)};
}
