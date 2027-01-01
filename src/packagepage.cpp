#include "packagepage.h"

#include "checkdelegate.h"
#include "emptystate.h"
#include "settings.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QScrollBar>
#include <QTableView>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::StringLiterals;

// A single letter would match almost everything
static constexpr int MinimumSearchLength = 2;

PackagePage::PackagePage(Mode mode, QWidget *parent)
    : QWidget(parent), m_mode(mode), m_model(mode == InstalledPackages), m_top(new QHBoxLayout), m_input(new QLineEdit),
      m_category(new QComboBox), m_table(new QTableView), m_status(new QLabel),
      m_empty(new EmptyState(mode == Search    ? u"edit-find"_s
                             : mode == Updates ? u"system-software-update"_s
                                               : u"package-x-generic"_s))
{
    m_input->setObjectName("input"_L1);
    m_input->setClearButtonEnabled(true);
    m_input->setPlaceholderText(mode == Search    ? tr("Search for packages…")
                                : mode == Updates ? tr("Filter updates…")
                                                  : tr("Filter installed packages…"));
    m_table->setObjectName("table"_L1);
    m_status->setObjectName("status"_L1);
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(true);

    m_model.setChecks(mode == Updates ? PackageModel::CheckUpdates : PackageModel::NoChecks);
    connect(&m_model, &QAbstractItemModel::dataChanged, this, &PackagePage::checkedChanged);
    connect(&m_model, &QAbstractItemModel::modelReset, this, &PackagePage::checkedChanged);
    m_filter.setSourceModel(&m_model);
    m_table->setModel(&m_filter);
    m_table->setItemDelegateForColumn(PackageModel::Name, new CheckDelegate(m_table));
    m_table->setSortingEnabled(true);
    m_table->sortByColumn(PackageModel::Name, Qt::AscendingOrder);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setShowGrid(false);
    m_table->setWordWrap(false);
    m_table->setTabKeyNavigation(false);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    m_table->verticalHeader()->setDefaultSectionSize(CheckDelegate::rowHeight(m_table->fontMetrics()));
    m_table->setMouseTracking(true);  // the check boxes get brighter
    QHeaderView *header = m_table->horizontalHeader();
    header->setHighlightSections(false);
    header->setDefaultAlignment(Qt::AlignLeading | Qt::AlignVCenter);
    header->setMinimumSectionSize(60);
    header->setSectionResizeMode(PackageModel::Name, QHeaderView::Stretch);
    for (const auto column : {PackageModel::Installed, PackageModel::Available, PackageModel::Origin, PackageModel::Repository}) {
        // Wide enough for the title in every language
        m_table->setColumnWidth(column, qMax(header->sectionSizeHint(column), column == PackageModel::Origin || column == PackageModel::Repository ? 80 : 100));
    }
    m_table->setColumnHidden(PackageModel::Description, true);  // below the name
    // Nearly always the same. The page of updates and the details have it.
    m_table->setColumnHidden(PackageModel::Available, mode == InstalledPackages);

    // Instead of an empty table
    m_empty->setObjectName("empty"_L1);

    m_top->addWidget(m_input, 1);
    m_category->setObjectName("category"_L1);
    m_category->setToolTip(tr("Show only packages of one category"));
    m_category->addItem(tr("All categories"), QString());
    const QList<PackageCategory> categories = packageCategories();
    for (const PackageCategory &category : categories) {
        m_category->addItem(QIcon::fromTheme(category.icon), category.name, category.id);
    }
    m_category->setMaxVisibleItems(m_category->count());
    m_category->hide();
    connect(m_category, &QComboBox::currentIndexChanged, this, &PackagePage::categoryChanged);
    addTool(m_category);
    if (mode == Search) {
        m_descriptions = new QCheckBox(tr("Also in &descriptions"));
        m_descriptions->setObjectName("descriptions"_L1);
        m_descriptions->setToolTip(tr("Debian and Arch always search descriptions too"));
        connect(m_descriptions, &QCheckBox::toggled, this, &PackagePage::reload);
        addTool(m_descriptions);
        // Takes its place while a category is shown
        m_testing = new QCheckBox(tr("Also &testing"));
        m_testing->setObjectName("testing"_L1);
        m_testing->setToolTip(tr("Also shows packages that are only in the testing branch of Gentoo. Their version starts with ~."));
        m_testing->hide();
        connect(m_testing, &QCheckBox::toggled, this, [this] {
            hideUnavailable();
            if (m_model.rowCount()) showCount();
        });
        addTool(m_testing);
    }
    auto *layout = new QVBoxLayout(this);
    layout->addLayout(m_top);
    if (mode == Updates) {
        // On Gentoo this takes long enough to look like there are no updates
        m_progress = new QProgressBar;
        m_progress->setObjectName("progress"_L1);
        m_progress->setRange(0, 0);
        m_progress->setTextVisible(false);
        m_progress->setMaximumHeight(6);
        QSizePolicy policy = m_progress->sizePolicy();
        policy.setRetainSizeWhenHidden(true);
        m_progress->setSizePolicy(policy);
        m_progress->hide();
        layout->addWidget(m_progress);
        connect(this, &PackagePage::loading, m_progress, &QWidget::show);
        connect(this, &PackagePage::loaded, m_progress, &QWidget::hide);
    }
    layout->addWidget(m_table, 1);
    layout->addWidget(m_empty, 1);
    layout->addWidget(m_status);

    m_delay.setSingleShot(true);
    m_delay.setInterval(300);
    connect(&m_delay, &QTimer::timeout, this, &PackagePage::reload);
    connect(m_input, &QLineEdit::textChanged, this, &PackagePage::textChanged);
    if (mode == Search) connect(m_input, &QLineEdit::returnPressed, this, &PackagePage::reload);

    connect(&m_altpkg, &Altpkg::finished, this,
            [this](const QJsonArray &result) { showPackages(parsePackages(result)); });
    connect(&m_altpkg, &Altpkg::failed, this, [this](const QString &message) {
        showPackages({});
        setStatus(message);
    });
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged, this,
            &PackagePage::selectionChanged);
    m_table->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_table, &QWidget::customContextMenuRequested, this, [this](const QPoint &position) {
        const QModelIndex index = m_table->indexAt(position);
        if (!index.isValid()) return;
        m_table->selectRow(index.row());
        emit menuRequested(m_table->viewport()->mapToGlobal(position));
    });
    if (mode == Search) showPrompt();
}

// Below the table, or in the middle if there is nothing in it
void PackagePage::setStatus(const QString &text)
{
    const bool isEmpty = m_filter.rowCount() == 0;
    m_status->setText(text);
    m_status->setVisible(!isEmpty);
    m_table->setVisible(!isEmpty);
    m_empty->setVisible(isEmpty);
    m_empty->setText(text);
}

void PackagePage::addTool(QWidget *widget)
{
    m_top->addWidget(widget);
}

void PackagePage::enableChecks(PackagePage *installed)
{
    if (installed) m_model.setRemovals(&installed->m_model);
    m_model.setChecks(m_mode == Search ? PackageModel::CheckInstalls : PackageModel::CheckRemovals);
}

void PackagePage::uncheck(const QStringList &names)
{
    m_model.uncheck(names);
    emit checkedChanged();  // also if none of them is shown
}

void PackagePage::focusInput()
{
    m_input->setFocus();
    m_input->selectAll();
}

const Package *PackagePage::selectedPackage() const
{
    const QModelIndexList rows = m_table->selectionModel()->selectedRows();
    return rows.isEmpty() ? nullptr : &m_model.package(m_filter.mapToSource(rows.first()).row());
}

QString PackagePage::category() const
{
    return m_category->currentData().toString();
}

// Only while browsing: a search finds everything
void PackagePage::hideUnavailable()
{
    const bool browsing = !category().isEmpty();
    m_filter.setHidden(browsing, browsing && !m_testing->isChecked());
}

void PackagePage::showCategories(bool hasTesting)
{
    m_hasTesting = hasTesting;
    m_category->show();
    if (m_mode == Search && m_input->text().isEmpty()) showPrompt();
}

void PackagePage::showPrompt()
{
    setStatus(m_category->isHidden() ? tr("Type at least two characters.")
                                             : tr("Type at least two characters or choose a category."));
}

// The search page loads a whole category, and then the text only filters it
void PackagePage::categoryChanged()
{
    if (m_mode == Search) {
        m_descriptions->setVisible(category().isEmpty());
        m_testing->setVisible(m_hasTesting && !category().isEmpty());
        hideUnavailable();
        m_filter.setFilterFixedString(category().isEmpty() ? QString() : m_input->text().trimmed());
        showPackages({});
        reload();
    } else {
        m_filter.setCategory(category());
        if (m_model.rowCount()) showCount();
    }
}

void PackagePage::textChanged()
{
    if (m_mode == Search && category().isEmpty()) {
        m_delay.start();
    } else {
        m_filter.setFilterFixedString(m_input->text().trimmed());
        if (!m_model.rowCount()) return;  // keep "Loading…" or an error
        showCount();
    }
}

void PackagePage::showUnchecked()
{
    setStatus(tr("Updates have not been checked yet."));
}

void PackagePage::reload()
{
    m_delay.stop();
    if (m_mode != Search) {
        emit loading();
        setStatus(m_mode == Updates ? tr("Checking for updates… This can take up to a minute.") : tr("Loading…"));
        QStringList arguments;
        if (m_mode == Updates) {
            arguments.append(u"--upgradable"_s);
            if (Settings::isOn(u"gui.show_held"_s, true)) arguments.append(u"--all"_s);
        }
        m_altpkg.query({u"list"_s}, arguments);
        return;
    }

    if (!category().isEmpty()) {
        setStatus(tr("Loading…"));
        m_altpkg.query({u"category"_s}, {category()});
        return;
    }
    const QString text = m_input->text().trimmed();
    if (text.size() < MinimumSearchLength) {
        m_altpkg.cancel();
        showPackages({});
        showPrompt();
        return;
    }
    QStringList arguments;
    if (m_descriptions->isChecked()) arguments.append(u"--description"_s);
    arguments.append(text);
    setStatus(tr("Searching…"));
    m_altpkg.query({u"search"_s}, arguments);
}

void PackagePage::showPackages(const QList<Package> &packages)
{
    const Package *selected = selectedPackage();
    const QString name = selected ? selected->name : QString();
    const int scrolled = m_table->verticalScrollBar()->value();
    m_model.setPackages(packages);
    m_table->setColumnHidden(PackageModel::Origin, !packages.isEmpty() && !m_model.hasOrigins());
    // More space for the names if a search finds nothing that is installed
    m_table->setColumnHidden(PackageModel::Installed, m_mode == Search && std::none_of(packages.begin(), packages.end(), [](const Package &package) {
        return !package.installed.isEmpty();
    }));
    showCount();

    // Keep the selection if the package is still there
    for (int row = 0; !name.isEmpty() && row < m_filter.rowCount(); row++) {
        const QModelIndex index = m_filter.index(row, PackageModel::Name);
        if (index.data().toString() != name) continue;
        m_table->selectRow(row);
        m_table->scrollTo(index);
        break;
    }
    // The same list again, maybe while somebody is reading it
    if (m_mode != Search || !category().isEmpty()) {
        m_table->doItemsLayout();
        m_table->verticalScrollBar()->setValue(scrolled);
    }
    emit selectionChanged();  // a model reset does not report it
    emit loaded();
}

void PackagePage::showCount()
{
    const int all = m_model.updateCount();
    const int held = m_model.rowCount() - all;
    int shown = 0;
    for (int row = 0; row < m_filter.rowCount(); row++) {
        shown += !m_model.package(m_filter.mapToSource(m_filter.index(row, 0)).row()).held;
    }
    if (all == 0 && m_mode == Updates) {
        setStatus(tr("No updates. Synchronize the repositories to look for newer versions."));
    } else if (m_filter.rowCount() == 0) {
        setStatus(tr("No packages found."));
    } else if (shown == all) {
        setStatus(tr("Packages: %1").arg(all));
    } else {
        setStatus(tr("Packages: %1 of %2").arg(shown).arg(all));
    }
    if (held) setStatus(tr("%1 · Held back: %2").arg(m_status->text()).arg(held));
}
