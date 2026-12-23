#include "backend/task_view_model.hpp"

TaskViewModel::TaskViewModel(QObject* parent)
    : QObject{parent}
{
    connect(&m_model, &TaskModel::changed, this, &TaskViewModel::summaryChanged);
}

QAbstractItemModel* TaskViewModel::tasks()
{
    return &m_model;
}

QString TaskViewModel::newTitle() const
{
    return m_newTitle;
}

void TaskViewModel::setNewTitle(const QString& title)
{
    if (m_newTitle == title) {
        return;
    }
    m_newTitle = title;
    emit newTitleChanged();
}

bool TaskViewModel::canAdd() const
{
    return !m_newTitle.trimmed().isEmpty();
}

QString TaskViewModel::summary() const
{
    return tr("%1 of %2 tasks open").arg(m_model.openCount()).arg(m_model.count());
}

void TaskViewModel::add()
{
    if (canAdd() && m_model.addTask(m_newTitle)) {
        setNewTitle({});
    }
}

void TaskViewModel::toggle(int row)
{
    m_model.toggleTask(row);
}

void TaskViewModel::remove(int row)
{
    m_model.removeTask(row);
}

void TaskViewModel::clearDone()
{
    m_model.clearDone();
}
