#include "logspage.h"

#include "commandlog.h"
#include "logview.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QShowEvent>
#include <QTabWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

static constexpr auto DateFormat = "yyyy-MM-dd HH:mm"_L1;

LogsPage::LogsPage(QWidget *parent)
    : QWidget(parent), m_tabs(new QTabWidget), m_commands(new LogView(true)), m_messages(new LogView(true)), m_builds(new LogView(false))
{
    m_commands->setObjectName("commandLogs"_L1);
    m_messages->setObjectName("messageLogs"_L1);
    m_builds->setObjectName("buildLogs"_L1);
    m_tabs->addTab(m_commands, tr("&Commands"));
    m_tabs->addTab(m_messages, tr("&Messages of packages"));
    m_tabs->addTab(m_builds, tr("&Failed builds"));
    m_tabs->setTabToolTip(0, tr("What the last commands printed in the terminal window"));
    m_tabs->setTabToolTip(1, tr("Warnings and hints that packages gave when they were installed"));
    m_tabs->setTabToolTip(2, tr("They stay until the build files are cleaned or the package is built again"));
    m_tabs->setDocumentMode(true);
    showPortage(false);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->addWidget(m_tabs);

    connect(m_tabs, &QTabWidget::currentChanged, this, &LogsPage::reload);
    connect(&m_altpkg, &Altpkg::finished, this, &LogsPage::showMessages);
    connect(&m_altpkg, &Altpkg::failed, this, [this](const QString &message) { m_messages->setEntries({}, message); });
    connect(&m_command, &RootCommand::finished, this, &LogsPage::buildsFinished);
}

void LogsPage::showPortage(bool visible)
{
    m_tabs->setTabVisible(1, visible);
    m_tabs->setTabVisible(2, visible);
}

void LogsPage::showEvent(QShowEvent *event)
{
    if (!event->spontaneous()) reload();
    QWidget::showEvent(event);
}

// Only what is visible: the builds may need the password
void LogsPage::reload()
{
    if (!isVisible() && m_tabs->currentWidget() != m_commands) return;
    if (m_tabs->currentWidget() == m_commands) return showCommands();
    if (m_tabs->currentWidget() == m_messages) {
        m_messages->setStatus(tr("Loading…"));
        return m_altpkg.query({u"logs"_s}, {u"--all"_s});
    }
    if (m_command.isRunning()) return;
    m_builds->setStatus(tr("Loading…"));
    m_asRoot = false;
    m_command.run({u"logs"_s, u"builds"_s, u"--json"_s}, true);
}

void LogsPage::showLastCommand()
{
    m_tabs->setCurrentWidget(m_commands);
    showCommands();
    m_commands->selectNewest();
}

void LogsPage::showCommands()
{
    QList<LogEntry> entries;
    for (const CommandLog::Entry &log : CommandLog::entries()) {
        const bool interrupted = log.code == CommandLog::Interrupted || log.code == 130;  // Ctrl+C, or an answer
        entries.append({log.path, log.time.toString(DateFormat), log.command,
                        log.code == 0 ? tr("finished") : interrupted ? tr("interrupted") : tr("failed (%1)").arg(log.code),
                        log.code == 0 ? LogEntry::Normal : interrupted ? LogEntry::Warning : LogEntry::Error,
                        [path = log.path] { return CommandLog::read(path); }});
    }
    m_commands->setEntries(entries, tr("No commands yet."));
}

void LogsPage::showMessages(const QJsonArray &packages)
{
    QList<LogEntry> entries;
    for (const QJsonValue &package : packages) {
        const QString name = package["name"_L1].toString() + u'-' + package["version"_L1].toString();
        LogEntry::Severity severity = LogEntry::Normal;
        QStringList texts;
        for (const QJsonValue &message : package["messages"_L1].toArray()) {
            const QString level = message["level"_L1].toString();
            if (level == "warning"_L1) severity = qMax(severity, LogEntry::Warning);
            if (level == "error"_L1) severity = LogEntry::Error;
            const QString title = level == "error"_L1     ? tr("Error")
                                  : level == "warning"_L1 ? tr("Warning")
                                  : level == "qa"_L1      ? tr("For developers")
                                                          : tr("Hint");
            texts.append(u"── %1 (%2) ──\n%3"_s.arg(title, message["phase"_L1].toString(),
                                                   CommandLog::plainText(message["text"_L1].toString())));
        }
        const QString time = package["time"_L1].toString(), text = texts.join("\n\n"_L1);
        entries.append({time + name + text.left(200), time, name,
                        severity == LogEntry::Error     ? tr("error")
                        : severity == LogEntry::Warning ? tr("warning")
                                                        : QString(),
                        severity, [text] { return text; }});
    }
    m_messages->setEntries(entries, tr("No messages."));
}

void LogsPage::buildsFinished(bool success, const QString &reason)
{
    const QJsonDocument document = QJsonDocument::fromJson(m_command.output());
    const QString errors = m_command.errors();
    if (!success && !(document.isArray() && errors.isEmpty())) {
        // Closed since then: do not ask for a password that nobody expects
        if (!m_asRoot && errors.contains("Only root may read"_L1) && RootCommand::isAvailable() && isVisible()) {
            m_asRoot = true;
            return m_command.run({u"logs"_s, u"builds"_s, u"--json"_s});
        }
        return m_builds->setEntries({}, tr("Cannot read the logs: %1").arg(reason));
    }
    QList<LogEntry> entries;
    for (const QJsonValue &build : document.array()) {
        const QString name = build["name"_L1].toString() + u'-' + build["version"_L1].toString();
        const bool failed = build["failed"_L1].toBool();
        const QString text = CommandLog::plainText(build["log"_L1].toString());
        const qint64 time = build["time"_L1].toInteger();
        entries.append({name + QString::number(time), QDateTime::fromSecsSinceEpoch(time).toString(DateFormat), name,
                        failed ? tr("failed") : tr("not finished"), failed ? LogEntry::Error : LogEntry::Warning,
                        [text] { return text; }});
    }
    m_builds->setEntries(entries, tr("No failed builds."));
}
