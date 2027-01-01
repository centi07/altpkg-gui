#include "rootcommand.h"

#include "altpkg.h"

#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

#include <unistd.h>

using namespace Qt::StringLiterals;

static QString pkexec()
{
    return QStandardPaths::findExecutable(u"pkexec"_s);
}

RootCommand::~RootCommand()
{
    if (!m_process) return;
    // Let it finish: the password dialog may still be open
    m_process->disconnect(this);
    m_process->setParent(nullptr);
    connect(m_process, &QProcess::finished, m_process, &QObject::deleteLater);
}

bool RootCommand::isAvailable()
{
    return geteuid() == 0 || !pkexec().isEmpty();
}

void RootCommand::run(const QStringList &arguments, bool direct)
{
    if (m_process) return;
    // pkexec needs the whole path
    QString altpkg = Altpkg::program();
    altpkg = altpkg.contains(u'/') ? QFileInfo(altpkg).absoluteFilePath() : QStandardPaths::findExecutable(altpkg);

    m_output.clear();
    m_process = new QProcess(this);
    connect(m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        m_output = m_process->readAllStandardOutput();
        end(status == QProcess::NormalExit ? code : -1,
            QString::fromLocal8Bit(m_process->readAllStandardError()).trimmed());
    });
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) end(-1, m_process->errorString());
    });
    m_process->setStandardInputFile(QProcess::nullDevice());
    if (direct || geteuid() == 0) {
        m_process->start(altpkg, arguments);
    } else {
        m_process->start(pkexec(), QStringList{altpkg} + arguments);
    }
}

void RootCommand::end(int code, const QString &errors)
{
    m_process->deleteLater();
    m_process = nullptr;
    m_errors = code == 126 || code == 127 ? u"pkexec"_s : errors;
    // pkexec uses these two codes
    emit finished(code == 0, code == 0           ? QString()
                             : code == 126       ? tr("no password was given")
                             : code == 127       ? tr("no permission")
                             : errors.isEmpty()  ? tr("unknown error")
                                                 : errors);
}
