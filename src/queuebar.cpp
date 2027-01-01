#include "queuebar.h"

#include "checkdelegate.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

QueueBar::QueueBar(QWidget *parent)
    : Panel({}, parent), m_toggle(new QToolButton), m_text(new QLabel), m_list(new QListWidget), m_cancel(new QPushButton(tr("&Cancel"))),
      m_apply(new QPushButton(tr("&Apply")))
{
    m_toggle->setObjectName("showQueue"_L1);
    m_toggle->setAutoRaise(true);
    m_toggle->setCheckable(true);
    m_toggle->setFocusPolicy(Qt::StrongFocus);
    m_toggle->setToolTip(tr("Shows the packages in the queue"));
    m_toggle->setAccessibleName(m_toggle->toolTip());
    m_text->setObjectName("queueText"_L1);
    m_text->setTextFormat(Qt::PlainText);
    m_list->setObjectName("queue"_L1);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setItemDelegate(new CheckDelegate(m_list));
    m_list->setToolTip(tr("Uncheck a package to take it out of the queue"));
    m_cancel->setObjectName("cancelQueue"_L1);
    m_cancel->setToolTip(tr("Empties the queue and changes nothing"));
    m_apply->setObjectName("applyQueue"_L1);
    m_apply->setToolTip(tr("Installs and removes all packages in the queue, also those of earlier searches"));

    auto *line = new QHBoxLayout;
    line->addWidget(m_toggle);
    line->addWidget(m_text, 1);
    line->addWidget(m_cancel);
    line->addWidget(m_apply);
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_list);
    layout->addLayout(line);
    setOuterMargins({12, 0, 12, 12});
    m_apply->setDefault(true);

    connect(m_toggle, &QToolButton::toggled, this, &QueueBar::update);
    connect(m_cancel, &QPushButton::clicked, this, &QueueBar::cancelled);
    connect(m_apply, &QPushButton::clicked, this, &QueueBar::applied);
    // Later, because this changes the list while it still handles the click
    connect(m_list, &QListWidget::itemChanged, this,
            [this](const QListWidgetItem *item) { emit unqueued(item->data(Qt::UserRole).toString()); }, Qt::QueuedConnection);
    update();
}

void QueueBar::setPackages(const QStringList &installs, const QStringList &removals)
{
    if (installs == m_installs && removals == m_removals) return;
    m_installs = installs;
    m_removals = removals;
    const QSignalBlocker blocker(m_list);
    m_list->clear();
    const auto add = [this](const QStringList &names, const QString &icon, const QString &text, CheckDelegate::Action action) {
        for (const QString &name : names) {
            auto *item = new QListWidgetItem(QIcon::fromTheme(icon), text.arg(name), m_list);
            item->setData(Qt::UserRole, name);
            item->setData(CheckDelegate::ActionRole, action);
            item->setCheckState(Qt::Checked);
        }
    };
    add(installs, u"list-add"_s, tr("Install %1"), CheckDelegate::Install);
    add(removals, u"list-remove"_s, tr("Remove %1"), CheckDelegate::Remove);
    update();
}

void QueueBar::setBusy(bool busy)
{
    m_busy = busy;
    update();
}

void QueueBar::setChecking(bool checking)
{
    m_checking = checking;
    update();
}

void QueueBar::update()
{
    QStringList parts;
    if (!m_installs.isEmpty()) parts.append(tr("To install: %1").arg(m_installs.size()));
    if (!m_removals.isEmpty()) parts.append(tr("To remove: %1").arg(m_removals.size()));
    m_text->setText(m_checking ? tr("Looking for dependencies…")
                               : parts.join(u" · "_s));
    m_toggle->setArrowType(m_toggle->isChecked() ? Qt::DownArrow : Qt::UpArrow);
    m_toggle->setEnabled(!isEmpty());
    // As high as the packages in it, up to five
    m_list->setFixedHeight(qBound(1, m_list->count(), 5) * qMax(m_list->sizeHintForRow(0), 20) + 2 * m_list->frameWidth() + 8);
    m_list->setVisible(m_toggle->isChecked() && !isEmpty());
    m_list->setEnabled(!m_busy);
    m_cancel->setEnabled(!m_busy && !isEmpty());
    m_apply->setEnabled(!m_busy && !isEmpty());
}
