#pragma once

#include <QLocalServer>

// Lets a second start of the program show the window of the first one, which may only be an
// icon in the tray
class Instance : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    // Returns false if no other one listens. Without show it only finds out.
    static bool callOther(bool show);
    void setListening(bool listening);

signals:
    void showRequested();

private:
    QLocalServer m_server;
};
