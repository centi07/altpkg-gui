#include "altpkg.h"

#include <QRegularExpression>
#include <QJsonDocument>
#include <QProcess>

using namespace Qt::StringLiterals;

QString Altpkg::program()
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

QString Altpkg::flagConflict(const QString &errors)
{
    static const QRegularExpression line(u"^Error: (\\S+) needs '([^']+)', but (.+) says the opposite"_s, QRegularExpression::MultilineOption);
    QStringList found;
    for (auto it = line.globalMatch(errors); it.hasNext();) {
        const QRegularExpressionMatch match = it.next();
        found.append(tr("%1\n%2 needs: %3").arg(match.captured(3), match.captured(1), match.captured(2)));
    }
    found.removeDuplicates();
    if (found.isEmpty()) return {};
    return tr("Another file says the opposite:\n\n%1\n\nPortage reads it after the file of altpkg, so these flags would do "
              "nothing. Change or remove them there first. Nothing was changed.")
        .arg(found.join("\n\n"_L1));
}

void Altpkg::query(const QStringList &command, const QStringList &arguments)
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
    m_process->start(program(), command + QStringList{u"--json"_s} + arguments);
}

// An empty array comes with an exit code like an error, but it is only an
// error if altpkg or the package manager also said something
void Altpkg::handleResult(const QByteArray &output, const QString &errors)
{
    const QJsonDocument document = QJsonDocument::fromJson(output);
    if (document.isArray() && (!document.array().isEmpty() || errors.isEmpty())) {
        emit finished(document.array());
    } else if (errors.contains("Unknown option '--"_L1)) {
        emit failed(tr("This version of altpkg is too old. Please update it."));
    } else if (!errors.isEmpty()) {
        emit failed(errors);
    } else {
        emit failed(tr("Cannot read the output of altpkg."));
    }
}
