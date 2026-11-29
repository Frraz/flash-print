#include "capture/ScreenCapture.h"

#include <QFile>
#include <QGuiApplication>
#include <QPainter>
#include <QPixmap>
#include <QScreen>
#include <QUrl>

#ifdef Q_OS_MACOS
#include <CoreGraphics/CoreGraphics.h>
#endif

#ifdef FP_HAVE_DBUS
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#endif

namespace {
const QString kPortalService = QStringLiteral("org.freedesktop.portal.Desktop");
const QString kPortalPath = QStringLiteral("/org/freedesktop/portal/desktop");
const QString kRequestIface = QStringLiteral("org.freedesktop.portal.Request");
} // namespace

ScreenCapture::ScreenCapture(QObject *parent)
    : QObject(parent)
{
}

bool ScreenCapture::usePortal()
{
#ifdef FP_HAVE_DBUS
    // Check the session, not Qt's platform: under XWayland, X11 grabbing returns black.
    return QGuiApplication::platformName().startsWith(QLatin1String("wayland"))
           || qEnvironmentVariable("XDG_SESSION_TYPE") == QLatin1String("wayland")
           || !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY");
#else
    return false;
#endif
}

#ifdef FP_HAVE_DBUS
namespace {
const QString kStoreService = QStringLiteral("org.freedesktop.impl.portal.PermissionStore");
const QString kStorePath = QStringLiteral("/org/freedesktop/impl/portal/PermissionStore");

// Flash Print's entry in the portal's "screenshot" permission table.
QStringList storedScreenshotPermission(bool *ok)
{
    QDBusMessage msg = QDBusMessage::createMethodCall(kStoreService, kStorePath, kStoreService, QStringLiteral("Lookup"));
    msg << QStringLiteral("screenshot") << QStringLiteral("screenshot");
    const QDBusMessage reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 1500);
    *ok = reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().isEmpty();
    if (!*ok)
        return {}; // no table yet: nothing has been decided
    QMap<QString, QStringList> table;
    reply.arguments().constFirst().value<QDBusArgument>() >> table;
    return table.value(QGuiApplication::desktopFileName());
}
} // namespace
#endif

bool ScreenCapture::hasPermission()
{
#ifdef FP_HAVE_DBUS
    if (!usePortal())
        return true;
    bool ok = false;
    return storedScreenshotPermission(&ok).contains(QStringLiteral("yes"));
#else
    return true;
#endif
}

bool ScreenCapture::resetPermission()
{
#ifdef FP_HAVE_DBUS
    if (!usePortal())
        return false;
    bool ok = false;
    if (!storedScreenshotPermission(&ok).contains(QStringLiteral("no")))
        return false;
    QDBusMessage msg = QDBusMessage::createMethodCall(kStoreService, kStorePath, kStoreService,
                                                      QStringLiteral("DeletePermission"));
    msg << QStringLiteral("screenshot") << QStringLiteral("screenshot") << QGuiApplication::desktopFileName();
    const QDBusMessage reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 1500);
    return reply.type() == QDBusMessage::ReplyMessage;
#else
    return false;
#endif
}

void ScreenCapture::grab(bool interactive)
{
    if (m_inProgress)
        return;
    m_inProgress = true;
    if (usePortal()) {
        grabWithPortal(interactive);
        return;
    }
    const QImage img = grabWithQt();
#ifdef Q_OS_MACOS
    finish(img, img.isNull() ? tr("Allow Flash Print under System Settings → Privacy & Security → Screen Recording, then try again.") : QString());
#else
    finish(img, img.isNull() ? tr("Could not grab the screen.") : QString());
#endif
}

QImage ScreenCapture::grabWithQt()
{
#ifdef Q_OS_MACOS
    // macOS only shows other apps' windows once Screen Recording is allowed.
    if (!CGPreflightScreenCaptureAccess()) {
        CGRequestScreenCaptureAccess();
        return {};
    }
#endif
    const QList<QScreen *> screens = QGuiApplication::screens();
    if (screens.isEmpty())
        return {};
    if (screens.size() == 1) {
        QImage img = screens.first()->grabWindow(0).toImage();
        img.setDevicePixelRatio(1.0);
        return img;
    }
    QRect virt;
    qreal dpr = 1.0;
    for (QScreen *s : screens) {
        virt |= s->geometry();
        dpr = qMax(dpr, s->devicePixelRatio());
    }
    QImage out((QSizeF(virt.size()) * dpr).toSize(), QImage::Format_RGB32);
    out.fill(Qt::black);
    QPainter p(&out);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    for (QScreen *s : screens) {
        QPixmap pm = s->grabWindow(0);
        pm.setDevicePixelRatio(1.0);
        const QRect g = s->geometry();
        const QRectF target(QPointF(g.topLeft() - virt.topLeft()) * dpr, QSizeF(g.size()) * dpr);
        p.drawPixmap(target, pm, QRectF(pm.rect()));
    }
    return out;
}

void ScreenCapture::grabWithPortal(bool interactive)
{
#ifdef FP_HAVE_DBUS
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        finish({}, tr("No D-Bus session bus available."));
        return;
    }
    const QString token = QStringLiteral("flashprint%1").arg(++m_tokenCounter);
    QString sender = bus.baseService();
    sender.remove(0, 1);
    sender.replace(QLatin1Char('.'), QLatin1Char('_'));
    // Subscribe before calling, to never miss a fast Response.
    connectRequest(QStringLiteral("/org/freedesktop/portal/desktop/request/%1/%2").arg(sender, token));

    QDBusMessage msg = QDBusMessage::createMethodCall(kPortalService, kPortalPath,
                                                      QStringLiteral("org.freedesktop.portal.Screenshot"),
                                                      QStringLiteral("Screenshot"));
    msg << QString() << QVariantMap{{QStringLiteral("handle_token"), token},
                                    {QStringLiteral("interactive"), interactive},
                                    {QStringLiteral("modal"), false}};

    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(msg), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        QDBusPendingReply<QDBusObjectPath> reply = *w;
        w->deleteLater();
        if (reply.isError()) {
            disconnectRequest();
            finish({}, reply.error().message());
            return;
        }
        const QString path = reply.value().path();
        if (path != m_requestPath) { // very old portals pick their own path
            disconnectRequest();
            connectRequest(path);
        }
    });
#endif
}

void ScreenCapture::connectRequest(const QString &path)
{
#ifdef FP_HAVE_DBUS
    m_requestPath = path;
    QDBusConnection::sessionBus().connect(kPortalService, path, kRequestIface, QStringLiteral("Response"), this,
                                          SLOT(onPortalResponse(uint, QVariantMap)));
#else
    Q_UNUSED(path)
#endif
}

void ScreenCapture::disconnectRequest()
{
#ifdef FP_HAVE_DBUS
    if (m_requestPath.isEmpty())
        return;
    QDBusConnection::sessionBus().disconnect(kPortalService, m_requestPath, kRequestIface,
                                             QStringLiteral("Response"), this,
                                             SLOT(onPortalResponse(uint, QVariantMap)));
    m_requestPath.clear();
#endif
}

void ScreenCapture::onPortalResponse(uint response, const QVariantMap &results)
{
    disconnectRequest();
    if (response == 2) {
        m_inProgress = false;
        emit permissionDenied();
        return;
    }
    if (response != 0) {
        finish({}, tr("Capture cancelled."), true);
        return;
    }
    const QString file = QUrl(results.value(QStringLiteral("uri")).toString()).toLocalFile();
    QImage img(file);
    // The portal writes a temporary file for us; don't leave it behind.
    if (!file.isEmpty())
        QFile::remove(file);
    img.setDevicePixelRatio(1.0);
    finish(img, img.isNull() ? tr("Could not read the screenshot returned by the system.") : QString());
}

void ScreenCapture::finish(const QImage &image, const QString &error, bool cancelled)
{
    m_inProgress = false;
    if (image.isNull())
        emit failed(error, cancelled);
    else
        emit captured(image);
}
