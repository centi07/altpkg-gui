#include "instance.h"

#include <QLocalSocket>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

// Only the user can write there
static QString socketPath()
{
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    return directory.isEmpty() ? QString() : directory + "/altpkg-gui"_L1;
}

bool Instance::callOther(bool show)
{
    if (socketPath().isEmpty()) return false;
    QLocalSocket socket;
    socket.connectToServer(socketPath());
    if (!socket.waitForConnected(1000)) return false;
    // On Wayland only the program that was started may open a window, and passes this on
    socket.write(show ? "show " + qgetenv("XDG_ACTIVATION_TOKEN") + '\n' : "\n"_ba);
    socket.waitForBytesWritten(1000);
    return true;
}

void Instance::setListening(bool listening)
{
    if (!listening) return m_server.close();
    if (m_server.isListening() || socketPath().isEmpty()) return;
    m_server.disconnect(this);
    connect(&m_server, &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket *socket = m_server.nextPendingConnection()) {
            connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
            const auto read = [this, socket] {
                if (!socket->canReadLine()) return;
                const QByteArray line = socket->readLine(1024).trimmed();
                socket->disconnectFromServer();
                if (!line.startsWith("show")) return;
                const QByteArray token = line.mid(5);
                if (!token.isEmpty()) qputenv("XDG_ACTIVATION_TOKEN", token);
                emit showRequested();
            };
            connect(socket, &QLocalSocket::readyRead, this, read);
            read();
        }
    });
    if (m_server.listen(socketPath())) return;
    // A file that is left after a crash. Nobody listens there, or this is the second one.
    if (callOther(false)) return;
    QLocalServer::removeServer(socketPath());
    m_server.listen(socketPath());
}
