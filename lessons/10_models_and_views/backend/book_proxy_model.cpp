#include "backend/book_proxy_model.hpp"

#include "backend/book_model.hpp"

BookProxyModel::BookProxyModel(QObject* parent)
    : QSortFilterProxyModel{parent}
{
    // The view must be told when the number of visible rows changes.
    connect(this, &QAbstractItemModel::rowsInserted, this, &BookProxyModel::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &BookProxyModel::countChanged);
    connect(this, &QAbstractItemModel::modelReset, this, &BookProxyModel::countChanged);
    connect(this, &QAbstractItemModel::layoutChanged, this, &BookProxyModel::countChanged);
}

QString BookProxyModel::searchText() const
{
    return m_searchText;
}

void BookProxyModel::setSearchText(const QString& text)
{
    if (m_searchText == text) {
        return;
    }
    m_searchText = text;
    invalidateFilter();
    emit searchTextChanged();
    emit countChanged();
}

int BookProxyModel::count() const
{
    return rowCount();
}

void BookProxyModel::removeBook(int proxyRow)
{
    if (sourceModel() == nullptr) {
        return;
    }
    const QModelIndex source = mapToSource(index(proxyRow, 0));
    if (source.isValid()) {
        sourceModel()->removeRows(source.row(), 1);
    }
}

bool BookProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const
{
    if (m_searchText.isEmpty()) {
        return true;
    }
    const QModelIndex row = sourceModel()->index(sourceRow, 0, sourceParent);
    const QString title = sourceModel()->data(row, BookModel::TitleRole).toString();
    const QString author = sourceModel()->data(row, BookModel::AuthorRole).toString();
    return title.contains(m_searchText, Qt::CaseInsensitive)
        || author.contains(m_searchText, Qt::CaseInsensitive);
}
