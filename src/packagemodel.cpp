#include "packagemodel.h"

using namespace Qt::StringLiterals;

void PackageModel::setPackages(const QList<Package> &packages)
{
    beginResetModel();
    m_packages = packages;
    endResetModel();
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
    if (role == Qt::ToolTipRole && index.column() == Description) return package.description.toHtmlEscaped();
    if (role != Qt::DisplayRole) return {};
    switch (index.column()) {
    case Name: return package.name;
    case Installed: return package.installed.join(", "_L1);
    case Available: return package.available;
    case Repository: return package.repository;
    case Description: return package.description;
    }
    return {};
}

QVariant PackageModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) return {};
    switch (section) {
    case Name: return tr("Name");
    case Installed: return tr("Installed");
    case Available: return tr("Available");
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

bool PackageFilter::filterAcceptsRow(int row, const QModelIndex &) const
{
    const auto *model = static_cast<const PackageModel *>(sourceModel());
    const Package &package = model->package(row);
    const QRegularExpression filter = filterRegularExpression();
    return package.name.contains(filter) || package.description.contains(filter);
}
