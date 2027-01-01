#include "historypage.h"

#include "checkdelegate.h"

#include "package.h"

#include <QDateTime>
#include <QHeaderView>
#include <QFileInfo>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QTreeWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

enum Column { Date, Name, Action, Version, Origin, Duration, ColumnCount };
enum Role { SortRole = Qt::UserRole, CompiledRole };

// Dates and times have a number to sort by
class HistoryItem : public QTreeWidgetItem
{
public:
    using QTreeWidgetItem::QTreeWidgetItem;
    bool operator<(const QTreeWidgetItem &other) const override
    {
        const int column = treeWidget()->sortColumn();
        const QVariant mine = data(column, SortRole), others = other.data(column, SortRole);
        if (!mine.isValid() && !others.isValid()) return text(column).localeAwareCompare(other.text(column)) < 0;
        return mine.toLongLong() < others.toLongLong();
    }
};

static QString actionName(const QString &action)
{
    if (action == "new"_L1) return HistoryPage::tr("installed");
    if (action == "update"_L1) return HistoryPage::tr("updated");
    if (action == "downgrade"_L1) return HistoryPage::tr("downgraded");
    if (action == "reinstall"_L1) return HistoryPage::tr("installed again");
    if (action == "remove"_L1) return HistoryPage::tr("removed");
    return action;
}

static QString durationText(qint64 seconds)
{
    if (seconds >= 3600) return HistoryPage::tr("%1 h %2 min").arg(seconds / 3600).arg(seconds % 3600 / 60);
    if (seconds >= 60) return HistoryPage::tr("%1 min %2 s").arg(seconds / 60).arg(seconds % 60);
    return HistoryPage::tr("%1 s").arg(seconds);
}

HistoryPage::HistoryPage(QWidget *parent)
    : QWidget(parent), m_input(new QLineEdit), m_list(new QTreeWidget), m_status(new QLabel)
{
    m_input->setObjectName("historyInput"_L1);
    m_input->setClearButtonEnabled(true);
    m_input->setPlaceholderText(tr("Filter by package…"));
    m_list->setObjectName("historyList"_L1);
    m_list->setHeaderLabels({tr("Date"), tr("Package"), tr("Action"), tr("Version"), tr("Origin"), tr("Time")});
    CheckDelegate::setUpList(m_list, Name, {Date, Action, Origin, Duration});  // the version is below the name
    m_list->setSortingEnabled(true);
    m_list->sortByColumn(Date, Qt::DescendingOrder);
    m_list->headerItem()->setToolTip(Duration, tr("If several packages are built at once, their times overlap"));
    for (const auto &[column, width] : {std::pair(Date, 145), std::pair(Action, 175), std::pair(Origin, 90), std::pair(Duration, 110)}) {
        m_list->setColumnWidth(column, qMax(m_list->header()->sectionSizeHint(column) + 8, width));
    }
    m_status->setObjectName("status"_L1);
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(true);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->addWidget(m_input);
    layout->addWidget(m_list, 1);
    layout->addWidget(m_status);

    connect(m_input, &QLineEdit::textChanged, this, &HistoryPage::filter);
    connect(&m_altpkg, &Altpkg::finished, this, &HistoryPage::showHistory);
    connect(&m_altpkg, &Altpkg::failed, m_status, &QLabel::setText);
    connect(&m_command, &RootCommand::finished, this, [this](bool success, const QString &reason) {
        if (m_asked != m_package) return reload();  // another one was opened meanwhile
        const QJsonDocument document = QJsonDocument::fromJson(m_command.output());
        // Without entries there is an exit code, but no error
        if (success || (document.isArray() && m_command.errors().isEmpty())) return showHistory(document.array());
        m_status->setText(tr("Cannot read the history: %1").arg(reason));
    });
}

void HistoryPage::setPackage(const QString &name)
{
    if (name == m_package) return;
    m_package = name;
    m_altpkg.cancel();
    m_input->hide();
    m_list->clear();
    m_list->setColumnHidden(Name, true);
    m_list->setColumnHidden(Version, false);
    m_list->header()->setSectionResizeMode(Version, QHeaderView::Stretch);
    m_status->clear();
}

void HistoryPage::reload()
{
    if (m_command.isRunning()) return;
    if (m_package.isEmpty()) m_input->setFocus();
    const QStringList package = m_package.isEmpty() ? QStringList() : QStringList{m_package};
    m_status->setText(tr("Loading…"));
    const QFileInfo log(qEnvironmentVariable("ALTPKG_ROOT") + "/var/log/emerge.log"_L1);
    // Without polkit altpkg explains who may read it
    if (log.isReadable() || !RootCommand::isAvailable()) {
        return m_altpkg.query({u"history"_s}, QStringList{u"--all"_s} + package);
    }
    m_asked = m_package;
    m_command.run(QStringList{u"history"_s, u"--json"_s, u"--all"_s} + package);
}

void HistoryPage::showHistory(const QJsonArray &history)
{
    QList<QTreeWidgetItem *> items;
    items.reserve(history.size());
    for (const QJsonValue &entry : history) {
        const QString version = entry["version"_L1].toString(), replaced = entry["replaced"_L1].toString();
        const qint64 time = entry["time"_L1].toInteger();
        auto *item = new HistoryItem(QStringList{
            QDateTime::fromSecsSinceEpoch(time).toString(u"yyyy-MM-dd HH:mm"_s), entry["name"_L1].toString(),
            actionName(entry["action"_L1].toString()),
            replaced.isEmpty() || replaced == version ? version : replaced + u" → "_s + version,
            originName(entry["source"_L1].toString())});
        item->setData(Date, SortRole, time);
        item->setData(Name, CheckDelegate::DescriptionRole, item->text(Version));
        const QJsonValue seconds = entry["seconds"_L1];
        item->setData(Duration, SortRole, seconds.toInteger(-1));
        item->setTextAlignment(Duration, Qt::AlignRight | Qt::AlignVCenter);
        if (seconds.isDouble()) item->setText(Duration, durationText(seconds.toInteger()));
        item->setData(Name, CompiledRole, seconds.isDouble() && entry["source"_L1].toString() == "source"_L1);
        items.append(item);
    }
    m_list->setSortingEnabled(false);
    m_list->clear();
    m_list->addTopLevelItems(items);
    m_list->setSortingEnabled(true);
    filter();
}

void HistoryPage::filter()
{
    const QString text = m_input->text().trimmed();
    const int all = m_list->topLevelItemCount();
    int shown = 0;
    qint64 seconds = 0, builds = 0;
    QString name;
    bool same = true;
    for (int i = 0; i < all; i++) {
        QTreeWidgetItem *item = m_list->topLevelItem(i);
        const bool match = item->text(Name).contains(text, Qt::CaseInsensitive);
        item->setHidden(!match);
        if (!match) continue;
        if (shown++ == 0) name = item->text(Name);
        same &= item->text(Name) == name;
        if (!item->data(Name, CompiledRole).toBool()) continue;
        builds++;
        seconds += item->data(Duration, SortRole).toLongLong();
    }
    QString status = all == 0       ? (m_package.isEmpty() ? tr("Nothing was installed yet.") : tr("Never installed, as far as the log goes."))
                     : shown == all ? tr("Entries: %1").arg(all)
                                    : tr("Entries: %1 of %2").arg(shown).arg(all);
    if (same && builds > 0) status += u" · "_s + tr("compiled: %1, on average in %2").arg(builds).arg(durationText(seconds / builds));
    m_status->setText(status);
}
