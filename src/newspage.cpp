#include "newspage.h"

#include <QFileInfo>
#include <QHeaderView>
#include <QJsonObject>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpression>
#include <QSplitter>
#include <QTextBrowser>
#include <QTreeWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

enum Column { Date, Title };
enum Role { IndexRole = Qt::UserRole, NameRole };

// Plain text with lines of a fixed width, in which addresses become links
static QString toHtml(const QString &text)
{
    static const QRegularExpression links(u"https?://[^\\s<>\"]*[^\\s<>\".,;:!?)\\]']"_s);
    QString html;
    qsizetype done = 0;
    for (auto it = links.globalMatch(text); it.hasNext();) {
        const QRegularExpressionMatch match = it.next();
        const QString link = match.captured().toHtmlEscaped();
        html += text.mid(done, match.capturedStart() - done).toHtmlEscaped();
        html += "<a href=\""_L1 + link + "\">"_L1 + link + "</a>"_L1;
        done = match.capturedEnd();
    }
    return html + text.mid(done).toHtmlEscaped();
}

NewsPage::NewsPage(QWidget *parent)
    : QWidget(parent), m_list(new QTreeWidget), m_text(new QTextBrowser), m_status(new QLabel),
      m_mark(new QPushButton(QIcon::fromTheme(u"mail-mark-read"_s), tr("&Mark as read"))),
      m_markAll(new QPushButton(tr("Mark &all as read")))
{
    m_list->setObjectName("newsList"_L1);
    m_list->setHeaderLabels({tr("Date"), tr("Title")});
    m_list->setRootIsDecorated(false);
    m_list->setAlternatingRowColors(true);
    m_list->setUniformRowHeights(true);
    m_list->setColumnWidth(Date, 100);
    m_text->setObjectName("newsText"_L1);
    m_text->setOpenExternalLinks(true);
    m_status->setObjectName("status"_L1);
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(true);
    m_mark->setObjectName("markNews"_L1);
    m_markAll->setObjectName("markAllNews"_L1);

    auto *splitter = new QSplitter;
    splitter->addWidget(m_list);
    splitter->addWidget(m_text);
    splitter->setStretchFactor(1, 1);
    splitter->setChildrenCollapsible(false);
    splitter->setSizes({380, 620});
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_status, 1);
    buttons->addWidget(m_mark);
    buttons->addWidget(m_markAll);
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(splitter, 1);
    layout->addLayout(buttons);

    connect(m_list, &QTreeWidget::itemSelectionChanged, this, &NewsPage::showSelected);
    connect(m_mark, &QPushButton::clicked, this,
            [this] { mark({m_list->selectedItems().value(0)->data(Date, NameRole).toString()}); });
    connect(m_markAll, &QPushButton::clicked, this, [this] { mark({}); });
    connect(&m_altpkg, &Altpkg::finished, this, &NewsPage::showNews);
    connect(&m_altpkg, &Altpkg::failed, this, [this](const QString &message) {
        showNews({});
        m_status->setText(message);
    });
    connect(&m_command, &RootCommand::finished, this, [this](bool success, const QString &reason) {
        updateButtons();
        m_failed = !success;
        if (success) {
            reload();
        } else {
            m_status->setText(tr("Not marked: %1").arg(reason));
        }
    });
    updateButtons();
}

void NewsPage::reload()
{
    if (m_news.isEmpty()) m_status->setText(tr("Loading…"));
    m_altpkg.query({u"news"_s});
}

void NewsPage::setBusy(bool busy)
{
    m_busy = busy;
    updateButtons();
}

int NewsPage::unreadCount() const
{
    int count = 0;
    for (const QJsonValue &item : m_news) count += item["unread"_L1].toBool();
    return count;
}

void NewsPage::showNews(const QJsonArray &news)
{
    if (news != m_news || news.isEmpty()) {
        const auto *old = m_list->selectedItems().value(0);
        const QString selected = old ? old->data(Date, NameRole).toString() : QString();
        const QJsonArray before = m_news;
        m_news = news;
        QTreeWidgetItem *current = nullptr, *unread = nullptr;
        // The text that somebody reads must not jump
        m_list->blockSignals(true);
        m_list->clear();
        for (qsizetype i = 0; i < news.size(); i++) {
            const QJsonValue entry = news.at(i);
            auto *item = new QTreeWidgetItem(m_list, {entry["date"_L1].toString(), entry["title"_L1].toString()});
            item->setData(Date, IndexRole, i);
            item->setData(Date, NameRole, entry["id"_L1].toString());
            item->setToolTip(Title, entry["title"_L1].toString().toHtmlEscaped());
            if (entry["unread"_L1].toBool()) {
                QFont font = m_list->font();
                font.setBold(true);
                item->setFont(Date, font);
                item->setFont(Title, font);
                if (!unread) unread = item;
            }
            if (item->data(Date, NameRole).toString() == selected) current = item;
        }
        const bool same = current != nullptr;
        if (!current) current = unread ? unread : m_list->topLevelItem(0);
        if (current) m_list->setCurrentItem(current);
        m_list->blockSignals(false);
        if (!same) showSelected();
        m_failed = false;
    }
    // The window also loads the news when it gets active again, for example after the
    // password dialog
    if (!m_failed && !m_command.isRunning()) {
        m_status->setText(news.isEmpty() ? tr("No news.") : tr("Unread: %1 of %2").arg(unreadCount()).arg(news.size()));
    }
    updateButtons();
    emit loaded(unreadCount());
}

void NewsPage::showSelected()
{
    updateButtons();
    const auto *item = m_list->selectedItems().value(0);
    if (!item) return m_text->clear();
    const QJsonValue news = m_news.at(item->data(Date, IndexRole).toInt());
    m_text->setHtml(u"<h3>%1</h3><p>%2</p><pre style=\"white-space: pre-wrap\">%3</pre>"_s.arg(
        news["title"_L1].toString().toHtmlEscaped(),
        QStringList{news["date"_L1].toString(), news["author"_L1].toString()}.join(u" · "_s).toHtmlEscaped(),
        toHtml(news["text"_L1].toString().trimmed())));
}

void NewsPage::updateButtons()
{
    const auto *item = m_list->selectedItems().value(0);
    const bool ready = !m_busy && !m_command.isRunning();
    m_mark->setEnabled(ready && item && m_news.at(item->data(Date, IndexRole).toInt())["unread"_L1].toBool());
    m_markAll->setEnabled(ready && unreadCount() > 0);
}

// Without names: all of them
void NewsPage::mark(const QStringList &names)
{
    const QStringList command = QStringList{u"news"_s, u"mark"_s} + names;
    // Members of the group portage need no password
    const bool allowed = QFileInfo(qEnvironmentVariable("ALTPKG_ROOT") + "/var/lib/gentoo/news"_L1).isWritable();
    if (!allowed && !RootCommand::isAvailable()) {
        emit commandRequested(command);
        return;
    }
    m_failed = false;
    m_command.run(command, allowed);
    m_status->setText(tr("Marking…"));
    updateButtons();
}
