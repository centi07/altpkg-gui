#include "testingpage.h"

#include <QHeaderView>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

enum Column { Name, Keyword, State };
enum Role { InUseRole = Qt::UserRole, UninstalledRole };

TestingPage::TestingPage(QWidget *parent)
    : QWidget(parent), m_list(new QTreeWidget), m_status(new QLabel),
      m_select(new QPushButton(tr("Select &not installed"))),
      m_remove(new QPushButton(QIcon::fromTheme(u"edit-delete"_s), tr("&Remove from the list…")))
{
    auto *text = new QLabel(tr("Packages that may be installed from the testing branch of Gentoo "
                               "(package.accept_keywords). Their entries stay here after you remove a package, until "
                               "you remove them too. Nothing is uninstalled here."));
    text->setWordWrap(true);
    m_list->setObjectName("testingList"_L1);
    m_list->setHeaderLabels({tr("Package"), tr("Keyword"), tr("State")});
    m_list->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_list->setUniformRowHeights(true);
    m_list->header()->setStretchLastSection(true);
    m_status->setObjectName("status"_L1);
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(true);
    m_select->setObjectName("selectUninstalled"_L1);
    m_remove->setObjectName("removeTesting"_L1);

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_status, 1);
    buttons->addWidget(m_select);
    buttons->addWidget(m_remove);
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(text);
    layout->addWidget(m_list, 1);
    layout->addLayout(buttons);

    connect(m_list, &QTreeWidget::itemSelectionChanged, this, &TestingPage::updateButtons);
    connect(m_select, &QPushButton::clicked, this, &TestingPage::selectUninstalled);
    connect(m_remove, &QPushButton::clicked, this, &TestingPage::confirmRemoval);
    connect(&m_altpkg, &Altpkg::finished, this, &TestingPage::showEntries);
    connect(&m_altpkg, &Altpkg::failed, this, [this](const QString &message) {
        showEntries({});
        m_status->setText(message);
    });
    connect(&m_command, &RootCommand::finished, this, [this](bool success, const QString &reason) {
        m_failed = !success;
        updateButtons();
        if (success) {
            reload();
        } else {
            m_status->setText(tr("Not removed: %1").arg(reason));
        }
    });
    updateButtons();
}

void TestingPage::reload()
{
    if (m_entries.isEmpty()) m_status->setText(tr("Loading…"));
    m_altpkg.query({u"testing"_s, u"list"_s});
}

void TestingPage::setBusy(bool busy)
{
    m_busy = busy;
    updateButtons();
}

void TestingPage::showEntries(const QJsonArray &entries)
{
    // The selection must not get lost when the window only gets active again
    if (entries != m_entries) {
        m_entries = entries;
        m_failed = false;
        m_list->clear();
        QHash<QString, QTreeWidgetItem *> groups;
        for (const QJsonValue &entry : entries) {
            const QString group = entry["group"_L1].toString();
            QTreeWidgetItem *&parent = groups[group];
            if (!parent) {
                parent = new QTreeWidgetItem(m_list, {group.isEmpty() ? tr("Other entries") : group});
                QFont font = m_list->font();
                font.setBold(true);
                parent->setFont(Name, font);
            }
            const QJsonValue installed = entry["installed"_L1];
            const bool uninstalled = installed.isBool() && !installed.toBool();
            auto *item = new QTreeWidgetItem(parent, {entry["name"_L1].toString(), entry["keyword"_L1].toString(),
                                                      uninstalled          ? tr("not installed")
                                                      : installed.isBool() ? tr("installed")
                                                                           : QString()});
            item->setData(Name, InUseRole, !uninstalled);
            item->setData(Name, UninstalledRole, uninstalled);
            if (uninstalled) {
                for (int column : {Name, Keyword, State}) {
                    item->setForeground(column, palette().brush(QPalette::Disabled, QPalette::Text));
                }
            }
        }
        m_list->expandAll();
        m_list->sortItems(Name, Qt::AscendingOrder);
        m_list->resizeColumnToContents(Name);
        m_list->resizeColumnToContents(Keyword);
    }
    if (!m_failed && !m_command.isRunning()) {
        m_status->setText(entries.isEmpty() ? tr("No testing packages are accepted.")
                                            : tr("Entries: %1").arg(entries.size()));
    }
    updateButtons();
}

// A selected category stands for everything in it
QStringList TestingPage::selectedNames(bool onlyInUse) const
{
    QStringList names;
    for (int i = 0; i < m_list->topLevelItemCount(); i++) {
        const QTreeWidgetItem *group = m_list->topLevelItem(i);
        for (int j = 0; j < group->childCount(); j++) {
            const QTreeWidgetItem *item = group->child(j);
            if (!group->isSelected() && !item->isSelected()) continue;
            if (onlyInUse && !item->data(Name, InUseRole).toBool()) continue;
            names.append(item->text(Name));
        }
    }
    names.removeDuplicates();
    return names;
}

void TestingPage::updateButtons()
{
    const bool ready = !m_busy && !m_command.isRunning();
    bool uninstalled = false;
    for (const QJsonValue &entry : m_entries) {
        uninstalled |= entry["installed"_L1].isBool() && !entry["installed"_L1].toBool();
    }
    m_select->setEnabled(ready && uninstalled);
    m_remove->setEnabled(ready && !selectedNames().isEmpty());
}

void TestingPage::selectUninstalled()
{
    m_list->clearSelection();
    for (int i = 0; i < m_list->topLevelItemCount(); i++) {
        QTreeWidgetItem *group = m_list->topLevelItem(i);
        for (int j = 0; j < group->childCount(); j++) {
            group->child(j)->setSelected(group->child(j)->data(Name, UninstalledRole).toBool());
        }
    }
    m_list->setFocus();
}

void TestingPage::confirmRemoval()
{
    const QStringList names = selectedNames(), inUse = selectedNames(true);
    if (names.isEmpty()) return;
    if (inUse.isEmpty()) return remove(names);
    auto *box = new QMessageBox(QMessageBox::Warning, tr("Testing packages"),
                                tr("Some of these entries are still in use. Remove them anyway?"),
                                QMessageBox::Cancel, this);
    box->setObjectName("testingRemoval"_L1);
    box->setTextFormat(Qt::PlainText);
    box->setInformativeText(tr("%1\n\nThe packages stay installed, but the next update may replace them with an older "
                               "stable version or report a problem.")
                                .arg(inUse.join(u'\n')));
    box->setAttribute(Qt::WA_DeleteOnClose);
    auto *accept = box->addButton(tr("Remove"), QMessageBox::AcceptRole);
    box->setDefaultButton(QMessageBox::Cancel);
    connect(accept, &QPushButton::clicked, this, [this, names] { remove(names); });
    box->open();
}

void TestingPage::remove(const QStringList &names)
{
    if (m_busy || m_command.isRunning()) return;  // since the question
    const QStringList command = QStringList{u"testing"_s, u"remove"_s} + names;
    if (!RootCommand::isAvailable()) {
        emit commandRequested(command);
        return;
    }
    m_failed = false;
    m_command.run(command);
    m_status->setText(tr("Removing…"));
    updateButtons();
}
