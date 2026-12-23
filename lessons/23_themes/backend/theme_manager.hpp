#pragma once

// The theme manager. It is a singleton in QML: every QML file can use
// ThemeManager.background, ThemeManager.text and so on, and all of them change
// together when the current theme changes. It is also the list model of the
// themes, for the list on the screen.

#include "core/themes.hpp"

#include <QAbstractListModel>
#include <QColor>
#include <QString>
#include <QtQml/qqmlregistration.h>

class ThemeManager : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY themeChanged)
    Q_PROPERTY(QString name READ name NOTIFY themeChanged)
    Q_PROPERTY(bool dark READ dark NOTIFY themeChanged)
    Q_PROPERTY(QColor background READ background NOTIFY themeChanged)
    Q_PROPERTY(QColor surface READ surface NOTIFY themeChanged)
    Q_PROPERTY(QColor border READ border NOTIFY themeChanged)
    Q_PROPERTY(QColor text READ text NOTIFY themeChanged)
    Q_PROPERTY(QColor mutedText READ mutedText NOTIFY themeChanged)
    Q_PROPERTY(QColor primary READ primary NOTIFY themeChanged)
    Q_PROPERTY(QColor primaryText READ primaryText NOTIFY themeChanged)
    Q_PROPERTY(QColor warning READ warning NOTIFY themeChanged)
    Q_PROPERTY(double textContrast READ textContrast NOTIFY themeChanged)

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        DarkRole,
        BackgroundRole,
        SurfaceRole,
        PrimaryRole,
        TextRole,
    };

    explicit ThemeManager(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int currentIndex() const;
    // An index outside the list is ignored.
    void setCurrentIndex(int index);
    QString name() const;
    bool dark() const;
    QColor background() const;
    QColor surface() const;
    QColor border() const;
    QColor text() const;
    QColor mutedText() const;
    QColor primary() const;
    QColor primaryText() const;
    QColor warning() const;
    // The contrast ratio of the text on the background, for example 13.5.
    double textContrast() const;

    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    // Chooses a theme by its name, without regard to upper and lower case.
    Q_INVOKABLE bool selectByName(const QString& name);

signals:
    void themeChanged();

private:
    const themes::Theme& current() const;
    static QColor color(const std::string& hex);

    int m_current = 0;
};
