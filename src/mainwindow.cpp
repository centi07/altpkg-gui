#include "mainwindow.h"

#include "altpkg.h"
#include "cleaningpage.h"
#include "detailspane.h"
#include "overlaypage.h"
#include "packagepage.h"
#include "systemwatcher.h"
#include "terminalwindow.h"

#include <QCloseEvent>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QShortcut>
#include <QSplitter>
#include <QStyle>
#include <QTabWidget>
#include <QToolButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_tabs(new QTabWidget), m_details(new DetailsPane), m_side(new QWidget),
      m_updateActions(new QWidget),
      m_overlays(new OverlayPage), m_cleaning(new CleaningPage), m_terminal(new TerminalWindow(this))
{
    auto *installed = m_installed = new PackagePage(PackagePage::InstalledPackages);
    auto *search = m_search = new PackagePage(PackagePage::Search);
    installed->setObjectName("installedPage"_L1);
    search->setObjectName("searchPage"_L1);
    m_tabs->addTab(installed, tr("&Installed"));
    m_tabs->addTab(search, tr("&Search"));
    PackagePage *updates = createUpdatesPage();
    m_overlays->setObjectName("overlayPage"_L1);
    m_cleaning->setObjectName("cleaningPage"_L1);
    m_tabs->setTabVisible(m_tabs->addTab(m_overlays, tr("&Overlays")), false);  // only on Gentoo
    m_tabs->addTab(m_cleaning, tr("C&leaning"));
    m_tabs->setDocumentMode(true);

    auto *side = new QVBoxLayout(m_side);
    side->setContentsMargins({});
    side->addWidget(m_updateActions);
    side->addWidget(m_details, 1);

    auto *splitter = new QSplitter;
    splitter->addWidget(m_tabs);
    splitter->addWidget(m_side);
    splitter->setStretchFactor(0, 1);
    splitter->setChildrenCollapsible(false);
    splitter->setSizes({800, 300});
    m_side->setMinimumWidth(220);
    setCentralWidget(splitter);
    setWindowTitle(u"AltPkg"_s);
    resize(1100, 650);

    connect(m_tabs, &QTabWidget::currentChanged, this, [this] {
        showDetails();
        focusCurrent();
    });
    for (PackagePage *page : {installed, search, updates}) {
        connect(page, &PackagePage::selectionChanged, this, [this, page] {
            if (page == currentPackages()) showDetails();
        });
    }
    connect(new QShortcut(QKeySequence::Refresh, this), &QShortcut::activated, this,
            &MainWindow::reloadCurrent);
    connect(new QShortcut(QKeySequence::Find, this), &QShortcut::activated, this,
            &MainWindow::focusCurrent);
    connect(m_overlays, &OverlayPage::commandRequested, m_terminal, &TerminalWindow::run);
    connect(m_cleaning, &CleaningPage::commandRequested, m_terminal, &TerminalWindow::run);

    connect(m_details, &DetailsPane::installRequested, this,
            [this](const QString &name) { m_terminal->run({u"install"_s, name}); });
    connect(m_details, &DetailsPane::updateRequested, this,
            [this](const QString &name) { m_terminal->run({u"upgrade"_s, name}); });
    connect(m_details, &DetailsPane::removeRequested, this, &MainWindow::confirmRemoval);
    connect(m_terminal, &TerminalWindow::started, this, [this] { setBusy(true); });
    connect(m_terminal, &TerminalWindow::finished, this, [this] {
        // Also after a failure: some of the packages may have been changed
        setBusy(false);
        reloadAll();
    });
    m_watcher = new SystemWatcher(this);
    connect(m_watcher, &SystemWatcher::changed, this, [this] {
        if (!m_busy) reloadAll();  // else it happens at the end
    });

    showDetails();
    installed->reload();
    updates->reload();
    installed->focusInput();
    detectDistribution();
}

MainWindow::~MainWindow()
{
    // Otherwise it reports its end while the window is already half deleted
    if (m_distribution) m_distribution->disconnect(this);
}

PackagePage *MainWindow::createUpdatesPage()
{
    auto *page = new PackagePage(PackagePage::Updates);
    m_updates = page;
    page->setObjectName("updatesPage"_L1);
    const int index = m_tabs->addTab(page, tr("&Updates"));
    connect(page, &PackagePage::loaded, this, [this, page, index] {
        const int count = page->packageCount();
        m_tabs->setTabText(index, count ? tr("&Updates (%1)").arg(count) : tr("&Updates"));
        showChecking(false);
        showUpdatable();
    });
    connect(page, &PackagePage::loading, this, [this, index] {
        m_tabs->setTabText(index, tr("&Updates (…)"));
        showChecking(true);
    });

    auto *actions = new QVBoxLayout(m_updateActions);
    actions->setContentsMargins({});
    actions->setSpacing(0);
    m_check = addUpdateAction(u"check"_s, QIcon::fromTheme(u"view-refresh"_s, style()->standardIcon(QStyle::SP_BrowserReload)),
                              tr("Chec&k for updates"));
    m_check->setToolTip(tr("Looks for updates in the package lists you already have, without downloading anything"));
    connect(m_check, &QToolButton::clicked, page, &PackagePage::reload);
    m_sync = addUpdateAction(u"sync"_s, QIcon::fromTheme(u"folder-sync"_s, style()->standardIcon(QStyle::SP_ArrowDown)),
                             tr("S&ynchronize repositories"));
    m_sync->setToolTip(tr("Downloads the current package lists (altpkg update), then checks for updates"));
    connect(m_sync, &QToolButton::clicked, this, [this] { m_terminal->run({u"update"_s}); });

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
    m_upgrade->setToolTip(tr("Updates all packages (altpkg upgrade)"));
    connect(m_upgrade, &QPushButton::clicked, this, [this] { m_terminal->run({u"upgrade"_s}); });
    page->addTool(m_upgrade);
    return page;
}

// Looks like text with an icon until the mouse is over it
QToolButton *MainWindow::addUpdateAction(const QString &name, const QIcon &icon, const QString &text)
{
    auto *button = new QToolButton;
    button->setObjectName(name);
    button->setIcon(icon);
    button->setText(text);
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::StrongFocus);
    m_updateActions->layout()->addWidget(button);
    return button;
}

void MainWindow::showChecking(bool checking)
{
    m_checking = checking;
    m_check->setEnabled(!m_busy && !m_checking);
}

void MainWindow::detectDistribution()
{
    auto *process = new QProcess(this);
    m_distribution = process;
    connect(process, &QProcess::finished, this, [this, process] {
        process->deleteLater();
        if (process->readAllStandardOutput().trimmed() != "gentoo") return;
        m_cleaning->showKernels(true);
        m_tabs->setTabVisible(m_tabs->indexOf(m_overlays), true);
        m_overlays->reload();
    });
    process->start(Altpkg::program(), {u"distro"_s});
}

PackagePage *MainWindow::currentPackages() const
{
    return qobject_cast<PackagePage *>(m_tabs->currentWidget());
}

void MainWindow::reloadAll()
{
    m_watcher->clear();
    m_installed->reload();
    m_search->reload();
    m_updates->reload();
    if (m_tabs->isTabVisible(m_tabs->indexOf(m_overlays))) m_overlays->reload();
}

void MainWindow::reloadCurrent()
{
    if (auto *page = currentPackages()) {
        page->reload();
    } else if (m_tabs->currentWidget() == m_overlays) {
        m_overlays->reload();
    }
}

void MainWindow::focusCurrent()
{
    if (auto *page = currentPackages()) {
        page->focusInput();
    } else if (m_tabs->currentWidget() == m_overlays) {
        m_overlays->focusInput();
    }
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
    m_details->setBusy(busy);
    m_overlays->setBusy(busy);
    m_cleaning->setBusy(busy);
    showChecking(m_checking);
    m_sync->setEnabled(!busy);
    m_upgrade->setEnabled(!busy);
}

void MainWindow::showDetails()
{
    const PackagePage *page = currentPackages();
    m_side->setVisible(page != nullptr);
    m_updateActions->setVisible(page == m_updates);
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
    if (event->type() == QEvent::ActivationChange && isActiveWindow()) m_watcher->flush();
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
    if (!m_terminal->isRunning()) return event->accept();
    QMessageBox box(QMessageBox::Warning, tr("Operation in progress"),
                    tr("The package manager is still running. Closing the window interrupts it."),
                    QMessageBox::NoButton, this);
    const auto *close = box.addButton(tr("Close anyway"), QMessageBox::DestructiveRole);
    auto *stay = box.addButton(tr("Keep running"), QMessageBox::RejectRole);
    box.setDefaultButton(stay);
    box.setEscapeButton(stay);
    box.exec();
    event->setAccepted(box.clickedButton() == close || !m_terminal->isRunning());
}
