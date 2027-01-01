#include "terminalwindow.h"

#include "altpkg.h"
#include "settings.h"

#include <qtermwidget.h>

#include <QCloseEvent>
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QShortcut>
#include <QTimer>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

// The terminal does not tell the exit code, so the shell writes it to a file.
// The trap keeps the shell alive when Ctrl+C stops the command.
static constexpr auto Script = R"(trap : INT QUIT; %1; echo $? > "$ALTPKG_GUI_RESULT")"_L1;

TerminalWindow::TerminalWindow(QWidget *parent)
    : QWidget(parent, Qt::Window), m_layout(new QVBoxLayout(this)), m_status(new QLabel), m_close(new QPushButton(tr("&Close")))
{
    m_status->setObjectName("terminalStatus"_L1);
    m_status->setTextFormat(Qt::PlainText);
    m_close->setObjectName("closeTerminal"_L1);
    connect(m_close, &QPushButton::clicked, this, &QWidget::close);

    auto *footer = new QHBoxLayout;
    footer->addWidget(m_status, 1);
    footer->addWidget(m_close);
    m_layout->addLayout(footer);
    setWindowTitle(tr("Terminal"));
    resize(900, 520);
}

TerminalWindow::~TerminalWindow()
{
    // It may still be running and must not report to a half destroyed window
    if (m_terminal) m_terminal->disconnect(this);
    delete m_terminal;
}

void TerminalWindow::runAll(const QList<QStringList> &commands)
{
    if (m_running || commands.isEmpty()) return;
    m_running = true;
    // The script only has the numbers of the arguments, so that none needs quotes
    QStringList calls, shown, arguments;
    for (const QStringList &command : commands) {
        QString call = u"\"$0\""_s;
        for (const QString &argument : command) {
            arguments.append(argument);
            call += u" \"${%1}\""_s.arg(arguments.size());
        }
        calls.append(call);
        QStringList words = command.mid(0, command.indexOf("--"_L1));
        words.removeAll("--yes"_L1);
        shown.append(u"altpkg "_s + words.join(u' '));
    }
    m_command = shown.join(", "_L1);
    m_line.clear();
    const QString result = m_directory.filePath(u"result"_s);
    QFile::remove(result);

    // A terminal runs only one program, so every command gets a new one
    delete m_terminal;
    m_terminal = new QTermWidget(0, this);
    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    const int size = Settings::value(u"gui.terminal_font_size"_s).toInt();
    if (size > 0) font.setPointSize(qMax(size, 6));
    m_terminal->setTerminalFont(font);
    if (QTermWidget::availableColorSchemes().contains("BreezeModified"_L1)) {
        m_terminal->setColorScheme(u"BreezeModified"_s);
    }
    m_terminal->setScrollBarPosition(QTermWidget::ScrollBarRight);
    m_terminal->setHistorySize(50000);
    m_terminal->setWorkingDirectory(QDir::currentPath());
    m_terminal->setEnvironment({u"TERM=xterm-256color"_s, u"ALTPKG_GUI_RESULT="_s + result});
    m_terminal->setShellProgram(u"/bin/sh"_s);
    m_terminal->setArgs(QStringList{u"-c"_s, QString(Script).arg(calls.join(" && "_L1)), Altpkg::program()} + arguments);
    connect(m_terminal, &QTermWidget::finished, this, &TerminalWindow::commandFinished);
    connect(m_terminal, &QTermWidget::receivedData, this, &TerminalWindow::readOutput);

    const auto shortcut = [this](const QString &keys, void (QTermWidget::*action)()) {
        auto *object = new QShortcut(QKeySequence(keys), m_terminal);
        object->setContext(Qt::WidgetWithChildrenShortcut);
        connect(object, &QShortcut::activated, m_terminal, action);
    };
    shortcut(u"Ctrl+Shift+C"_s, &QTermWidget::copyClipboard);
    shortcut(u"Ctrl+Shift+V"_s, &QTermWidget::pasteClipboard);

    m_layout->insertWidget(0, m_terminal, 1);
    m_status->setText(tr("Running: %1").arg(m_command));
    m_close->setEnabled(false);
    show();
    raise();
    activateWindow();
    m_terminal->startShellProgram();
    m_terminal->setFocus();
    emit started();
}

void TerminalWindow::readOutput(const QString &text)
{
    // Colors, movements of the cursor and titles of the window
    static const QRegularExpression escapes(u"\\x1b(?:\\[[0-9;?]*[A-Za-z]|\\][^\\x07]*\\x07|[()].)|\\x0f"_s);
    // ">>> Emerging binary (1 of 3) category/name-1.2::gentoo"
    static const QRegularExpression step(
        u">>> (Emerging|Emerging binary|Installing|Unmerging) \\((\\d+) of (\\d+)\\) ([^\\s:]+/[^\\s:]+?)(?:\\.\\.\\.|::|\\s|$)"_s);
    static const QRegularExpression ends(u"[\\r\\n]"_s);
    if (!m_running) return;
    QStringList lines = (m_line + text).split(ends);
    m_line = lines.takeLast().right(4096);
    for (QString &line : lines) {
        const QRegularExpressionMatch match = step.match(line.remove(escapes));
        if (!match.hasMatch()) continue;
        m_status->setText((match.captured(1) == "Unmerging"_L1 ? tr("Removing %1 of %2: %3") : tr("Installing %1 of %2: %3"))
                              .arg(match.captured(2), match.captured(3), match.captured(4)));
    }
}

void TerminalWindow::commandFinished()
{
    if (!m_running) return;
    m_running = false;
    m_close->setEnabled(true);
    // QTermWidget hides its display at the end, but the output has to stay readable
    QTimer::singleShot(0, m_terminal, [terminal = m_terminal] {
        if (QWidget *display = terminal->focusProxy()) display->show();
    });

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
    if (known && code == 0 && Settings::isOn(u"gui.close_terminal"_s, false)) close();
}

void TerminalWindow::closeEvent(QCloseEvent *event)
{
    if (!m_running) return event->accept();
    event->ignore();
    QMessageBox box(QMessageBox::Warning, tr("Operation in progress"), tr("The package manager is still running."),
                    QMessageBox::NoButton, this);
    const auto *interrupt = box.addButton(tr("Interrupt"), QMessageBox::DestructiveRole);
    auto *stay = box.addButton(tr("Keep running"), QMessageBox::RejectRole);
    box.setDefaultButton(stay);
    box.setEscapeButton(stay);
    box.exec();
    // Like Ctrl+C, so that the package manager can clean up. The window stays to
    // show how it ended.
    if (box.clickedButton() == interrupt && m_running) m_terminal->sendText(u"\x03"_s);
}
