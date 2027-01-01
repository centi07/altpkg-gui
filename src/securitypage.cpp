#include "securitypage.h"

#include "checkdelegate.h"
#include "emptystate.h"
#include "splitter.h"

#include <QHBoxLayout>
#include <QJsonObject>
#include <QLabel>
#include <QPushButton>
#include <QSet>
#include <QTextBrowser>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::StringLiterals;

enum Column { Severity, Title };
enum Role { IndexRole = Qt::UserRole, IdRole };

static int rank(const QString &severity)
{
    return severity == "high"_L1 ? 3 : severity == "normal"_L1 || severity == "medium"_L1 ? 2 : severity.isEmpty() ? 0 : 1;
}

static QString severityText(const QString &severity)
{
    switch (rank(severity)) {
    case 3: return SecurityPage::tr("high");
    case 2: return SecurityPage::tr("normal");
    case 1: return SecurityPage::tr("low");
    default: return SecurityPage::tr("unknown");
    }
}

SecurityPage::SecurityPage(QWidget *parent)
    : QWidget(parent), m_list(new QTreeWidget), m_text(new QTextBrowser), m_status(new QLabel), m_empty(new EmptyState(u"security-high"_s)),
      m_update(new QPushButton(QIcon::fromTheme(u"system-software-update"_s), tr("&Install fixed versions…")))
{
    m_list->setObjectName("advisories"_L1);
    m_list->setHeaderLabels({tr("Severity"), tr("Problem")});
    CheckDelegate::setUpList(m_list, Title);
    m_text->setObjectName("advisoryText"_L1);
    m_text->setOpenExternalLinks(true);
    m_status->setObjectName("status"_L1);
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(true);
    m_update->setObjectName("installFixes"_L1);
    m_update->setToolTip(tr("Installs the newest versions of all packages listed here that have a fix"));
    auto *note = new QLabel(tr("From the security advisories (GLSA) of Gentoo that you have since the last synchronization. Gentoo "
                               "does not write one for every problem, and not for packages from overlays."));
    note->setWordWrap(true);
    note->setForegroundRole(QPalette::PlaceholderText);
    m_update->setDefault(true);

    auto *splitter = m_splitter = new Splitter;
    splitter->addWidget(m_list);
    splitter->addWidget(m_text);
    splitter->setStretchFactor(1, 1);
    splitter->setChildrenCollapsible(false);
    splitter->setSizes({400, 500});
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_status, 1);
    buttons->addWidget(m_update);
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(note);
    layout->addWidget(splitter, 1);
    layout->addWidget(m_empty, 1);
    layout->addLayout(buttons);

    connect(m_list, &QTreeWidget::itemSelectionChanged, this, &SecurityPage::showSelected);
    connect(m_update, &QPushButton::clicked, this, [this] {
        // --oneshot: a dependency stays one
        emit commandRequested(QStringList{u"install"_s, u"--oneshot"_s} + fixes());
    });
    connect(&m_altpkg, &Altpkg::finished, this, &SecurityPage::showAdvisories);
    connect(&m_altpkg, &Altpkg::failed, this, [this](const QString &message) {
        showAdvisories({});
        setStatus(message);
    });
    setBusy(false);
}

void SecurityPage::reload()
{
    setStatus(tr("Checking the installed packages…"));
    m_altpkg.query({u"security"_s});
}

// Below the list, or in the middle if there is nothing to show
void SecurityPage::setStatus(const QString &text)
{
    const bool isEmpty = m_list->topLevelItemCount() == 0;
    m_status->setText(text);
    m_empty->setText(text);
    m_empty->setVisible(isEmpty);
    m_splitter->setVisible(!isEmpty);
    m_update->setVisible(!isEmpty);
    m_status->setVisible(!isEmpty);
}

void SecurityPage::cancel()
{
    m_altpkg.cancel();
}

void SecurityPage::setBusy(bool busy)
{
    m_busy = busy;
    m_update->setEnabled(!m_busy && !fixes().isEmpty());
}

// The exact versions: an update of the name alone would leave old slots as they are
QStringList SecurityPage::fixes() const
{
    QStringList result;
    for (const QJsonValue &advisory : m_advisories) {
        for (const QJsonValue &package : advisory["packages"_L1].toArray()) {
            const QString fixed = package["fixed"_L1].toString();
            if (!fixed.isEmpty()) result.append(u'=' + package["name"_L1].toString() + u'-' + fixed);
        }
    }
    result.removeDuplicates();
    return result;
}

void SecurityPage::showAdvisories(const QJsonArray &advisories)
{
    const auto *old = m_list->selectedItems().value(0);
    const QString selected = old ? old->data(Severity, IdRole).toString() : QString();
    m_advisories = advisories;
    QList<int> order;
    QSet<QString> packages;
    for (int i = 0; i < advisories.size(); i++) {
        order.append(i);
        for (const QJsonValue &package : advisories.at(i)["packages"_L1].toArray()) packages.insert(package["name"_L1].toString());
    }
    // The worst first, then the newest
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        const QJsonValue left = advisories.at(a), right = advisories.at(b);
        const int first = rank(left["severity"_L1].toString()), second = rank(right["severity"_L1].toString());
        return first != second ? first > second : left["id"_L1].toString() > right["id"_L1].toString();
    });
    m_list->blockSignals(true);
    m_list->clear();
    for (const int i : std::as_const(order)) {
        const QJsonValue advisory = advisories.at(i);
        const QString id = advisory["id"_L1].toString(), title = advisory["title"_L1].toString(id);
        auto *item = new QTreeWidgetItem(m_list, {severityText(advisory["severity"_L1].toString()), title});
        item->setData(Severity, IndexRole, i);
        item->setData(Severity, IdRole, id);
        item->setToolTip(Title, title.toHtmlEscaped());
        QStringList about{item->text(Severity)};
        for (const QJsonValue &package : advisory["packages"_L1].toArray()) about.append(package["name"_L1].toString());
        about.removeDuplicates();
        item->setData(Title, CheckDelegate::DescriptionRole, about.join(u" · "_s));
        item->setIcon(Title, QIcon::fromTheme(rank(advisory["severity"_L1].toString()) == 3 ? u"dialog-error"_s : u"dialog-warning"_s));
        if (id == selected) m_list->setCurrentItem(item);
    }
    if (m_list->selectedItems().isEmpty() && m_list->topLevelItemCount() > 0) m_list->setCurrentItem(m_list->topLevelItem(0));
    m_list->blockSignals(false);
    showSelected();
    setBusy(m_busy);
    setStatus(packages.isEmpty() ? tr("No advisory is about the versions you have installed.")
                                         : tr("Affected packages: %1").arg(packages.size()));
    emit loaded(int(packages.size()));
}

void SecurityPage::showSelected()
{
    const auto *item = m_list->selectedItems().value(0);
    if (!item) return m_text->clear();
    const QJsonValue advisory = m_advisories.at(item->data(Severity, IndexRole).toInt());
    const QString id = advisory["id"_L1].toString();
    QString html = u"<h3>%1</h3><p>%2</p><ul>"_s.arg(
        item->text(Title).toHtmlEscaped(),
        QStringList{"GLSA "_L1 + id, advisory["date"_L1].toString(), tr("Severity: %1").arg(item->text(Severity))}.join(u" · "_s).toHtmlEscaped());
    for (const QJsonValue &package : advisory["packages"_L1].toArray()) {
        const QString name = package["name"_L1].toString() + u' ' + package["version"_L1].toString();
        const QString fixed = package["fixed"_L1].toString();
        const QString line = fixed.isEmpty() ? tr("%1: no version with a fix can be installed. Consider removing it.").arg(name)
                                             : tr("%1: fixed in %2").arg(name, fixed);
        html += "<li>"_L1 + line.toHtmlEscaped() + "</li>"_L1;
    }
    html += "</ul>"_L1;
    const auto add = [&](const QString &title, const QString &text) {
        if (!text.isEmpty()) html += "<h4>"_L1 + title.toHtmlEscaped() + "</h4><p>"_L1 + text.toHtmlEscaped() + "</p>"_L1;
    };
    add(tr("What it is"), advisory["synopsis"_L1].toString());
    add(tr("What can happen"), advisory["impact"_L1].toString());
    add(tr("Without an update"), advisory["workaround"_L1].toString());
    const QString link = ("https://security.gentoo.org/glsa/"_L1 + id).toHtmlEscaped();
    m_text->setHtml(html + "<p><a href=\""_L1 + link + "\">"_L1 + link + "</a></p>"_L1);
}
