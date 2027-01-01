#include "mainwindow.h"

#include "altpkg.h"
#include "cleaningpage.h"
#include "detailspane.h"
#include "overlaypage.h"
#include "packagepage.h"
#include "terminalwindow.h"

#include <QCloseEvent>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QShortcut>
#include <QSplitter>
#include <QTabWidget>

using namespace Qt::StringLiterals;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_tabs(new QTabWidget), m_details(new DetailsPane),
      m_overlays(new OverlayPage), m_cleaning(new CleaningPage), m_terminal(new TerminalWindow(this))
{
    auto *installed = new PackagePage(PackagePage::InstalledPackages);
    auto *search = new PackagePage(PackagePage::Search);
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

    auto *splitter = new QSplitter;
    splitter->addWidget(m_tabs);
    splitter->addWidget(m_details);
    splitter->setStretchFactor(0, 1);
    splitter->setChildrenCollapsible(false);
    splitter->setSizes({800, 300});
    m_details->setMinimumWidth(220);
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
    connect(m_details, &DetailsPane::removeRequested, this, &MainWindow::confirmRemoval);
    connect(m_terminal, &TerminalWindow::started, this, [this] { setBusy(true); });
    connect(m_terminal, &TerminalWindow::finished, this, [this, installed, search, updates] {
        // Also after a failure: some of the packages may have been changed
        setBusy(false);
        installed->reload();
        search->reload();
        updates->reload();
        if (m_tabs->isTabVisible(m_tabs->indexOf(m_overlays))) m_overlays->reload();
    });

    installed->reload();
    updates->reload();
    installed->focusInput();
    detectDistribution();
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
    });

    m_check = new QPushButton(QIcon::fromTheme(u"view-refresh"_s), tr("Chec&k for updates"));
    m_check->setObjectName("check"_L1);
    m_check->setToolTip(tr("Downloads the current package lists (altpkg update)"));
    connect(m_check, &QPushButton::clicked, this, [this] { m_terminal->run({u"update"_s}); });
    page->addTool(m_check);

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

void MainWindow::detectDistribution()
{
    auto *process = new QProcess(this);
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
    m_check->setEnabled(!busy);
    m_upgrade->setEnabled(!busy);
}

void MainWindow::showDetails()
{
    const PackagePage *page = currentPackages();
    m_details->setVisible(page != nullptr);
    m_details->setPackage(page ? page->selectedPackage() : nullptr);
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
