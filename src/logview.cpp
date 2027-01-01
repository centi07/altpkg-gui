#include "logview.h"

#include "checkdelegate.h"
#include "commandlog.h"
#include "emptystate.h"
#include "splitter.h"

#include <QCheckBox>
#include <QClipboard>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStyle>
#include <QTextBlock>
#include <QTreeWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

enum Column { Date, Title, State };
static constexpr int IndexRole = Qt::UserRole;

LogView::LogView(bool severities, QWidget *parent)
    : QWidget(parent), m_input(new QLineEdit), m_problems(new QCheckBox(tr("Only &warnings and errors"))),
      m_list(new QTreeWidget), m_text(new QPlainTextEdit), m_status(new QLabel), m_empty(new EmptyState(u"text-x-generic"_s)),
      m_copy(new QPushButton(QIcon::fromTheme(u"edit-copy"_s), tr("&Copy text")))
{
    m_input->setClearButtonEnabled(true);
    m_input->setPlaceholderText(tr("Filter…"));
    m_problems->setVisible(severities);
    m_list->setHeaderLabels({tr("Date"), tr("Name"), tr("State")});
    CheckDelegate::setUpList(m_list, Title);
    m_text->setProperty("_breeze_force_frame", true);
    m_text->setReadOnly(true);
    m_text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_status->setObjectName("status"_L1);
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(true);

    auto *top = new QHBoxLayout;
    top->addWidget(m_input, 1);
    top->addWidget(m_problems);
    auto *splitter = m_splitter = new Splitter;
    splitter->addWidget(m_list);
    splitter->addWidget(m_text);
    splitter->setStretchFactor(1, 1);
    splitter->setChildrenCollapsible(false);
    splitter->setSizes({340, 740});
    auto *bottom = new QHBoxLayout;
    bottom->addWidget(m_status, 1);
    bottom->addWidget(m_copy);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->addLayout(top);
    layout->addWidget(splitter, 1);
    layout->addWidget(m_empty, 1);
    layout->addLayout(bottom);

    connect(m_input, &QLineEdit::textChanged, this, &LogView::filter);
    connect(m_problems, &QCheckBox::toggled, this, &LogView::filter);
    connect(m_list, &QTreeWidget::itemSelectionChanged, this, &LogView::showSelected);
    connect(m_copy, &QPushButton::clicked, this, [this] { QGuiApplication::clipboard()->setText(m_text->toPlainText()); });
    showSelected();
}

void LogView::setEntries(const QList<LogEntry> &entries, const QString &nothing)
{
    m_entries = entries;
    m_nothing = nothing;
    m_list->blockSignals(true);
    m_list->clear();
    QTreeWidgetItem *current = nullptr;
    for (qsizetype i = 0; i < entries.size(); i++) {
        const LogEntry &entry = entries.at(i);
        auto *item = new QTreeWidgetItem(m_list, {entry.date, entry.title, entry.state});
        item->setData(Date, IndexRole, i);
        item->setToolTip(Title, entry.title.toHtmlEscaped());
        item->setData(Title, CheckDelegate::DescriptionRole, entry.state.isEmpty() ? entry.date : entry.date + u" · "_s + entry.state);
        if (entry.severity != LogEntry::Normal) {
            item->setIcon(Title, style()->standardIcon(entry.severity == LogEntry::Error ? QStyle::SP_MessageBoxCritical
                                                                                       : QStyle::SP_MessageBoxWarning));
        }
        if (entry.id == m_shown) current = item;
    }
    if (!current) current = m_list->topLevelItem(0);
    if (current) m_list->setCurrentItem(current);
    m_list->blockSignals(false);
    filter();
    showSelected();
}

void LogView::setStatus(const QString &text)
{
    const bool isEmpty = m_entries.isEmpty();
    m_status->setText(text);
    m_status->setVisible(!isEmpty);
    m_empty->setText(text);
    m_empty->setVisible(isEmpty);
    m_splitter->setVisible(!isEmpty);
    m_copy->setVisible(!isEmpty);
}

void LogView::selectNewest()
{
    m_input->clear();
    m_problems->setChecked(false);
    if (auto *item = m_list->topLevelItem(0)) m_list->setCurrentItem(item);
}

void LogView::filter()
{
    const QString text = m_input->text().trimmed();
    int shown = 0;
    for (int i = 0; i < m_list->topLevelItemCount(); i++) {
        QTreeWidgetItem *item = m_list->topLevelItem(i);
        const bool match = item->text(Title).contains(text, Qt::CaseInsensitive) &&
                           (!m_problems->isChecked() || m_entries.at(i).severity != LogEntry::Normal);
        item->setHidden(!match);
        shown += match;
    }
    setStatus(m_entries.isEmpty()          ? m_nothing
                      : shown == m_entries.size() ? tr("Entries: %1").arg(shown)
                                                  : tr("Entries: %1 of %2").arg(shown).arg(m_entries.size()));
}

void LogView::showSelected()
{
    const auto *item = m_list->selectedItems().value(0);
    m_copy->setEnabled(item != nullptr);
    if (!item) {
        m_shown.clear();
        m_text->clear();
        return m_text->setExtraSelections({});
    }
    const LogEntry &entry = m_entries.at(item->data(Date, IndexRole).toInt());
    const QString text = entry.text();
    if (entry.id == m_shown && text == m_text->toPlainText()) return;  // somebody may be reading it
    m_shown = entry.id;
    m_text->setPlainText(text);
    const int line = entry.severity == LogEntry::Error ? CommandLog::errorLine(text) : -1;
    if (line < 0) return m_text->setExtraSelections({});
    QTextEdit::ExtraSelection mark;
    mark.cursor = QTextCursor(m_text->document()->findBlockByNumber(line));
    mark.format.setBackground(QColor(211, 47, 47, 90));
    mark.format.setProperty(QTextFormat::FullWidthSelection, true);
    m_text->setExtraSelections({mark});
    m_text->setTextCursor(mark.cursor);
    m_text->centerCursor();
}
