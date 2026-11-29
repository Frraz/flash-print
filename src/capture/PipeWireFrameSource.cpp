#include "capture/PipeWireFrameSource.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusUnixFileDescriptor>
#include <QDBusVariant>
#include <QScreen>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QSettings>

#include <dlfcn.h>
#include <fcntl.h>
#include <unistd.h>

#include <pipewire/pipewire.h>
#include <spa/param/format-utils.h>
#include <spa/param/video/format-utils.h>
#include <spa/pod/builder.h>

namespace {

const QString kService = QStringLiteral("org.freedesktop.portal.Desktop");
const QString kPath = QStringLiteral("/org/freedesktop/portal/desktop");
const QString kScreenCast = QStringLiteral("org.freedesktop.portal.ScreenCast");
// One remembered screen-sharing choice per monitor.
QString restoreKey(const QString &screenName)
{
    QString name = screenName;
    name.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_-]")), QStringLiteral("_"));
    return QStringLiteral("scroll/restoreToken/") + (name.isEmpty() ? QStringLiteral("default") : name);
}

// A (ii) struct from the portal's stream properties.
bool readIntPair(const QVariant &v, int *a, int *b)
{
    if (!v.canConvert<QDBusArgument>())
        return false;
    const QDBusArgument arg = v.value<QDBusArgument>();
    arg.beginStructure();
    arg >> *a >> *b;
    arg.endStructure();
    return true;
}

// libpipewire, resolved at run time.
struct PwApi
{
    bool ok = false;
#define FP_PW_FN(name) decltype(&::name) name = nullptr;
    FP_PW_FN(pw_init)
    FP_PW_FN(pw_thread_loop_new)
    FP_PW_FN(pw_thread_loop_destroy)
    FP_PW_FN(pw_thread_loop_start)
    FP_PW_FN(pw_thread_loop_stop)
    FP_PW_FN(pw_thread_loop_lock)
    FP_PW_FN(pw_thread_loop_unlock)
    FP_PW_FN(pw_thread_loop_get_loop)
    FP_PW_FN(pw_context_new)
    FP_PW_FN(pw_context_destroy)
    FP_PW_FN(pw_context_connect_fd)
    FP_PW_FN(pw_core_disconnect)
    FP_PW_FN(pw_properties_new)
    FP_PW_FN(pw_stream_new)
    FP_PW_FN(pw_stream_destroy)
    FP_PW_FN(pw_stream_add_listener)
    FP_PW_FN(pw_stream_connect)
    FP_PW_FN(pw_stream_disconnect)
    FP_PW_FN(pw_stream_dequeue_buffer)
    FP_PW_FN(pw_stream_queue_buffer)
    FP_PW_FN(pw_stream_update_params)
#undef FP_PW_FN
};

const PwApi &pw()
{
    static const PwApi api = [] {
        PwApi a;
        void *lib = dlopen("libpipewire-0.3.so.0", RTLD_NOW | RTLD_LOCAL);
        if (!lib)
            return a;
        bool ok = true;
#define FP_PW_LOAD(name)                                                                  \
    a.name = reinterpret_cast<decltype(a.name)>(dlsym(lib, #name));                     \
    ok = ok && a.name != nullptr;
        FP_PW_LOAD(pw_init)
        FP_PW_LOAD(pw_thread_loop_new)
        FP_PW_LOAD(pw_thread_loop_destroy)
        FP_PW_LOAD(pw_thread_loop_start)
        FP_PW_LOAD(pw_thread_loop_stop)
        FP_PW_LOAD(pw_thread_loop_lock)
        FP_PW_LOAD(pw_thread_loop_unlock)
        FP_PW_LOAD(pw_thread_loop_get_loop)
        FP_PW_LOAD(pw_context_new)
        FP_PW_LOAD(pw_context_destroy)
        FP_PW_LOAD(pw_context_connect_fd)
        FP_PW_LOAD(pw_core_disconnect)
        FP_PW_LOAD(pw_properties_new)
        FP_PW_LOAD(pw_stream_new)
        FP_PW_LOAD(pw_stream_destroy)
        FP_PW_LOAD(pw_stream_add_listener)
        FP_PW_LOAD(pw_stream_connect)
        FP_PW_LOAD(pw_stream_disconnect)
        FP_PW_LOAD(pw_stream_dequeue_buffer)
        FP_PW_LOAD(pw_stream_queue_buffer)
        FP_PW_LOAD(pw_stream_update_params)
#undef FP_PW_LOAD
        if (ok) {
            a.pw_init(nullptr, nullptr);
            a.ok = true;
        }
        return a;
    }();
    return api;
}

QImage::Format imageFormat(uint32_t spaFormat)
{
    switch (spaFormat) {
    case SPA_VIDEO_FORMAT_BGRx:
    case SPA_VIDEO_FORMAT_BGRA: return QImage::Format_RGB32; // B,G,R,X in memory = 0xXXRRGGBB
    case SPA_VIDEO_FORMAT_RGBx: return QImage::Format_RGBX8888;
    case SPA_VIDEO_FORMAT_RGBA: return QImage::Format_RGBA8888;
    default: return QImage::Format_Invalid;
    }
}

QString senderPathPart()
{
    QString sender = QDBusConnection::sessionBus().baseService().mid(1);
    sender.replace(QLatin1Char('.'), QLatin1Char('_'));
    return sender;
}

QVariant portalProperty(const QString &name)
{
    QDBusMessage msg = QDBusMessage::createMethodCall(kService, kPath, QStringLiteral("org.freedesktop.DBus.Properties"),
                                                      QStringLiteral("Get"));
    msg << kScreenCast << name;
    const QDBusMessage reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 2000);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty())
        return {};
    return reply.arguments().constFirst().value<QDBusVariant>().variant();
}

} // namespace

// Receives one portal Request::Response signal.
class PortalResponse : public QObject
{
    Q_OBJECT
public:
    PortalResponse(const QString &path, std::function<void(uint, const QVariantMap &)> cb, QObject *parent)
        : QObject(parent), m_cb(std::move(cb))
    {
        listen(path);
    }
    void listen(const QString &path)
    {
        if (!m_path.isEmpty())
            QDBusConnection::sessionBus().disconnect(kService, m_path, QStringLiteral("org.freedesktop.portal.Request"),
                                                     QStringLiteral("Response"), this, SLOT(onResponse(uint, QVariantMap)));
        m_path = path;
        QDBusConnection::sessionBus().connect(kService, m_path, QStringLiteral("org.freedesktop.portal.Request"),
                                              QStringLiteral("Response"), this, SLOT(onResponse(uint, QVariantMap)));
    }
    QString path() const { return m_path; }

public slots:
    void onResponse(uint code, const QVariantMap &results)
    {
        QDBusConnection::sessionBus().disconnect(kService, m_path, QStringLiteral("org.freedesktop.portal.Request"),
                                                 QStringLiteral("Response"), this, SLOT(onResponse(uint, QVariantMap)));
        auto cb = std::move(m_cb);
        deleteLater();
        if (cb)
            cb(code, results);
    }

private:
    QString m_path;
    std::function<void(uint, const QVariantMap &)> m_cb;
};

// ---------------------------------------------------------------------------

struct PwCallbacks
{
    static void stateChanged(void *data, pw_stream_state, pw_stream_state state, const char *error)
    {
        auto *self = static_cast<PipeWireFrameSource *>(data);
        if (state != PW_STREAM_STATE_ERROR || self->m_stopping)
            return;
        const QString reason = QString::fromUtf8(error ? error : "PipeWire error");
        QMetaObject::invokeMethod(self, [self, reason] { self->fail(reason); }, Qt::QueuedConnection);
    }

    static void paramChanged(void *data, uint32_t id, const spa_pod *param)
    {
        auto *self = static_cast<PipeWireFrameSource *>(data);
        if (!param || id != SPA_PARAM_Format)
            return;
        uint32_t mediaType = 0, mediaSubtype = 0;
        if (spa_format_parse(param, &mediaType, &mediaSubtype) < 0 || mediaType != SPA_MEDIA_TYPE_video
            || mediaSubtype != SPA_MEDIA_SUBTYPE_raw)
            return;
        spa_video_info_raw info{};
        if (spa_format_video_raw_parse(param, &info) < 0)
            return;

        bool wrongScreen = false;
        {
            QMutexLocker lock(&self->m_mutex);
            self->m_format = int(info.format);
            self->m_width = int(info.size.width);
            self->m_height = int(info.size.height);
            // Map the logical region onto the stream's pixels through the screen it's on.
            const QRect g = self->m_screenGeometry;
            const qreal sx = self->m_width / qreal(qMax(1, g.width()));
            const qreal sy = self->m_height / qreal(qMax(1, g.height()));
            // A different aspect ratio means another monitor was picked.
            wrongScreen = qAbs(sx - sy) > 0.03 * qMax(sx, sy);
            const QRect r = self->m_region.translated(-g.topLeft());
            self->m_crop = QRect(qRound(r.x() * sx), qRound(r.y() * sy), qRound(r.width() * sx), qRound(r.height() * sy))
                               .intersected(QRect(0, 0, self->m_width, self->m_height));
        }
        if (wrongScreen) {
            QMetaObject::invokeMethod(self, [self] {
                QSettings().remove(restoreKey(self->m_screenName)); // ask again next time
                self->fail(PipeWireFrameSource::tr("Share the screen that contains the selected area."));
            }, Qt::QueuedConnection);
            return;
        }

        // Plain memory buffers: no GPU buffer import needed.
        uint8_t buffer[256];
        spa_pod_builder b = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));
        const spa_pod *params[1];
        params[0] = static_cast<const spa_pod *>(spa_pod_builder_add_object(
            &b, SPA_TYPE_OBJECT_ParamBuffers, SPA_PARAM_Buffers,
            SPA_PARAM_BUFFERS_dataType, SPA_POD_CHOICE_FLAGS_Int((1 << SPA_DATA_MemPtr) | (1 << SPA_DATA_MemFd))));
        pw().pw_stream_update_params(self->m_stream, params, 1);
    }

    static void process(void *data)
    {
        auto *self = static_cast<PipeWireFrameSource *>(data);
        const PwApi &a = pw();
        pw_buffer *b = a.pw_stream_dequeue_buffer(self->m_stream);
        if (!b)
            return;
        // Only the newest frame matters.
        while (pw_buffer *next = a.pw_stream_dequeue_buffer(self->m_stream)) {
            a.pw_stream_queue_buffer(self->m_stream, b);
            b = next;
        }
        spa_buffer *buf = b->buffer;
        if (!self->m_stopping && buf && buf->n_datas > 0 && self->m_sinceFrame.elapsed() >= 40) {
            const spa_data &d = buf->datas[0];
            if (d.data && d.chunk && d.chunk->size > 0 && !(d.chunk->flags & SPA_CHUNK_FLAG_CORRUPTED)) {
                QImage frame;
                {
                    QMutexLocker lock(&self->m_mutex);
                    const QImage::Format fmt = imageFormat(uint32_t(self->m_format));
                    const int stride = d.chunk->stride > 0 ? d.chunk->stride : self->m_width * 4;
                    const qsizetype needed = qsizetype(stride) * self->m_height;
                    if (fmt != QImage::Format_Invalid && !self->m_crop.isEmpty()
                        && qsizetype(d.maxsize) - qsizetype(d.chunk->offset) >= needed) {
                        const QImage view(static_cast<const uchar *>(d.data) + d.chunk->offset, self->m_width,
                                          self->m_height, stride, fmt);
                        frame = view.copy(self->m_crop).convertToFormat(QImage::Format_RGB32);
                    }
                }
                if (!frame.isNull()) {
                    self->m_sinceFrame.restart();
                    QMetaObject::invokeMethod(self, [self, frame] {
                        if (!self->m_running)
                            return;
                        if (!self->m_announced) {
                            self->m_announced = true;
                            emit self->started();
                        }
                        emit self->frameReady(frame);
                    }, Qt::QueuedConnection);
                }
            }
        }
        a.pw_stream_queue_buffer(self->m_stream, b);
    }
};

// ---------------------------------------------------------------------------

PipeWireFrameSource::PipeWireFrameSource(QObject *parent)
    : FrameSource(parent)
{
}

PipeWireFrameSource::~PipeWireFrameSource()
{
    stop();
}

bool PipeWireFrameSource::available()
{
    return pw().ok;
}

void PipeWireFrameSource::portalRequest(const QString &method, const QList<QVariant> &args, QVariantMap options,
                                        Callback onResponse)
{
    const QString token = QStringLiteral("flashprint_sc%1").arg(++m_token);
    options.insert(QStringLiteral("handle_token"), token);
    const QString path = QStringLiteral("/org/freedesktop/portal/desktop/request/%1/%2").arg(senderPathPart(), token);
    // Subscribe before calling, so a fast Response can't be missed.
    QPointer<PortalResponse> response = new PortalResponse(path, std::move(onResponse), this);

    QDBusMessage msg = QDBusMessage::createMethodCall(kService, kPath, kScreenCast, method);
    QList<QVariant> all = args;
    all << options;
    msg.setArguments(all);
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, response](QDBusPendingCallWatcher *w) {
        QDBusPendingReply<QDBusObjectPath> reply = *w;
        w->deleteLater();
        if (reply.isError()) {
            if (response)
                response->deleteLater();
            fail(reply.error().message());
            return;
        }
        if (response && reply.value().path() != response->path()) // very old portals
            response->listen(reply.value().path());
    });
}

void PipeWireFrameSource::start(const QRect &region, QScreen *screen)
{
    m_region = region;
    m_screenGeometry = screen ? screen->geometry() : region;
    m_screenName = screen ? screen->name() : QString();
    m_running = true;
    m_announced = false;
    m_stopping = false;
    m_sinceFrame.start();

    QVariantMap options{{QStringLiteral("session_handle_token"), QStringLiteral("flashprint%1").arg(m_token + 1)}};
    portalRequest(QStringLiteral("CreateSession"), {}, options, [this](uint code, const QVariantMap &results) {
        if (!m_running)
            return;
        if (code != 0) {
            fail(tr("Could not start screen sharing."), code == 1);
            return;
        }
        const QVariant handle = results.value(QStringLiteral("session_handle"));
        m_session = handle.canConvert<QDBusObjectPath>() && !handle.value<QDBusObjectPath>().path().isEmpty()
                        ? handle.value<QDBusObjectPath>().path()
                        : handle.toString();
        selectSources();
    });
}

void PipeWireFrameSource::selectSources()
{
    const uint cursorModes = portalProperty(QStringLiteral("AvailableCursorModes")).toUInt();
    const uint version = portalProperty(QStringLiteral("version")).toUInt();
    QVariantMap options{
        {QStringLiteral("types"), 1u},  // monitor
        {QStringLiteral("multiple"), false},
        {QStringLiteral("cursor_mode"), (cursorModes & 1u) ? 1u : 2u}, // hidden, else embedded
    };
    if (version >= 4) {
        options.insert(QStringLiteral("persist_mode"), 2u); // until revoked
        const QString token = QSettings().value(restoreKey(m_screenName)).toString();
        if (!token.isEmpty())
            options.insert(QStringLiteral("restore_token"), token);
    }
    portalRequest(QStringLiteral("SelectSources"), {QVariant::fromValue(QDBusObjectPath(m_session))}, options,
                  [this](uint code, const QVariantMap &) {
                      if (!m_running)
                          return;
                      if (code != 0) {
                          fail(tr("Could not start screen sharing."), code == 1);
                          return;
                      }
                      startCast();
                  });
}

void PipeWireFrameSource::startCast()
{
    portalRequest(QStringLiteral("Start"), {QVariant::fromValue(QDBusObjectPath(m_session)), QString()}, {},
                  [this](uint code, const QVariantMap &results) {
                      if (!m_running)
                          return;
                      if (code != 0) {
                          fail(tr("Screen sharing was cancelled."), code == 1);
                          return;
                      }
                      const QString token = results.value(QStringLiteral("restore_token")).toString();
                      if (!token.isEmpty())
                          QSettings().setValue(restoreKey(m_screenName), token);

                      uint node = 0;
                      bool found = false;
                      QRect streamRect;
                      const QDBusArgument streams = results.value(QStringLiteral("streams")).value<QDBusArgument>();
                      streams.beginArray();
                      while (!streams.atEnd()) {
                          uint id = 0;
                          QVariantMap props;
                          streams.beginStructure();
                          streams >> id >> props;
                          streams.endStructure();
                          if (!found) {
                              node = id;
                              found = true;
                              int x = 0, y = 0, w = 0, h = 0;
                              if (readIntPair(props.value(QStringLiteral("position")), &x, &y)
                                  && readIntPair(props.value(QStringLiteral("size")), &w, &h))
                                  streamRect = QRect(x, y, w, h);
                          }
                      }
                      streams.endArray();
                      if (!found) {
                          fail(tr("Could not start screen sharing."));
                          return;
                      }
                      // With several monitors, make sure the shared one holds the selection.
                      if (QGuiApplication::screens().size() > 1 && streamRect.isValid()
                          && !streamRect.contains(m_region.center())) {
                          QSettings().remove(restoreKey(m_screenName));
                          fail(tr("Share the screen that contains the selected area."));
                          return;
                      }
                      openRemote(node);
                  });
}

void PipeWireFrameSource::openRemote(uint node)
{
    QDBusMessage msg = QDBusMessage::createMethodCall(kService, kPath, kScreenCast, QStringLiteral("OpenPipeWireRemote"));
    msg << QVariant::fromValue(QDBusObjectPath(m_session)) << QVariantMap();
    const QDBusMessage reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 5000);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
        fail(reply.errorMessage().isEmpty() ? tr("Could not start screen sharing.") : reply.errorMessage());
        return;
    }
    const QDBusUnixFileDescriptor fd = reply.arguments().constFirst().value<QDBusUnixFileDescriptor>();
    if (!fd.isValid()) {
        fail(tr("Could not start screen sharing."));
        return;
    }
    // PipeWire takes ownership of the descriptor; QDBusUnixFileDescriptor closes its own.
    const int owned = fcntl(fd.fileDescriptor(), F_DUPFD_CLOEXEC, 3);
    if (owned < 0 || !connectStream(owned, node))
        fail(tr("Could not connect to PipeWire."));
}

bool PipeWireFrameSource::connectStream(int fd, uint node)
{
    const PwApi &a = pw();
    m_loop = a.pw_thread_loop_new("flashprint-cast", nullptr);
    if (!m_loop) {
        ::close(fd);
        return false;
    }
    m_context = a.pw_context_new(a.pw_thread_loop_get_loop(m_loop), nullptr, 0);
    if (!m_context || a.pw_thread_loop_start(m_loop) < 0) {
        ::close(fd);
        return false;
    }

    static pw_stream_events events = [] {
        pw_stream_events e{};
        e.version = PW_VERSION_STREAM_EVENTS;
        e.state_changed = &PwCallbacks::stateChanged;
        e.param_changed = &PwCallbacks::paramChanged;
        e.process = &PwCallbacks::process;
        return e;
    }();

    a.pw_thread_loop_lock(m_loop);
    m_core = a.pw_context_connect_fd(m_context, fd, nullptr, 0);
    if (!m_core) {
        a.pw_thread_loop_unlock(m_loop);
        return false;
    }
    m_stream = a.pw_stream_new(m_core, "Flash Print scrolling capture",
                               a.pw_properties_new(PW_KEY_MEDIA_TYPE, "Video", PW_KEY_MEDIA_CATEGORY, "Capture",
                                                   PW_KEY_MEDIA_ROLE, "Screen", nullptr));
    if (!m_stream) {
        a.pw_thread_loop_unlock(m_loop);
        return false;
    }
    m_listener = new spa_hook{};
    a.pw_stream_add_listener(m_stream, m_listener, &events, this);

    uint8_t buffer[1024];
    spa_pod_builder b = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));
    spa_rectangle defSize{1920, 1080}, minSize{1, 1}, maxSize{16384, 16384};
    spa_fraction defRate{30, 1}, minRate{0, 1}, maxRate{240, 1};
    const spa_pod *params[1];
    params[0] = static_cast<const spa_pod *>(spa_pod_builder_add_object(
        &b, SPA_TYPE_OBJECT_Format, SPA_PARAM_EnumFormat,
        SPA_FORMAT_mediaType, SPA_POD_Id(SPA_MEDIA_TYPE_video),
        SPA_FORMAT_mediaSubtype, SPA_POD_Id(SPA_MEDIA_SUBTYPE_raw),
        SPA_FORMAT_VIDEO_format,
        SPA_POD_CHOICE_ENUM_Id(5, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_BGRA,
                               SPA_VIDEO_FORMAT_RGBx, SPA_VIDEO_FORMAT_RGBA),
        SPA_FORMAT_VIDEO_size, SPA_POD_CHOICE_RANGE_Rectangle(&defSize, &minSize, &maxSize),
        SPA_FORMAT_VIDEO_framerate, SPA_POD_CHOICE_RANGE_Fraction(&defRate, &minRate, &maxRate)));

    const int res = a.pw_stream_connect(m_stream, PW_DIRECTION_INPUT, node,
                                        pw_stream_flags(PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS),
                                        params, 1);
    a.pw_thread_loop_unlock(m_loop);
    return res >= 0;
}

void PipeWireFrameSource::stop()
{
    m_running = false;
    m_stopping = true;
    const PwApi &a = pw();
    if (m_loop) {
        a.pw_thread_loop_lock(m_loop);
        if (m_stream) {
            a.pw_stream_disconnect(m_stream);
            a.pw_stream_destroy(m_stream);
            m_stream = nullptr;
        }
        if (m_core) {
            a.pw_core_disconnect(m_core);
            m_core = nullptr;
        }
        a.pw_thread_loop_unlock(m_loop);
        a.pw_thread_loop_stop(m_loop);
        if (m_context) {
            a.pw_context_destroy(m_context);
            m_context = nullptr;
        }
        a.pw_thread_loop_destroy(m_loop);
        m_loop = nullptr;
    }
    delete m_listener;
    m_listener = nullptr;
    closeSession();
}

void PipeWireFrameSource::closeSession()
{
    if (m_session.isEmpty())
        return;
    QDBusMessage msg = QDBusMessage::createMethodCall(kService, m_session, QStringLiteral("org.freedesktop.portal.Session"),
                                                      QStringLiteral("Close"));
    QDBusConnection::sessionBus().asyncCall(msg);
    m_session.clear();
}

void PipeWireFrameSource::fail(const QString &reason, bool cancelled)
{
    if (!m_running)
        return;
    stop();
    emit failed(reason, cancelled);
}

#include "PipeWireFrameSource.moc"
