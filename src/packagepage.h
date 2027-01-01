#pragma once

#include "altpkg.h"
#include "packagemodel.h"

#include <QTimer>
#include <QWidget>

class QCheckBox;
class QLabel;
class QLineEdit;
class QTableView;

// A text field and a table of packages. The page of installed packages loads
// them once and filters them; the search page asks altpkg for every text.
class PackagePage : public QWidget
{
    Q_OBJECT

public:
    enum Mode { InstalledPackages, Search };

    explicit PackagePage(Mode mode, QWidget *parent = nullptr);

    void reload();
    void focusInput();
    // nullptr if nothing is selected
    const Package *selectedPackage() const;

signals:
    void selectionChanged();

private:
    void textChanged();
    void showPackages(const QList<Package> &packages);
    void showCount();

    const Mode m_mode;
    Altpkg m_altpkg;
    PackageModel m_model;
    PackageFilter m_filter;
    QTimer m_delay;
    QLineEdit *m_input;
    QCheckBox *m_descriptions = nullptr;
    QTableView *m_table;
    QLabel *m_status;
};
