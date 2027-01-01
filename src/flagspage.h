#pragma once

#include "altpkg.h"
#include "rootcommand.h"

#include <QHash>
#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

// All USE flags of one package, to turn them on and off in package.use. Before anything is
// saved, emerge has to say what it would do with the new ones.
class FlagsPage : public QWidget
{
    Q_OBJECT

public:
    explicit FlagsPage(QWidget *parent = nullptr);

    void setPackage(const QString &name, bool installed);
    void reload();
    void setBusy(bool busy);
    bool hasChanges() const { return !m_changes.isEmpty(); }

signals:
    void commandsRequested(const QList<QStringList> &commands);
    // Saved although it cannot be installed yet: other packages may need changes too
    void installRequested(const QString &name);
    void saved();

private:
    enum Change { On, Off, Default };

    void showFlags(const QJsonArray &flags);
    void showState(QTreeWidgetItem *item);
    void itemChanged(QTreeWidgetItem *item);
    void restoreDefault();
    void filter();
    void updateButtons();
    void showCount();
    QStringList arguments() const;
    void check(bool rebuild);
    void confirm(const QJsonArray &installs);
    void explain(const QString &errors);
    void refuse(const QString &conflict);
    void save();

    QString m_package;
    QString m_saving;  // the package being saved: another one may be shown by then
    bool m_installed = false;
    bool m_busy = false;
    bool m_checking = false;
    bool m_rebuild = false;  // after saving
    bool m_works = false;    // emerge can install it with the changes
    QHash<QString, Change> m_changes;
    Altpkg m_flags;
    Altpkg m_check;
    RootCommand m_command;
    QLineEdit *m_input;
    QTreeWidget *m_list;
    QLabel *m_status;
    QPushButton *m_default;
    QPushButton *m_discard;
    QPushButton *m_save;
    QPushButton *m_saveRebuild;
};
