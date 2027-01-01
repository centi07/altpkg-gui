#include "packagewindow.h"

#include "checkdelegate.h"
#include "flagspage.h"
#include "historypage.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QLocale>
#include <QShowEvent>
#include <QTabWidget>
#include <QTreeWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

enum Tab { Flags, Files, Needed, History };

static QLabel *statusLabel(const QString &name)
{
    auto *label = new QLabel;
    label->setObjectName(name);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    return label;
}

PackageWindow::PackageWindow(QWidget *parent)
    : QWidget(parent), m_tabs(new QTabWidget), m_flags(new FlagsPage), m_input(new QLineEdit), m_fileStatus(statusLabel(u"fileStatus"_s)),
      m_needed(new QTreeWidget), m_neededStatus(statusLabel(u"neededStatus"_s)), m_history(new HistoryPage)
{
    m_input->setObjectName("fileInput"_L1);
    m_input->setClearButtonEnabled(true);
    m_input->setPlaceholderText(tr("Filter files…"));
    m_filter.setSourceModel(&m_paths);
    m_filter.setFilterCaseSensitivity(Qt::CaseInsensitive);
    auto *files = new QListView;
    files->setObjectName("files"_L1);
    files->setModel(&m_filter);
    files->setUniformItemSizes(true);
    files->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_needed->setObjectName("needed"_L1);
    m_needed->setHeaderLabels({tr("Package"), tr("Version")});
    CheckDelegate::setUpList(m_needed, 0);
    m_history->setObjectName("packageHistory"_L1);

    auto *filePage = new QWidget;
    auto *fileLayout = new QVBoxLayout(filePage);
    fileLayout->setContentsMargins(12, 12, 12, 12);
    fileLayout->addWidget(m_input);
    fileLayout->addWidget(files, 1);
    fileLayout->addWidget(m_fileStatus);
    auto *neededPage = new QWidget;
    auto *neededLayout = new QVBoxLayout(neededPage);
    neededLayout->setContentsMargins(12, 12, 12, 12);
    neededLayout->addWidget(m_needed, 1);
    neededLayout->addWidget(m_neededStatus);
    m_tabs->addTab(m_flags, tr("&USE flags"));
    m_tabs->addTab(filePage, tr("&Files"));
    m_tabs->addTab(neededPage, tr("&Needed by"));
    m_tabs->addTab(m_history, tr("&History"));
    m_tabs->setTabToolTip(Needed, tr("Installed packages that depend on this one"));
    m_tabs->setDocumentMode(true);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->addWidget(m_tabs);

    connect(m_flags, &FlagsPage::commandsRequested, this, &PackageWindow::commandsRequested);
    connect(m_flags, &FlagsPage::installRequested, this, &PackageWindow::installRequested);
    connect(m_flags, &FlagsPage::saved, this, &PackageWindow::flagsSaved);
    connect(m_tabs, &QTabWidget::currentChanged, this, &PackageWindow::load);
    connect(m_input, &QLineEdit::textChanged, this, [this](const QString &text) {
        m_filter.setFilterFixedString(text.trimmed());
        showFileCount();
    });
    connect(&m_contents, &Altpkg::finished, this, &PackageWindow::showFiles);
    connect(&m_contents, &Altpkg::failed, m_fileStatus, &QLabel::setText);
    connect(&m_dependents, &Altpkg::finished, this, [this](const QJsonArray &packages) {
        for (const QJsonValue &package : packages) {
            auto *item = new QTreeWidgetItem(m_needed, {package["name"_L1].toString(), package["version"_L1].toString()});
            item->setData(0, CheckDelegate::DescriptionRole, item->text(1));
        }
        m_neededStatus->setText(packages.isEmpty() ? tr("No installed package needs it.") : tr("Packages: %1").arg(packages.size()));
    });
    connect(&m_dependents, &Altpkg::failed, m_neededStatus, &QLabel::setText);
}

void PackageWindow::setPackage(const QString &name, bool installed)
{
    if (name != m_package) m_input->clear();
    m_package = name;
    setWindowTitle(name);
    m_flags->setPackage(name, installed);
    m_history->setPackage(name);
    m_tabs->setTabEnabled(Files, installed);
    m_tabs->setTabEnabled(Needed, installed);
    // Hidden tabs wait, also so that nobody asks for a password without a reason
    std::fill(std::begin(m_loaded), std::end(m_loaded), false);
    m_loaded[Flags] = m_flags->hasChanges();  // the same package again
    if (!installed && m_tabs->currentIndex() != History) m_tabs->setCurrentIndex(Flags);
    load();
}

void PackageWindow::showFlags(const QString &name, bool installed)
{
    // Without loading the old package again
    m_tabs->blockSignals(true);
    m_tabs->setCurrentIndex(Flags);
    m_tabs->blockSignals(false);
    setPackage(name, installed);
}

void PackageWindow::reload()
{
    m_loaded[m_tabs->currentIndex()] = false;
    load();
}

void PackageWindow::refresh()
{
    m_loaded[Files] = m_loaded[Needed] = false;
    if (!m_flags->hasChanges()) m_loaded[Flags] = false;
    load();
}

void PackageWindow::setBusy(bool busy)
{
    m_flags->setBusy(busy);
}

void PackageWindow::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (!event->spontaneous()) load();
}

void PackageWindow::load()
{
    const int tab = m_tabs->currentIndex();
    if (!isVisible() || m_package.isEmpty() || m_loaded[tab]) return;
    m_loaded[tab] = true;
    if (tab == Flags) return m_flags->reload();
    if (tab == History) return m_history->reload();
    if (tab == Needed) {
        m_needed->clear();
        m_neededStatus->setText(tr("Looking for packages that need it…"));
        return m_dependents.query({u"depends"_s}, {m_package});
    }
    m_paths.setStringList({});
    m_fileStatus->setText(tr("Loading…"));
    m_contents.query({u"files"_s}, {m_package});
}

void PackageWindow::showFiles(const QJsonArray &versions)
{
    QStringList paths;
    qint64 size = 0;
    for (const QJsonValue &version : versions) {
        size += version["size"_L1].toInteger();
        for (const QJsonValue &path : version["files"_L1].toArray()) paths.append(path.toString());
    }
    paths.sort();
    m_paths.setStringList(paths);
    m_size = QLocale().formattedDataSize(size);
    showFileCount();
}

void PackageWindow::showFileCount()
{
    const int all = m_paths.rowCount(), shown = m_filter.rowCount();
    m_fileStatus->setText(all == 0       ? tr("No files.")
                          : shown == all ? tr("Files: %1 · %2").arg(QString::number(all), m_size)
                                         : tr("Files: %1 of %2 · %3").arg(QString::number(shown), QString::number(all), m_size));
}
