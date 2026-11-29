#pragma once

#include <QImage>
#include <QObject>
#include <QPointer>
#include <QRect>

class QScreen;
class QTimer;
class ScreenCapture;

// A live feed of one screen region, for scrolling captures.
//
//   Wayland + PipeWire : ScreenCast portal stream (PipeWireFrameSource)
//   Wayland otherwise  : repeated Screenshot portal calls (PortalShotFrameSource)
//   X11/Windows/macOS  : QScreen::grabWindow polling (GrabFrameSource)
class FrameSource : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;

    // region: logical coordinates on the virtual desktop, inside `screen`.
    virtual void start(const QRect &region, QScreen *screen) = 0;
    virtual void stop() = 0;
    // Smooth sources deliver many frames per second; others are slower and
    // need the page scrolled more gently.
    virtual bool isSmooth() const { return true; }

    static FrameSource *create(QObject *parent);

signals:
    void started();
    void frameReady(const QImage &frame); // the region, in physical pixels
    void failed(const QString &reason, bool cancelled);
};

class GrabFrameSource : public FrameSource
{
    Q_OBJECT
public:
    explicit GrabFrameSource(QObject *parent = nullptr);
    void start(const QRect &region, QScreen *screen) override;
    void stop() override;

private:
    void grabOnce();
    QTimer *m_timer;
    QRect m_region;
    QPointer<QScreen> m_screen;
};

// Wayland without PipeWire: one portal screenshot after another.
class PortalShotFrameSource : public FrameSource
{
    Q_OBJECT
public:
    explicit PortalShotFrameSource(QObject *parent = nullptr);
    void start(const QRect &region, QScreen *screen) override;
    void stop() override;
    bool isSmooth() const override { return false; }

private:
    ScreenCapture *m_capture;
    QRect m_region;
    bool m_running = false;
    bool m_first = true;
};
