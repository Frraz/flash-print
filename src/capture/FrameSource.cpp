#include "capture/FrameSource.h"

#include <QGuiApplication>
#include <QPixmap>
#include <QScreen>
#include <QTimer>

#include "capture/ScreenCapture.h"
#ifdef FP_HAVE_PIPEWIRE
#include "capture/PipeWireFrameSource.h"
#endif

FrameSource *FrameSource::create(QObject *parent)
{
    if (ScreenCapture::usePortal()) {
#ifdef FP_HAVE_PIPEWIRE
        if (PipeWireFrameSource::available())
            return new PipeWireFrameSource(parent);
#endif
        return new PortalShotFrameSource(parent);
    }
    return new GrabFrameSource(parent);
}

// --- GrabFrameSource ---------------------------------------------------------

GrabFrameSource::GrabFrameSource(QObject *parent)
    : FrameSource(parent)
    , m_timer(new QTimer(this))
{
    m_timer->setInterval(70);
    connect(m_timer, &QTimer::timeout, this, &GrabFrameSource::grabOnce);
}

void GrabFrameSource::start(const QRect &region, QScreen *screen)
{
    m_region = region;
    m_screen = screen;
    if (!m_screen) {
        emit failed(tr("Could not grab the screen."), false);
        return;
    }
    emit started();
    m_timer->start();
    grabOnce();
}

void GrabFrameSource::stop()
{
    m_timer->stop();
}

void GrabFrameSource::grabOnce()
{
    if (!m_screen)
        return;
    const QRect local = m_region.translated(-m_screen->geometry().topLeft());
    QImage img = m_screen->grabWindow(0, local.x(), local.y(), local.width(), local.height()).toImage();
    if (img.isNull())
        return;
    img.setDevicePixelRatio(1.0);
    emit frameReady(img);
}

// --- PortalShotFrameSource ---------------------------------------------------

PortalShotFrameSource::PortalShotFrameSource(QObject *parent)
    : FrameSource(parent)
    , m_capture(new ScreenCapture(this))
{
    connect(m_capture, &ScreenCapture::captured, this, [this](const QImage &image) {
        if (!m_running)
            return;
        if (m_first) {
            m_first = false;
            emit started();
        }
        // The portal returns the whole desktop; cut out our region.
        QRect virt;
        for (QScreen *s : QGuiApplication::screens())
            virt |= s->geometry();
        const qreal scale = image.width() / qreal(qMax(1, virt.width()));
        const QRect r = m_region.translated(-virt.topLeft());
        const QRect src(qRound(r.x() * scale), qRound(r.y() * scale), qRound(r.width() * scale),
                        qRound(r.height() * scale));
        emit frameReady(image.copy(src.intersected(image.rect())));
        QTimer::singleShot(30, this, [this] {
            if (m_running)
                m_capture->grab(false);
        });
    });
    connect(m_capture, &ScreenCapture::failed, this, [this](const QString &reason, bool cancelled) {
        if (m_running)
            emit failed(reason, cancelled);
    });
    connect(m_capture, &ScreenCapture::permissionDenied, this, [this] {
        if (m_running)
            emit failed(tr("Screen capture permission was denied."), false);
    });
}

void PortalShotFrameSource::start(const QRect &region, QScreen *)
{
    m_region = region;
    m_running = true;
    m_first = true;
    m_capture->grab(false);
}

void PortalShotFrameSource::stop()
{
    m_running = false;
}
