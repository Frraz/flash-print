#include "app/AppScope.h"

#if defined(__linux__) && defined(FP_HAVE_DBUS)
#define FP_APP_SCOPE 1
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusVariant>
#include <QElapsedTimer>
#include <QFile>
#include <QList>
#include <QThread>
#include <unistd.h>
#endif

#ifdef FP_APP_SCOPE
namespace fp {
namespace {

const QString kAppId = QStringLiteral("io.github.flashprint.FlashPrint");

// systemd's (sv) and (sa(sv)) D-Bus structs.
struct UnitProperty
{
    QString name;
    QDBusVariant value;
};
struct AuxUnit
{
    QString name;
    QList<UnitProperty> properties;
};

QDBusArgument &operator<<(QDBusArgument &arg, const UnitProperty &p)
{
    arg.beginStructure();
    arg << p.name << p.value;
    arg.endStructure();
    return arg;
}
const QDBusArgument &operator>>(const QDBusArgument &arg, UnitProperty &p)
{
    arg.beginStructure();
    arg >> p.name >> p.value;
    arg.endStructure();
    return arg;
}
QDBusArgument &operator<<(QDBusArgument &arg, const AuxUnit &a)
{
    arg.beginStructure();
    arg << a.name << a.properties;
    arg.endStructure();
    return arg;
}
const QDBusArgument &operator>>(const QDBusArgument &arg, AuxUnit &a)
{
    arg.beginStructure();
    arg >> a.name >> a.properties;
    arg.endStructure();
    return arg;
}

bool inOwnScope()
{
    QFile cgroup(QStringLiteral("/proc/self/cgroup"));
    if (!cgroup.open(QIODevice::ReadOnly))
        return true; // can't tell: leave things alone
    return QString::fromUtf8(cgroup.readAll()).contains(kAppId);
}

} // namespace
} // namespace fp

Q_DECLARE_METATYPE(fp::UnitProperty)
Q_DECLARE_METATYPE(fp::AuxUnit)

namespace fp {

void ensureOwnAppScope()
{
    if (inOwnScope())
        return;
    qDBusRegisterMetaType<UnitProperty>();
    qDBusRegisterMetaType<QList<UnitProperty>>();
    qDBusRegisterMetaType<AuxUnit>();
    qDBusRegisterMetaType<QList<AuxUnit>>();

    // A private connection: the portal must first see us *after* the move.
    const QString connName = QStringLiteral("flashprint-scope");
    {
        QDBusConnection bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, connName);
        if (bus.isConnected()) {
            const QString unit = QStringLiteral("app-%1-%2.scope").arg(kAppId).arg(::getpid());
            QDBusMessage msg = QDBusMessage::createMethodCall(
                QStringLiteral("org.freedesktop.systemd1"), QStringLiteral("/org/freedesktop/systemd1"),
                QStringLiteral("org.freedesktop.systemd1.Manager"), QStringLiteral("StartTransientUnit"));
            const QList<UnitProperty> props = {
                {QStringLiteral("PIDs"), QDBusVariant(QVariant::fromValue(QList<uint>{uint(::getpid())}))},
                {QStringLiteral("CollectMode"), QDBusVariant(QStringLiteral("inactive-or-failed"))},
            };
            msg << unit << QStringLiteral("fail") << QVariant::fromValue(props)
                << QVariant::fromValue(QList<AuxUnit>());
            const QDBusMessage reply = bus.call(msg, QDBus::Block, 2000);
            if (reply.type() == QDBusMessage::ReplyMessage) {
                // The move happens when systemd runs the job: wait for it briefly.
                QElapsedTimer t;
                t.start();
                while (!inOwnScope() && t.elapsed() < 500)
                    QThread::msleep(10);
            }
        }
    }
    QDBusConnection::disconnectFromBus(connName);
}

} // namespace fp
#else
// Other platforms identify apps differently: nothing to do.
namespace fp {
void ensureOwnAppScope() {}
} // namespace fp
#endif
