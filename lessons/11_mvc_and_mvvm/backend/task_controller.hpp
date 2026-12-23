#pragma once

// The controller of the MVC version. The view sends every user action here.
// The controller changes the model. It does not update the view: the view
// listens to the signals of the model.

#include "backend/task_model.hpp"

#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

class TaskController : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(TaskModel* model READ model WRITE setModel NOTIFY modelChanged)

public:
    explicit TaskController(QObject* parent = nullptr);

    TaskModel* model() const;
    void setModel(TaskModel* model);

    Q_INVOKABLE void addTask(const QString& title);
    Q_INVOKABLE void toggleTask(int row);
    Q_INVOKABLE void removeTask(int row);
    Q_INVOKABLE void clearDone();

signals:
    void modelChanged();

private:
    QPointer<TaskModel> m_model;
};
