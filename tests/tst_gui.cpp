#include "mainwindow.h"
#include "package.h"

#include <qtermwidget.h>

#include <QAbstractButton>
#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QTabWidget>
#include <QTableView>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class TestGui : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    std::unique_ptr<MainWindow> m_window;
    QWidget *m_page = nullptr;
    int m_questions = 0;

    void open(const QString &page = u"installedPage"_s)
    {
        m_window = std::make_unique<MainWindow>();
        m_page = m_window->findChild<QWidget *>(page);
        m_window->findChild<QTabWidget *>()->setCurrentWidget(m_page);
        m_window->show();
    }
    void type(const QString &text) { m_page->findChild<QLineEdit *>(u"input"_s)->setText(text); }
    QString status() { return m_page->findChild<QLabel *>(u"status"_s)->text(); }
    QTableView *table() { return m_page->findChild<QTableView *>(u"table"_s); }
    QString cell(int row, int column) { return table()->model()->index(row, column).data().toString(); }
    QString detail(const QString &name) { return m_window->findChild<QLabel *>(name)->text(); }
    QWidget *button(const QString &name) { return m_window->findChild<QAbstractButton *>(name); }
    void click(const QString &name) { QTest::mouseClick(button(name), Qt::LeftButton); }
    QString terminalStatus() { return detail(u"terminalStatus"_s); }
    // Types into the terminal once the package manager has asked
    void answer(const QString &text)
    {
        m_questions++;
        QTRY_COMPARE(log().count(u"asked"_s), m_questions);
        m_window->findChild<QTermWidget *>()->sendText(text);
    }
    void openTool()
    {
        open(u"searchPage"_s);
        type(u"tool"_s);
        QTRY_COMPARE(table()->model()->rowCount(), 1);
        table()->selectRow(0);
    }
    QStringList log()
    {
        QFile file(m_dir.filePath(u"log"_s));
        if (!file.open(QIODevice::ReadOnly)) return {};
        return QString::fromUtf8(file.readAll()).split(u'\n', Qt::SkipEmptyParts);
    }

private slots:
    void init()
    {
        QFile::remove(m_dir.filePath(u"log"_s));
        qputenv("ALTPKG", FAKE_ALTPKG);
        qputenv("FAKE_LOG", m_dir.filePath(u"log"_s).toUtf8());
        qunsetenv("FAKE_MODE");
        m_questions = 0;
        qputenv("FAKE_STATE", m_dir.filePath(u"state"_s).toUtf8());
        QFile::remove(m_dir.filePath(u"state"_s));
        QFile::remove(m_dir.filePath(u"state.up"_s));
    }
    void cleanup() { m_window.reset(); }

    void parsing()
    {
        QVERIFY(!parsePackages("") && !parsePackages("{}") && !parsePackages("[1]"));
        QVERIFY(parsePackages("[]")->isEmpty());
        const auto packages = parsePackages(R"([{"name": "a", "installed": ["1", "2"], "available": null}])");
        QCOMPARE(packages->size(), 1);
        QCOMPARE(packages->first().installed, (QStringList{u"1"_s, u"2"_s}));
        QVERIFY(packages->first().available.isEmpty());
    }

    void installedList()
    {
        open();
        QTRY_COMPARE(status(), u"Packages: 2"_s);
        QCOMPARE(cell(0, 0), u"app-shells/bash"_s);  // sorted
        QCOMPARE(cell(1, 1), u"3.13, 3.14"_s);
        type(u"LANGUAGE"_s);
        QCOMPARE(status(), u"Packages: 1 of 2"_s);
        QCOMPARE(cell(0, 0), u"dev-lang/python"_s);
        type(u"("_s);  // not a regular expression
        QCOMPARE(status(), u"No packages found."_s);
        QCOMPARE(log().count(u"list --json"_s), 1);
    }

    void details()
    {
        open();
        QTRY_COMPARE(table()->model()->rowCount(), 2);
        QVERIFY(!m_window->findChild<QLabel *>(u"name"_s)->isVisible());
        table()->selectRow(0);
        QVERIFY(m_window->findChild<QLabel *>(u"name"_s)->isVisible());
        QCOMPARE(detail(u"name"_s), u"app-shells/bash"_s);
        QCOMPARE(m_window->findChild<QLabel *>(u"description"_s)->textFormat(), Qt::PlainText);
        QCOMPARE(detail(u"homepage"_s).remove(u'\u200B'), u"<a href=\"https://e.org/?a&amp;b\">https://e.org/?a&amp;b</a>"_s);
        table()->selectRow(1);
        QCOMPARE(detail(u"homepage"_s), u"javascript:alert(1)"_s);  // not a link
        type(u"bash"_s);  // hides the selected package, so Qt selects the next one
        QCOMPARE(detail(u"name"_s), u"app-shells/bash"_s);
        type(u"nope"_s);
        QVERIFY(!m_window->findChild<QLabel *>(u"name"_s)->isVisible());
    }

    void reloadKeepsSelection()
    {
        open();
        QTRY_COMPARE(table()->model()->rowCount(), 2);
        table()->selectRow(1);
        QTest::keyClick(m_window.get(), Qt::Key_F5);
        QTRY_COMPARE(log().count(u"list --json"_s), 2);
        QTRY_COMPARE(status(), u"Packages: 2"_s);
        QCOMPARE(detail(u"name"_s), u"dev-lang/python"_s);
        QCOMPARE(table()->selectionModel()->selectedRows().value(0).row(), 1);
    }

    void search()
    {
        open(u"searchPage"_s);
        QTRY_COMPARE(log().size(), 2);  // the lists on the other pages
        type(u"b"_s);
        QTest::qWait(400);
        QCOMPARE(log().size(), 2);
        type(u"ba"_s);
        type(u" bash "_s);
        QTRY_COMPARE(status(), u"Packages: 1"_s);
        QCOMPARE(log().last(), u"search --json bash"_s);
        QCOMPARE(log().size(), 3);
        m_page->findChild<QCheckBox *>(u"descriptions"_s)->setChecked(true);
        QTRY_COMPARE(log().last(), u"search --json --description bash"_s);
        type(u"nope"_s);
        QTRY_COMPARE(status(), u"No packages found."_s);
        type({});
        QTRY_COMPARE(status(), u"Type at least two characters."_s);
    }

    void newSearchReplacesOld()
    {
        open(u"searchPage"_s);
        type(u"slow"_s);
        QTRY_VERIFY(log().contains(u"search --json slow"_s));
        type(u"bash"_s);
        QTRY_COMPARE_WITH_TIMEOUT(status(), u"Packages: 1"_s, 3000);
    }

    void missingHomepage()
    {
        open(u"searchPage"_s);
        type(u"nohome"_s);
        QTRY_COMPARE(table()->model()->rowCount(), 1);
        table()->selectRow(0);
        QCOMPARE(detail(u"installed"_s), u"no"_s);
        QTRY_VERIFY(detail(u"homepage"_s).contains(u"href=\"https://found.org\""_s));
    }

    void installAndRemove()
    {
        openTool();
        QVERIFY(button(u"install"_s)->isVisible() && !button(u"remove"_s)->isVisible());
        QVERIFY(!m_window->findChild<QTermWidget *>());
        click(u"install"_s);
        QCOMPARE(terminalStatus(), u"Running: altpkg install tool"_s);
        QVERIFY(!button(u"install"_s)->isEnabled() && !button(u"closeTerminal"_s)->isEnabled());
        answer(u"y\r"_s);
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg install tool"_s);
        QTRY_VERIFY(button(u"remove"_s)->isVisible());  // the list was loaded again
        QCOMPARE(detail(u"installed"_s), u"1"_s);

        click(u"remove"_s);
        auto *box = m_window->findChild<QMessageBox *>();
        QVERIFY(box);
        box->button(QMessageBox::Cancel)->click();
        QTRY_VERIFY(!m_window->findChild<QMessageBox *>());
        QVERIFY(!log().contains(u"remove tool"_s));

        click(u"remove"_s);
        box = m_window->findChild<QMessageBox *>();
        for (auto *choice : box->buttons()) {
            if (box->buttonRole(choice) == QMessageBox::AcceptRole) choice->click();
        }
        answer(u"y\r"_s);
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg remove tool"_s);
        QTRY_VERIFY(button(u"install"_s)->isVisible());
        click(u"closeTerminal"_s);
        QVERIFY(!m_window->findChild<QTermWidget *>()->isVisible());
    }

    void declineAndInterrupt()
    {
        openTool();
        click(u"install"_s);
        answer(u"n\r"_s);
        QTRY_COMPARE(terminalStatus(), u"Failed or cancelled (exit code 3): altpkg install tool"_s);
        QVERIFY(button(u"install"_s)->isEnabled());
        click(u"install"_s);
        answer(u"\x03"_s);  // Ctrl+C
        QTRY_COMPARE(terminalStatus(), u"Failed or cancelled (exit code 130): altpkg install tool"_s);
    }

    void closeWhileRunning()
    {
        openTool();
        click(u"install"_s);
        bool asked = false;
        QTimer::singleShot(200, this, [&] {
            auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            asked = box != nullptr;
            if (box) box->reject();
        });
        QVERIFY(!m_window->close());
        QVERIFY(asked && m_window->isVisible());
        answer(u"y\r"_s);
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg install tool"_s);
        QVERIFY(m_window->close());

        openTool();  // now installed
        click(u"remove"_s);
        for (auto *choice : m_window->findChild<QMessageBox *>()->buttons()) {
            if (choice->text() == "Remove"_L1) choice->click();
        }
        m_questions++;
        QTRY_COMPARE(log().count(u"asked"_s), m_questions);
        m_window.reset();  // like "Close anyway"
    }

    void updates()
    {
        open(u"updatesPage"_s);
        const auto *tabs = m_window->findChild<QTabWidget *>();
        QTRY_COMPARE(tabs->tabText(2), u"&Updates (1)"_s);
        QCOMPARE(cell(0, 0), u"sys-libs/glibc"_s);
        QCOMPARE(cell(0, 2), u"2"_s);
        click(u"upgrade"_s);
        QCOMPARE(terminalStatus(), u"Running: altpkg upgrade"_s);
        QVERIFY(!button(u"upgrade"_s)->isEnabled() && !button(u"check"_s)->isEnabled());
        answer(u"y\r"_s);
        QTRY_COMPARE(tabs->tabText(2), u"&Updates"_s);
        QVERIFY(status().startsWith(u"No updates known"_s));
        QVERIFY(button(u"upgrade"_s)->isEnabled());
        click(u"check"_s);
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg update"_s);
        QTRY_COMPARE(tabs->tabText(2), u"&Updates (1)"_s);
    }

    void maskedPackage()
    {
        open(u"searchPage"_s);
        type(u"masked"_s);
        QTRY_COMPARE(table()->model()->rowCount(), 1);
        table()->selectRow(0);
        QVERIFY(button(u"install"_s)->isVisible() && !button(u"install"_s)->isEnabled());
    }

    void errors()
    {
        open(u"searchPage"_s);
        type(u"fail"_s);
        QTRY_COMPARE(status(), u"Error: No database."_s);

        qputenv("FAKE_MODE", "old");
        open();
        QTRY_VERIFY(status().contains(u"too old"_s));
        qputenv("FAKE_MODE", "broken");
        open();
        QTRY_VERIFY(status().contains(u"Cannot read"_s));
        qputenv("ALTPKG", "/nonexistent/altpkg");
        open();
        QTRY_VERIFY(status().contains(u"/nonexistent/altpkg"_s));
    }
};

QTEST_MAIN(TestGui)
#include "tst_gui.moc"
