#include "mainwindow.h"
#include "commandlog.h"
#include "instance.h"
#include "package.h"
#include "securitypage.h"
#include "settings.h"
#include "sidebar.h"
#include "trayicon.h"

#include <qtermwidget.h>

#include <QGuiApplication>
#include <QClipboard>
#include <QAbstractButton>
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QProxyStyle>
#include <QPlainTextEdit>
#include <QDateTime>
#include <QPointer>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QSignalSpy>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTableView>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTreeWidget>
#include <QTest>

#include <unistd.h>

using namespace Qt::StringLiterals;

// Like Breeze: fills every second item, with a clip of its own
class AlternateStyle : public QProxyStyle
{
public:
    AlternateStyle() : QProxyStyle(u"Fusion"_s) {}
    void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override
    {
        const auto *item = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        if (element == CE_ItemViewItem && item && item->features.testFlag(QStyleOptionViewItem::Alternate)) {
            painter->save();
            painter->setClipRect(item->rect);
            painter->fillRect(item->rect, item->palette.alternateBase());
            painter->restore();
        }
        QProxyStyle::drawControl(element, option, painter, widget);
    }
};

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
        Settings::instance().load();
        m_window = std::make_unique<MainWindow>();
        m_page = m_window->findChild<QWidget *>(page);
        m_window->show();
        showPage(page);
    }
    // Some of them are windows that the menu opens
    void showPage(const QString &name)
    {
        const int index = m_window->findChild<QStackedWidget *>(u"pages"_s)->indexOf(m_window->findChild<QWidget *>(name));
        if (index >= 0) return m_window->findChild<SideBar *>(u"tabs"_s)->setCurrentIndex(index);
        QAction *open = action(name == "overlayPage"_L1 ? u"openOverlays"_s : name == "newsPage"_L1 ? u"openNews"_s : u"openSettings"_s);
        QTRY_VERIFY(open->isVisible());  // once the distribution is known
        open->trigger();
    }
    QAction *action(const QString &name) { return m_window->findChild<QAction *>(name); }
    void type(const QString &text) { m_page->findChild<QLineEdit *>(u"input"_s)->setText(text); }
    QString status() { return m_page->findChild<QLabel *>(u"status"_s)->text(); }
    QTableView *table() { return m_page->findChild<QTableView *>(u"table"_s); }
    QString cell(int row, int column) { return table()->model()->index(row, column).data().toString(); }
    QString detail(const QString &name) { return m_window->findChild<QLabel *>(name)->text(); }
    QWidget *button(const QString &name) { return m_window->findChild<QAbstractButton *>(name); }
    void click(const QString &name) { QTest::mouseClick(button(name), Qt::LeftButton); }
    // The color of the check box in a row
    static QString boxColor(QAbstractItemView *view, int row)
    {
        const QImage image = view->grab().toImage();
        // Only the box: the edges of letters next to it can be colored too
        QStyleOptionViewItem option;
        option.initFrom(view);
        option.rect = view->visualRect(view->model()->index(row, 0));
        option.features = QStyleOptionViewItem::HasCheckIndicator;
        const QRect rect = view->style()->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &option, view)
                               .translated(view->viewport()->pos());
        QMap<QString, int> counts;
        for (int y = rect.top(); y <= rect.bottom(); y++) {
            for (int x = rect.left(); x <= rect.right(); x++) {
                // Boxes that are not checked are darker, so only the hue counts
                const QColor color = image.pixelColor(x, y);
                if (color.hsvSaturation() < 90 || color.value() < 60) continue;
                const int hue = color.hsvHue();
                if (qAbs(hue - 123) < 15) counts[u"green"_s]++;
                if (qAbs(hue - 210) < 12) counts[u"blue"_s]++;
                if (hue < 12 || hue > 345) counts[u"red"_s]++;
            }
        }
        QStringList found;
        for (const auto &[name, count] : counts.asKeyValueRange()) {
            if (count > 15) found.append(name);
        }
        return found.join(u' ');
    }
    QDialog *plan() { return m_window->findChild<QDialog *>(u"planDialog"_s); }
    // Changes the check box of a package, if it has one
    bool check(const QString &name, bool on = true)
    {
        for (int row = 0; row < table()->model()->rowCount(); row++) {
            const QModelIndex index = table()->model()->index(row, 0);
            if (index.data().toString() != name) continue;
            return index.flags().testFlag(Qt::ItemIsUserCheckable)
                   && table()->model()->setData(index, on ? Qt::Checked : Qt::Unchecked, Qt::CheckStateRole);
        }
        return false;
    }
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
    static void write(const QString &path, const QByteArray &text)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(text);
    }
    QStringList log()
    {
        QFile file(m_dir.filePath(u"log"_s));
        if (!file.open(QIODevice::ReadOnly)) return {};
        return QString::fromUtf8(file.readAll()).split(u'\n', Qt::SkipEmptyParts);
    }

private slots:
    void initTestCase()
    {
        // Instead of the real one, which would ask for a password
        const QString pkexec = m_dir.filePath(u"pkexec"_s);
        write(pkexec, "#!/bin/sh\necho \"pkexec $2 $3\" >> \"$FAKE_LOG\"\n[ -z \"$FAKE_PKEXEC\" ] || exit $FAKE_PKEXEC\nexport FAKE_ROOT=1\nexec \"$@\"\n");
        QVERIFY(QFile::setPermissions(pkexec, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("PATH", m_dir.path().toUtf8() + ':' + qgetenv("PATH"));
    }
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
        QFile::remove(m_dir.filePath(u"state.one"_s));
        QFile::remove(m_dir.filePath(u"state.config"_s));
        QFile::remove(m_dir.filePath(u"state.settings"_s));
        QFile::remove(m_dir.filePath(u"state.news"_s));
        QFile::remove(m_dir.filePath(u"state.testing"_s));
        QFile::remove(m_dir.filePath(u"state.use"_s));
        QFile::remove(m_dir.filePath(u"state.nobash"_s));
        QFile::remove(m_dir.filePath(u"state.flags"_s));
        QFile::remove(m_dir.filePath(u"state.fixed"_s));
        for (const char *name : {"FAKE_PKEXEC", "FAKE_FAIL", "FAKE_WARNING", "FAKE_UNREAD", "FAKE_ACCEPTED", "FAKE_USE", "FAKE_NOPLAN", "FAKE_BREAK", "FAKE_STEPS", "FAKE_NOHISTORY", "ALTPKG_GUI_TRAY", "FAKE_LOCKED", "FAKE_ROOT", "FAKE_FLAGS", "FAKE_ADVICE"}) qunsetenv(name);
        qunsetenv("FAKE_HELD");
        qputenv("XDG_DATA_HOME", m_dir.filePath(u"data"_s).toUtf8());
        QDir(m_dir.filePath(u"data"_s)).removeRecursively();
        // Changes on this system must not disturb the tests
        const QString root = m_dir.filePath(u"root"_s);
        QDir(root).removeRecursively();
        QVERIFY(QDir().mkpath(root + "/var/db/pkg"_L1) && QDir().mkpath(root + "/var/cache/eix"_L1));
        QVERIFY(QDir().mkpath(root + "/proc/12"_L1));
        write(root + "/var/cache/eix/portage.eix"_L1, "1");
        qputenv("ALTPKG_ROOT", root.toUtf8());
        qputenv("ALTPKG_GUI_WATCH_INTERVAL", "200");
    }
    void cleanup() { m_window.reset(); }

    void parsing()
    {
        const auto parse = [](const char *json) { return parsePackages(QJsonDocument::fromJson(json).array()); };
        QVERIFY(parse("[]").isEmpty() && parse("[1, {}]").isEmpty());
        const auto packages = parse(R"([{"name": "a", "installed": ["1", "2"], "available": null}])");
        QCOMPARE(packages.size(), 1);
        QCOMPARE(packages.first().installed, (QStringList{u"1"_s, u"2"_s}));
        QVERIFY(packages.first().available.isEmpty());
    }

    void installedList()
    {
        open();
        QTRY_COMPARE(status(), u"Packages: 2"_s);
        QCOMPARE(cell(0, 0), u"app-shells/bash"_s);  // sorted
        QCOMPARE(cell(1, 1), u"3.13, 3.14"_s);
        QCOMPARE(cell(0, 3), u"Source"_s);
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
        QCOMPARE(detail(u"name"_s), u"bash"_s);
        QCOMPARE(detail(u"packageCategory"_s), u"app-shells"_s);
        QCOMPARE(detail(u"installed"_s), u"5.3 (src)"_s);
        QCOMPARE(detail(u"available"_s), u"5.3 (bin)"_s);
        QCOMPARE(m_window->findChild<QLabel *>(u"description"_s)->textFormat(), Qt::PlainText);
        QCOMPARE(detail(u"homepage"_s).remove(u'\u200B'), u"<a href=\"https://e.org/?a&amp;b\">e.org/?a&amp;b</a>"_s);
        table()->selectRow(1);
        QCOMPARE(detail(u"homepage"_s), u"javascript:alert(1)"_s);  // not a link
        type(u"bash"_s);  // hides the selected package, so Qt selects the next one
        QCOMPARE(detail(u"name"_s), u"bash"_s);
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
        QCOMPARE(detail(u"name"_s), u"python"_s);
        QCOMPARE(table()->selectionModel()->selectedRows().value(0).row(), 1);
    }

    void search()
    {
        open(u"searchPage"_s);
        const auto searches = [this] { return log().filter(u"search"_s).size(); };
        type(u"b"_s);
        QTest::qWait(400);
        QCOMPARE(searches(), 0);
        type(u"ba"_s);
        type(u" bash "_s);
        QTRY_COMPARE(status(), u"Packages: 1"_s);
        QVERIFY(log().contains(u"search --json bash"_s));
        QCOMPARE(searches(), 1);
        m_page->findChild<QCheckBox *>(u"descriptions"_s)->setChecked(true);
        QTRY_VERIFY(log().contains(u"search --json --description bash"_s));
        type(u"nope"_s);
        QTRY_COMPARE(status(), u"No packages found."_s);
        type({});
        QTRY_COMPARE(status(), u"Type at least two characters or choose a category."_s);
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
        QTRY_VERIFY(m_window->findChild<QTermWidget *>());
        QCOMPARE(terminalStatus(), u"Running: altpkg install tool"_s);
        QVERIFY(!button(u"install"_s)->isEnabled() && !button(u"closeTerminal"_s)->isEnabled());
        answer(u"y\r"_s);
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg install tool"_s);
        // The output stays visible after the end
        QTest::qWait(100);
        QVERIFY(m_window->findChild<QTermWidget *>()->focusProxy()->isVisible());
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
        QTRY_VERIFY(m_window->findChild<QTermWidget *>());  // emerge is asked first
        bool asked = false;
        QTimer::singleShot(200, this, [&] {
            auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            asked = box != nullptr;
            if (box) box->reject();
        });
        QVERIFY(!m_window->close());
        QVERIFY(m_window->findChild<QTermWidget *>()->window() != m_window.get());  // its own window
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
        const auto *tabs = m_window->findChild<SideBar *>(u"tabs"_s);
        QTRY_COMPARE(tabs->tabNumber(2), u"2"_s);
        QCOMPARE(cell(0, 0), u"sys-libs/glibc"_s);
        QCOMPARE(cell(0, 2), u"2"_s);
        click(u"upgrade"_s);
        QCOMPARE(terminalStatus(), u"Running: altpkg upgrade"_s);
        QVERIFY(!button(u"upgrade"_s)->isEnabled() && !action(u"check"_s)->isEnabled() && !action(u"sync"_s)->isEnabled());
        answer(u"y\r"_s);
        QTRY_COMPARE(tabs->tabNumber(2), QString());
        QVERIFY(status().startsWith(u"No updates."_s));
        QVERIFY(button(u"upgrade"_s)->isEnabled());
        action(u"sync"_s)->trigger();
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg update"_s);
        QTRY_COMPARE(tabs->tabNumber(2), u"2"_s);
    }

    void closeAtOnce()
    {
        for (int i = 0; i < 20; i++) {
            open();
            QTest::qWait(i % 5);
            m_window.reset();
        }
    }

    void checkWithoutSync()
    {
        qputenv("FAKE_DELAY", "0.5");
        open(u"updatesPage"_s);
        const auto *tabs = m_window->findChild<SideBar *>(u"tabs"_s);
        const auto *progress = m_page->findChild<QWidget *>(u"progress"_s);
        // Not the same as no updates
        QVERIFY2(progress->isVisible() && status().startsWith(u"Checking"_s), qPrintable(status()));
        QVERIFY(!action(u"check"_s)->isEnabled() && action(u"sync"_s)->isEnabled());
        QCOMPARE(tabs->tabNumber(2), QString());
        QTRY_COMPARE(tabs->tabNumber(2), u"2"_s);
        QVERIFY(!progress->isVisible());
        QFile up(m_dir.filePath(u"state.up"_s));  // changed in another terminal
        QVERIFY(up.open(QIODevice::WriteOnly));
        up.close();
        action(u"check"_s)->trigger();
        QVERIFY(progress->isVisible() && !action(u"check"_s)->isEnabled());
        QCOMPARE(tabs->tabNumber(2), u"2"_s);  // the last known number
        QTRY_COMPARE(tabs->tabNumber(2), QString());
        qunsetenv("FAKE_DELAY");
        QVERIFY(action(u"check"_s)->isEnabled());
        QVERIFY(!m_window->findChild<QTermWidget *>() && !log().contains(u"update"_s));

        // Also from another page
        showPage(u"installedPage"_s);
        QVERIFY(!m_page->isVisible());
        action(u"check"_s)->trigger();
        QVERIFY(m_page->isVisible() && !action(u"check"_s)->isEnabled());
    }

    void menu()
    {
        open();
        const auto *side = m_window->findChild<SideBar *>(u"tabs"_s);
        QVERIFY(button(u"menu"_s)->y() > side->height() / 2);  // at the bottom
        QTRY_VERIFY(action(u"openOverlays"_s)->isVisible());
        click(u"menu"_s);
        auto *menu = m_window->findChild<QMenu *>();
        QVERIFY(menu->isVisible());
        menu->close();
        QTRY_COMPARE(QApplication::activeWindow(), m_window.get());
        QVERIFY(!log().contains(u"overlay list --json --all"_s));  // only when it is needed
        for (const auto &[name, page] : {std::pair(u"openOverlays"_s, u"overlayPage"_s), std::pair(u"openSettings"_s, u"settingsPage"_s)}) {
            auto *window = m_window->findChild<QWidget *>(page);
            QVERIFY(window->isWindow() && !window->isVisible());
            action(name)->trigger();
            QVERIFY(window->isVisible() && m_page->isVisible());
            QTRY_COMPARE(QApplication::activeWindow(), window);
            QTest::keyClick(window, Qt::Key_Escape);
            QVERIFY(!window->isVisible() && m_window->isVisible());
        }
        auto *tabs = m_window->findChild<SideBar *>(u"tabs"_s);
        m_window->activateWindow();
        QTRY_COMPARE(QApplication::activeWindow(), m_window.get());
        QTest::keyClick(m_window.get(), Qt::Key_Tab, Qt::ControlModifier);
        QCOMPARE(tabs->currentIndex(), 1);
        QVERIFY(m_window->findChild<QWidget *>(u"searchPage"_s)->isVisible());
        QTest::keyClick(m_window.get(), Qt::Key_Backtab, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(tabs->currentIndex(), 0);
    }

    void checkedUpdates()
    {
        open(u"updatesPage"_s);
        QTRY_COMPARE(table()->model()->rowCount(), 2);
        auto *upgrade = m_window->findChild<QPushButton *>(u"upgradeChecked"_s);
        QVERIFY(!upgrade->isEnabled());
        // Click on the box itself
        const auto toggle = [this](int row) {
            const QModelIndex index = table()->model()->index(row, 0);
            QStyleOptionViewItem option;
            option.initFrom(table());
            option.rect = table()->visualRect(index);
            option.features = QStyleOptionViewItem::HasCheckIndicator | QStyleOptionViewItem::HasDisplay;
            const QRect box = table()->style()->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &option, table());
            QTest::mouseClick(table()->viewport(), Qt::LeftButton, {}, box.center());
        };
        toggle(0);
        QCOMPARE(upgrade->text(), u"Update &checked (1)"_s);
        toggle(1);
        QCOMPARE(upgrade->text(), u"Update &checked (2)"_s);
        QCOMPARE(boxColor(table(), 0), u"blue"_s);
        QCOMPARE(boxColor(table(), 1), u"blue"_s);
        toggle(1);
        QVERIFY(upgrade->isEnabled());
        click(u"upgradeChecked"_s);
        QCOMPARE(terminalStatus(), u"Running: altpkg upgrade sys-libs/glibc"_s);
        QVERIFY(!upgrade->isEnabled());
        toggle(1);  // marks can be changed meanwhile
        QVERIFY(!upgrade->isEnabled());
        answer(u"y\r"_s);
        QTRY_COMPARE(table()->model()->rowCount(), 1);
        QCOMPARE(upgrade->text(), u"Update &checked (1)"_s);  // the other one is still marked
        QVERIFY(upgrade->isEnabled());
    }

    void updateOne()
    {
        open(u"updatesPage"_s);
        QTRY_COMPARE(table()->model()->rowCount(), 2);
        table()->selectRow(0);
        QVERIFY(button(u"update"_s)->isVisible());
        click(u"update"_s);
        QCOMPARE(terminalStatus(), u"Running: altpkg upgrade sys-libs/glibc"_s);
        QVERIFY(!button(u"update"_s)->isEnabled());
        answer(u"y\r"_s);
        QTRY_COMPARE(table()->model()->rowCount(), 1);
        // Not for packages without an update
        m_page = m_window->findChild<QWidget *>(u"installedPage"_s);
        showPage(m_page->objectName());
        QTRY_COMPARE(status(), u"Packages: 2"_s);
        table()->selectRow(0);
        QVERIFY(button(u"remove"_s)->isVisible() && !button(u"update"_s)->isVisible());
    }

    void heldBack()
    {
        qputenv("FAKE_HELD", "1");
        open(u"updatesPage"_s);
        QTRY_COMPARE(table()->model()->rowCount(), 4);
        QCOMPARE(m_window->findChild<SideBar *>(u"tabs"_s)->tabNumber(2), u"2"_s);
        QCOMPARE(status(), u"Packages: 2 · Held back: 2"_s);
        // At the end in both directions
        QCOMPARE(cell(0, 0), u"sys-libs/glibc"_s);
        QCOMPARE(cell(2, 0), u"a/held"_s);
        table()->sortByColumn(0, Qt::DescendingOrder);
        QCOMPARE(cell(0, 0), u"sys-libs/zlib"_s);
        QCOMPARE(cell(3, 0), u"a/held"_s);
        const QModelIndex held = table()->model()->index(3, 0);
        QVERIFY(!held.data(Qt::CheckStateRole).isValid() && held.data(Qt::ForegroundRole).isValid());
        QVERIFY(!table()->model()->setData(held, Qt::Checked, Qt::CheckStateRole));
        QVERIFY(held.data(Qt::ToolTipRole).toString().contains(u"x/y-1, x/z-2"_s));

        table()->selectRow(3);
        QCOMPARE(detail(u"heldBy"_s), u"x/y-1\nx/z-2"_s);
        QVERIFY(m_window->findChild<QLabel *>(u"heldBy"_s)->isVisible() && !button(u"update"_s)->isVisible());
        table()->selectRow(2);
        QCOMPARE(detail(u"heldBy"_s), u"unknown"_s);
        table()->selectRow(0);
        QVERIFY(!m_window->findChild<QLabel *>(u"heldBy"_s)->isVisible() && button(u"update"_s)->isVisible());
        type(u"held"_s);
        QCOMPARE(table()->model()->rowCount(), 1);
        QCOMPARE(status(), u"Packages: 0 of 2 · Held back: 2"_s);
    }

    void configFiles()
    {
        open();
        const auto *bar = m_window->findChild<QWidget *>(u"configBar"_s);
        QTRY_VERIFY(log().contains(u"config --json"_s));
        QTest::qWait(200);
        QVERIFY(!bar->isVisible());
        write(m_dir.filePath(u"state.config"_s), "");
        QEvent activation(QEvent::ActivationChange);  // back from a terminal
        m_window->activateWindow();
        QTRY_VERIFY(m_window->isActiveWindow());
        QApplication::sendEvent(m_window.get(), &activation);
        QTRY_VERIFY(bar->isVisible());
        QCOMPARE(detail(u"configText"_s), u"Configuration files with a new version to review: 2"_s);
        QCOMPARE(m_window->findChild<QLabel *>(u"configText"_s)->toolTip(), u"/etc/a&lt;b<br>/etc/c"_s);
        click(u"review"_s);
        QVERIFY(!button(u"review"_s)->isEnabled());
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg config"_s);
        QTRY_VERIFY(!bar->isVisible());
    }

    void settings()
    {
        open(u"settingsPage"_s);
        const auto check = [this](const char *name) { return m_page->findChild<QCheckBox *>(QString::fromLatin1(name)); };
        auto *packages = m_page->findChild<QComboBox *>(u"packages"_s);
        auto *kernels = m_page->findChild<QSpinBox *>(u"keep_kernels"_s);
        QTRY_VERIFY(!check("aur")->isVisible());  // only on Arch
        QVERIFY(packages->isVisible() && kernels->maximum() == 20);
        QCOMPARE(packages->currentData().toString(), u"auto"_s);
        QVERIFY(check("gui.check_on_start")->isChecked() && !check("gui.close_terminal")->isChecked());
        QVERIFY(!button(u"saveSettings"_s)->isEnabled() && !button(u"revertSettings"_s)->isEnabled());

        kernels->setValue(5);
        QVERIFY(button(u"saveSettings"_s)->isEnabled());
        click(u"revertSettings"_s);
        QCOMPARE(kernels->value(), 2);
        QVERIFY(!button(u"saveSettings"_s)->isEnabled());

        // Cancelled, refused and failed: the changes stay
        kernels->setValue(3);
        packages->setCurrentIndex(packages->findData(u"source"_s));
        check("clean_kernels")->setChecked(true);
        check("gui.close_terminal")->setChecked(true);
        const bool root = geteuid() == 0;  // needs no password
        for (const char *code : {"126", "127"}) {
            if (root) break;
            qputenv("FAKE_PKEXEC", code);
            click(u"saveSettings"_s);
            QVERIFY(!button(u"saveSettings"_s)->isEnabled());
            QTRY_VERIFY(status().startsWith(u"Not saved: no"_s));
            QCOMPARE(kernels->value(), 3);
        }
        qunsetenv("FAKE_PKEXEC");
        qputenv("FAKE_FAIL", "1");
        click(u"saveSettings"_s);
        QTRY_COMPARE(status(), u"Not saved: Error: disk full"_s);
        qunsetenv("FAKE_FAIL");
        click(u"saveSettings"_s);
        QTRY_VERIFY(status().startsWith(u"Saved."_s));
        QVERIFY(log().contains(u"settings apply packages=source clean_kernels=yes keep_kernels=3 gui.close_terminal=yes"_s));
        QCOMPARE(log().count(u"pkexec settings apply"_s), root ? 0 : 4);
        QVERIFY(!button(u"saveSettings"_s)->isEnabled() && kernels->isEnabled());
        QCOMPARE(kernels->value(), 3);
        QVERIFY(!m_window->findChild<QTermWidget *>());

        // They have an effect at once
        showPage(u"cleaningPage"_s);
        auto *clean = m_window->findChild<QCheckBox *>(u"kernels"_s);
        QVERIFY(clean->isChecked() && clean->text().contains(u'3'));
        clean->setChecked(false);
        click(u"clean"_s);
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg clean --no-kernels"_s);
        QTRY_VERIFY(!m_window->findChild<QTermWidget *>()->isVisible());  // closed by itself

        // Changed with an editor, with a mistake
        write(m_dir.filePath(u"state.settings"_s), "keep_kernels=9\n");
        qputenv("FAKE_WARNING", "Warning: line 3");
        kernels->setValue(4);  // not saved: gone with the window
        m_page->close();
        showPage(u"settingsPage"_s);
        QCOMPARE(kernels->value(), 9);
        QCOMPARE(status(), u"Warning: line 3"_s);
        click(u"defaultSettings"_s);
        QCOMPARE(kernels->value(), 2);
        QVERIFY(button(u"saveSettings"_s)->isEnabled());
        m_page = m_window->findChild<QWidget *>(u"installedPage"_s);
    }

    void settingsAtStart()
    {
        qputenv("FAKE_HELD", "1");
        write(m_dir.filePath(u"state.config"_s), "");
        write(m_dir.filePath(u"state.settings"_s),
              "gui.start_page=updates\ngui.check_on_start=no\ngui.show_held=no\ngui.config_reminder=no\ngui.watch_changes=no\n");
        Settings::instance().load();
        m_window = std::make_unique<MainWindow>();
        m_window->show();
        m_page = m_window->findChild<QWidget *>(u"updatesPage"_s);
        QVERIFY(m_page->isVisible());
        QCOMPARE(status(), u"Updates have not been checked yet."_s);
        QVERIFY(QDir().mkdir(m_dir.filePath(u"root/var/db/pkg/x"_s)));
        QTest::qWait(700);
        QVERIFY(log().filter(u"upgradable"_s).isEmpty() && !log().contains(u"config --json"_s));
        QVERIFY(!m_window->findChild<QWidget *>(u"configBar"_s)->isVisible());
        action(u"check"_s)->trigger();
        QTRY_COMPARE(table()->model()->rowCount(), 2);
        QVERIFY(log().contains(u"list --json --upgradable"_s));

        // And turned on again while it runs
        write(m_dir.filePath(u"state.settings"_s), "");
        Settings::instance().load();
        QTRY_COMPARE(table()->model()->rowCount(), 4);
        QTRY_VERIFY(m_window->findChild<QWidget *>(u"configBar"_s)->isVisible());

        write(m_dir.filePath(u"state.settings"_s), "gui.start_page=overlays\n");
        Settings::instance().load();
        m_window = std::make_unique<MainWindow>();
        m_window->show();
        // No longer a page, but altpkg 1.8.0 still knows it
        QVERIFY(m_window->findChild<QWidget *>(u"installedPage"_s)->isVisible());
        showPage(u"settingsPage"_s);
        QVERIFY(!button(u"saveSettings"_s)->isEnabled());
    }

    void changesFromOutside()
    {
        const QString root = m_dir.filePath(u"root"_s);
        const auto loads = [this] { return log().count(u"list --json --upgradable --all"_s); };
        open(u"updatesPage"_s);
        QTRY_COMPARE(table()->model()->rowCount(), 2);
        QTest::qWait(500);
        QCOMPARE(loads(), 1);  // nothing has changed

        write(m_dir.filePath(u"state.up"_s), "");
        QVERIFY(QDir().mkdir(root + "/var/db/pkg/a"_L1));
        QTRY_COMPARE(table()->model()->rowCount(), 0);
        QCOMPARE(loads(), 2);

        // The database of eix, both written in place and replaced
        for (int i = 3; i < 5; i++) {
            write(root + "/var/cache/eix/portage.eix"_L1, "2");
            QTRY_COMPARE(loads(), i);
        }
        QFile::remove(root + "/var/cache/eix/portage.eix"_L1);
        write(root + "/var/cache/eix/portage.eix"_L1, "3");
        QTRY_COMPARE(loads(), 5);
        QTest::qWait(400);
        write(root + "/var/cache/eix/portage.eix"_L1, "4");
        QTRY_COMPARE(loads(), 6);

        // Waits for the package manager, but not if the user comes back
        write(root + "/proc/12/comm"_L1, "emerge\n");
        QVERIFY(QDir().mkdir(root + "/var/db/pkg/b"_L1));
        QTest::qWait(700);
        QCOMPARE(loads(), 6);
        write(root + "/proc/12/comm"_L1, "bash\n");
        QTRY_COMPARE(loads(), 7);
        write(root + "/proc/12/comm"_L1, "emerge\n");
        QVERIFY(QDir().mkdir(root + "/var/db/pkg/c"_L1));
        QTest::qWait(300);
        QEvent activation(QEvent::ActivationChange);
        m_window->activateWindow();
        QTRY_VERIFY(m_window->isActiveWindow());
        QApplication::sendEvent(m_window.get(), &activation);
        QTRY_COMPARE(loads(), 8);
    }

    void closeTerminalWhileRunning()
    {
        openTool();
        click(u"install"_s);
        m_questions++;
        QTRY_COMPARE(log().count(u"asked"_s), m_questions);
        QWidget *terminal = m_window->findChild<QTermWidget *>()->window();
        for (const QString &choice : {u"Keep running"_s, u"Interrupt"_s}) {
            QTimer::singleShot(200, this, [choice] {
                auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
                if (!box) return;
                for (auto *button : box->buttons()) {
                    if (button->text() == choice) button->click();
                }
            });
            QVERIFY(!terminal->close());
            if (choice == "Keep running"_L1) QCOMPARE(terminalStatus(), u"Running: altpkg install tool"_s);
        }
        QTRY_COMPARE(terminalStatus(), u"Failed or cancelled (exit code 130): altpkg install tool"_s);
        QVERIFY(terminal->isVisible() && terminal->close());
    }

    void security()
    {
        qputenv("FAKE_ADVICE", "1");
        open();
        const auto *bar = m_window->findChild<QWidget *>(u"securityBar"_s);
        QTRY_VERIFY(bar->isVisible());
        QCOMPARE(detail(u"securityText"_s), u"Installed packages with known security problems: 2"_s);
        click(u"showSecurity"_s);
        m_page = m_window->findChild<QWidget *>(u"securityPage"_s);
        QVERIFY(m_page->isWindow() && m_page->isVisible());
        QCOMPARE(status(), u"Affected packages: 2"_s);
        auto *list = m_page->findChild<QTreeWidget *>();
        const auto *text = m_page->findChild<QTextBrowser *>();
        QCOMPARE(list->topLevelItem(0)->text(1), u"Worse"_s);  // first, as it is worse
        QVERIFY(text->toPlainText().contains(u"a/b 1: fixed in 2-r1"_s) && text->toPlainText().contains(u"Root"_s));
        list->setCurrentItem(list->topLevelItem(1));
        const QString shown = text->toPlainText();
        QVERIFY2(shown.contains(u"Old: <b>"_s) && shown.contains(u"Text <i>"_s) && shown.contains(u"a/c 3: no version"_s), qPrintable(shown));

        // Each package once, and only those with a fix
        write(m_dir.filePath(u"state.fixed"_s), "");
        click(u"installFixes"_s);
        QTRY_VERIFY(log().contains(u"install --oneshot =a/b-2-r1"_s));
        answer(u"y\r"_s);
        QTRY_COMPARE(status(), u"No advisory is about the versions you have installed."_s);
        QVERIFY(!bar->isVisible() && !button(u"installFixes"_s)->isEnabled());

        qputenv("FAKE_FAIL", "1");
        m_window->findChild<SecurityPage *>()->reload();
        QTRY_COMPARE(status(), u"Error: no advisories"_s);
        QVERIFY(!bar->isVisible());
        qunsetenv("FAKE_FAIL");

        // Switched off: only when the window is opened
        QFile::remove(m_dir.filePath(u"state.fixed"_s));
        write(m_dir.filePath(u"state.settings"_s), "gui.security_reminder=no\n");
        m_window.reset();  // it would check again, as its window is open
        QFile::remove(m_dir.filePath(u"log"_s));
        open();
        QTRY_VERIFY(action(u"openSecurity"_s)->isVisible());
        QTest::qWait(200);
        QVERIFY(log().filter(u"security"_s).isEmpty());
        action(u"openSecurity"_s)->trigger();
        m_page = m_window->findChild<QWidget *>(u"securityPage"_s);
        QTRY_COMPARE(status(), u"Affected packages: 2"_s);
        QVERIFY(!m_window->findChild<QWidget *>(u"securityBar"_s)->isVisible());
    }

    void news()
    {
        qputenv("FAKE_UNREAD", "true");
        open();
        const auto *bar = m_window->findChild<QWidget *>(u"newsBar"_s);
        QTRY_VERIFY(bar->isVisible());
        QCOMPARE(detail(u"newsText"_s), u"Unread news of Gentoo: 2"_s);
        click(u"readNews"_s);
        m_page = m_window->findChild<QWidget *>(u"newsPage"_s);
        QVERIFY(m_page->isWindow() && m_page->isVisible());
        QTRY_COMPARE(status(), u"Unread: 2 of 3"_s);
        auto *list = m_page->findChild<QTreeWidget *>();
        auto *text = m_page->findChild<QTextBrowser *>();
        QCOMPARE(list->currentIndex().row(), 1);  // the newest unread one
        QVERIFY(!list->topLevelItem(0)->font(1).bold() && list->topLevelItem(1)->font(1).bold());
        const QString shown = text->toPlainText();
        QVERIFY2(shown.contains(u"Two <b>"_s) && shown.contains(u"Me <me@e.org>"_s), qPrintable(shown));
        QVERIFY2(shown.contains(u"See <https://e.org/a?b&c>."_s) && shown.contains(u"  - indented <i>"_s), qPrintable(shown));
        QVERIFY2(text->toHtml().contains(u"href=\"https://e.org/a?b&amp;c\""_s), qPrintable(text->toHtml()));

        const bool root = geteuid() == 0;  // needs no password
        if (!root) {
            qputenv("FAKE_PKEXEC", "126");
            click(u"markNews"_s);
            QVERIFY(!button(u"markNews"_s)->isEnabled() && !button(u"markAllNews"_s)->isEnabled());
            QTRY_COMPARE(status(), u"Not marked: no password was given"_s);
            QTest::keyClick(m_page, Qt::Key_F5);  // also happens when the window gets active again
            QTest::qWait(200);
            QCOMPARE(status(), u"Not marked: no password was given"_s);
            qunsetenv("FAKE_PKEXEC");
        }
        // Loads them again between the change and the end of the command
        qputenv("FAKE_DELAY", "0.6");
        click(u"markNews"_s);
        QTest::qWait(200);
        QTest::keyClick(m_page, Qt::Key_F5);
        QTRY_VERIFY(!list->topLevelItem(1)->font(1).bold());
        QCOMPARE(status(), u"Marking…"_s);
        QTRY_COMPARE(status(), u"Unread: 1 of 3"_s);
        qunsetenv("FAKE_DELAY");
        QCOMPARE(log().filter(u"news mark"_s), root ? QStringList{u"news mark 2026-2"_s}
                                                    : (QStringList{u"pkexec news mark"_s, u"pkexec news mark"_s, u"news mark 2026-2"_s}));
        QCOMPARE(list->currentIndex().row(), 1);
        QCOMPARE(text->toPlainText(), shown);
        QVERIFY(!button(u"markNews"_s)->isEnabled() && bar->isVisible());
        list->setCurrentItem(list->topLevelItem(2));
        QVERIFY(text->toPlainText().contains(u"One"_s) && button(u"markNews"_s)->isEnabled());

        // The group portage needs no password
        QVERIFY(QDir().mkpath(m_dir.filePath(u"root/var/lib/gentoo/news"_s)));
        qputenv("FAKE_PKEXEC", "127");
        click(u"markAllNews"_s);
        QTRY_COMPARE(status(), u"Unread: 0 of 3"_s);
        QVERIFY(log().contains(u"news mark"_s));
        QVERIFY(!bar->isVisible() && !button(u"markAllNews"_s)->isEnabled());

        write(m_dir.filePath(u"state.news"_s), "");
        write(m_dir.filePath(u"state.settings"_s), "gui.news_reminder=no\n");
        open();
        QTRY_VERIFY(action(u"openNews"_s)->isVisible());
        QTest::qWait(300);
        QVERIFY(!m_window->findChild<QWidget *>(u"newsBar"_s)->isVisible());
        showPage(u"newsPage"_s);
        m_page = m_window->findChild<QWidget *>(u"newsPage"_s);
        QTRY_COMPARE(status(), u"Unread: 2 of 3"_s);
        QVERIFY(!m_window->findChild<QWidget *>(u"newsBar"_s)->isVisible());
    }

    void history()
    {
        open();
        QTRY_VERIFY(action(u"openHistory"_s)->isVisible());
        m_page = m_window->findChild<QWidget *>(u"historyPage"_s);
        auto *list = m_page->findChild<QTreeWidget *>();
        const bool root = geteuid() == 0;  // needs no password
        if (!root) {
            qputenv("FAKE_PKEXEC", "126");
            action(u"openHistory"_s)->trigger();
            QTRY_COMPARE(status(), u"Cannot read the history: no password was given"_s);
            m_page->close();
            qunsetenv("FAKE_PKEXEC");
        }
        action(u"openHistory"_s)->trigger();
        QTRY_COMPARE(status(), u"Entries: 4"_s);
        QCOMPARE(log().contains(u"pkexec history --json"_s), !root);
        const auto row = [list](int index) {
            QStringList texts;
            for (int column = 1; column < 6; column++) texts.append(list->topLevelItem(index)->text(column));
            return texts.join(u'|');
        };
        QCOMPARE(row(0), u"dev-libs/a|updated|1 → 2|Source|2 h 1 min"_s);
        QCOMPARE(row(1), u"dev-libs/b|installed|1|Binary|5 s"_s);
        QCOMPARE(row(2), u"dev-libs/a|installed again|1|Source|1 min 0 s"_s);
        QCOMPARE(row(3), u"x/gone|removed|3||"_s);
        list->sortByColumn(5, Qt::AscendingOrder);  // not by the text
        QCOMPARE(row(1), u"dev-libs/b|installed|1|Binary|5 s"_s);
        QCOMPARE(row(3), u"dev-libs/a|updated|1 → 2|Source|2 h 1 min"_s);
        auto *input = m_page->findChild<QLineEdit *>();
        input->setText(u"LIBS/A"_s);
        QCOMPARE(status(), u"Entries: 2 of 4 · compiled: 2, on average in 1 h 1 min"_s);
        input->setText(u"gone"_s);
        QCOMPARE(status(), u"Entries: 1 of 4"_s);
        input->clear();

        // Without a password for those who may read the log
        QVERIFY(QDir().mkpath(m_dir.filePath(u"root/var/log"_s)));
        write(m_dir.filePath(u"root/var/log/emerge.log"_s), "");
        qputenv("FAKE_NOHISTORY", "1");
        QTest::keyClick(m_page, Qt::Key_F5);
        QTRY_COMPARE(status(), u"Nothing was installed yet."_s);
        QVERIFY(log().last() == "history --json --all"_L1 && log().at(log().size() - 2) != "pkexec history --json"_L1);
        qputenv("FAKE_FAIL", "1");
        QTest::keyClick(m_page, Qt::Key_F5);
        QTRY_COMPARE(status(), u"Error: no log"_s);
    }

    void more()
    {
        open();
        QTRY_COMPARE(table()->model()->rowCount(), 2);
        table()->selectRow(0);
        QTRY_VERIFY(button(u"more"_s)->isVisible());
        QVERIFY(log().filter(u"files"_s).isEmpty());
        click(u"more"_s);
        auto *window = m_window->findChild<QWidget *>(u"packageWindow"_s);
        QVERIFY(window->isVisible());
        QCOMPARE(window->windowTitle(), u"app-shells/bash"_s);
        auto *tabs = window->findChild<QTabWidget *>();
        const auto label = [window](const QString &name) { return window->findChild<QLabel *>(name)->text(); };
        QVERIFY(log().filter(u"files"_s).isEmpty());
        tabs->setCurrentIndex(1);
        QTRY_VERIFY(label(u"fileStatus"_s).startsWith(u"Files: 3 · 2"_s));
        auto *files = window->findChild<QListView *>(u"files"_s)->model();
        QCOMPARE(files->index(0, 0).data().toString(), u"/etc/A"_s);
        window->findChild<QLineEdit *>(u"fileInput"_s)->setText(u"BIN/"_s);
        QVERIFY(files->rowCount() == 2 && label(u"fileStatus"_s).startsWith(u"Files: 2 of 3"_s));
        QVERIFY(log().filter(u"depends"_s).isEmpty() && log().filter(u"history"_s).isEmpty());  // only when they are opened

        tabs->setCurrentIndex(2);
        QTRY_COMPARE(label(u"neededStatus"_s), u"Packages: 2"_s);
        QCOMPARE(window->findChild<QTreeWidget *>(u"needed"_s)->topLevelItem(0)->text(1), u"1-r1"_s);
        tabs->setCurrentIndex(3);
        auto *history = window->findChild<QWidget *>(u"packageHistory"_s);
        QTRY_VERIFY(history->findChild<QLabel *>(u"status"_s)->text().startsWith(u"Entries: 4"_s));
        QVERIFY(log().contains(u"history --json --all app-shells/bash"_s));
        tabs->setCurrentIndex(2);
        QCOMPARE(log().count(u"depends --json app-shells/bash"_s), 1);  // not again
        QTest::keyClick(window, Qt::Key_F5);
        QTRY_COMPARE(log().count(u"depends --json app-shells/bash"_s), 2);

        // Another package in the same window
        table()->selectRow(1);
        click(u"more"_s);
        QTRY_COMPARE(label(u"neededStatus"_s), u"No installed package needs it."_s);
        QCOMPARE(window->windowTitle(), u"dev-lang/python"_s);
        QCOMPARE(window->findChild<QTreeWidget *>(u"needed"_s)->topLevelItemCount(), 0);
        QVERIFY(window->findChild<QLineEdit *>(u"fileInput"_s)->text().isEmpty());
        qputenv("FAKE_FAIL", "1");
        tabs->setCurrentIndex(1);
        QTRY_COMPARE(label(u"fileStatus"_s), u"Error: no files"_s);
        qunsetenv("FAKE_FAIL");

        // One that is not installed has no files
        openTool();
        QTRY_VERIFY(button(u"more"_s)->isVisible());
        click(u"more"_s);
        tabs = m_window->findChild<QWidget *>(u"packageWindow"_s)->findChild<QTabWidget *>();
        QVERIFY(tabs->currentIndex() == 0 && !tabs->isTabEnabled(1) && !tabs->isTabEnabled(2));
        QTRY_VERIFY(log().contains(u"use flags --json tool"_s));
    }

    void packageFlags()
    {
        open();
        QTRY_COMPARE(table()->model()->rowCount(), 2);
        table()->selectRow(0);
        QTRY_VERIFY(button(u"more"_s)->isVisible());
        click(u"more"_s);
        m_page = m_window->findChild<QWidget *>(u"packageWindow"_s);
        auto *list = m_page->findChild<QTreeWidget *>(u"flags"_s);
        const auto state = [this] { return m_page->findChild<QLabel *>(u"flagStatus"_s)->text(); };
        QTRY_COMPARE(state(), u"USE flags: 3"_s);
        QCOMPARE(list->topLevelItem(0)->text(1), u"set by you"_s);
        QCOMPARE(list->topLevelItem(2)->text(1), u"fixed by the profile"_s);
        QVERIFY(!list->topLevelItem(2)->flags().testFlag(Qt::ItemIsEnabled));
        QVERIFY(list->topLevelItem(1)->checkState(0) == Qt::Checked && list->topLevelItem(0)->checkState(0) == Qt::Unchecked);
        QVERIFY(!button(u"saveFlags"_s)->isEnabled() && !button(u"defaultFlag"_s)->isEnabled());

        // There and back again is no change
        list->topLevelItem(1)->setCheckState(0, Qt::Unchecked);
        QCOMPARE(state(), u"USE flags: 3 · changes that are not saved: 1"_s);
        QCOMPARE(list->topLevelItem(1)->text(1), u"will be turned off"_s);
        list->topLevelItem(1)->setCheckState(0, Qt::Checked);
        QVERIFY(state() == "USE flags: 3"_L1 && !button(u"saveRebuild"_s)->isEnabled());

        // Cancelled, then refused by emerge
        list->topLevelItem(1)->setCheckState(0, Qt::Unchecked);
        list->setCurrentItem(list->topLevelItem(0));
        click(u"defaultFlag"_s);
        QCOMPARE(list->topLevelItem(0)->text(1), u"will be the default"_s);
        click(u"saveRebuild"_s);
        QVERIFY(!button(u"saveRebuild"_s)->isEnabled());
        QTRY_VERIFY(plan());
        QVERIFY(log().contains(u"use apply --json --reset app-shells/bash X --use app-shells/bash -wayland"_s));
        click(u"rejectPlan"_s);
        QTRY_VERIFY(!plan());
        qputenv("FAKE_FLAGS", "x\n  The following REQUIRED_USE flag constraints are unsatisfied:\n    any-of ( a b )\n\nmore");
        click(u"saveFlags"_s);
        const auto problem = [this] { return m_window->findChild<QMessageBox *>(u"flagProblem"_s); };
        QTRY_VERIFY(problem());
        QVERIFY2(problem()->informativeText().contains(u"It needs:\n\nany-of ( a b )\n\n"_s), qPrintable(problem()->informativeText()));
        problem()->reject();
        QTRY_VERIFY(!problem());
        qunsetenv("FAKE_FLAGS");
        QVERIFY(log().filter(QRegularExpression(u"^use apply --(use|reset)"_s)).isEmpty());  // nothing was saved
        QCOMPARE(state(), u"USE flags: 3 · changes that are not saved: 2"_s);

        // An error keeps the changes
        qputenv("FAKE_FAIL", "1");
        click(u"saveFlags"_s);
        QTRY_COMPARE(state(), u"Not saved: disk full"_s);
        qunsetenv("FAKE_FAIL");
        click(u"saveRebuild"_s);
        QTRY_VERIFY(plan());
        click(u"acceptPlan"_s);
        QTRY_VERIFY(log().contains(u"install --oneshot --yes app-shells/bash -- --binpkg-respect-use=y"_s));
        QCOMPARE(log().count(u"use apply --reset app-shells/bash X --use app-shells/bash -wayland"_s), 2);
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg install --oneshot app-shells/bash"_s);
        QTRY_COMPARE(state(), u"USE flags: 3"_s);
        QCOMPARE(list->topLevelItem(1)->text(1), u"after a rebuild"_s);

        // Other packages need something too: the usual way with a proposal
        list->topLevelItem(0)->setCheckState(0, Qt::Checked);
        qputenv("FAKE_FLAGS", "- a/b-1::gentoo (Change USE: +x)");
        click(u"saveRebuild"_s);
        QTRY_VERIFY(problem());
        QVERIFY(problem()->informativeText().contains(u"a/b-1::gentoo"_s));
        for (auto *choice : problem()->buttons()) {
            if (choice->text() == "Save anyway"_L1) choice->click();
        }
        QTRY_VERIFY(log().contains(u"use --json app-shells/bash"_s));

        // A later file would win, so there is no way to save it anyway
        QTRY_VERIFY(m_window->findChild<QMessageBox *>(u"testingDialog"_s));
        m_window->findChild<QMessageBox *>(u"testingDialog"_s)->reject();
        QTRY_COMPARE(state(), u"USE flags: 3"_s);
        list->topLevelItem(0)->setCheckState(0, Qt::Checked);
        qputenv("FAKE_FLAGS", "Error: app-shells/bash needs 'X', but /etc/portage/package.use/zz says the opposite, and more.");
        QTRY_VERIFY(button(u"saveFlags"_s)->isEnabled());
        click(u"saveFlags"_s);
        const auto conflict = [this] { return m_window->findChild<QMessageBox *>(u"flagConflict"_s); };
        QTRY_VERIFY(conflict());
        QVERIFY(conflict()->informativeText().contains(u"\n\n/etc/portage/package.use/zz\napp-shells/bash needs: X\n\n"_s));
        QVERIFY(!problem() && conflict()->buttons().size() == 1);
        conflict()->reject();
        QCOMPARE(state(), u"USE flags: 3 · changes that are not saved: 1"_s);
        qunsetenv("FAKE_FLAGS");
    }

    void contextMenu()
    {
        open();
        QTRY_COMPARE(table()->model()->rowCount(), 2);
        QTRY_VERIFY(!button(u"more"_s)->isHidden());  // once the distribution is known
        const auto menu = [this] { return m_window->findChild<QMenu *>(u"packageMenu"_s); };
        const auto point = [this](int row) { return table()->visualRect(table()->model()->index(row, 1)).center(); };
        const auto names = [&] {
            QStringList names;
            for (const QAction *action : menu()->actions()) {
                if (!action->isSeparator()) names.append(action->objectName());
            }
            return names.join(u' ');
        };
        emit table()->customContextMenuRequested(QPoint(5, table()->viewport()->height() - 2));
        QVERIFY(!menu());  // below the packages
        emit table()->customContextMenuRequested(point(1));
        QVERIFY(menu() && menu()->isVisible());
        QCOMPARE(detail(u"name"_s), u"python"_s);
        QCOMPARE(names(), u"removeAction moreAction copyName"_s);
        menu()->findChild<QAction *>(u"copyName"_s)->trigger();
        QCOMPARE(QGuiApplication::clipboard()->text(), u"dev-lang/python"_s);
        menu()->close();
        QTRY_VERIFY(!menu());
        emit table()->customContextMenuRequested(point(0));
        menu()->findChild<QAction *>(u"moreAction"_s)->trigger();
        auto *window = m_window->findChild<QWidget *>(u"packageWindow"_s);
        QVERIFY(window->isVisible());
        QCOMPARE(window->windowTitle(), u"app-shells/bash"_s);
        menu()->findChild<QAction *>(u"removeAction"_s)->trigger();
        QVERIFY(m_window->findChild<QMessageBox *>()->text().contains(u"app-shells/bash"_s));
        m_window->findChild<QMessageBox *>()->reject();

        openTool();
        emit table()->customContextMenuRequested(point(0));
        QVERIFY(names().startsWith("installAction"_L1));
        menu()->findChild<QAction *>(u"installAction"_s)->trigger();
        answer(u"n\r"_s);
        QVERIFY(log().contains(u"install tool"_s));
    }

    void plainOutput()
    {
        QCOMPARE(CommandLog::plainText(u"a\x1b[1;31mb\x1b[0m\r\n10%\r20%\r\nx|\b/\b\x1b]0;title\x07 y\x1b(B\r\n\r"_s), u"ab\n20%\nx y\n"_s);
        const auto line = [](const QString &text) { return CommandLog::errorLine(text); };
        QCOMPARE(line(u"fine\n0 errors\n-Werror=x"_s), -1);
        QCOMPARE(line(u"a\nx.c:3:1: error: y\nz"_s), 1);
        QCOMPARE(line(u"a\n * ERROR: a/b-1::gentoo failed (unpack phase):\nerror: later"_s), 1);
        // Too long before the end
        const QString report = u" * ERROR: a/b-1::gentoo failed (compile phase):"_s;
        QCOMPARE(line(u"error: harmless\n"_s + u"x\n"_s.repeated(500) + u"ld: undefined reference to `y'\n"_s + report), 501);
        for (int i = 0; i < 53; i++) {
            CommandLog::save(u"c %1"_s.arg(i), i % 2, u"text\n"_s);
            QTest::qWait(2);
        }
        const auto entries = CommandLog::entries();
        QCOMPARE(entries.size(), 50);
        QVERIFY(entries.first().command == "c 52"_L1 && entries.first().code == 0 && entries.at(1).code == 1);
        QCOMPARE(CommandLog::read(entries.first().path), u"text\n"_s);
        QCOMPARE(QFile::permissions(entries.first().path) & (QFile::ReadGroup | QFile::ReadOther), QFile::Permissions());
    }

    void logs()
    {
        // A failure
        qputenv("FAKE_BREAK", "1");
        open(u"installedPage"_s);
        QTRY_VERIFY(check(u"app-shells/bash"_s));
        click(u"applyQueue"_s);
        QTRY_VERIFY(plan());
        click(u"acceptPlan"_s);
        QTRY_VERIFY(terminalStatus().startsWith("Failed"_L1));
        QVERIFY(button(u"showError"_s)->isVisible());
        click(u"showError"_s);
        m_page = m_window->findChild<QWidget *>(u"logsPage"_s);
        QVERIFY(m_page->isVisible());
        auto *tabs = m_page->findChild<QTabWidget *>();
        const auto list = [&] { return tabs->currentWidget()->findChild<QTreeWidget *>(); };
        const auto text = [&] { return tabs->currentWidget()->findChild<QPlainTextEdit *>(); };
        const auto state = [&] { return tabs->currentWidget()->findChild<QLabel *>(u"status"_s)->text(); };
        const auto marked = [&] { return text()->extraSelections().isEmpty() ? QString() : text()->extraSelections().first().cursor.block().text(); };
        QCOMPARE(list()->topLevelItemCount(), 1);
        QCOMPARE(list()->topLevelItem(0)->text(1), u"altpkg remove app-shells/bash"_s);
        QCOMPARE(list()->topLevelItem(0)->text(2), u"failed (3)"_s);
        QCOMPARE(marked(), u"x.c:1: error: bad"_s);

        tabs->setCurrentIndex(1);
        QTRY_COMPARE(state(), u"Entries: 2"_s);
        QCOMPARE(list()->topLevelItem(0)->text(2), u"warning"_s);
        QVERIFY(text()->toPlainText().contains(u"Old kernel"_s) && marked().isEmpty());
        tabs->currentWidget()->findChild<QCheckBox *>()->setChecked(true);
        QCOMPARE(state(), u"Entries: 1 of 2"_s);

        const bool root = geteuid() == 0;  // needs no password
        tabs->setCurrentIndex(2);
        QTRY_COMPARE(state(), u"Entries: 2"_s);
        QVERIFY(!log().contains(u"pkexec logs builds"_s));
        QCOMPARE(marked(), u"x.c:1:2: error: no <b>"_s);
        list()->setCurrentItem(list()->topLevelItem(1));
        QCOMPARE(text()->toPlainText(), u"checking\n"_s);
        QVERIFY(marked().isEmpty());
        if (root) return;
        qputenv("FAKE_LOCKED", "1");
        qputenv("FAKE_PKEXEC", "126");
        QTest::keyClick(m_page, Qt::Key_F5);
        QTRY_COMPARE(state(), u"Cannot read the logs: no password was given"_s);
        qunsetenv("FAKE_PKEXEC");
        QTest::keyClick(m_page, Qt::Key_F5);
        QTRY_COMPARE(state(), u"Entries: 2"_s);
        QCOMPARE(log().count(u"pkexec logs builds"_s), 2);
    }

    void tray()
    {
        qputenv("XDG_RUNTIME_DIR", m_dir.path().toUtf8());
        open();
        QVERIFY(!m_window->findChild<TrayIcon *>() && QApplication::quitOnLastWindowClosed());
        QVERIFY(!Instance::callOther(true));
        m_window.reset();

        qputenv("ALTPKG_GUI_TRAY", "1");
        write(m_dir.filePath(u"state.settings"_s), "gui.tray=yes\ngui.check_on_start=no\n");
        Settings::instance().load();
        m_window = std::make_unique<MainWindow>();  // like with --tray: not shown
        auto *tray = m_window->findChild<TrayIcon *>();
        QVERIFY(tray && !QApplication::quitOnLastWindowClosed());
        QSignalSpy notified(tray, &TrayIcon::notified);
        QTRY_COMPARE(notified.size(), 1);
        QCOMPARE(notified.first().first().toString(), u"Updates available: 2\nsys-libs/zlib 4\nsys-libs/glibc 2"_s);
        // Not again for the same ones, also if there were none for a moment
        const auto check = [&] {
            const auto before = log().count(u"list --json --upgradable --all"_s);
            emit tray->checkRequested();
            QTRY_COMPARE(log().count(u"list --json --upgradable --all"_s), before + 1);
            QTRY_VERIFY(action(u"check"_s)->isEnabled());
        };
        check();
        write(m_dir.filePath(u"state.up"_s), "");
        check();
        QFile::remove(m_dir.filePath(u"state.up"_s));
        check();
        QCOMPARE(notified.size(), 1);

        // A second start shows this window
        QVERIFY(!m_window->isVisible() && Instance::callOther(false));
        QTest::qWait(100);
        QVERIFY(!m_window->isVisible() && Instance::callOther(true));
        QTRY_VERIFY(m_window->isVisible());
        QVERIFY(m_window->close() && !m_window->isVisible());
        emit tray->updatesRequested();
        QVERIFY(m_window->isVisible() && m_window->findChild<QWidget *>(u"updatesPage"_s)->isVisible());

        write(m_dir.filePath(u"state.settings"_s), "gui.tray=no\n");
        Settings::instance().load();
        QVERIFY(!m_window->findChild<TrayIcon *>() && QApplication::quitOnLastWindowClosed());
        QVERIFY(!Instance::callOther(true));
    }

    void categories()
    {
        open();
        auto *category = m_page->findChild<QComboBox *>(u"category"_s);
        QTRY_VERIFY(category->isVisible());
        QTRY_COMPARE(status(), u"Packages: 2"_s);
        category->setCurrentIndex(category->findData(u"development"_s));
        QCOMPARE(status(), u"Packages: 1 of 2"_s);
        QCOMPARE(cell(0, 0), u"dev-lang/python"_s);
        type(u"bash"_s);
        QCOMPARE(status(), u"No packages found."_s);
        category->setCurrentIndex(0);
        QCOMPARE(cell(0, 0), u"app-shells/bash"_s);

        showPage(u"searchPage"_s);
        m_page = m_window->findChild<QWidget *>(u"searchPage"_s);
        category = m_page->findChild<QComboBox *>(u"category"_s);
        const auto *descriptions = m_page->findChild<QCheckBox *>(u"descriptions"_s);
        category->setCurrentIndex(category->findData(u"games"_s));
        auto *available = m_page->findChild<QCheckBox *>(u"testing"_s);
        QVERIFY(!descriptions->isVisible() && available->isVisible());
        QTRY_COMPARE(status(), u"Packages: 2 of 4"_s);
        available->setChecked(true);
        QCOMPARE(status(), u"Packages: 3 of 4"_s);  // never the masked one
        available->setChecked(false);
        type(u"q"_s);
        QCOMPARE(status(), u"Packages: 1 of 4"_s);
        QCOMPARE(cell(0, 0), u"games-fps/quake"_s);
        QTest::qWait(400);
        QCOMPARE(log().count(u"category --json games"_s), 1);  // not for every letter
        QVERIFY(log().filter(u"search"_s).isEmpty());
        type(u"bash"_s);
        QCOMPARE(table()->model()->rowCount(), 0);
        category->setCurrentIndex(0);  // searches everywhere
        QTRY_COMPARE(table()->model()->rowCount(), 1);
        QCOMPARE(cell(0, 0), u"app-shells/bash"_s);
        QVERIFY(descriptions->isVisible() && !available->isVisible());
        type(u"masked"_s);  // but the search still finds these
        QTRY_COMPARE(cell(0, 0), u"masked"_s);
    }

    void testingBranch()
    {
        open(u"searchPage"_s);
        auto *category = m_page->findChild<QComboBox *>(u"category"_s);
        QTRY_VERIFY(category->isVisible());
        category->setCurrentIndex(category->findData(u"games"_s));
        m_page->findChild<QCheckBox *>(u"testing"_s)->setChecked(true);
        type(u"testing"_s);
        QTRY_COMPARE(table()->model()->rowCount(), 1);
        QCOMPARE(cell(0, 2), u"~0.9"_s);
        table()->selectRow(0);
        QCOMPARE(detail(u"available"_s), u"0.9 (testing branch)"_s);
        const auto dialog = [this] { return m_window->findChild<QMessageBox *>(u"testingDialog"_s); };
        const auto error = [this] { return m_window->findChild<QMessageBox *>(u"testingError"_s); };
        const auto choose = [&](const QString &text) {
            for (auto *choice : dialog()->buttons()) {
                if (choice->text().contains(text)) return choice->click();
            }
            QFAIL("no such button");
        };

        click(u"install"_s);
        QVERIFY(!button(u"install"_s)->isEnabled());
        QCOMPARE(m_window->findChild<QPushButton *>(u"install"_s)->text(), u"Checking what it needs…"_s);
        QTRY_VERIFY(dialog());
        QVERIFY(dialog()->informativeText().contains(u"games-fps/testing ~amd64\ndev-libs/x ~amd64\n"_s));
        QVERIFY(dialog()->informativeText().contains(u"dev-libs/x c\n"_s));
        QCOMPARE(dialog()->icon(), QMessageBox::Warning);
        QVERIFY(dialog()->informativeText().contains(u"tab Testing"_s));
        choose(u"Cancel"_s);
        QTRY_VERIFY(!dialog());
        QVERIFY(button(u"install"_s)->isEnabled());
        QVERIFY(log().filter(u"use apply"_s).isEmpty());

        if (geteuid() != 0) {
            qputenv("FAKE_PKEXEC", "126");
            click(u"install"_s);
            QTRY_VERIFY(dialog());
            choose(u"Add"_s);
            QTRY_VERIFY(error());
            QCOMPARE(error()->informativeText(), u"no password was given"_s);
            error()->close();
            QTRY_VERIFY(!error());
            QVERIFY(button(u"install"_s)->isEnabled() && !m_window->findChild<QTermWidget *>());
            qunsetenv("FAKE_PKEXEC");
        }
        qputenv("FAKE_FAIL", "1");
        click(u"install"_s);
        QTRY_VERIFY(error());
        QCOMPARE(error()->informativeText(), u"masked <b>"_s);
        QCOMPARE(error()->textFormat(), Qt::PlainText);
        error()->close();
        QTRY_VERIFY(!error());
        qunsetenv("FAKE_FAIL");

        click(u"install"_s);
        QTRY_VERIFY(dialog());
        choose(u"Add"_s);
        answer(u"y\r"_s);
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg install games-fps/testing"_s);
        QVERIFY(log().contains(u"use apply --testing games-fps/testing::guru --testing dev-libs/x --use dev-libs/x c"_s));

        // Nothing to add, so nothing to ask
        qputenv("FAKE_ACCEPTED", "1");
        QTRY_VERIFY(button(u"install"_s)->isEnabled());
        click(u"install"_s);
        answer(u"n\r"_s);
        QVERIFY(!dialog());
        QCOMPARE(log().count(u"use apply --testing games-fps/testing::guru --testing dev-libs/x --use dev-libs/x c"_s), 1);
    }

    void testingEntries()
    {
        open();
        auto *tabs = m_window->findChild<SideBar *>(u"tabs"_s);
        const int index = tabs->count() - 3;
        QTRY_VERIFY(tabs->isTabVisible(index));
        QVERIFY(!log().contains(u"testing list --json"_s));  // only when it is needed
        showPage(u"testingPage"_s);
        m_page = m_window->findChild<QWidget *>(u"testingPage"_s);
        QVERIFY(m_page->isVisible());
        QTRY_COMPARE(status(), u"Entries: 4"_s);
        auto *list = m_window->findChild<QTreeWidget *>(u"testingList"_s);
        const auto group = [list](const QString &name) { return list->findItems(name, Qt::MatchExactly).value(0); };
        QCOMPARE(list->topLevelItemCount(), 3);
        QCOMPARE(group(u"games-fps"_s)->childCount(), 2);
        QCOMPARE(group(u"games-fps"_s)->child(0)->text(2), u"not installed"_s);
        QCOMPARE(group(u"Other entries"_s)->child(0)->text(0), u"*/*::x"_s);
        QVERIFY(!button(u"removeTesting"_s)->isEnabled());

        // Still installed: asks first. The category stands for both packages.
        const auto question = [this] { return m_window->findChild<QMessageBox *>(u"testingRemoval"_s); };
        group(u"games-fps"_s)->setSelected(true);
        click(u"removeTesting"_s);
        QVERIFY(question() && question()->informativeText().startsWith(u"games-fps/testing\n\n"_s));
        question()->close();
        QTRY_VERIFY(!question());
        QVERIFY(log().filter(u"testing remove"_s).isEmpty());

        // The others need no question
        click(u"selectUninstalled"_s);
        QCOMPARE(list->selectedItems().size(), 2);
        qputenv("FAKE_FAIL", "1");
        click(u"removeTesting"_s);
        QTRY_COMPARE(status(), u"Not removed: Error: disk full"_s);
        qunsetenv("FAKE_FAIL");
        m_window->activateWindow();
        QTest::qWait(200);
        QCOMPARE(status(), u"Not removed: Error: disk full"_s);
        click(u"removeTesting"_s);
        QVERIFY(!question());
        QTRY_COMPARE(status(), u"Entries: 2"_s);
        QCOMPARE(log().count(u"testing remove dev-libs/x games-fps/gone"_s), 2);
        QVERIFY(!button(u"selectUninstalled"_s)->isEnabled() && !button(u"removeTesting"_s)->isEnabled());

        list->selectAll();
        click(u"removeTesting"_s);
        for (auto *choice : question()->buttons()) {
            if (choice->text().contains("Remove"_L1)) choice->click();
        }
        QTRY_COMPARE(status(), u"No testing packages are accepted."_s);
        QCOMPARE(list->topLevelItemCount(), 0);
    }

    void installSeveral()
    {
        open(u"searchPage"_s);
        auto *bar = m_window->findChild<QLabel *>(u"queueText"_s);
        QTRY_VERIFY(m_window->findChild<SideBar *>(u"tabs"_s)->isTabVisible(4));  // it is Gentoo
        type(u"multi-b"_s);
        QTRY_COMPARE(cell(1, 0), u"x/multi-b"_s);
        QVERIFY(!bar->isVisible());  // nothing is in it
        QVERIFY(!check(u"x/old-b"_s) && !check(u"x/masked-b"_s));
        QVERIFY(check(u"x/multi-b"_s));
        QVERIFY(button(u"applyQueue"_s)->isEnabled());
        type(u"multi-a"_s);
        QTRY_COMPARE(cell(1, 0), u"x/multi-a"_s);
        QCOMPARE(bar->text(), u"To install: 1"_s);  // from the other search
        QVERIFY(check(u"x/multi-a"_s));
        QCOMPARE(bar->text(), u"To install: 2"_s);
        click(u"cancelQueue"_s);
        QVERIFY(!bar->isVisible());
        QCOMPARE(table()->model()->index(1, 0).data(Qt::CheckStateRole).toInt(), int(Qt::Unchecked));
        QVERIFY(check(u"x/multi-a"_s));
        type(u"multi-b"_s);
        QTRY_COMPARE(cell(1, 0), u"x/multi-b"_s);
        QVERIFY(check(u"x/multi-b"_s));

        click(u"applyQueue"_s);
        QVERIFY(!button(u"applyQueue"_s)->isEnabled());
        const auto dialog = [this] { return m_window->findChild<QMessageBox *>(u"testingDialog"_s); };
        QTRY_VERIFY(dialog());
        QCOMPARE(dialog()->text(), u"Other USE flags are needed to install: x/multi-a, x/multi-b"_s);
        QCOMPARE(log().count(u"use --json x/multi-a x/multi-b"_s), 1);
        for (auto *choice : dialog()->buttons()) {
            if (choice->text().contains("Add"_L1)) choice->click();
        }
        QTRY_VERIFY(plan());
        QCOMPARE(bar->text(), u"Looking for dependencies…"_s);
        click(u"rejectPlan"_s);
        QTRY_VERIFY(!plan());
        QVERIFY(button(u"applyQueue"_s)->isEnabled());
        QCOMPARE(bar->text(), u"To install: 2"_s);  // nothing was installed
        qputenv("FAKE_ACCEPTED", "1");
        click(u"applyQueue"_s);
        QTRY_VERIFY(plan());
        auto *list = plan()->findChild<QTreeWidget *>();
        QCOMPARE(list->topLevelItemCount(), 2);
        QCOMPARE(list->topLevelItem(0)->text(0), u"To install: 2"_s);
        QCOMPARE(list->topLevelItem(1)->text(0), u"Dependencies, also to install: 1"_s);
        QCOMPARE(list->topLevelItem(1)->child(0)->text(0), u"dev-libs/dep"_s);
        QCOMPARE(list->topLevelItem(1)->child(0)->text(2), u"Update from 1"_s);
        QVERIFY(!plan()->findChild<QLabel *>(u"planNote"_s)->isVisible());
        QVERIFY(plan()->findChild<QPushButton *>(u"acceptPlan"_s)->isDefault());
        click(u"acceptPlan"_s);  // emerge does not ask again
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg install x/multi-a x/multi-b"_s);
        QCOMPARE(log().count(u"install --yes x/multi-a x/multi-b"_s), 1);
        QTRY_VERIFY(!bar->isVisible());
    }

    void namesAreVisible()
    {
        open();
        QTRY_COMPARE(table()->model()->rowCount(), 2);
        QTRY_VERIFY(m_window->findChild<SideBar *>(u"tabs"_s)->isTabVisible(4));  // it is Gentoo
        AlternateStyle style;
        table()->setStyle(&style);
        table()->viewport()->setStyle(&style);
        const auto textPixels = [this](int row) {
            const QRect rect = table()->visualRect(table()->model()->index(row, 0)).adjusted(30, 2, -2, -2);
            const QImage image = table()->viewport()->grab(rect).toImage();
            int count = 0;
            for (int y = 0; y < image.height(); y++) {
                for (int x = 0; x < image.width(); x++) count += qAbs(image.pixelColor(x, y).lightness() - image.pixelColor(0, 0).lightness()) > 80;
            }
            return count;
        };
        for (const bool selected : {false, true}) {
            for (int row = 0; row < 2; row++) {
                if (selected) table()->selectRow(row);
                QVERIFY2(textPixels(row) > 50, qPrintable(QString::number(row)));
                QVERIFY(boxColor(table(), row).contains(u"red"_s));  // the selection is blue
            }
        }
        table()->viewport()->setStyle(nullptr);
        table()->setStyle(nullptr);
    }

    void removeFromSearch()
    {
        open();
        const auto text = [this] { return detail(u"queueText"_s); };
        QTRY_COMPARE(table()->model()->rowCount(), 2);
        QTableView *installed = table();
        showPage(u"searchPage"_s);
        m_page = m_window->findChild<QWidget *>(u"searchPage"_s);
        QTRY_VERIFY(m_window->findChild<SideBar *>(u"tabs"_s)->isTabVisible(4));  // it is Gentoo
        type(u"bash"_s);
        QTRY_COMPARE(table()->model()->rowCount(), 1);
        const auto state = [](QTableView *view) { return view->model()->index(0, 0).data(Qt::CheckStateRole).toInt(); };
        QCOMPARE(installed->model()->index(0, 0).data().toString(), u"app-shells/bash"_s);
        QVERIFY(check(u"app-shells/bash"_s));
        QCOMPARE(text(), u"To remove: 1"_s);
        QCOMPARE(state(installed), int(Qt::Checked));
        QCOMPARE(state(table()), int(Qt::Checked));
        QCOMPARE(boxColor(table(), 0), u"red"_s);
        QCOMPARE(boxColor(installed, 1), u"red"_s);  // also if it is not checked
        // Both ways
        QVERIFY(installed->model()->setData(installed->model()->index(0, 0), Qt::Unchecked, Qt::CheckStateRole));
        QCOMPARE(state(table()), int(Qt::Unchecked));
        QVERIFY(check(u"app-shells/bash"_s));

        // The mark stays during other searches, next to one for an installation
        type(u"multi-a"_s);
        QTRY_COMPARE(cell(1, 0), u"x/multi-a"_s);
        QVERIFY(check(u"x/multi-a"_s));
        QCOMPARE(boxColor(table(), 1), u"green"_s);
        click(u"showQueue"_s);
        auto *queue = m_window->findChild<QListWidget *>(u"queue"_s);
        QCOMPARE(boxColor(queue, 0), u"green"_s);
        QCOMPARE(boxColor(queue, 1), u"red"_s);
        QCOMPARE(text(), u"To install: 1 · To remove: 1"_s);
        // With the keyboard
        table()->setFocus();
        table()->setCurrentIndex(table()->model()->index(1, 0));
        QTest::keyClick(table(), Qt::Key_Space);
        QCOMPARE(text(), u"To remove: 1"_s);
        click(u"cancelQueue"_s);
        QCOMPARE(state(installed), int(Qt::Unchecked));
        type(u"bash"_s);
        QTRY_COMPARE(table()->model()->rowCount(), 1);
        QVERIFY(check(u"app-shells/bash"_s));

        click(u"applyQueue"_s);
        QVERIFY(plan());
        QCOMPARE(plan()->findChild<QTreeWidget *>()->topLevelItem(0)->child(0)->text(0), u"app-shells/bash"_s);
        click(u"acceptPlan"_s);
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg remove app-shells/bash"_s);
        QCOMPARE(log().count(u"remove app-shells/bash -- --ask=n"_s), 1);
        QTRY_VERIFY(text().isEmpty());
    }

    void queue()
    {
        open();
        auto *bar = m_window->findChild<QWidget *>(u"queueBar"_s);
        const auto text = [this] { return detail(u"queueText"_s); };
        QTRY_VERIFY(m_window->findChild<SideBar *>(u"tabs"_s)->isTabVisible(4));  // it is Gentoo
        QTRY_COMPARE(table()->model()->rowCount(), 2);
        QVERIFY(!bar->isVisible());
        QVERIFY(check(u"app-shells/bash"_s) && check(u"dev-lang/python"_s));
        QVERIFY(bar->isVisible());
        QCOMPARE(text(), u"To remove: 2"_s);
        type(u"python"_s);  // the filter does not change the queue
        QCOMPARE(text(), u"To remove: 2"_s);
        type(QString());

        // One is taken out in the list
        auto *list = m_window->findChild<QListWidget *>(u"queue"_s);
        QVERIFY(!list->isVisible());
        click(u"showQueue"_s);
        QVERIFY(list->isVisible());
        QCOMPARE(list->count(), 2);
        for (int row = 0; row < 2; row++) {
            if (list->item(row)->text() == "Remove dev-lang/python"_L1) {
                list->item(row)->setCheckState(Qt::Unchecked);
                break;
            }
        }
        QTRY_COMPARE(text(), u"To remove: 1"_s);
        QCOMPARE(list->count(), 1);

        showPage(u"updatesPage"_s);
        QVERIFY(!bar->isVisible());
        showPage(u"searchPage"_s);
        QVERIFY(bar->isVisible());
        m_page = m_window->findChild<QWidget *>(u"searchPage"_s);
        type(u"multi-a"_s);
        QTRY_COMPARE(cell(1, 0), u"x/multi-a"_s);
        QVERIFY(check(u"x/multi-a"_s));
        QCOMPARE(text(), u"To install: 1 · To remove: 1"_s);

        qputenv("FAKE_ACCEPTED", "1");
        click(u"applyQueue"_s);
        QTRY_VERIFY(plan());
        auto *shown = plan()->findChild<QTreeWidget *>();
        QCOMPARE(shown->topLevelItemCount(), 3);
        QCOMPARE(shown->topLevelItem(2)->text(0), u"To remove: 1"_s);
        QCOMPARE(shown->topLevelItem(2)->child(0)->text(0), u"app-shells/bash"_s);
        QVERIFY(plan()->findChild<QLabel *>(u"planNote"_s)->isVisible());
        QVERIFY(plan()->findChild<QPushButton *>(u"rejectPlan"_s)->isDefault());
        QTest::keyClick(plan(), Qt::Key_Escape);
        QTRY_VERIFY(!plan());
        QVERIFY(log().filter(u"install --yes"_s).isEmpty());
        QCOMPARE(text(), u"To install: 1 · To remove: 1"_s);

        // Nothing is removed if the installation fails
        qputenv("FAKE_BREAK", "1");
        click(u"applyQueue"_s);
        QTRY_VERIFY(plan());
        click(u"acceptPlan"_s);
        QTRY_VERIFY(terminalStatus().startsWith("Failed"_L1));
        QVERIFY(log().filter(u"remove "_s).isEmpty());
        QCOMPARE(text(), u"To install: 1 · To remove: 1"_s);
        qunsetenv("FAKE_BREAK");

        // Without a plan the package manager asks for both
        qputenv("FAKE_NOPLAN", "1");
        QTRY_VERIFY(!plan());
        click(u"applyQueue"_s);
        answer(u"n\r"_s);
        QTRY_VERIFY(terminalStatus().contains(u"install x/multi-a, altpkg remove app-shells/bash"_s) && terminalStatus().startsWith("Failed"_L1));
        QVERIFY(!plan());
        qunsetenv("FAKE_NOPLAN");
        qputenv("FAKE_STEPS", "1");

        click(u"applyQueue"_s);
        QTRY_VERIFY(plan());
        click(u"acceptPlan"_s);
        answer(QString());
        QTRY_COMPARE(terminalStatus(), u"Installing 1 of 2: dev-libs/dep-2-r1"_s);
        m_window->findChild<QTermWidget *>()->sendText(u"\r"_s);
        answer(QString());
        QTRY_COMPARE(terminalStatus(), u"Installing 2 of 2: x/multi-a-1"_s);
        m_window->findChild<QTermWidget *>()->sendText(u"\r"_s);
        answer(QString());
        QTRY_COMPARE(terminalStatus(), u"Removing 1 of 2: app-shells/bash-5.3"_s);
        m_window->findChild<QTermWidget *>()->sendText(u"\r"_s);
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg install x/multi-a, altpkg remove app-shells/bash"_s);
        QTRY_VERIFY(text().isEmpty());
        QVERIFY(!list->isVisible() && !button(u"applyQueue"_s)->isEnabled());

        // Only a removal
        showPage(u"installedPage"_s);
        m_page = m_window->findChild<QWidget *>(u"installedPage"_s);
        QTRY_VERIFY(check(u"dev-lang/python"_s));
        click(u"applyQueue"_s);
        QVERIFY(plan());
        QCOMPARE(plan()->findChild<QTreeWidget *>()->topLevelItemCount(), 1);
        click(u"rejectPlan"_s);
        QVERIFY(button(u"applyQueue"_s)->isEnabled());
    }

    void useFlags()
    {
        openTool();
        auto *tabs = m_window->findChild<SideBar *>(u"tabs"_s);
        QTRY_VERIFY(tabs->isTabVisible(tabs->count() - 2));
        const auto dialog = [this] { return m_window->findChild<QMessageBox *>(u"testingDialog"_s); };
        qputenv("FAKE_USE", "1");
        click(u"install"_s);
        QTRY_VERIFY(dialog());
        QCOMPARE(dialog()->text(), u"tool needs other USE flags."_s);
        QVERIFY(dialog()->informativeText().contains(u"\ndev-libs/y a -b\n"_s));
        QVERIFY(dialog()->informativeText().endsWith(u"dev-libs/y (built from source)\ndev-libs/z (binary package)"_s));
        QVERIFY(!dialog()->informativeText().contains(u"accept_keywords"_s));
        for (auto *choice : dialog()->buttons()) {
            if (choice->text().contains("Add"_L1)) choice->click();
        }
        answer(u"n\r"_s);
        QVERIFY(log().contains(u"use apply --use dev-libs/y::gentoo a -b"_s));
        QTRY_VERIFY(button(u"install"_s)->isEnabled());
        // emerge itself explains why a stable package cannot be installed
        qputenv("FAKE_FAIL", "1");
        click(u"install"_s);
        answer(u"n\r"_s);
        QVERIFY(!m_window->findChild<QMessageBox *>());
        // but not why altpkg does not set the flags
        qputenv("FAKE_FLAGS", "Error: dev-libs/y needs '-b', but /etc/portage/package.use/zz says the opposite, and more.");
        QTRY_VERIFY(button(u"install"_s)->isEnabled());
        click(u"install"_s);
        const auto refusal = [this] { return m_window->findChild<QMessageBox *>(u"testingError"_s); };
        QTRY_VERIFY(refusal());
        QVERIFY(refusal()->informativeText().contains(u"package.use/zz\ndev-libs/y needs: -b"_s));
        refusal()->reject();
        qunsetenv("FAKE_FLAGS");
        qunsetenv("FAKE_FAIL");

        showPage(u"usePage"_s);
        m_page = m_window->findChild<QWidget *>(u"usePage"_s);
        QTRY_COMPARE(status(), u"Entries: 3"_s);
        auto *list = m_window->findChild<QTreeWidget *>(u"useList"_s);
        // The window of a package changes its flags, but not for a single version
        QVERIFY(!button(u"editUse"_s)->isEnabled());
        for (int i = 0; i < 3; i++) {
            QTreeWidgetItem *item = list->topLevelItem(0)->child(i);
            list->setCurrentItem(item);
            QCOMPARE(button(u"editUse"_s)->isEnabled(), item->text(0) == "dev-libs/a"_L1);
        }
        list->setCurrentItem(list->topLevelItem(0)->child(1));
        auto *window = m_window->findChild<QWidget *>(u"packageWindow"_s);
        window->findChild<QTabWidget *>()->setCurrentIndex(3);
        click(u"editUse"_s);
        QVERIFY(window->isVisible() && window->windowTitle() == "dev-libs/a"_L1);
        QCOMPARE(window->findChild<QTabWidget *>()->currentIndex(), 0);
        QTRY_VERIFY(log().contains(u"use flags --json dev-libs/a"_s));
        QVERIFY(log().filter(u"history"_s).isEmpty());  // it may need the password
        window->close();
        emit list->itemDoubleClicked(list->topLevelItem(0)->child(1), 0);
        QVERIFY(window->isVisible());
        window->close();
        QCOMPARE(list->topLevelItem(0)->child(1)->text(1), u"x -y"_s);
        QTRY_VERIFY(button(u"selectUninstalledUse"_s)->isEnabled());
        click(u"selectUninstalledUse"_s);
        click(u"removeUse"_s);
        QTRY_COMPARE(status(), u"No USE flags are set for single packages."_s);
        QCOMPARE(log().count(u"use remove =dev-libs/v-1 dev-libs/a"_s), 1);
    }

    void overlays()
    {
        open(u"overlayPage"_s);
        auto *list = m_window->findChild<QTreeWidget *>(u"list"_s);
        QTRY_COMPARE(status(), u"Overlays: 3"_s);
        QCOMPARE(list->topLevelItem(0)->text(0), u"guru"_s);  // enabled ones first
        QVERIFY(!button(u"enableOverlay"_s)->isEnabled() && !button(u"syncOverlay"_s)->isEnabled());
        const auto run = [&](int row, const QString &name, const QString &command) {
            list->setCurrentItem(list->topLevelItem(row));
            click(name);
            if (auto *box = m_window->findChild<QMessageBox *>()) {
                for (auto *choice : box->buttons()) {
                    if (choice->text() == "Remove"_L1 || choice->text() == "Disable"_L1) choice->click();
                }
            }
            QTRY_COMPARE(terminalStatus(), u"Finished: altpkg overlay "_s + command);
            QTRY_COMPARE(status(), u"Overlays: 3"_s);
        };
        // What is installed from them
        const auto *packages = m_window->findChild<QListWidget *>(u"overlayPackages"_s);
        QVERIFY(packages->isHidden());
        QCOMPARE(list->topLevelItem(0)->text(2), u"2"_s);
        QCOMPARE(list->topLevelItem(0)->text(3), QDateTime::fromSecsSinceEpoch(1798786898).toString(u"yyyy-MM-dd HH:mm"_s));
        QVERIFY(list->topLevelItem(1)->text(2).isEmpty() && list->topLevelItem(1)->text(3).isEmpty());
        list->setCurrentItem(list->topLevelItem(0));
        QVERIFY(packages->isVisible() && packages->count() == 2);
        click(u"disableOverlay"_s);
        QPointer<QMessageBox> question = m_window->findChild<QMessageBox *>();
        QVERIFY(question && question->text().contains(u"came from it: 2."_s) && question->text().contains(u"a/b\na/c"_s));
        question->reject();
        QTRY_VERIFY(!question);
        QVERIFY(log().filter(u"overlay disable"_s).isEmpty());
        list->setCurrentItem(list->topLevelItem(1));
        QVERIFY(packages->isHidden());

        run(2, u"enableOverlay"_s, u"enable abc"_s);
        run(0, u"syncOverlay"_s, u"sync guru"_s);
        run(0, u"disableOverlay"_s, u"disable guru"_s);
        run(1, u"removeOverlay"_s, u"remove --force mine"_s);

        list->setCurrentItem(list->topLevelItem(0));
        type(u"abc"_s);
        QCOMPARE(status(), u"Overlays: 1"_s);
        QVERIFY(list->selectedItems().isEmpty() && !button(u"removeOverlay"_s)->isEnabled());

        click(u"addOverlay"_s);
        auto *dialog = m_window->findChild<QDialog *>(u"addDialog"_s);
        auto *ok = dialog->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok);
        auto *name = dialog->findChild<QLineEdit *>(u"overlayName"_s);
        name->setText(u"new"_s);
        QVERIFY(!ok->isEnabled());
        dialog->findChild<QLineEdit *>(u"overlayAddress"_s)->setText(u"https://e.org/x.git"_s);
        QVERIFY(ok->isEnabled());
        for (const QString &bad : {u"12"_s, u"-f"_s, u"a b"_s, u"a]"_s}) {
            name->setText(bad);
            QVERIFY(!ok->isEnabled());
        }
        name->setText(u"new"_s);
        ok->click();
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg overlay add new git https://e.org/x.git"_s);
    }

    void cleaning()
    {
        open(u"cleaningPage"_s);
        auto *kernels = m_window->findChild<QCheckBox *>(u"kernels"_s);
        QTRY_VERIFY(kernels->isVisible());
        click(u"clean"_s);
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg clean"_s);
        kernels->setChecked(true);
        click(u"clean"_s);
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg clean --kernels"_s);
        click(u"purge"_s);
        QTRY_COMPARE(terminalStatus(), u"Finished: altpkg purge"_s);
    }

    void otherDistribution()
    {
        qputenv("FAKE_DISTRO", "arch");
        open(u"cleaningPage"_s);
        QTRY_VERIFY(log().contains(u"distro"_s));
        QTest::qWait(200);
        qunsetenv("FAKE_DISTRO");
        QVERIFY(!action(u"openOverlays"_s)->isVisible() && !action(u"openNews"_s)->isVisible());
        QVERIFY(!log().contains(u"news --json"_s));
        // A hidden tab is skipped
        auto *tabs = m_window->findChild<SideBar *>(u"tabs"_s);
        QVERIFY(!tabs->isTabVisible(tabs->count() - 2) && !tabs->isTabVisible(tabs->count() - 3));
        QTest::keyClick(m_window.get(), Qt::Key_Tab, Qt::ControlModifier);
        QCOMPARE(tabs->currentIndex(), 0);
        QTest::keyClick(m_window.get(), Qt::Key_Backtab, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(tabs->currentIndex(), tabs->count() - 1);
        QVERIFY(m_window->findChild<QWidget *>(u"searchPage"_s)->findChild<QComboBox *>()->isHidden());
        QVERIFY(!m_window->findChild<QCheckBox *>(u"kernels"_s)->isVisible());
        QVERIFY(!log().contains(u"overlay list --json --all"_s));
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
