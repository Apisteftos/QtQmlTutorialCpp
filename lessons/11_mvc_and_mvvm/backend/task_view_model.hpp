#pragma once

// The view model of the MVVM version. The view binds to its properties and
// calls its commands. It holds the state of the screen too: the text being
// typed, whether "Add" is allowed and the summary text. It never refers to a
// QML item.

#include "backend/task_model.hpp"

#include <QAbstractItemModel>
#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class TaskViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QAbstractItemModel* tasks READ tasks CONSTANT)
    Q_PROPERTY(QString newTitle READ newTitle WRITE setNewTitle NOTIFY newTitleChanged)
    Q_PROPERTY(bool canAdd READ canAdd NOTIFY newTitleChanged)
    Q_PROPERTY(QString summary READ summary NOTIFY summaryChanged)

public:
    explicit TaskViewModel(QObject* parent = nullptr);

    QAbstractItemModel* tasks();
    QString newTitle() const;
    void setNewTitle(const QString& title);
    bool canAdd() const;
    QString summary() const;

    // Commands
    Q_INVOKABLE void add();
    Q_INVOKABLE void toggle(int row);
    Q_INVOKABLE void remove(int row);
    Q_INVOKABLE void clearDone();

signals:
    void newTitleChanged();
    void summaryChanged();

private:
    TaskModel m_model;
    QString m_newTitle;
};
