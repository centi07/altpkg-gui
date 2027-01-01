#pragma once

#include "package.h"

#include <QAbstractTableModel>
#include <QSortFilterProxyModel>

class PackageModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column { Name, Installed, Available, Repository, Description, ColumnCount };

    using QAbstractTableModel::QAbstractTableModel;

    void setPackages(const QList<Package> &packages);
    const Package &package(int row) const { return m_packages.at(row); }

    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

private:
    QList<Package> m_packages;
};

// Keeps the packages with the text in their name or description
class PackageFilter : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit PackageFilter(QObject *parent = nullptr);

protected:
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override;
};
