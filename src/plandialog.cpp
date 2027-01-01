#include "plandialog.h"

#include <QDialogButtonBox>
#include <QHeaderView>
#include <QJsonObject>
#include <QLabel>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

static QString change(const QJsonObject &package)
{
    const QString action = package["action"_L1].toString(), installed = package["installed"_L1].toString();
    if (action == "update"_L1) return PlanDialog::tr("Update from %1").arg(installed);
    if (action == "downgrade"_L1) return PlanDialog::tr("Older version, instead of %1").arg(installed);
    if (action == "reinstall"_L1) return PlanDialog::tr("Installed again");
    return PlanDialog::tr("New");
}

PlanDialog::PlanDialog(const QJsonArray &installs, const QStringList &wanted, const QStringList &removals, QWidget *parent)
    : QDialog(parent)
{
    setObjectName("planDialog"_L1);
    setWindowTitle(tr("Apply the queue"));
    setAttribute(Qt::WA_DeleteOnClose);
    resize(680, 440);

    auto *list = new QTreeWidget;
    list->setObjectName("plan"_L1);
    list->setHeaderLabels({tr("Package"), tr("Version"), tr("Change"), tr("Origin")});
    list->setSelectionMode(QAbstractItemView::NoSelection);
    list->setUniformRowHeights(true);
    QList<QTreeWidgetItem *> chosen, dependencies, removed;
    for (const QJsonValue &value : installs) {
        const QJsonObject package = value.toObject();
        const QString name = package["name"_L1].toString();
        auto *item = new QTreeWidgetItem({name, package["version"_L1].toString(), change(package),
                                          package["source"_L1].toString() == "binary"_L1 ? tr("Binary package")
                                                                                         : tr("Built from source")});
        (wanted.contains(name) ? chosen : dependencies).append(item);
    }
    for (const QString &name : removals) removed.append(new QTreeWidgetItem({name}));
    const auto add = [list](const QString &icon, const QString &title, const QList<QTreeWidgetItem *> &items) {
        if (items.isEmpty()) return;
        auto *group = new QTreeWidgetItem(list, {title.arg(items.size())});
        group->setIcon(0, QIcon::fromTheme(icon));
        group->setFirstColumnSpanned(true);
        group->addChildren(items);
        group->setExpanded(true);
    };
    add(u"list-add"_s, tr("To install: %1"), chosen);
    add(u"list-add"_s, tr("Dependencies, also to install: %1"), dependencies);
    add(u"list-remove"_s, tr("To remove: %1"), removed);
    list->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    list->header()->setStretchLastSection(true);

    auto *text = new QLabel(tr("Apply these changes?"));
    QFont font = text->font();
    font.setBold(true);
    font.setPointSizeF(font.pointSizeF() * 1.15);
    text->setFont(font);
    auto *note = new QLabel(tr("Only these packages are removed, not their dependencies. A package that others still need stays."));
    note->setObjectName("planNote"_L1);
    note->setWordWrap(true);
    note->setVisible(!removals.isEmpty());
    auto *buttons = new QDialogButtonBox;
    auto *apply = buttons->addButton(tr("Apply"), QDialogButtonBox::AcceptRole);
    auto *cancel = buttons->addButton(tr("Cancel"), QDialogButtonBox::RejectRole);
    apply->setObjectName("acceptPlan"_L1);
    cancel->setObjectName("rejectPlan"_L1);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->addWidget(text);
    layout->addWidget(list, 1);
    layout->addWidget(note);
    layout->addWidget(buttons);
    // Only now: a button without a dialog cannot be its default
    (removals.isEmpty() ? apply : cancel)->setDefault(true);
    (removals.isEmpty() ? apply : cancel)->setFocus();
}
