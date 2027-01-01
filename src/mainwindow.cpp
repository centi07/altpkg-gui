#include "mainwindow.h"

#include "detailspane.h"
#include "packagepage.h"

#include <QShortcut>
#include <QSplitter>
#include <QTabWidget>

using namespace Qt::StringLiterals;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_tabs(new QTabWidget), m_details(new DetailsPane)
{
    auto *installed = new PackagePage(PackagePage::InstalledPackages);
    auto *search = new PackagePage(PackagePage::Search);
    installed->setObjectName("installedPage"_L1);
    search->setObjectName("searchPage"_L1);
    m_tabs->addTab(installed, tr("&Installed"));
    m_tabs->addTab(search, tr("&Search"));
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
        currentPage()->focusInput();
    });
    for (PackagePage *page : {installed, search}) {
        connect(page, &PackagePage::selectionChanged, this, [this, page] {
            if (page == currentPage()) showDetails();
        });
    }
    connect(new QShortcut(QKeySequence::Refresh, this), &QShortcut::activated, this,
            [this] { currentPage()->reload(); });
    connect(new QShortcut(QKeySequence::Find, this), &QShortcut::activated, this,
            [this] { currentPage()->focusInput(); });

    installed->reload();
    installed->focusInput();
}

PackagePage *MainWindow::currentPage() const
{
    return static_cast<PackagePage *>(m_tabs->currentWidget());
}

void MainWindow::showDetails()
{
    m_details->setPackage(currentPage()->selectedPackage());
}
