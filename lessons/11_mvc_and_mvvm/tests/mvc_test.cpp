// MVC test
//
// The controller changes the model, and the model announces the change.

#include "backend/task_controller.hpp"
#include "backend/task_model.hpp"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

class MvcTest : public QObject {
    Q_OBJECT

private slots:
    void modelPassesTheTester()
    {
        TaskModel model;
        QAbstractItemModelTester tester{&model};
        model.addTask(QStringLiteral("One more"));
        model.toggleTask(0);
        model.removeTask(1);
        model.clearDone();
    }

    void controllerChangesTheModel()
    {
        TaskModel model;
        TaskController controller;
        controller.setModel(&model);
        QSignalSpy changed{&model, &TaskModel::changed};

        controller.addTask(QStringLiteral("Third"));
        QCOMPARE(model.count(), 3);
        QCOMPARE(model.openCount(), 2);
        QCOMPARE(changed.count(), 1);

        controller.toggleTask(0);
        QCOMPARE(model.openCount(), 1);

        controller.removeTask(0);
        QCOMPARE(model.count(), 2);
    }

    void blankTitleIsRefused()
    {
        TaskModel model;
        QSignalSpy changed{&model, &TaskModel::changed};
        QVERIFY(!model.addTask(QStringLiteral("   ")));
        QCOMPARE(model.count(), 2);
        QCOMPARE(changed.count(), 0);
    }

    void controllerWithoutModelDoesNothing()
    {
        TaskController controller;
        controller.addTask(QStringLiteral("Nobody listens"));
        controller.clearDone();
    }

    void controllerSurvivesAModelThatIsGone()
    {
        TaskController controller;
        {
            TaskModel model;
            controller.setModel(&model);
        }
        QVERIFY(controller.model() == nullptr);
        controller.removeTask(0);
    }
};

QTEST_GUILESS_MAIN(MvcTest)
#include "mvc_test.moc"
