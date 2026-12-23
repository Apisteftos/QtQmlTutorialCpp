#include "backend/task_controller.hpp"

TaskController::TaskController(QObject* parent)
    : QObject{parent}
{
}

TaskModel* TaskController::model() const
{
    return m_model;
}

void TaskController::setModel(TaskModel* model)
{
    if (m_model == model) {
        return;
    }
    m_model = model;
    emit modelChanged();
}

void TaskController::addTask(const QString& title)
{
    if (m_model) {
        m_model->addTask(title);
    }
}

void TaskController::toggleTask(int row)
{
    if (m_model) {
        m_model->toggleTask(row);
    }
}

void TaskController::removeTask(int row)
{
    if (m_model) {
        m_model->removeTask(row);
    }
}

void TaskController::clearDone()
{
    if (m_model) {
        m_model->clearDone();
    }
}
