#pragma once

#include <QLocalServer>
#include <QObject>

// Keeps one resident Flash Print per user. Later launches
// (e.g. `flashprint --capture` from a keyboard shortcut) just forward
// a message to it, so the overlay opens instantly.
class SingleInstance : public QObject
{
    Q_OBJECT
public:
    explicit SingleInstance(QObject *parent = nullptr);

    static QString serverName();
    static bool sendToRunning(const QByteArray &message);
    bool listen();
    void close() { m_server.close(); }

signals:
    void messageReceived(const QString &message);

private:
    QLocalServer m_server;
};
