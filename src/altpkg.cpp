#include "altpkg.h"

#include <QProcess>

using namespace Qt::StringLiterals;

// The ALTPKG variable selects another program, for example a fresh build
static QString program()
{
    return qEnvironmentVariable("ALTPKG", u"altpkg"_s);
}

Altpkg::~Altpkg()
{
    cancel();
}

void Altpkg::cancel()
{
    if (!m_process) return;
    m_process->disconnect(this);
    // Delete it only when it has ended, so that the window does not wait for it
    if (m_process->state() == QProcess::NotRunning) {
        m_process->deleteLater();
    } else {
        m_process->setParent(nullptr);
        connect(m_process, &QProcess::finished, m_process, &QObject::deleteLater);
        connect(m_process, &QProcess::errorOccurred, m_process, &QObject::deleteLater);
        m_process->kill();
    }
    m_process = nullptr;
}

void Altpkg::query(const QString &command, const QStringList &arguments)
{
    cancel();
    m_process = new QProcess(this);
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart) return;  // the others also emit finished
        cancel();
        emit failed(tr("Cannot run '%1'. Is altpkg installed?").arg(program()));
    });
    connect(m_process, &QProcess::finished, this, [this] {
        const QByteArray output = m_process->readAllStandardOutput();
        const QString errors = QString::fromLocal8Bit(m_process->readAllStandardError()).trimmed();
        cancel();
        handleResult(output, errors);
    });
    m_process->setStandardInputFile(QProcess::nullDevice());
    m_process->start(program(), QStringList{command, u"--json"_s} + arguments);
}

// An empty array comes with an exit code like an error, but it is only an
// error if altpkg or the package manager also said something
void Altpkg::handleResult(const QByteArray &output, const QString &errors)
{
    const auto packages = parsePackages(output);
    if (packages && (!packages->isEmpty() || errors.isEmpty())) {
        emit finished(*packages);
    } else if (errors.contains("Unknown option '--json'"_L1)) {
        emit failed(tr("This version of altpkg is too old: it does not support --json."));
    } else if (!errors.isEmpty()) {
        emit failed(errors);
    } else {
        emit failed(tr("Cannot read the output of altpkg."));
    }
}
