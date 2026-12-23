#pragma once

// A list model for QML. It adapts library::Library to Qt's model/view classes.
// The model owns the data and tells every view about each change with the
// begin/end calls, so a ListView can update only the rows that changed.

#include "core/library.hpp"

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

class BookModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int totalPages READ totalPages NOTIFY countChanged)

public:
    enum Role { TitleRole = Qt::UserRole + 1, AuthorRole, PagesRole, ReadRole };
    Q_ENUM(Role)

    explicit BookModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role) override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    QHash<int, QByteArray> roleNames() const override;
    bool removeRows(int row, int count, const QModelIndex& parent = {}) override;

    int count() const;
    int totalPages() const;

    Q_INVOKABLE void add(const QString& title, const QString& author, int pages);

signals:
    void countChanged();

private:
    library::Library m_library;
};
