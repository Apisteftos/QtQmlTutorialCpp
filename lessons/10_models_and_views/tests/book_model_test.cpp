// BookModel test
//
// Checks the model with Qt Test, including the signals a view depends on.

#include "backend/book_model.hpp"
#include "backend/book_proxy_model.hpp"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

class BookModelTest : public QObject {
    Q_OBJECT

private slots:
    void rolesAndData()
    {
        BookModel model;
        QCOMPARE(model.rowCount(), 4);
        QCOMPARE(model.data(model.index(0), BookModel::TitleRole).toString(), QStringLiteral("Dune"));
        QCOMPARE(model.data(model.index(1), BookModel::PagesRole).toInt(), 365);
        QVERIFY(model.data(model.index(0), BookModel::ReadRole).toBool());
        QCOMPARE(model.roleNames().value(BookModel::AuthorRole), QByteArray("author"));
    }

    void passesTheModelTester()
    {
        BookModel model;
        QAbstractItemModelTester tester{&model};
        model.add(QStringLiteral("Emma"), QStringLiteral("Jane Austen"), 474);
        model.removeRows(0, 1);
        model.setData(model.index(0), true, BookModel::ReadRole);
    }

    void addEmitsInsertSignals()
    {
        BookModel model;
        QSignalSpy inserted{&model, &QAbstractItemModel::rowsInserted};
        QSignalSpy count{&model, &BookModel::countChanged};
        model.add(QStringLiteral("Emma"), QStringLiteral("Jane Austen"), 474);
        QCOMPARE(inserted.count(), 1);
        QCOMPARE(inserted.first().at(1).toInt(), 4);
        QCOMPARE(count.count(), 1);
        QCOMPARE(model.count(), 5);
    }

    void setDataEmitsDataChanged()
    {
        BookModel model;
        QSignalSpy changed{&model, &QAbstractItemModel::dataChanged};
        QVERIFY(model.setData(model.index(1), true, BookModel::ReadRole));
        QCOMPARE(changed.count(), 1);
        QVERIFY(!model.setData(model.index(1), QStringLiteral("x"), BookModel::TitleRole));
    }

    void removeRowsChecksTheRange()
    {
        BookModel model;
        QVERIFY(!model.removeRows(10, 1));
        QVERIFY(model.removeRows(3, 1));
        QCOMPARE(model.count(), 3);
    }

    void proxyFiltersTitleAndAuthor()
    {
        BookModel model;
        BookProxyModel proxy;
        proxy.setSourceModel(&model);
        QCOMPARE(proxy.count(), 4);
        proxy.setSearchText(QStringLiteral("sagan"));
        QCOMPARE(proxy.count(), 1);
        proxy.setSearchText(QStringLiteral("HIST"));
        QCOMPARE(proxy.count(), 1);
        proxy.setSearchText(QStringLiteral("nothing like this"));
        QCOMPARE(proxy.count(), 0);
        proxy.setSearchText({});
        QCOMPARE(proxy.count(), 4);
    }

    void proxyRemovesTheRightSourceRow()
    {
        BookModel model;
        BookProxyModel proxy;
        proxy.setSourceModel(&model);
        proxy.setSearchText(QStringLiteral("cosmos"));
        proxy.removeBook(0);
        QCOMPARE(model.count(), 3);
        QCOMPARE(model.data(model.index(1), BookModel::TitleRole).toString(),
                 QStringLiteral("The Histories"));
    }
};

QTEST_GUILESS_MAIN(BookModelTest)
#include "book_model_test.moc"
