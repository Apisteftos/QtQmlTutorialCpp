// MVVM test
//
// The view model is tested like any QObject: no QML is needed, because it
// never refers to QML items.

#include "backend/task_view_model.hpp"

#include <QSignalSpy>
#include <QTest>

class MvvmTest : public QObject {
    Q_OBJECT

private slots:
    void canAddFollowsTheText()
    {
        TaskViewModel viewModel;
        QVERIFY(!viewModel.canAdd());
        viewModel.setNewTitle(QStringLiteral("  "));
        QVERIFY(!viewModel.canAdd());
        viewModel.setNewTitle(QStringLiteral("Water the plants"));
        QVERIFY(viewModel.canAdd());
    }

    void addUsesAndClearsTheText()
    {
        TaskViewModel viewModel;
        QSignalSpy summary{&viewModel, &TaskViewModel::summaryChanged};
        viewModel.setNewTitle(QStringLiteral("Water the plants"));
        viewModel.add();
        QCOMPARE(viewModel.newTitle(), QString{});
        QCOMPARE(viewModel.tasks()->rowCount(), 3);
        QCOMPARE(viewModel.summary(), QStringLiteral("2 of 3 tasks open"));
        QCOMPARE(summary.count(), 1);
    }

    void addWithoutTextDoesNothing()
    {
        TaskViewModel viewModel;
        viewModel.add();
        QCOMPARE(viewModel.tasks()->rowCount(), 2);
    }

    void commands()
    {
        TaskViewModel viewModel;
        viewModel.toggle(0);
        QCOMPARE(viewModel.summary(), QStringLiteral("0 of 2 tasks open"));
        viewModel.clearDone();
        QCOMPARE(viewModel.tasks()->rowCount(), 0);
        viewModel.remove(0);
    }
};

QTEST_GUILESS_MAIN(MvvmTest)
#include "mvvm_test.moc"
