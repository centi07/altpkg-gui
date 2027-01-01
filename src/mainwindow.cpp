#include "mainwindow.h"

#include "cleaningpage.h"
#include "detailspane.h"
#include "historypage.h"
#include "logspage.h"
#include "newspage.h"
#include "overlaypage.h"
#include "packagepage.h"
#include "packagewindow.h"
#include "panel.h"
#include "queuebar.h"
#include "securitypage.h"
#include "settings.h"
#include "settingspage.h"
#include "sidebar.h"
#include "systemwatcher.h"
#include "terminalwindow.h"
#include "testinginstaller.h"
#include "testingpage.h"
#include "trayicon.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QJsonObject>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QShortcut>
#include <QSplitter>
#include <QStackedWidget>
#include <QStyle>
#include <QTabWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_tabs(new SideBar), m_pages(new QStackedWidget), m_details(new DetailsPane),
      m_cleaning(new CleaningPage), m_accepted(new TestingPage(TestingPage::Testing)),
      m_useFlags(new TestingPage(TestingPage::UseFlags)), m_overlays(new OverlayPage(this)), m_settings(new SettingsPage(this)),
      m_news(new NewsPage(this)), m_security(new SecurityPage(this)), m_history(new HistoryPage(this)), m_logs(new LogsPage(this)), m_more(new PackageWindow(this)),
      m_terminal(new TerminalWindow(this)), m_testing(new TestingInstaller(this))
{
    auto *installed = m_installed = new PackagePage(PackagePage::InstalledPackages);
    auto *search = m_search = new PackagePage(PackagePage::Search);
    addPage(installed, u"installedPage"_s, tr("&Installed"), u"package-x-generic"_s);
    addPage(search, u"searchPage"_s, tr("&Search"), u"edit-find"_s);
    PackagePage *updates = createUpdatesPage();
    m_tabs->setTabVisible(addPage(m_accepted, u"testingPage"_s, tr("&Testing"), u"applications-science"_s), false);  // only on Gentoo
    m_tabs->setTabVisible(addPage(m_useFlags, u"usePage"_s, tr("USE &flags"), u"flag"_s), false);
    addPage(m_cleaning, u"cleaningPage"_s, tr("C&leaning"), u"edit-clear-all"_s);
    m_tabs->setObjectName("tabs"_L1);
    m_pages->setObjectName("pages"_L1);
    setUpWindow(m_overlays, u"overlayPage"_s, tr("Overlays"), {850, 550});
    setUpWindow(m_security, u"securityPage"_s, tr("Security"), {950, 550});
    setUpWindow(m_news, u"newsPage"_s, tr("News of Gentoo"), {1100, 650});
    setUpWindow(m_history, u"historyPage"_s, tr("History"), {950, 600});
    setUpWindow(m_logs, u"logsPage"_s, tr("Logs"), {1100, 650});
    setUpWindow(m_more, u"packageWindow"_s, {}, {880, 580});
    setUpWindow(m_settings, u"settingsPage"_s, tr("Settings"), {700, 720});

    m_tabs->addAction(createMenu());
    auto *splitter = new QSplitter;
    splitter->addWidget(m_pages);
    splitter->addWidget(m_details);
    splitter->setStretchFactor(0, 1);
    splitter->setChildrenCollapsible(false);
    splitter->setSizes({620, 290});
    m_details->setMinimumWidth(250);
    auto *content = new QVBoxLayout;
    content->setSpacing(0);
    content->addWidget(createSecurityBar());
    content->addWidget(createNewsBar());
    content->addWidget(createConfigBar());
    content->addWidget(splitter, 1);
    content->addWidget(createQueue());
    auto *central = new QWidget;
    auto *layout = new QHBoxLayout(central);
    layout->setContentsMargins({});
    layout->setSpacing(0);
    layout->addWidget(m_tabs);
    layout->addLayout(content, 1);
    setCentralWidget(central);
    setWindowTitle(u"AltPkg"_s);
    resize(1180, 700);

    connect(m_tabs, &SideBar::currentChanged, this, [this](int index) {
        m_pages->setCurrentIndex(index);
        reloadEntries();
        showDetails();
        showQueue();
        focusCurrent();
    });
    for (PackagePage *page : {installed, search, updates}) {
        connect(page, &PackagePage::selectionChanged, this, [this, page] {
            if (page == currentPackages()) showDetails();
        });
        connect(page, &PackagePage::menuRequested, this, [this](const QPoint &position) {
            auto *menu = new QMenu(this);
            menu->setObjectName("packageMenu"_L1);
            menu->setAttribute(Qt::WA_DeleteOnClose);
            m_details->addActions(menu);
            menu->popup(position);
        });
    }
    const auto nextPage = [this](int step) {
        int index = m_tabs->currentIndex();
        do {
            index = (index + step + m_tabs->count()) % m_tabs->count();
        } while (!m_tabs->isTabVisible(index));
        m_tabs->setCurrentIndex(index);
    };
    connect(new QShortcut(QKeySequence(u"Ctrl+Tab"_s), this), &QShortcut::activated, this, [nextPage] { nextPage(1); });
    connect(new QShortcut(QKeySequence(u"Ctrl+Shift+Tab"_s), this), &QShortcut::activated, this, [nextPage] { nextPage(-1); });
    connect(new QShortcut(QKeySequence::Refresh, this), &QShortcut::activated, this,
            &MainWindow::reloadCurrent);
    connect(new QShortcut(QKeySequence::Refresh, m_overlays), &QShortcut::activated, m_overlays, &OverlayPage::reload);
    connect(new QShortcut(QKeySequence::Find, m_overlays), &QShortcut::activated, m_overlays, &OverlayPage::focusInput);
    connect(new QShortcut(QKeySequence::Find, this), &QShortcut::activated, this,
            &MainWindow::focusCurrent);
    connect(m_overlays, &OverlayPage::commandRequested, m_terminal, &TerminalWindow::run);
    connect(m_cleaning, &CleaningPage::commandRequested, m_terminal, &TerminalWindow::run);
    connect(m_accepted, &TestingPage::commandRequested, m_terminal, &TerminalWindow::run);
    connect(m_useFlags, &TestingPage::commandRequested, m_terminal, &TerminalWindow::run);
    connect(m_useFlags, &TestingPage::editRequested, this, [this](const QString &name, bool isInstalled) {
        openWindow(m_more);
        m_more->showFlags(name, isInstalled);
    });
    connect(m_security, &SecurityPage::commandRequested, m_terminal, &TerminalWindow::run);
    connect(new QShortcut(QKeySequence::Refresh, m_security), &QShortcut::activated, m_security, &SecurityPage::reload);
    connect(new QShortcut(QKeySequence::Refresh, m_news), &QShortcut::activated, m_news, &NewsPage::reload);
    connect(new QShortcut(QKeySequence::Refresh, m_history), &QShortcut::activated, m_history, &HistoryPage::reload);
    connect(new QShortcut(QKeySequence::Refresh, m_logs), &QShortcut::activated, m_logs, &LogsPage::reload);
    connect(new QShortcut(QKeySequence::Refresh, m_more), &QShortcut::activated, m_more, &PackageWindow::reload);
    connect(m_more, &PackageWindow::commandsRequested, m_terminal, &TerminalWindow::runAll);
    connect(m_more, &PackageWindow::installRequested, m_testing, &TestingInstaller::startRebuild);
    connect(m_more, &PackageWindow::flagsSaved, this, &MainWindow::reloadEntries);
    connect(m_details, &DetailsPane::moreRequested, this, [this](const QString &name, bool isInstalled) {
        openWindow(m_more);
        m_more->setPackage(name, isInstalled);
    });
    connect(m_terminal, &TerminalWindow::errorRequested, this, [this] {
        openWindow(m_logs);
        m_logs->showLastCommand();
    });
    connect(m_news, &NewsPage::commandRequested, m_terminal, &TerminalWindow::run);
    connect(m_settings, &SettingsPage::commandRequested, m_terminal, &TerminalWindow::run);
    connect(&Settings::instance(), &Settings::changed, this, &MainWindow::applySettings);

    connect(m_details, &DetailsPane::installRequested, this,
            [this](const QString &name) {
                if (m_gentoo) return m_testing->start({name}, false);
                m_terminal->run({u"install"_s, name});
            });
    connect(m_details, &DetailsPane::testingRequested, this, [this](const QString &name) { m_testing->start({name}, true); });
    connect(m_testing, &TestingInstaller::busyChanged, this, [this](bool busy) {
        m_details->setChecking(busy);
        m_queue->setChecking(busy);
        setBusy(busy);
        // emerge needs some seconds to answer
        if (busy) {
            setCursor(Qt::BusyCursor);
        } else {
            unsetCursor();
        }
    });
    connect(m_testing, &TestingInstaller::commandsRequested, m_terminal, &TerminalWindow::runAll);
    connect(m_details, &DetailsPane::updateRequested, this,
            [this](const QString &name) { m_terminal->run({u"upgrade"_s, name}); });
    connect(m_details, &DetailsPane::removeRequested, this, &MainWindow::confirmRemoval);
    connect(m_terminal, &TerminalWindow::started, this, [this] { setBusy(true); });
    connect(m_terminal, &TerminalWindow::finished, this, [this] {
        // Also after a failure: some of the packages may have been changed
        setBusy(false);
        Settings::instance().load();  // may have been the command
        reloadAll();
    });
    m_watcher = new SystemWatcher(this);
    connect(m_watcher, &SystemWatcher::changed, this, [this] {
        if (!m_busy) reloadAll();  // else it happens at the end
    });

    const QString start = Settings::value(u"gui.start_page"_s);
    if (start == "search"_L1) showPage(search);
    if (start == "updates"_L1) showPage(updates);
    if (start == "cleaning"_L1) showPage(m_cleaning);
    m_showHeld = Settings::isOn(u"gui.show_held"_s, true);
    m_watcher->setEnabled(Settings::isOn(u"gui.watch_changes"_s, true));

    showDetails();
    installed->reload();
    connect(&m_instance, &Instance::showRequested, this, &MainWindow::present);
    connect(&m_recheck, &QTimer::timeout, this, [this] {
        if (!m_busy && !m_checking) m_updates->reload();
    });
    applyTraySettings();
    if (m_tray || Settings::isOn(u"gui.check_on_start"_s, true)) {
        updates->reload();
    } else {
        updates->showUnchecked();
    }
    checkConfig();
    focusCurrent();
    detectDistribution();
}

MainWindow::~MainWindow()
{
    // Otherwise it reports its end while the window is already half deleted
    if (m_distribution) m_distribution->disconnect(this);
    QApplication::setQuitOnLastWindowClosed(true);
}

QueueBar *MainWindow::createQueue()
{
    m_queue = new QueueBar;
    m_queue->setObjectName("queueBar"_L1);
    m_queue->hide();
    connect(m_queue, &QueueBar::applied, this, [this] {
        m_testing->startQueue(m_search->checkedNames(), m_search->hasCheckedTesting(), m_installed->checkedNames());
    });
    connect(m_queue, &QueueBar::cancelled, this, [this] {
        for (PackagePage *page : {m_search, m_installed}) page->uncheck(page->checkedNames());
    });
    connect(m_queue, &QueueBar::unqueued, this, [this](const QString &name) {
        for (PackagePage *page : {m_search, m_installed}) page->uncheck({name});
    });
    for (PackagePage *page : {m_search, m_installed}) {
        connect(page, &PackagePage::checkedChanged, this, &MainWindow::showQueue);
    }
    // Whoever installed them: they are done
    connect(m_installed, &PackagePage::loaded, this, [this] {
        QStringList done = m_search->checkedNames();
        done.removeIf([this](const QString &name) { return !m_installed->contains(name); });
        if (!done.isEmpty()) m_search->uncheck(done);
    });
    return m_queue;
}

void MainWindow::showQueue()
{
    const PackagePage *page = currentPackages();
    m_queue->setPackages(m_search->checkedNames(), m_installed->checkedNames());
    m_queue->setVisible(m_gentoo && !m_queue->isEmpty() && (page == m_search || page == m_installed));
}

PackagePage *MainWindow::createUpdatesPage()
{
    auto *page = new PackagePage(PackagePage::Updates);
    m_updates = page;
    // Breeze only has the second one
    const QString icon = QIcon::hasThemeIcon(u"software-update-available-symbolic"_s) ? u"software-update-available"_s : u"system-software-update"_s;
    const int index = addPage(page, u"updatesPage"_s, tr("&Updates"), icon);
    connect(page, &PackagePage::loaded, this, [this, page, index] {
        m_tabs->setTabNumber(index, page->packageCount());
        showChecking(false);
        showUpdatable();
        showTrayUpdates();
    });
    // The tab keeps its last number until the new one is known
    connect(page, &PackagePage::loading, this, [this] { showChecking(true); });

    m_upgradeChecked = new QPushButton;
    m_upgradeChecked->setObjectName("upgradeChecked"_L1);
    m_upgradeChecked->setToolTip(tr("Updates only the checked packages and what they need"));
    connect(m_upgradeChecked, &QPushButton::clicked, this,
            [this] { m_terminal->run(QStringList{u"upgrade"_s} + m_updates->checkedNames()); });
    connect(page, &PackagePage::checkedChanged, this, &MainWindow::showCheckedCount);
    page->addTool(m_upgradeChecked);
    showCheckedCount();

    // Always possible: there may be changes that are not new versions, like USE flags
    m_upgrade = new QPushButton(QIcon::fromTheme(u"system-software-update"_s), tr("Update &all"));
    m_upgrade->setObjectName("upgrade"_L1);
    m_upgrade->setDefault(true);
    m_upgrade->setToolTip(tr("Updates all packages (altpkg upgrade)"));
    connect(m_upgrade, &QPushButton::clicked, this, [this] { m_terminal->run({u"upgrade"_s}); });
    page->addTool(m_upgrade);
    return page;
}

int MainWindow::addPage(QWidget *page, const QString &name, const QString &title, const QString &icon)
{
    page->setObjectName(name);
    page->layout()->setContentsMargins(12, 12, 12, 12);
    m_pages->addWidget(page);
    return m_tabs->addTab(icon, title);
}

void MainWindow::showPage(QWidget *page)
{
    m_tabs->setCurrentIndex(m_pages->indexOf(page));
}

// At the bottom of the side bar
SideButton *MainWindow::createMenu()
{
    auto *menu = new QMenu(this);
    menu->setToolTipsVisible(true);
    const auto add = [menu](const QString &name, const QIcon &icon, const QString &text) {
        auto *action = menu->addAction(icon, text);
        action->setObjectName(name);
        return action;
    };
    m_check = add(u"check"_s, QIcon::fromTheme(u"view-refresh"_s, style()->standardIcon(QStyle::SP_BrowserReload)),
                  tr("&Check for updates"));
    m_check->setToolTip(tr("Looks for updates in the package lists you already have, without downloading anything"));
    connect(m_check, &QAction::triggered, this, [this] {
        showPage(m_updates);
        m_updates->reload();
    });
    m_sync = add(u"sync"_s, QIcon::fromTheme(u"folder-sync"_s, style()->standardIcon(QStyle::SP_ArrowDown)),
                 tr("S&ynchronize repositories"));
    m_sync->setToolTip(tr("Downloads the current package lists (altpkg update), then checks for updates"));
    connect(m_sync, &QAction::triggered, this, [this] { m_terminal->run({u"update"_s}); });
    menu->addSeparator();
    m_openOverlays = add(u"openOverlays"_s, QIcon::fromTheme(u"folder-cloud"_s, style()->standardIcon(QStyle::SP_DirIcon)),
                         tr("&Overlays…"));
    m_openOverlays->setVisible(false);  // only on Gentoo
    connect(m_openOverlays, &QAction::triggered, this, [this] {
        if (!m_overlays->isVisible()) m_overlays->reload();
        openWindow(m_overlays);
        m_overlays->focusInput();
    });
    m_openNews = add(u"openNews"_s, QIcon::fromTheme(u"news-subscribe"_s, style()->standardIcon(QStyle::SP_FileDialogInfoView)),
                     tr("&News of Gentoo…"));
    m_openNews->setVisible(false);  // only on Gentoo
    connect(m_openNews, &QAction::triggered, this, &MainWindow::openNews);
    m_openSecurity = add(u"openSecurity"_s, QIcon::fromTheme(u"security-low"_s, style()->standardIcon(QStyle::SP_MessageBoxWarning)),
                         tr("S&ecurity…"));
    m_openSecurity->setToolTip(tr("Shows installed packages with known security problems"));
    m_openSecurity->setVisible(false);  // only on Gentoo
    connect(m_openSecurity, &QAction::triggered, this, [this] {
        if (!m_security->isVisible()) m_security->reload();
        openWindow(m_security);
    });
    m_openHistory = add(u"openHistory"_s, QIcon::fromTheme(u"view-history"_s), tr("&History…"));
    m_openHistory->setToolTip(tr("Shows what was installed and removed, and how long it took"));
    m_openHistory->setVisible(false);  // only on Gentoo
    connect(m_openHistory, &QAction::triggered, this, [this] {
        const bool visible = m_history->isVisible();
        openWindow(m_history);
        if (!visible) m_history->reload();  // may ask for the password
    });
    auto *logs = add(u"openLogs"_s, QIcon::fromTheme(u"text-x-log"_s, QIcon::fromTheme(u"text-x-generic"_s)), tr("&Logs…"));
    logs->setToolTip(tr("Shows what the last commands printed, and messages and errors of packages"));
    connect(logs, &QAction::triggered, this, [this] { openWindow(m_logs); });
    auto *settings = add(u"openSettings"_s, QIcon::fromTheme(u"configure"_s), tr("&Settings…"));
    connect(settings, &QAction::triggered, this, [this] { openWindow(m_settings); });

    auto *button = new SideButton(u"open-menu"_s, tr("&Menu"));
    button->setObjectName("menu"_L1);
    connect(button, &QAbstractButton::clicked, menu,
            [button, menu] { menu->popup(button->mapToGlobal(QPoint(0, -menu->sizeHint().height()))); });
    return button;
}

void MainWindow::setUpWindow(QWidget *window, const QString &name, const QString &title, QSize size)
{
    window->setWindowFlag(Qt::Window);
    window->setObjectName(name);
    window->setWindowTitle(title);
    window->resize(size);
    // Those with tabs have the space inside of them
    if (!window->findChild<QTabWidget *>()) window->layout()->setContentsMargins(12, 12, 12, 12);
    connect(new QShortcut(QKeySequence(Qt::Key_Escape), window), &QShortcut::activated, window, &QWidget::close);
}

void MainWindow::openWindow(QWidget *window)
{
    window->setWindowState(window->windowState() & ~Qt::WindowMinimized);
    window->show();
    window->raise();
    window->activateWindow();
}

void MainWindow::showChecking(bool checking)
{
    m_checking = checking;
    m_check->setEnabled(!m_busy && !m_checking);
    if (m_tray) m_tray->setBusy(m_busy || m_checking);
}

// A line above the pages, only visible if there is something to do
MainWindow::Reminder MainWindow::createReminder(const QString &name, const QString &icon, const QColor &color, const QString &buttonName,
                                                const QString &buttonText)
{
    auto *bar = new Panel(color);
    const Reminder reminder{bar, new QLabel, new QPushButton(buttonText)};
    bar->setObjectName(name + "Bar"_L1);
    reminder.text->setObjectName(name + "Text"_L1);
    reminder.text->setWordWrap(true);
    reminder.button->setObjectName(buttonName);
    auto *image = new QLabel;
    image->setPixmap(QIcon::fromTheme(icon, style()->standardIcon(QStyle::SP_MessageBoxInformation)).pixmap(QSize(22, 22), devicePixelRatio()));
    auto *layout = new QHBoxLayout(bar);
    layout->setSpacing(10);
    layout->addWidget(image);
    layout->addWidget(reminder.text, 1);
    layout->addWidget(reminder.button);
    bar->setOuterMargins({12, 12, 12, 0});
    bar->hide();
    return reminder;
}

QWidget *MainWindow::createNewsBar()
{
    m_newsReminder = createReminder(u"news"_s, u"dialog-information"_s, {0x3d, 0xae, 0xe9}, u"readNews"_s, tr("&Read…"));
    connect(m_newsReminder.button, &QPushButton::clicked, this, &MainWindow::openNews);
    connect(m_news, &NewsPage::loaded, this, [this](int unread) {
        m_newsReminder.text->setText(tr("Unread news of Gentoo: %1").arg(unread));
        m_newsReminder.bar->setVisible(unread > 0 && Settings::isOn(u"gui.news_reminder"_s, true));
    });
    return m_newsReminder.bar;
}

QWidget *MainWindow::createSecurityBar()
{
    m_securityReminder = createReminder(u"security"_s, u"dialog-warning"_s, {0xda, 0x44, 0x53}, u"showSecurity"_s, tr("S&how…"));
    connect(m_securityReminder.button, &QPushButton::clicked, this, [this] { openWindow(m_security); });
    connect(m_security, &SecurityPage::loaded, this, [this](int packages) {
        m_securityReminder.text->setText(tr("Installed packages with known security problems: %1").arg(packages));
        m_securityReminder.bar->setVisible(packages > 0 && Settings::isOn(u"gui.security_reminder"_s, true));
    });
    return m_securityReminder.bar;
}

// Takes some seconds, so only when packages may have changed
void MainWindow::checkSecurity()
{
    const bool remind = Settings::isOn(u"gui.security_reminder"_s, true);
    if (!remind) m_securityReminder.bar->hide();
    if (!m_gentoo) return;
    if (remind || m_security->isVisible()) {
        m_security->reload();
    } else {
        m_security->cancel();
    }
}

void MainWindow::checkNews()
{
    const bool remind = Settings::isOn(u"gui.news_reminder"_s, true);
    if (!remind) m_newsReminder.bar->hide();
    if (m_openNews->isVisible() && (remind || m_news->isVisible())) m_news->reload();
}

void MainWindow::openNews()
{
    m_news->reload();
    openWindow(m_news);
}

QWidget *MainWindow::createConfigBar()
{
    m_configReminder = createReminder(u"config"_s, u"dialog-information"_s, {0xf6, 0x74, 0x00}, u"review"_s, tr("Re&view…"));
    m_configReminder.button->setToolTip(tr("Shows the changes and asks what to do with them (altpkg config)"));
    connect(m_configReminder.button, &QPushButton::clicked, this, [this] { m_terminal->run({u"config"_s}); });

    connect(&m_config, &Altpkg::finished, this, [this](const QJsonArray &result) {
        QStringList files;
        for (const QJsonValue &value : result) files.append(value.toObject()["file"_L1].toString());
        files.removeDuplicates();
        m_configReminder.text->setText(tr("Configuration files with a new version to review: %1").arg(files.size()));
        m_configReminder.text->setToolTip(files.mid(0, 20).join(u'\n').toHtmlEscaped().replace(u'\n', "<br>"_L1));
        m_configReminder.bar->setVisible(!files.isEmpty());
    });
    // Not available on every distribution
    connect(&m_config, &Altpkg::failed, m_configReminder.bar, &QWidget::hide);
    return m_configReminder.bar;
}

void MainWindow::checkConfig()
{
    if (Settings::isOn(u"gui.config_reminder"_s, true)) {
        m_config.query({u"config"_s});
    } else {
        m_config.cancel();
        m_configReminder.bar->hide();
    }
}

void MainWindow::applySettings()
{
    m_watcher->setEnabled(Settings::isOn(u"gui.watch_changes"_s, true));
    m_cleaning->applySettings();
    checkConfig();
    checkNews();
    checkSecurity();
    applyTraySettings();
    const bool showHeld = Settings::isOn(u"gui.show_held"_s, true);
    if (showHeld != m_showHeld && !m_busy) m_updates->reload();
    m_showHeld = showHeld;
}

// While the icon is in the tray, closing the window only hides it
void MainWindow::applyTraySettings()
{
    const bool wanted = Settings::isOn(u"gui.tray"_s, false);
    QApplication::setQuitOnLastWindowClosed(!wanted);
    m_instance.setListening(wanted);
    if (!wanted) {
        m_recheck.stop();
        delete m_tray;
        m_tray = nullptr;
        return;
    }
    const auto hours = std::chrono::hours(qMax(1, Settings::value(u"gui.check_hours"_s, u"6"_s).toInt()));
    if (!m_recheck.isActive() || m_recheck.intervalAsDuration() != hours) m_recheck.start(hours);
    if (m_tray) return;
    m_tray = new TrayIcon(this);
    m_tray->setBusy(m_busy || m_checking);
    connect(m_tray, &TrayIcon::openRequested, this, &MainWindow::present);
    connect(m_tray, &TrayIcon::updatesRequested, this, [this] {
        showPage(m_updates);
        present();
    });
    connect(m_tray, &TrayIcon::checkRequested, m_updates, &PackagePage::reload);
    connect(m_tray, &TrayIcon::syncRequested, m_sync, &QAction::trigger);
    connect(m_tray, &TrayIcon::quitRequested, this, &MainWindow::quit);
    showTrayUpdates();
}

void MainWindow::showTrayUpdates()
{
    // Somebody who looks at the window sees them there
    if (m_tray) m_tray->setUpdates(m_updates->updates(), QApplication::activeWindow() != nullptr);
}

void MainWindow::present()
{
    openWindow(this);
}

void MainWindow::quit()
{
    if (m_terminal->isRunning()) {
        present();
        if (!confirmInterrupt()) return;
    }
    QCoreApplication::exit();
}

void MainWindow::detectDistribution()
{
    auto *process = new QProcess(this);
    m_distribution = process;
    connect(process, &QProcess::finished, this, [this, process] {
        process->deleteLater();
        const QString distribution = QString::fromLatin1(process->readAllStandardOutput().trimmed());
        m_settings->setDistribution(distribution);
        if (distribution != "arch"_L1 && !distribution.isEmpty()) {
            m_installed->showCategories(false);
            m_search->showCategories(distribution == "gentoo"_L1);
        }
        if (distribution != "gentoo"_L1) return;
        m_cleaning->showKernels(true);
        m_gentoo = true;
        m_installed->enableChecks();
        m_search->enableChecks(m_installed);
        showQueue();
        m_tabs->setTabVisible(m_pages->indexOf(m_accepted), true);
        m_tabs->setTabVisible(m_pages->indexOf(m_useFlags), true);
        m_openOverlays->setVisible(true);
        m_openNews->setVisible(true);
        m_openSecurity->setVisible(true);
        m_openHistory->setVisible(true);
        m_logs->showPortage(true);
        m_details->showMore(true);
        checkNews();
        checkSecurity();
    });
    process->start(Altpkg::program(), {u"distro"_s});
}

PackagePage *MainWindow::currentPackages() const
{
    return qobject_cast<PackagePage *>(m_pages->currentWidget());
}

void MainWindow::reloadAll()
{
    m_watcher->clear();
    checkConfig();
    checkNews();
    checkSecurity();
    m_more->refresh();
    m_installed->reload();
    m_search->reload();
    m_updates->reload();
    if (m_overlays->isVisible()) m_overlays->reload();  // else when it is opened
    reloadEntries();
}

void MainWindow::reloadEntries()
{
    for (TestingPage *page : {m_accepted, m_useFlags}) {
        if (page->isVisible()) page->reload();
    }
}

void MainWindow::reloadCurrent()
{
    if (auto *page = currentPackages()) page->reload();
    reloadEntries();
}

void MainWindow::focusCurrent()
{
    if (auto *page = currentPackages()) page->focusInput();
}

void MainWindow::showCheckedCount()
{
    const auto count = m_updates->checkedNames().size();
    m_upgradeChecked->setText(count ? tr("Update &checked (%1)").arg(count) : tr("Update &checked"));
    m_upgradeChecked->setEnabled(!m_busy && count > 0);
}

void MainWindow::setBusy(bool busy)
{
    m_busy = busy;
    showCheckedCount();
    m_queue->setBusy(busy);
    m_details->setBusy(busy);
    m_overlays->setBusy(busy);
    m_cleaning->setBusy(busy);
    m_accepted->setBusy(busy);
    m_useFlags->setBusy(busy);
    showChecking(m_checking);
    m_sync->setEnabled(!busy);
    m_configReminder.button->setEnabled(!busy);
    m_news->setBusy(busy);
    m_security->setBusy(busy);
    m_more->setBusy(busy);
    m_upgrade->setEnabled(!busy);
}

void MainWindow::showDetails()
{
    const PackagePage *page = currentPackages();
    m_details->setVisible(page != nullptr);
    m_details->setPackage(page ? page->selectedPackage() : nullptr);
    showUpdatable();
}

// Only the list of updates knows what can be updated: a newer version on the other
// pages may be held back
void MainWindow::showUpdatable()
{
    const PackagePage *page = currentPackages();
    const Package *package = page ? page->selectedPackage() : nullptr;
    m_details->setUpdatable(package && m_updates->contains(package->name));
}

// Somebody who comes back from a terminal wants to see the result now
void MainWindow::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::ActivationChange && isActiveWindow()) {
        m_watcher->flush();
        checkConfig();
        checkNews();
        reloadEntries();
    }
    QMainWindow::changeEvent(event);
}

// Package managers do not always ask, for example apt with a single package
void MainWindow::confirmRemoval(const QString &name)
{
    auto *box = new QMessageBox(QMessageBox::Question, tr("Remove package"), tr("Remove %1?").arg(name),
                                QMessageBox::Cancel, this);
    box->setTextFormat(Qt::PlainText);
    box->setAttribute(Qt::WA_DeleteOnClose);
    const auto *remove = box->addButton(tr("Remove"), QMessageBox::AcceptRole);
    box->setDefaultButton(QMessageBox::Cancel);
    connect(remove, &QPushButton::clicked, this, [this, name] { m_terminal->run({u"remove"_s, name}); });
    box->open();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!m_terminal->isRunning()) {
        // Only if there is an icon to open it again
        if (m_tray && !TrayIcon::isAvailable()) QCoreApplication::exit();
        return event->accept();
    }
    event->setAccepted(confirmInterrupt());
    if (event->isAccepted() && m_tray) QCoreApplication::exit();  // hiding would not interrupt it
}

// Returns whether nothing is running or may be interrupted
bool MainWindow::confirmInterrupt()
{
    QMessageBox box(QMessageBox::Warning, tr("Operation in progress"),
                    tr("The package manager is still running. Closing the window interrupts it."),
                    QMessageBox::NoButton, this);
    const auto *close = box.addButton(tr("Close anyway"), QMessageBox::DestructiveRole);
    auto *stay = box.addButton(tr("Keep running"), QMessageBox::RejectRole);
    box.setDefaultButton(stay);
    box.setEscapeButton(stay);
    box.exec();
    return box.clickedButton() == close || !m_terminal->isRunning();
}
