#pragma once

// The model of both versions. It owns a tasks::TaskList and shows it as a
// list model. Its change methods are plain C++ methods, not Q_INVOKABLE, so
// QML cannot call them. Only a controller or a view model changes the model.

#include "core/task_list.hpp"

#include <QAbstractListModel>
#include <QString>
#include <QtQml/qqmlregistration.h>

class TaskModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(int openCount READ openCount NOTIFY changed)

public:
    enum Role { TitleRole = Qt::UserRole + 1, DoneRole };

    explicit TaskModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const;
    int openCount() const;

    bool addTask(const QString& title);
    bool toggleTask(int row);
    bool removeTask(int row);
    void clearDone();

signals:
    // Emitted after every change. Views update from this signal.
    void changed();

private:
    tasks::TaskList m_tasks;
};
