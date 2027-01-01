#include "mainwindow.h"

#include "detailspane.h"
#include "packagepage.h"
#include "terminalpanel.h"

#include <QCloseEvent>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QSplitter>
#include <QTabWidget>

using namespace Qt::StringLiterals;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_tabs(new QTabWidget), m_details(new DetailsPane),
      m_terminal(new TerminalPanel)
{
    auto *installed = new PackagePage(PackagePage::InstalledPackages);
    auto *search = new PackagePage(PackagePage::Search);
    installed->setObjectName("installedPage"_L1);
    search->setObjectName("searchPage"_L1);
    m_tabs->addTab(installed, tr("&Installed"));
    m_tabs->addTab(search, tr("&Search"));
    PackagePage *updates = createUpdatesPage();
    m_tabs->setDocumentMode(true);

    auto *splitter = new QSplitter;
    splitter->addWidget(m_tabs);
    splitter->addWidget(m_details);
    splitter->setStretchFactor(0, 1);
    splitter->setChildrenCollapsible(false);
    splitter->setSizes({800, 300});
    m_details->setMinimumWidth(220);
    auto *vertical = new QSplitter(Qt::Vertical);
    vertical->addWidget(splitter);
    vertical->addWidget(m_terminal);
    vertical->setStretchFactor(0, 1);
    vertical->setChildrenCollapsible(false);
    vertical->setSizes({380, 270});
    setCentralWidget(vertical);
    setWindowTitle(u"AltPkg"_s);
    resize(1100, 650);

    connect(m_tabs, &QTabWidget::currentChanged, this, [this] {
        showDetails();
        currentPage()->focusInput();
    });
    for (PackagePage *page : {installed, search, updates}) {
        connect(page, &PackagePage::selectionChanged, this, [this, page] {
            if (page == currentPage()) showDetails();
        });
    }
    connect(new QShortcut(QKeySequence::Refresh, this), &QShortcut::activated, this,
            [this] { currentPage()->reload(); });
    connect(new QShortcut(QKeySequence::Find, this), &QShortcut::activated, this,
            [this] { currentPage()->focusInput(); });

    connect(m_details, &DetailsPane::installRequested, this,
            [this](const QString &name) { m_terminal->run({u"install"_s, name}); });
    connect(m_details, &DetailsPane::removeRequested, this, &MainWindow::confirmRemoval);
    connect(m_terminal, &TerminalPanel::started, this, [this] {
        m_details->setBusy(true);
        m_check->setEnabled(false);
        m_upgrade->setEnabled(false);
    });
    connect(m_terminal, &TerminalPanel::finished, this, [this, installed, search, updates] {
        // Also after a failure: some of the packages may have been changed
        m_details->setBusy(false);
        m_check->setEnabled(true);
        m_upgrade->setEnabled(true);
        installed->reload();
        search->reload();
        updates->reload();
    });

    installed->reload();
    updates->reload();
    installed->focusInput();
}

PackagePage *MainWindow::createUpdatesPage()
{
    auto *page = new PackagePage(PackagePage::Updates);
    page->setObjectName("updatesPage"_L1);
    const int index = m_tabs->addTab(page, tr("&Updates"));
    connect(page, &PackagePage::loaded, this, [this, page, index] {
        const int count = page->packageCount();
        m_tabs->setTabText(index, count ? tr("&Updates (%1)").arg(count) : tr("&Updates"));
    });

    m_check = new QPushButton(QIcon::fromTheme(u"view-refresh"_s), tr("&Check for updates"));
    m_check->setObjectName("check"_L1);
    m_check->setToolTip(tr("Downloads the current package lists (altpkg update)"));
    connect(m_check, &QPushButton::clicked, this, [this] { m_terminal->run({u"update"_s}); });
    page->addTool(m_check);

    // Always possible: there may be changes that are not new versions, like USE flags
    m_upgrade = new QPushButton(QIcon::fromTheme(u"system-software-update"_s), tr("Up&grade system"));
    m_upgrade->setObjectName("upgrade"_L1);
    m_upgrade->setToolTip(tr("Updates all packages (altpkg upgrade)"));
    connect(m_upgrade, &QPushButton::clicked, this, [this] { m_terminal->run({u"upgrade"_s}); });
    page->addTool(m_upgrade);
    return page;
}

PackagePage *MainWindow::currentPage() const
{
    return static_cast<PackagePage *>(m_tabs->currentWidget());
}

void MainWindow::showDetails()
{
    m_details->setPackage(currentPage()->selectedPackage());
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
