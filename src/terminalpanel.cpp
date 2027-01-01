#include "terminalpanel.h"

#include "altpkg.h"

#include <qtermwidget.h>

#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QShortcut>
#include <QToolButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

// The terminal does not tell the exit code, so the shell writes it to a file.
// The trap keeps the shell alive when Ctrl+C stops the command.
static constexpr auto Script = R"(trap : INT QUIT; "$0" "$@"; echo $? > "$ALTPKG_GUI_RESULT")"_L1;

TerminalPanel::TerminalPanel(QWidget *parent)
    : QWidget(parent), m_layout(new QVBoxLayout(this)), m_status(new QLabel), m_close(new QToolButton)
{
    m_status->setObjectName("terminalStatus"_L1);
    m_status->setTextFormat(Qt::PlainText);
    m_close->setObjectName("closeTerminal"_L1);
    m_close->setText(tr("Close"));
    m_close->setAutoRaise(true);
    connect(m_close, &QToolButton::clicked, this, &QWidget::hide);

    auto *header = new QHBoxLayout;
    header->addWidget(m_status, 1);
    header->addWidget(m_close);
    m_layout->addLayout(header);
    setMinimumHeight(160);
    hide();
}

TerminalPanel::~TerminalPanel()
{
    // It may still be running and must not report to a half destroyed panel
    if (m_terminal) m_terminal->disconnect(this);
    delete m_terminal;
}

void TerminalPanel::run(const QStringList &arguments)
{
    if (m_running) return;
    m_running = true;
    m_command = u"altpkg "_s + arguments.join(u' ');
    const QString result = m_directory.filePath(u"result"_s);
    QFile::remove(result);

    // A terminal runs only one program, so every command gets a new one
    delete m_terminal;
    m_terminal = new QTermWidget(0, this);
    m_terminal->setTerminalFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    if (QTermWidget::availableColorSchemes().contains("BreezeModified"_L1)) {
        m_terminal->setColorScheme(u"BreezeModified"_s);
    }
    m_terminal->setScrollBarPosition(QTermWidget::ScrollBarRight);
    m_terminal->setHistorySize(50000);
    m_terminal->setWorkingDirectory(QDir::currentPath());
    m_terminal->setEnvironment({u"TERM=xterm-256color"_s, u"ALTPKG_GUI_RESULT="_s + result});
    m_terminal->setShellProgram(u"/bin/sh"_s);
    m_terminal->setArgs(QStringList{u"-c"_s, Script, Altpkg::program()} + arguments);
    connect(m_terminal, &QTermWidget::finished, this, &TerminalPanel::commandFinished);

    const auto shortcut = [this](const QString &keys, void (QTermWidget::*action)()) {
        auto *object = new QShortcut(QKeySequence(keys), m_terminal);
        object->setContext(Qt::WidgetWithChildrenShortcut);
        connect(object, &QShortcut::activated, m_terminal, action);
    };
    shortcut(u"Ctrl+Shift+C"_s, &QTermWidget::copyClipboard);
    shortcut(u"Ctrl+Shift+V"_s, &QTermWidget::pasteClipboard);

    m_layout->addWidget(m_terminal, 1);
    m_status->setText(tr("Running: %1").arg(m_command));
    m_close->setEnabled(false);
    show();
    m_terminal->startShellProgram();
    m_terminal->setFocus();
    emit started();
}

void TerminalPanel::commandFinished()
{
    if (!m_running) return;
    m_running = false;
    m_close->setEnabled(true);

    QFile file(m_directory.filePath(u"result"_s));
    bool known = false;
    const int code = file.open(QIODevice::ReadOnly) ? file.readAll().trimmed().toInt(&known) : 0;
    if (!known) {
        m_status->setText(tr("Interrupted: %1").arg(m_command));
    } else if (code == 0) {
        m_status->setText(tr("Finished: %1").arg(m_command));
    } else {
        m_status->setText(tr("Failed or cancelled (exit code %1): %2").arg(QString::number(code), m_command));
    }
    emit finished(known && code == 0);
}
