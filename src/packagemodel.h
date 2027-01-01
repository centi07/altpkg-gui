#pragma once

#include "package.h"

#include <QAbstractTableModel>
#include <QHash>
#include <QSortFilterProxyModel>

class PackageModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column { Name, Installed, Available, Origin, Repository, Description, ColumnCount };

    // The origin of a package is the one of its installed or of its available version
    explicit PackageModel(bool installedOrigin) : m_installedOrigin(installedOrigin) {}

    // Which packages get a check box: updates that are not held back, packages that can be
    // installed, or installed ones. Marks for an installation stay while other packages are shown.
    enum Checks { NoChecks, CheckUpdates, CheckInstalls, CheckRemovals };
    void setChecks(Checks checks);
    // With CheckInstalls: installed packages get a check box too, which is the one that they
    // have in this model of installed packages
    void setRemovals(PackageModel *removals);
    QStringList checkedNames() const;
    // Whether one of the checked packages is only in the testing branch
    bool hasCheckedTesting() const;
    void uncheck(const QStringList &names);

    // Held back packages do not count here
    bool contains(const QString &name) const;
    int updateCount() const;
    QStringList updates() const;
    void setPackages(const QList<Package> &packages);
    bool hasOrigins() const;  // not on Debian
    const Package &package(int row) const { return m_packages.at(row); }

    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

private:
    QString origin(const Package &package) const;
    bool isCheckable(const Package &package) const;
    // Whether the check box belongs to the other model
    bool isRemoval(const Package &package) const { return m_removals && !package.installed.isEmpty(); }
    void updateChecks();

    const bool m_installedOrigin;
    Checks m_checks = NoChecks;
    PackageModel *m_removals = nullptr;
    QList<Package> m_packages;
    QHash<QString, bool> m_checked;  // and whether it is a testing package
};

// Keeps the packages with the text in their name or description
class PackageFilter : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit PackageFilter(QObject *parent = nullptr);
    // Empty: all of them
    void setCategory(const QString &category);
    // Hides packages that are not installed and cannot be installed, or only from the
    // testing branch
    void setHidden(bool unavailable, bool testing);

protected:
    // Held back packages are always at the end
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override;

private:
    QString m_category;
    bool m_hideUnavailable = false;
    bool m_hideTesting = false;
};
