#include "app/ScrollCapture.h"

#include <QCoreApplication>
#include <QJSEngine>
#include <QScreen>

#include "capture/FrameSource.h"

using fp::Stitcher;

void StitchWorker::process(const QImage &frame)
{
    const Stitcher::Result r = m_stitcher.add(frame);
    const bool changed = r == Stitcher::Result::First || r == Stitcher::Result::Appended;
    emit processed(int(r), m_stitcher.width(), m_stitcher.height(), changed ? m_stitcher.preview() : QImage());
}

ScrollCapture *ScrollCapture::instance()
{
    static ScrollCapture *s = new ScrollCapture(qApp);
    return s;
}

ScrollCapture *ScrollCapture::create(QQmlEngine *, QJSEngine *)
{
    ScrollCapture *s = instance();
    QJSEngine::setObjectOwnership(s, QJSEngine::CppOwnership);
    return s;
}

ScrollCapture::ScrollCapture(QObject *parent)
    : QObject(parent)
    , m_worker(new StitchWorker)
{
    m_thread.setObjectName(QStringLiteral("flashprint-stitch"));
    m_worker->moveToThread(&m_thread);
    connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(m_worker, &StitchWorker::processed, this, &ScrollCapture::onProcessed);
    m_thread.start(QThread::LowPriority);
}

ScrollCapture::~ScrollCapture()
{
    stopSource();
    m_thread.quit();
    m_thread.wait();
}

bool ScrollCapture::smooth() const
{
    return !m_source || m_source->isSmooth();
}

void ScrollCapture::setPhase(Phase phase)
{
    if (m_phase == phase)
        return;
    m_phase = phase;
    emit phaseChanged();
}

void ScrollCapture::begin()
{
    stopSource();
    QMetaObject::invokeMethod(m_worker, &StitchWorker::reset, Qt::BlockingQueuedConnection);
    m_status = Waiting;
    m_width = m_height = 0;
    m_noMatch = 0;
    m_busy = false;
    m_pending = QImage();
    m_preview = QImage();
    m_result = QImage();
    ++m_previewRevision;
    emit progressChanged();
    setPhase(Starting);
}

void ScrollCapture::layoutReady(const QRectF &capture, const QRectF &panel)
{
    if (m_phase == Starting || m_phase == Capturing)
        emit layoutChanged(capture, panel);
}

void ScrollCapture::startSource(const QRect &globalRegion, QScreen *screen)
{
    stopSource();
    m_pixelRatio = screen ? screen->devicePixelRatio() : 1.0;
    m_logicalWidth = globalRegion.width();
    m_source = FrameSource::create(this);
    connect(m_source, &FrameSource::started, this, [this] {
        if (m_phase == Starting)
            setPhase(Capturing);
    });
    connect(m_source, &FrameSource::frameReady, this, &ScrollCapture::feed);
    connect(m_source, &FrameSource::failed, this, [this](const QString &reason, bool wasCancelled) {
        stopSource();
        setPhase(Idle);
        emit failed(reason, wasCancelled);
    });
    emit phaseChanged(); // `smooth` depends on the source
    m_source->start(globalRegion, screen);
}

void ScrollCapture::stopSource()
{
    if (m_source) {
        FrameSource *s = m_source;
        m_source.clear();
        s->stop();
        s->deleteLater();
    }
}

void ScrollCapture::feed(const QImage &frame)
{
    if (m_phase != Capturing && m_phase != Starting)
        return;
    if (m_phase == Starting)
        setPhase(Capturing);
    if (m_logicalWidth > 0)
        m_pixelRatio = frame.width() / qreal(m_logicalWidth);
    // Latest frame wins while the stitcher is busy.
    if (m_busy) {
        m_pending = frame;
        return;
    }
    m_busy = true;
    QMetaObject::invokeMethod(m_worker, [w = m_worker, frame] { w->process(frame); }, Qt::QueuedConnection);
}

void ScrollCapture::onProcessed(int result, int width, int height, const QImage &preview)
{
    m_busy = false;
    if (m_phase != Capturing)
        return;
    switch (Stitcher::Result(result)) {
    case Stitcher::Result::First:
    case Stitcher::Result::Unchanged:
        if (m_status == Waiting || m_noMatch == 0)
            break;
        [[fallthrough]];
    case Stitcher::Result::Appended:
    case Stitcher::Result::Moved:
        m_noMatch = 0;
        m_status = Active;
        break;
    case Stitcher::Result::NoMatch:
        if (++m_noMatch >= 2)
            m_status = TooFast;
        break;
    case Stitcher::Result::Full:
        m_status = Full;
        break;
    }
    if (Stitcher::Result(result) == Stitcher::Result::First)
        m_status = Waiting;
    m_width = width;
    m_height = height;
    if (!preview.isNull()) {
        m_preview = preview;
        ++m_previewRevision;
    }
    emit progressChanged();

    if (!m_pending.isNull()) {
        const QImage next = m_pending;
        m_pending = QImage();
        feed(next);
    }
}

void ScrollCapture::finish()
{
    if (m_phase != Capturing && m_phase != Starting)
        return;
    stopSource();
    m_pending = QImage();
    QImage img;
    QMetaObject::invokeMethod(m_worker, &StitchWorker::result, Qt::BlockingQueuedConnection, qReturnArg(img));
    if (img.isNull()) {
        cancel();
        return;
    }
    img.setDevicePixelRatio(1.0);
    m_result = img;
    m_width = img.width();
    m_height = img.height();
    ++m_resultRevision;
    emit progressChanged();
    emit resultChanged();
    setPhase(Result);
    emit resultReady();
}

void ScrollCapture::cancel()
{
    if (m_phase == Idle)
        return;
    stopSource();
    m_pending = QImage();
    m_result = QImage();
    releaseStitcher();
    setPhase(Idle);
    emit cancelled();
}

void ScrollCapture::releaseStitcher()
{
    // The strips of a long capture can take hundreds of MB: free them now,
    // not at the next scrolling capture.
    QMetaObject::invokeMethod(m_worker, &StitchWorker::reset, Qt::BlockingQueuedConnection);
}

void ScrollCapture::copy()
{
    if (m_phase == Result)
        emit copyRequested();
}

void ScrollCapture::save()
{
    if (m_phase == Result)
        emit saveRequested();
}

void ScrollCapture::end()
{
    stopSource();
    m_pending = QImage();
    m_result = QImage();
    m_preview = QImage();
    if (m_phase != Idle)
        releaseStitcher();
    setPhase(Idle);
}
