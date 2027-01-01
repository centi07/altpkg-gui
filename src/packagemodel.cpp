#include "packagemodel.h"

#include "checkdelegate.h"

#include <QGuiApplication>
#include <QPalette>

#include <algorithm>

using namespace Qt::StringLiterals;

void PackageModel::setPackages(const QList<Package> &packages)
{
    beginResetModel();
    m_packages = packages;
    // Keep the marks of packages that are still there
    QHash<QString, bool> shown;
    for (const Package &package : packages) shown.insert(package.name, isCheckable(package) && !isRemoval(package));
    m_checked.removeIf([&](const auto &mark) { return !shown.value(mark.key(), m_checks == CheckInstalls); });
    endResetModel();
}

void PackageModel::setChecks(Checks checks)
{
    m_checks = checks;
    updateChecks();
}

void PackageModel::setRemovals(PackageModel *removals)
{
    m_removals = removals;
    connect(removals, &QAbstractItemModel::dataChanged, this, &PackageModel::updateChecks);
    connect(removals, &QAbstractItemModel::modelReset, this, &PackageModel::updateChecks);
    updateChecks();
}

void PackageModel::updateChecks()
{
    if (!m_packages.isEmpty()) emit dataChanged(index(0, Name), index(rowCount() - 1, Name), {Qt::CheckStateRole});
}

bool PackageModel::isCheckable(const Package &package) const
{
    switch (m_checks) {
    case NoChecks: return false;
    case CheckUpdates: return !package.held;
    case CheckInstalls:
        if (isRemoval(package)) return true;
        return package.installed.isEmpty() && !(package.available.isEmpty() && package.testing.isEmpty());
    case CheckRemovals: return !package.installed.isEmpty();
    }
    return false;
}

QString PackageModel::origin(const Package &package) const
{
    return m_installedOrigin ? package.installedFrom : package.availableFrom;
}

bool PackageModel::hasOrigins() const
{
    return std::any_of(m_packages.begin(), m_packages.end(),
                       [this](const Package &package) { return !origin(package).isEmpty(); });
}

bool PackageModel::contains(const QString &name) const
{
    return std::any_of(m_packages.begin(), m_packages.end(), [&](const Package &package) { return package.name == name && !package.held; });
}

int PackageModel::updateCount() const
{
    return int(std::count_if(m_packages.begin(), m_packages.end(), [](const Package &package) { return !package.held; }));
}

QStringList PackageModel::updates() const
{
    QStringList updates;
    for (const Package &package : m_packages) {
        if (!package.held) updates.append(package.name + u' ' + package.available);
    }
    return updates;
}

QStringList PackageModel::checkedNames() const
{
    if (m_checks == CheckInstalls) {
        QStringList names = m_checked.keys();
        names.sort();
        return names;
    }
    QStringList names;
    for (const Package &package : m_packages) {
        if (m_checked.contains(package.name)) names.append(package.name);
    }
    return names;
}

bool PackageModel::hasCheckedTesting() const
{
    return std::any_of(m_checked.begin(), m_checked.end(), [](bool testing) { return testing; });
}

void PackageModel::uncheck(const QStringList &names)
{
    for (const QString &name : names) m_checked.remove(name);
    updateChecks();
}

bool PackageModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || index.column() != Name || role != Qt::CheckStateRole) return false;
    const Package &package = m_packages.at(index.row());
    if (!isCheckable(package)) return false;
    if (isRemoval(package)) {
        for (int row = 0; row < m_removals->rowCount(); row++) {
            if (m_removals->package(row).name == package.name) return m_removals->setData(m_removals->index(row, Name), value, role);
        }
        return false;
    }
    if (value.toInt() == Qt::Checked) {
        m_checked.insert(package.name, !package.testing.isEmpty());
    } else {
        m_checked.remove(package.name);
    }
    emit dataChanged(index, index, {Qt::CheckStateRole});
    return true;
}

Qt::ItemFlags PackageModel::flags(const QModelIndex &index) const
{
    const Qt::ItemFlags flags = QAbstractTableModel::flags(index);
    return index.column() == Name && isCheckable(m_packages.at(index.row())) ? flags | Qt::ItemIsUserCheckable : flags;
}

int PackageModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_packages.size());
}

int PackageModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant PackageModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) return {};
    const Package &package = m_packages.at(index.row());
    if (package.held) {
        if (role == Qt::ForegroundRole) return QGuiApplication::palette().brush(QPalette::Disabled, QPalette::Text);
        if (role == Qt::ToolTipRole && index.column() != Description) {
            return package.heldBy.isEmpty() ? tr("This version cannot be installed now")
                                            : tr("Held back by %1").arg(package.heldBy.join(", "_L1)).toHtmlEscaped();
        }
    }
    if (role == CheckDelegate::DescriptionRole && index.column() == Name) return package.description;
    if (role == Qt::ToolTipRole && index.column() == Description) return package.description.toHtmlEscaped();
    if (role == Qt::ToolTipRole && index.column() == Name && m_checks != CheckUpdates && isCheckable(package)) {
        const QString hint = m_checks == CheckRemovals || isRemoval(package) ? tr("Check it to remove it") : tr("Check it to install it");
        return package.description.isEmpty() ? hint : package.description.toHtmlEscaped() + "<br><i>"_L1 + hint + "</i>"_L1;
    }
    if (role == CheckDelegate::ActionRole) {
        if (m_checks == CheckUpdates) return CheckDelegate::Update;
        return m_checks == CheckRemovals || isRemoval(package) ? CheckDelegate::Remove : CheckDelegate::Install;
    }
    if (role == Qt::CheckStateRole && index.column() == Name && isCheckable(package)) {
        return (isRemoval(package) ? m_removals : this)->m_checked.contains(package.name) ? Qt::Checked : Qt::Unchecked;
    }
    if (role != Qt::DisplayRole) return {};
    switch (index.column()) {
    case Name: return package.name;
    case Installed: return package.installed.join(", "_L1);
    case Available: return package.testing.isEmpty() ? package.available : u'~' + package.testing;
    case Origin: return originName(origin(package));
    case Repository: return package.repository;
    case Description: return package.description;
    }
    return {};
}

QVariant PackageModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation == Qt::Horizontal && role == Qt::ToolTipRole && section == Origin) {
        return m_installedOrigin ? tr("Where the installed version came from")
                                 : tr("Where the available version would come from");
    }
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) return {};
    switch (section) {
    case Name: return tr("Name");
    case Installed: return tr("Installed");
    case Available: return tr("Available");
    case Origin: return tr("Origin");
    case Repository: return tr("Repository");
    case Description: return tr("Description");
    }
    return {};
}

PackageFilter::PackageFilter(QObject *parent) : QSortFilterProxyModel(parent)
{
    setSortCaseSensitivity(Qt::CaseInsensitive);
    setFilterCaseSensitivity(Qt::CaseInsensitive);
}

void PackageFilter::setCategory(const QString &category)
{
    m_category = category;
    invalidate();
}

void PackageFilter::setHidden(bool unavailable, bool testing)
{
    m_hideUnavailable = unavailable;
    m_hideTesting = testing;
    invalidate();
}

bool PackageFilter::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    const auto *model = static_cast<const PackageModel *>(sourceModel());
    const bool leftHeld = model->package(left.row()).held;
    const bool rightHeld = model->package(right.row()).held;
    if (leftHeld != rightHeld) return sortOrder() == Qt::AscendingOrder ? rightHeld : leftHeld;
    return QSortFilterProxyModel::lessThan(left, right);
}

bool PackageFilter::filterAcceptsRow(int row, const QModelIndex &) const
{
    const auto *model = static_cast<const PackageModel *>(sourceModel());
    const Package &package = model->package(row);
    if (!m_category.isEmpty() && package.category != m_category) return false;
    if (package.available.isEmpty() && package.installed.isEmpty()
        && (package.testing.isEmpty() ? m_hideUnavailable : m_hideTesting)) {
        return false;
    }
    const QRegularExpression filter = filterRegularExpression();
    return package.name.contains(filter) || package.description.contains(filter);
}
