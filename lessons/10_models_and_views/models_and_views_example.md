# Lesson 10: Models and views

## Goal

Show a list with `ListView`, write a `QAbstractListModel`, and filter it with a proxy model.

## Screenshot

![Models and views](../../docs/screenshots/10_models_and_views.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_10_models_and_views
./build/debug/bin/lesson_10_models_and_views
```

## Explanation

**Model, view, delegate.** A view (`ListView`) shows the rows of a *model*. For each visible row it creates a *delegate*, an
item that draws one row. The model only provides data and tells the view about changes. The view never
copies the data.

**Kinds of model.** QML accepts a number (a repeat count), a JavaScript array, a `ListModel` written in QML, and a C++
class derived from `QAbstractItemModel`. Use arrays and `ListModel` for small static data. Use C++ when the data
lives in C++ code, is large, changes from threads, or needs validation.

**QAbstractListModel.** `BookModel` implements four things:

1. `rowCount()` says how many rows there are.
2. `data()` returns the value for a row and a *role*.
3. `roleNames()` maps role numbers to the names that QML uses. The delegate reads `title`, `author`, `pages`
   and `read` as `required property` values.
4. `setData()` and `flags()` allow editing a role. The view writes back through them.

**Tell the view.** Every change must be announced. Inserting is `beginInsertRows` + change + `endInsertRows`, removing is
`beginRemoveRows` + `endRemoveRows`, and a changed value is `dataChanged`. Without the calls, the view shows old data
or crashes. `QAbstractItemModelTester` in the test checks many of these rules automatically.

**Core and model.** The data is `library::Library`, plain C++ without Qt. `BookModel` is only an adapter. The same
`Library` could back a command line program.

**Proxy model.** `BookProxyModel` derives from `QSortFilterProxyModel`. It sits between the model and the view and shows only
the rows that match the search text. It can also sort. Rows of a proxy have their own numbers, so `removeBook` maps the row to
the source model with `mapToSource` first. Never use a view row number on the source model.

**Delegates.** The delegate is reused while the user scrolls, so it must not keep state of its own that belongs to the
data. State goes into the model.

**Difference to MVC and MVVM.** Qt's model/view classes are a mechanism for lists and tables. They are not an application
architecture. Lesson 11 shows MVC and MVVM and explains how they relate to this lesson.

**Test.** A core test, a Qt Test program for the model and the proxy, and a QML test for the view.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson10
    CORE_SOURCES core/library.cpp core/library.hpp
    BACKEND_SOURCES backend/book_model.cpp backend/book_model.hpp
                    backend/book_proxy_model.cpp backend/book_proxy_model.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/library_test.cpp
    BACKEND_TESTS tests/book_model_test.cpp
    QML_TEST_DIR tests)
```

#### `main.cpp`

```cpp
// Lesson 10: Models and views
//
// Shows a list of books with a ListView. The model is a C++ QAbstractListModel
// over a plain C++ class, and a proxy model filters it.

#include "common/ui/app_support.hpp"

#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <print>

int main(int argc, char* argv[])
{
    QGuiApplication app{argc, argv};
    tutorial::useBasicStyle();

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] {
            std::println(stderr, "The QML file could not be loaded");
            QCoreApplication::exit(1);
        },
        Qt::QueuedConnection);
    engine.loadFromModule("Lesson10", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `backend/book_model.cpp`

```cpp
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
```

#### `backend/book_model.hpp`

```cpp
#pragma once

// A list model for QML. It adapts library::Library to Qt's model/view classes.
// The model owns the data and tells every view about each change with the
// begin/end calls, so a ListView can update only the rows that changed.

#include "core/library.hpp"

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

class BookModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int totalPages READ totalPages NOTIFY countChanged)

public:
    enum Role { TitleRole = Qt::UserRole + 1, AuthorRole, PagesRole, ReadRole };
    Q_ENUM(Role)

    explicit BookModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role) override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    QHash<int, QByteArray> roleNames() const override;
    bool removeRows(int row, int count, const QModelIndex& parent = {}) override;

    int count() const;
    int totalPages() const;

    Q_INVOKABLE void add(const QString& title, const QString& author, int pages);

signals:
    void countChanged();

private:
    library::Library m_library;
};
```

#### `backend/book_proxy_model.cpp`

```cpp
#include "backend/book_proxy_model.hpp"

#include "backend/book_model.hpp"

BookProxyModel::BookProxyModel(QObject* parent)
    : QSortFilterProxyModel{parent}
{
    // The view must be told when the number of visible rows changes.
    connect(this, &QAbstractItemModel::rowsInserted, this, &BookProxyModel::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &BookProxyModel::countChanged);
    connect(this, &QAbstractItemModel::modelReset, this, &BookProxyModel::countChanged);
    connect(this, &QAbstractItemModel::layoutChanged, this, &BookProxyModel::countChanged);
}

QString BookProxyModel::searchText() const
{
    return m_searchText;
}

void BookProxyModel::setSearchText(const QString& text)
{
    if (m_searchText == text) {
        return;
    }
    m_searchText = text;
    invalidateFilter();
    emit searchTextChanged();
    emit countChanged();
}

int BookProxyModel::count() const
{
    return rowCount();
}

void BookProxyModel::removeBook(int proxyRow)
{
    if (sourceModel() == nullptr) {
        return;
    }
    const QModelIndex source = mapToSource(index(proxyRow, 0));
    if (source.isValid()) {
        sourceModel()->removeRows(source.row(), 1);
    }
}

bool BookProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const
{
    if (m_searchText.isEmpty()) {
        return true;
    }
    const QModelIndex row = sourceModel()->index(sourceRow, 0, sourceParent);
    const QString title = sourceModel()->data(row, BookModel::TitleRole).toString();
    const QString author = sourceModel()->data(row, BookModel::AuthorRole).toString();
    return title.contains(m_searchText, Qt::CaseInsensitive)
        || author.contains(m_searchText, Qt::CaseInsensitive);
}
```

#### `backend/book_proxy_model.hpp`

```cpp
#pragma once

// Filters the books by a search text. The proxy sits between the model and
// the view, so the model itself never changes.

#include <QSortFilterProxyModel>
#include <QtQml/qqmlregistration.h>

class BookProxyModel : public QSortFilterProxyModel {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    explicit BookProxyModel(QObject* parent = nullptr);

    QString searchText() const;
    void setSearchText(const QString& text);
    int count() const;

    // Removes a row that is given in proxy (view) numbers.
    Q_INVOKABLE void removeBook(int proxyRow);

signals:
    void searchTextChanged();
    void countChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

private:
    QString m_searchText;
};
```

#### `core/library.cpp`

```cpp
#include "core/library.hpp"

#include <numeric>
#include <utility>

namespace library {

Library Library::withSampleBooks()
{
    Library library;
    library.add({"Dune", "Frank Herbert", 412, true});
    library.add({"Cosmos", "Carl Sagan", 365, false});
    library.add({"The Histories", "Herodotus", 560, false});
    library.add({"Solaris", "Stanislaw Lem", 204, true});
    return library;
}

std::size_t Library::size() const
{
    return m_books.size();
}

const Book& Library::at(std::size_t index) const
{
    return m_books.at(index);
}

void Library::add(Book book)
{
    m_books.push_back(std::move(book));
}

bool Library::remove(std::size_t index)
{
    if (index >= m_books.size()) {
        return false;
    }
    m_books.erase(m_books.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

bool Library::setRead(std::size_t index, bool read)
{
    if (index >= m_books.size()) {
        return false;
    }
    m_books[index].read = read;
    return true;
}

int Library::totalPages() const
{
    return std::accumulate(m_books.begin(), m_books.end(), 0,
                           [](int sum, const Book& book) { return sum + book.pages; });
}

}  // namespace library
```

#### `core/library.hpp`

```cpp
#pragma once

// A collection of books in plain C++23. No Qt.

#include <cstddef>
#include <string>
#include <vector>

namespace library {

struct Book {
    std::string title;
    std::string author;
    int pages = 0;
    bool read = false;
};

class Library {
public:
    static Library withSampleBooks();

    std::size_t size() const;
    const Book& at(std::size_t index) const;

    void add(Book book);
    // Returns false when the index is out of range.
    bool remove(std::size_t index);
    bool setRead(std::size_t index, bool read);
    int totalPages() const;

private:
    std::vector<Book> m_books;
};

}  // namespace library
```

#### `qml/Main.qml`

```qml
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    id: root

    width: 640
    height: 520
    visible: true
    title: qsTr("Models and views")
    color: Theme.background

    BookModel {
        id: books
    }

    // The proxy is the model of the view. It filters the books.
    BookProxyModel {
        id: visibleBooks

        sourceModel: books
        searchText: searchField.text
    }

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Books")

        TextField {
            id: searchField

            objectName: "searchField"
            Layout.fillWidth: true
            placeholderText: qsTr("Search title or author")
        }

        ListView {
            id: list

            objectName: "list"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 6
            model: visibleBooks

            // One delegate is created for each visible row, and it is reused
            // when the user scrolls.
            delegate: Rectangle {
                id: row

                required property int index
                required property string title
                required property string author
                required property int pages
                required property bool read

                width: list.width
                height: 56
                radius: Theme.radius
                color: Theme.background

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: Theme.spacing

                    ColumnLayout {
                        spacing: 0
                        Layout.fillWidth: true

                        AppLabel {
                            text: row.title
                            font.bold: true
                        }
                        AppLabel {
                            text: qsTr("%1, %2 pages").arg(row.author).arg(row.pages)
                            muted: true
                        }
                    }

                    CheckBox {
                        objectName: "readBox"
                        text: qsTr("Read")
                        checked: row.read
                        // Assigning to the role calls setData() of the model.
                        onToggled: list.model.setData(list.model.index(row.index, 0), checked, BookModel.ReadRole)
                    }

                    AppButton {
                        objectName: "removeButton"
                        text: qsTr("Remove")
                        onClicked: visibleBooks.removeBook(row.index)
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            AppLabel {
                objectName: "summaryLabel"
                text: qsTr("Showing %1 of %2 books, %3 pages in total")
                      .arg(visibleBooks.count).arg(books.count).arg(books.totalPages)
                muted: true
                Layout.fillWidth: true
            }

            AppButton {
                objectName: "addButton"
                text: qsTr("Add book")
                onClicked: books.add(qsTr("Book %1").arg(books.count + 1), qsTr("Unknown"), 100)
            }
        }
    }
}
```

#### `tests/book_model_test.cpp`

```cpp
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
```

#### `tests/library_test.cpp`

```cpp
// Library test
//
// The core code has no Qt, so this test is a plain C++ program.

#include "common/core/test_support.hpp"
#include "core/library.hpp"

int main()
{
    auto books = library::Library::withSampleBooks();
    TUTORIAL_CHECK(books.size() == 4);
    TUTORIAL_CHECK(books.at(0).title == "Dune");
    TUTORIAL_CHECK(books.totalPages() == 412 + 365 + 560 + 204);

    books.add({"Emma", "Jane Austen", 474, false});
    TUTORIAL_CHECK(books.size() == 5);

    TUTORIAL_CHECK(books.remove(0));
    TUTORIAL_CHECK(books.at(0).title == "Cosmos");
    TUTORIAL_CHECK(!books.remove(99));

    TUTORIAL_CHECK(books.setRead(0, true));
    TUTORIAL_CHECK(books.at(0).read);
    TUTORIAL_CHECK(!books.setRead(99, true));

    return tutorial::testResult();
}
```

#### `tests/tst_books.qml`

```qml
import QtQuick
import QtTest
import Lesson10

TestCase {
    id: testCase

    name: "ModelsAndViews"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_list_shows_all_books_and_filters() {
        const window = createTemporaryObject(windowComponent, testCase)
        const list = findChild(window.contentItem, "list")
        compare(list.count, 4)

        findChild(window.contentItem, "searchField").text = "lem"
        compare(list.count, 1)
        compare(findChild(window.contentItem, "summaryLabel").text,
                "Showing 1 of 4 books, 1541 pages in total")

        findChild(window.contentItem, "searchField").text = ""
        compare(list.count, 4)
    }

    function test_add_and_remove() {
        const window = createTemporaryObject(windowComponent, testCase)
        const list = findChild(window.contentItem, "list")
        findChild(window.contentItem, "addButton").clicked()
        compare(list.count, 5)

        // The delegates are created for the visible rows.
        tryVerify(function () { return findChild(list.contentItem, "removeButton") !== null })
        findChild(list.contentItem, "removeButton").clicked()
        compare(list.count, 4)
    }
}
```

## Reference

- Headers: `<QAbstractListModel>`, `<QSortFilterProxyModel>`, `<QAbstractItemModelTester>`, `<QtQml/qqmlregistration.h>`
- Qt modules: Qt Core, Qt Qml, Qt Quick, Qt Quick Controls, Qt Test
- QML types: `ListView`, `TextField`, `CheckBox`, `required property`
- C++ standard: C++23
