#pragma once

#include "altpkg.h"
#include "package.h"
#include "packagemodel.h"

#include <QTimer>
#include <QWidget>

class EmptyState;
class QCheckBox;
class QComboBox;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QProgressBar;
class QTableView;

// A text field and a table of packages. The pages of installed packages and of
// updates load them once and filter them; the search page asks altpkg for every
// text.
class PackagePage : public QWidget
{
    Q_OBJECT

public:
    enum Mode { InstalledPackages, Search, Updates };

    explicit PackagePage(Mode mode, QWidget *parent = nullptr);

    void reload();
    // Instead of loading the list at the start
    void showUnchecked();
    // Not on every distribution
    void showCategories(bool hasTesting);
    void focusInput();
    // nullptr if nothing is selected
    const Package *selectedPackage() const;
    // Adds a widget next to the text field
    void addTool(QWidget *widget);
    // The page of updates always has check boxes, the others only after this: to remove
    // packages on the page of installed ones, and on the search page also to install them
    void enableChecks(PackagePage *installed = nullptr);
    QStringList checkedNames() const { return m_model.checkedNames(); }
    bool hasCheckedTesting() const { return m_model.hasCheckedTesting(); }
    void uncheck(const QStringList &names);
    bool contains(const QString &name) const { return m_model.contains(name); }
    // Each one with its new version
    QStringList updates() const { return m_model.updates(); }
    int packageCount() const { return m_model.updateCount(); }

signals:
    void selectionChanged();
    void loading();
    void loaded();
    void checkedChanged();
    // A right click on a package, which is selected then
    void menuRequested(const QPoint &position);

private:
    void textChanged();
    void categoryChanged();
    void showPrompt();
    void hideUnavailable();
    QString category() const;
    void showPackages(const QList<Package> &packages);
    void showCount();
    void setStatus(const QString &text);

    const Mode m_mode;
    Altpkg m_altpkg;
    PackageModel m_model;
    PackageFilter m_filter;
    QTimer m_delay;
    QHBoxLayout *m_top;
    QLineEdit *m_input;
    QComboBox *m_category;
    QCheckBox *m_descriptions = nullptr;  // only on the search page, like the next one
    QCheckBox *m_testing = nullptr;
    bool m_hasTesting = false;
    QTableView *m_table;
    QLabel *m_status;
    EmptyState *m_empty;
    QProgressBar *m_progress = nullptr;  // only on the page of updates
};
