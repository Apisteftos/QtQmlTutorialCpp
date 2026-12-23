#pragma once

// Filters the books by a search text. The proxy sits between the model and
// the view, so the model itself never changes.

#include <QSortFilterProxyModel>
#include <QtQml/qqmlregistration.h>

class BookProxyModel : public QSortFilterProxyModel {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    explicit BookProxyModel(QObject* parent = nullptr);

    QString searchText() const;
    void setSearchText(const QString& text);
    int count() const;

    // Removes a row that is given in proxy (view) numbers.
    Q_INVOKABLE void removeBook(int proxyRow);

signals:
    void searchTextChanged();
    void countChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

private:
    QString m_searchText;
};
