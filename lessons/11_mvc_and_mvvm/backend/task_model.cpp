#include "backend/task_model.hpp"

TaskModel::TaskModel(QObject* parent)
    : QAbstractListModel{parent}
    , m_tasks{tasks::TaskList::withSampleTasks()}
{
}

int TaskModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_tasks.size());
}

QVariant TaskModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount()) {
        return {};
    }
    const tasks::Task& task = m_tasks.at(static_cast<std::size_t>(index.row()));
    switch (role) {
    case TitleRole:
    case Qt::DisplayRole:
        return QString::fromStdString(task.title);
    case DoneRole:
        return task.done;
    default:
        return {};
    }
}

QHash<int, QByteArray> TaskModel::roleNames() const
{
    return {{TitleRole, "title"}, {DoneRole, "done"}};
}

int TaskModel::count() const
{
    return rowCount();
}

int TaskModel::openCount() const
{
    return static_cast<int>(m_tasks.openCount());
}

bool TaskModel::addTask(const QString& title)
{
    const std::string text = title.toStdString();
    // Ask the core first. begin/endInsertRows must only surround a real change.
    if (!tasks::TaskList::isValidTitle(text)) {
        return false;
    }
    const int row = rowCount();
    beginInsertRows({}, row, row);
    m_tasks.add(text);
    endInsertRows();
    emit changed();
    return true;
}

bool TaskModel::toggleTask(int row)
{
    if (row < 0 || !m_tasks.toggle(static_cast<std::size_t>(row))) {
        return false;
    }
    emit dataChanged(index(row), index(row), {DoneRole});
    emit changed();
    return true;
}

bool TaskModel::removeTask(int row)
{
    if (row < 0 || row >= rowCount()) {
        return false;
    }
    beginRemoveRows({}, row, row);
    m_tasks.remove(static_cast<std::size_t>(row));
    endRemoveRows();
    emit changed();
    return true;
}

void TaskModel::clearDone()
{
    beginResetModel();
    const std::size_t removed = m_tasks.removeDone();
    endResetModel();
    if (removed > 0) {
        emit changed();
    }
}
