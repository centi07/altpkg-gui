#include "overlaypage.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QStyle>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

enum Column { Name, Enabled, Homepage };
enum Role { EnabledRole = Qt::UserRole, OfficialRole };

OverlayPage::OverlayPage(QWidget *parent)
    : QWidget(parent), m_input(new QLineEdit), m_onlyEnabled(new QCheckBox(tr("Only &enabled"))),
      m_list(new QTreeWidget), m_status(new QLabel)
{
    m_input->setObjectName("input"_L1);
    m_input->setClearButtonEnabled(true);
    m_input->setPlaceholderText(tr("Filter overlays…"));
    m_list->setObjectName("list"_L1);
    m_list->setHeaderLabels({tr("Name"), tr("Enabled"), tr("Homepage")});
    m_list->setRootIsDecorated(false);
    m_list->setAlternatingRowColors(true);
    m_list->setUniformRowHeights(true);
    m_list->setColumnWidth(Name, 250);
    m_list->setColumnWidth(Enabled, 110);
    m_status->setObjectName("status"_L1);
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(true);

    auto *top = new QHBoxLayout;
    top->addWidget(m_input);
    top->addWidget(m_onlyEnabled);

    // On the right, like text with an icon until the mouse is over it
    auto *buttons = new QVBoxLayout;
    buttons->setSpacing(0);
    const auto button = [this, buttons](const QString &text, const QString &name, const QString &icon,
                                        QStyle::StandardPixmap fallback) {
        auto *result = new QToolButton;
        result->setObjectName(name);
        result->setText(text);
        result->setIcon(QIcon::fromTheme(icon, style()->standardIcon(fallback)));
        result->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        result->setAutoRaise(true);
        result->setFocusPolicy(Qt::StrongFocus);
        buttons->addWidget(result);
        return result;
    };
    m_enable = button(tr("E&nable"), u"enableOverlay"_s, u"dialog-ok-apply"_s, QStyle::SP_DialogApplyButton);
    m_sync = button(tr("S&ync"), u"syncOverlay"_s, u"folder-sync"_s, QStyle::SP_ArrowDown);
    m_disable = button(tr("&Disable"), u"disableOverlay"_s, u"dialog-cancel"_s, QStyle::SP_DialogCancelButton);
    m_disable->setToolTip(tr("Keeps the files of the overlay"));
    m_remove = button(tr("&Remove…"), u"removeOverlay"_s, u"edit-delete"_s, QStyle::SP_TrashIcon);
    m_remove->setToolTip(tr("Also deletes the files of the overlay"));
    buttons->addSpacing(12);
    m_add = button(tr("&Add other…"), u"addOverlay"_s, u"list-add"_s, QStyle::SP_FileDialogNewFolder);
    m_add->setToolTip(tr("Adds an overlay that is not on the official list"));
    buttons->addStretch();

    auto *left = new QVBoxLayout;
    left->addLayout(top);
    left->addWidget(m_list);
    left->addWidget(m_status);
    auto *layout = new QHBoxLayout(this);
    layout->addLayout(left, 1);
    layout->addLayout(buttons);

    connect(m_input, &QLineEdit::textChanged, this, &OverlayPage::filter);
    connect(m_onlyEnabled, &QCheckBox::toggled, this, &OverlayPage::filter);
    connect(m_list, &QTreeWidget::itemSelectionChanged, this, &OverlayPage::updateButtons);
    connect(&m_altpkg, &Altpkg::finished, this, &OverlayPage::showOverlays);
    connect(&m_altpkg, &Altpkg::failed, this, [this](const QString &message) {
        m_list->clear();
        m_status->setText(message);
    });
    const auto selected = [this] { return m_list->selectedItems().value(0)->text(Name); };
    connect(m_enable, &QToolButton::clicked, this,
            [this, selected] { emit commandRequested({u"overlay"_s, u"enable"_s, selected()}); });
    connect(m_sync, &QToolButton::clicked, this,
            [this, selected] { emit commandRequested({u"overlay"_s, u"sync"_s, selected()}); });
    connect(m_disable, &QToolButton::clicked, this, [this] { disableOrRemove(u"disable"_s); });
    connect(m_remove, &QToolButton::clicked, this, &OverlayPage::confirmRemoval);
    connect(m_add, &QToolButton::clicked, this, &OverlayPage::showAddDialog);
    updateButtons();
}

void OverlayPage::reload()
{
    m_status->setText(tr("Loading…"));
    m_altpkg.query({u"overlay"_s, u"list"_s}, {u"--all"_s});
}

void OverlayPage::focusInput()
{
    m_input->setFocus();
    m_input->selectAll();
}

void OverlayPage::setBusy(bool busy)
{
    m_busy = busy;
    updateButtons();
}

void OverlayPage::showOverlays(const QJsonArray &overlays)
{
    const auto *old = m_list->selectedItems().value(0);
    const QString selected = old ? old->text(Name) : QString();
    m_list->clear();
    // Enabled ones first, each group in the order of altpkg
    for (const bool enabled : {true, false}) {
        for (const QJsonValue &overlay : overlays) {
            if (overlay["enabled"_L1].toBool() != enabled) continue;
            auto *item = new QTreeWidgetItem(
                m_list, {overlay["name"_L1].toString(), enabled ? tr("yes") : QString(),
                         overlay["homepage"_L1].toString()});
            item->setData(Name, EnabledRole, enabled);
            item->setData(Name, OfficialRole, overlay["official"_L1].toBool());
            if (item->text(Name) == selected) item->setSelected(true);
        }
    }
    filter();
}

void OverlayPage::filter()
{
    const QString text = m_input->text().trimmed();
    int shown = 0;
    for (int i = 0; i < m_list->topLevelItemCount(); i++) {
        auto *item = m_list->topLevelItem(i);
        const bool matches = item->text(Name).contains(text, Qt::CaseInsensitive)
                             || item->text(Homepage).contains(text, Qt::CaseInsensitive);
        const bool visible = matches && (!m_onlyEnabled->isChecked() || item->data(Name, EnabledRole).toBool());
        item->setHidden(!visible);
        // The buttons must not work on something that is not on the screen
        if (!visible) item->setSelected(false);
        shown += visible;
    }
    m_status->setText(tr("Overlays: %1").arg(shown));
    updateButtons();
}

void OverlayPage::updateButtons()
{
    const auto *item = m_list->selectedItems().value(0);
    const bool enabled = item && item->data(Name, EnabledRole).toBool();
    m_enable->setEnabled(!m_busy && item && !enabled);
    m_disable->setEnabled(!m_busy && enabled);
    m_remove->setEnabled(!m_busy && enabled);
    m_sync->setEnabled(!m_busy && enabled);
    m_add->setEnabled(!m_busy);
}

void OverlayPage::disableOrRemove(const QString &action)
{
    const auto *item = m_list->selectedItems().value(0);
    if (!item) return;
    QStringList command{u"overlay"_s, action};
    // altpkg wants this for overlays that cannot be enabled again from the list
    if (!item->data(Name, OfficialRole).toBool()) command.append(u"--force"_s);
    emit commandRequested(command << item->text(Name));
}

void OverlayPage::confirmRemoval()
{
    const auto *item = m_list->selectedItems().value(0);
    if (!item) return;
    QString text = tr("Remove the overlay %1 and delete its files?").arg(item->text(Name));
    if (!item->data(Name, OfficialRole).toBool()) {
        text += u"\n\n"_s + tr("It is not on the official list. Changes you made in it may be lost.");
    }
    auto *box = new QMessageBox(QMessageBox::Warning, tr("Remove overlay"), text, QMessageBox::Cancel, this);
    box->setTextFormat(Qt::PlainText);
    box->setAttribute(Qt::WA_DeleteOnClose);
    const auto *remove = box->addButton(tr("Remove"), QMessageBox::AcceptRole);
    box->setDefaultButton(QMessageBox::Cancel);
    connect(remove, &QPushButton::clicked, this, [this] { disableOrRemove(u"remove"_s); });
    box->open();
}

void OverlayPage::showAddDialog()
{
    auto *dialog = new QDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setObjectName("addDialog"_L1);
    dialog->setWindowTitle(tr("Add overlay"));
    auto *name = new QLineEdit;
    name->setObjectName("overlayName"_L1);
    auto *type = new QComboBox;
    type->addItems({u"git"_s, u"rsync"_s, u"mercurial"_s, u"svn"_s});
    auto *address = new QLineEdit;
    address->setObjectName("overlayAddress"_L1);
    address->setPlaceholderText(u"https://example.org/overlay.git"_s);
    address->setMinimumWidth(360);
    auto *note = new QLabel(tr("Packages from an overlay can run any code as root. Add only overlays you trust."));
    note->setWordWrap(true);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    auto *add = buttons->button(QDialogButtonBox::Ok);
    add->setText(tr("Add"));

    auto *form = new QFormLayout(dialog);
    form->addRow(tr("Name:"), name);
    form->addRow(tr("Type:"), type);
    form->addRow(tr("Address:"), address);
    form->addRow(note);
    form->addRow(buttons);

    const auto validate = [name, address, add] {
        // altpkg does not take numbers, as eselect would use them as an index
        static const QRegularExpression names(u"^(?![0-9]+$)[A-Za-z0-9_][A-Za-z0-9_-]*$"_s);
        static const QRegularExpression addresses(u"^[^\\s-]\\S*$"_s);
        add->setEnabled(names.match(name->text()).hasMatch() && addresses.match(address->text()).hasMatch());
    };
    connect(name, &QLineEdit::textChanged, dialog, validate);
    connect(address, &QLineEdit::textChanged, dialog, validate);
    validate();
    connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, dialog, &QDialog::accept);
    connect(dialog, &QDialog::accepted, this, [this, name, type, address] {
        emit commandRequested({u"overlay"_s, u"add"_s, name->text(), type->currentText(), address->text()});
    });
    dialog->open();
}
