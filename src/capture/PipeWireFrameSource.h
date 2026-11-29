#pragma once

#include <QAtomicInteger>
#include <QElapsedTimer>
#include <QMutex>
#include <QVariantMap>
#include <functional>

#include "capture/FrameSource.h"

struct pw_buffer;
struct pw_context;
struct pw_core;
struct pw_stream;
struct pw_thread_loop;
struct spa_hook;

// Live screen frames on Wayland: the XDG ScreenCast portal picks the monitor
// (once; the choice is remembered with a restore token) and hands us a
// PipeWire stream. libpipewire is loaded at run time, so the app still starts
// where it's missing and falls back to portal screenshots.
class PipeWireFrameSource : public FrameSource
{
    Q_OBJECT
public:
    explicit PipeWireFrameSource(QObject *parent = nullptr);
    ~PipeWireFrameSource() override;

    static bool available();

    void start(const QRect &region, QScreen *screen) override;
    void stop() override;

private:
    using Callback = std::function<void(uint, const QVariantMap &)>;
    void portalRequest(const QString &method, const QList<QVariant> &args, QVariantMap options,
                       Callback onResponse);
    void selectSources();
    void startCast();
    void openRemote(uint node);
    bool connectStream(int fd, uint node);
    void closeSession();
    void fail(const QString &reason, bool cancelled = false);

    friend struct PwCallbacks; // PipeWire thread callbacks

    QRect m_region;            // logical, virtual desktop
    QRect m_screenGeometry;    // logical geometry of the screen holding the region
    QString m_screenName;
    QString m_session;
    int m_token = 0;
    bool m_running = false;
    bool m_announced = false;

    pw_thread_loop *m_loop = nullptr;
    pw_context *m_context = nullptr;
    pw_core *m_core = nullptr;
    pw_stream *m_stream = nullptr;
    spa_hook *m_listener = nullptr;

    // Shared with the PipeWire thread
    QMutex m_mutex;
    QRect m_crop;              // region within the stream, physical pixels
    int m_format = 0;
    int m_width = 0, m_height = 0;
    QElapsedTimer m_sinceFrame;
    QAtomicInteger<bool> m_stopping = false;
};
