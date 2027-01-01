#pragma once

#include <QJsonArray>
#include <QObject>
#include <QStringList>

class QProcess;

// Runs altpkg queries in the background, one at a time: a new query replaces
// the one that is still running.
class Altpkg : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;
    ~Altpkg() override;

    // The ALTPKG variable selects another program, for example a fresh build
    static QString program();

    void query(const QStringList &command, const QStringList &arguments = {});
    void cancel();

signals:
    void finished(const QJsonArray &result);
    void failed(const QString &message);

private:
    void handleResult(const QByteArray &output, const QString &errors);

    QProcess *m_process = nullptr;
};
