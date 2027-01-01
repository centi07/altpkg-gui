#include "flagspage.h"

#include "checkdelegate.h"
#include "plandialog.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

enum Column { Flag, State, Description };
enum Role { EnabledRole = Qt::UserRole, SetRole, FixedRole, InstalledRole };

FlagsPage::FlagsPage(QWidget *parent)
    : QWidget(parent), m_input(new QLineEdit), m_list(new QTreeWidget), m_status(new QLabel),
      m_default(new QPushButton(tr("Back to &default"))), m_discard(new QPushButton(tr("Dis&card"))),
      m_save(new QPushButton(QIcon::fromTheme(u"document-save"_s), tr("&Save…"))),
      m_saveRebuild(new QPushButton(QIcon::fromTheme(u"run-build"_s), tr("Save and &rebuild…")))
{
    m_input->setObjectName("flagInput"_L1);
    m_input->setClearButtonEnabled(true);
    m_input->setPlaceholderText(tr("Filter USE flags…"));
    m_list->setObjectName("flags"_L1);
    m_list->setHeaderLabels({tr("USE flag"), tr("State"), tr("Description")});
    CheckDelegate::setUpList(m_list, Flag, {State});  // the description is below the name
    m_list->setColumnWidth(State, 190);
    m_status->setObjectName("flagStatus"_L1);
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(true);
    m_default->setObjectName("defaultFlag"_L1);
    m_default->setToolTip(tr("Removes the selected flag of this package from package.use"));
    m_discard->setObjectName("discardFlags"_L1);
    m_discard->setToolTip(tr("Discards changes that are not saved"));
    m_save->setObjectName("saveFlags"_L1);
    m_save->setToolTip(tr("Writes package.use. An installed package only changes when it is built again."));
    m_saveRebuild->setObjectName("saveRebuild"_L1);
    m_saveRebuild->setToolTip(tr("Writes package.use and installs the package again with the new flags"));

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_default);
    buttons->addStretch();
    buttons->addWidget(m_discard);
    buttons->addWidget(m_save);
    buttons->addWidget(m_saveRebuild);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->addWidget(m_input);
    layout->addWidget(m_list, 1);
    layout->addWidget(m_status);
    layout->addLayout(buttons);

    connect(m_input, &QLineEdit::textChanged, this, &FlagsPage::filter);
    connect(m_list, &QTreeWidget::itemChanged, this, &FlagsPage::itemChanged);
    connect(m_list, &QTreeWidget::itemSelectionChanged, this, &FlagsPage::updateButtons);
    connect(m_default, &QPushButton::clicked, this, &FlagsPage::restoreDefault);
    connect(m_discard, &QPushButton::clicked, this, &FlagsPage::reload);
    connect(m_save, &QPushButton::clicked, this, [this] { check(false); });
    connect(m_saveRebuild, &QPushButton::clicked, this, [this] { check(true); });
    connect(&m_flags, &Altpkg::finished, this, &FlagsPage::showFlags);
    connect(&m_flags, &Altpkg::failed, this, [this](const QString &message) { m_status->setText(message); });
    connect(&m_check, &Altpkg::finished, this, &FlagsPage::confirm);
    connect(&m_check, &Altpkg::failed, this, &FlagsPage::explain);
    connect(&m_command, &RootCommand::finished, this, [this](bool success, const QString &reason) {
        if (!success) {
            if (m_saving != m_package) reload();
            const QString conflict = Altpkg::flagConflict(reason);
            m_status->setText(conflict.isEmpty() ? tr("Not saved: %1").arg(reason) : tr("Not saved"));
            if (!conflict.isEmpty()) refuse(conflict);
            return updateButtons();  // keep the changes, so that one can try again
        }
        const QString name = m_saving;
        const bool rebuild = m_rebuild, works = m_works;
        reload();
        emit saved();
        if (!rebuild) return;
        if (!works) return emit installRequested(name);
        // Not an explicit choice of the user if it was a dependency until now
        emit commandsRequested({{u"install"_s, u"--oneshot"_s, u"--yes"_s, name, u"--"_s, u"--binpkg-respect-use=y"_s}});
    });
    updateButtons();
}

void FlagsPage::setPackage(const QString &name, bool installed)
{
    m_installed = installed;
    if (name != m_package) {
        m_input->clear();
        m_flags.cancel();
        m_check.cancel();
        m_checking = false;
        m_changes.clear();
        m_list->clear();
        m_status->clear();
    }
    m_package = name;
    updateButtons();
}

void FlagsPage::reload()
{
    if (m_checking || m_command.isRunning()) return;
    m_changes.clear();
    m_list->setEnabled(false);
    m_status->setText(tr("Loading…"));
    m_flags.query({u"use"_s, u"flags"_s}, {m_package});
    updateButtons();
}

void FlagsPage::setBusy(bool busy)
{
    m_busy = busy;
    updateButtons();
}

void FlagsPage::showFlags(const QJsonArray &flags)
{
    const auto *old = m_list->currentItem();
    const QString selected = old ? old->text(Flag) : QString();
    m_list->blockSignals(true);
    m_list->clear();
    for (const QJsonValue &flag : flags) {
        const QString name = flag["flag"_L1].toString(), description = flag["description"_L1].toString();
        auto *item = new QTreeWidgetItem(m_list, {name, QString(), description});
        item->setData(Flag, EnabledRole, flag["enabled"_L1].toBool());
        item->setData(Flag, SetRole, !flag["set"_L1].isNull());
        item->setData(Flag, FixedRole, flag["fixed"_L1].toBool());
        item->setData(Flag, InstalledRole, flag["installed"_L1].toVariant());
        item->setToolTip(Flag, description.toHtmlEscaped());
        item->setData(Flag, CheckDelegate::DescriptionRole, description);
        // Forced and masked ones cannot be changed in package.use
        item->setFlags(flag["fixed"_L1].toBool() ? Qt::ItemIsSelectable
                                                 : Qt::ItemIsSelectable | Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        showState(item);
        if (name == selected) m_list->setCurrentItem(item);
    }
    m_list->blockSignals(false);
    m_list->setEnabled(true);
    filter();
    updateButtons();
}

// The check box and the state, with what would be changed
void FlagsPage::showState(QTreeWidgetItem *item)
{
    const bool enabled = item->data(Flag, EnabledRole).toBool();
    const auto change = m_changes.constFind(item->text(Flag));
    const bool changed = change != m_changes.cend();
    const QVariant installed = item->data(Flag, InstalledRole);
    QString state;
    if (changed) {
        state = *change == On ? tr("will be turned on") : *change == Off ? tr("will be turned off") : tr("will be the default");
    } else if (item->data(Flag, FixedRole).toBool()) {
        state = tr("fixed by the profile");
    } else if (m_installed && installed.isValid() && !installed.isNull() && installed.toBool() != enabled) {
        state = tr("after a rebuild");  // the installed version has the other one
    } else if (item->data(Flag, SetRole).toBool()) {
        state = tr("set by you");
    }
    const bool blocked = m_list->blockSignals(true);
    const bool on = changed && *change != Default ? *change == On : enabled;
    item->setCheckState(Flag, changed && *change == Default ? Qt::PartiallyChecked : on ? Qt::Checked : Qt::Unchecked);
    item->setText(State, state);
    QFont font = m_list->font();
    font.setBold(changed);
    item->setFont(State, font);
    m_list->blockSignals(blocked);
}

void FlagsPage::itemChanged(QTreeWidgetItem *item)
{
    const bool on = item->checkState(Flag) == Qt::Checked;
    if (on == item->data(Flag, EnabledRole).toBool()) {
        m_changes.remove(item->text(Flag));
    } else {
        m_changes.insert(item->text(Flag), on ? On : Off);
    }
    showState(item);
    showCount();
    updateButtons();
}

void FlagsPage::restoreDefault()
{
    auto *item = m_list->selectedItems().value(0);
    if (!item) return;
    m_changes.insert(item->text(Flag), Default);
    showState(item);
    showCount();
    updateButtons();
}

void FlagsPage::filter()
{
    const QString text = m_input->text().trimmed();
    for (int i = 0; i < m_list->topLevelItemCount(); i++) {
        QTreeWidgetItem *item = m_list->topLevelItem(i);
        item->setHidden(!item->text(Flag).contains(text, Qt::CaseInsensitive) &&
                        !item->text(Description).contains(text, Qt::CaseInsensitive));
    }
    showCount();
}

void FlagsPage::showCount()
{
    const int all = m_list->topLevelItemCount();
    m_status->setText(all == 0              ? tr("This package has no USE flags.")
                      : m_changes.isEmpty() ? tr("USE flags: %1").arg(all)
                                            : tr("USE flags: %1 · changes that are not saved: %2").arg(all).arg(m_changes.size()));
}

void FlagsPage::updateButtons()
{
    const bool working = m_checking || m_command.isRunning();
    const bool ready = !working && !m_changes.isEmpty();
    const auto *item = m_list->selectedItems().value(0);
    m_list->setEnabled(!working);
    m_default->setEnabled(!working && item && item->data(Flag, SetRole).toBool() && m_changes.value(item->text(Flag), On) != Default);
    m_discard->setEnabled(ready);
    m_save->setEnabled(ready && !m_busy);
    m_saveRebuild->setVisible(m_installed);
    m_saveRebuild->setEnabled(ready && !m_busy);
}

QStringList FlagsPage::arguments() const
{
    QStringList set, reset;
    for (const auto &[flag, change] : m_changes.asKeyValueRange()) {
        if (change == Default) {
            reset.append(flag);
        } else {
            set.append(change == On ? flag : u'-' + flag);
        }
    }
    set.sort();
    reset.sort();
    QStringList arguments;
    if (!reset.isEmpty()) arguments << u"--reset"_s << m_package << reset;
    if (!set.isEmpty()) arguments << u"--use"_s << m_package << set;
    return arguments;
}

void FlagsPage::check(bool rebuild)
{
    if (m_changes.isEmpty() || m_checking || m_command.isRunning()) return;
    if (!RootCommand::isAvailable()) return m_status->setText(tr("Not saved: this needs polkit"));
    m_rebuild = rebuild;
    m_checking = true;
    m_status->setText(tr("Asking emerge whether this works…"));
    m_check.query({u"use"_s, u"apply"_s}, arguments());
    updateButtons();
}

void FlagsPage::confirm(const QJsonArray &installs)
{
    m_checking = false;
    m_works = true;
    showCount();
    updateButtons();
    if (!m_rebuild) return save();
    auto *dialog = new PlanDialog(installs, {m_package}, {}, this);
    dialog->setWindowTitle(tr("Rebuild with other USE flags"));
    connect(dialog, &QDialog::accepted, this, &FlagsPage::save);
    dialog->open();
}

// The part of the messages of emerge that says what is wrong
static QString reason(const QString &errors)
{
    const QStringList lines = errors.split(u'\n');
    QStringList found;
    for (qsizetype i = 0; i < lines.size(); i++) {
        if (lines.at(i).contains("REQUIRED_USE flag constraints"_L1)) {
            for (i++; i < lines.size() && !lines.at(i).trimmed().isEmpty(); i++) found.append(lines.at(i).trimmed());
            return FlagsPage::tr("The package does not allow this combination of flags. It needs:\n\n%1").arg(found.join(u'\n'));
        }
        if (lines.at(i).contains("(Change USE: "_L1)) found.append(lines.at(i).trimmed());
    }
    found.removeDuplicates();
    if (!found.isEmpty()) return FlagsPage::tr("Other packages need other flags for this:\n\n%1").arg(found.mid(0, 8).join(u'\n'));
    return FlagsPage::tr("The details are in the messages of emerge.");
}

void FlagsPage::explain(const QString &errors)
{
    m_checking = false;
    m_works = false;
    showCount();
    updateButtons();
    if (const QString conflict = Altpkg::flagConflict(errors); !conflict.isEmpty()) return refuse(conflict);
    auto *box = new QMessageBox(QMessageBox::Warning, tr("USE flags"), tr("emerge cannot install %1 with these flags.").arg(m_package),
                                QMessageBox::Cancel, this);
    box->setObjectName("flagProblem"_L1);
    box->setTextFormat(Qt::PlainText);
    box->setInformativeText(reason(errors) + "\n\n"_L1
                            + (m_rebuild ? tr("If you save them anyway, altpkg looks for what other packages need.")
                                         : tr("If you save them anyway, updates of the system may fail until this is solved.")));
    box->setDetailedText(errors);
    box->setAttribute(Qt::WA_DeleteOnClose);
    auto *anyway = box->addButton(tr("Save anyway"), QMessageBox::DestructiveRole);
    box->setDefaultButton(QMessageBox::Cancel);
    connect(anyway, &QPushButton::clicked, this, &FlagsPage::save);
    box->open();
}

// Here saving anyway would fail too
void FlagsPage::refuse(const QString &conflict)
{
    auto *box = new QMessageBox(QMessageBox::Warning, tr("USE flags"), tr("These flags of %1 cannot be saved.").arg(m_package),
                                QMessageBox::Close, this);
    box->setObjectName("flagConflict"_L1);
    box->setTextFormat(Qt::PlainText);
    box->setTextInteractionFlags(Qt::TextSelectableByMouse);
    box->setInformativeText(conflict);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->open();
}

void FlagsPage::save()
{
    if (m_changes.isEmpty() || m_busy || m_command.isRunning()) return;  // since the question
    m_saving = m_package;
    m_command.run(QStringList{u"use"_s, u"apply"_s} + arguments());
    m_status->setText(tr("Saving…"));
    updateButtons();
}
