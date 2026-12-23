#include "backend/book_model.hpp"

BookModel::BookModel(QObject* parent)
    : QAbstractListModel{parent}
    , m_library{library::Library::withSampleBooks()}
{
}

int BookModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_library.size());
}

QVariant BookModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount()) {
        return {};
    }
    const library::Book& book = m_library.at(static_cast<std::size_t>(index.row()));
    switch (role) {
    case TitleRole:
    case Qt::DisplayRole:
        return QString::fromStdString(book.title);
    case AuthorRole:
        return QString::fromStdString(book.author);
    case PagesRole:
        return book.pages;
    case ReadRole:
        return book.read;
    default:
        return {};
    }
}

bool BookModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || role != ReadRole) {
        return false;
    }
    if (!m_library.setRead(static_cast<std::size_t>(index.row()), value.toBool())) {
        return false;
    }
    emit dataChanged(index, index, {ReadRole});
    return true;
}

Qt::ItemFlags BookModel::flags(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }
    return QAbstractListModel::flags(index) | Qt::ItemIsEditable;
}

QHash<int, QByteArray> BookModel::roleNames() const
{
    return {
        {TitleRole, "title"},
        {AuthorRole, "author"},
        {PagesRole, "pages"},
        {ReadRole, "read"},
    };
}

bool BookModel::removeRows(int row, int count, const QModelIndex& parent)
{
    if (parent.isValid() || count != 1 || row < 0 || row >= rowCount()) {
        return false;
    }
    beginRemoveRows({}, row, row);
    m_library.remove(static_cast<std::size_t>(row));
    endRemoveRows();
    emit countChanged();
    return true;
}

int BookModel::count() const
{
    return rowCount();
}

int BookModel::totalPages() const
{
    return m_library.totalPages();
}

void BookModel::add(const QString& title, const QString& author, int pages)
{
    const int row = rowCount();
    beginInsertRows({}, row, row);
    m_library.add({title.toStdString(), author.toStdString(), pages, false});
    endInsertRows();
    emit countChanged();
}
