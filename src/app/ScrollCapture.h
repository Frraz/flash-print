#pragma once

#include <QImage>
#include <QObject>
#include <QPointer>
#include <QRect>
#include <QThread>
#include <QtQml/qqmlregistration.h>

#include "core/Stitcher.h"

class FrameSource;
class QScreen;
class QQmlEngine;
class QJSEngine;

// Runs the stitcher off the GUI thread.
class StitchWorker : public QObject
{
    Q_OBJECT
public:
    QImage result() const { return m_stitcher.result(); }
public slots:
    void reset() { m_stitcher.reset(); }
    void process(const QImage &frame);
signals:
    void processed(int result, int width, int height, const QImage &preview);

private:
    fp::Stitcher m_stitcher{180};
};

// One scrolling capture: live frames → stitched image. Exposed to QML as the
// `ScrollSession` singleton; Application owns the windows around it.
class ScrollCapture : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(ScrollSession)
    QML_SINGLETON

    Q_PROPERTY(int phase READ phase NOTIFY phaseChanged)
    Q_PROPERTY(int status READ status NOTIFY progressChanged)
    Q_PROPERTY(int imageWidth READ imageWidth NOTIFY progressChanged)
    Q_PROPERTY(int imageHeight READ imageHeight NOTIFY progressChanged)
    Q_PROPERTY(int previewRevision READ previewRevision NOTIFY progressChanged)
    Q_PROPERTY(int resultRevision READ resultRevision NOTIFY resultChanged)
    Q_PROPERTY(qreal pixelRatio READ pixelRatio NOTIFY resultChanged)
    Q_PROPERTY(bool smooth READ smooth NOTIFY phaseChanged)

public:
    enum Phase { Idle = 0, Starting, Capturing, Result };
    Q_ENUM(Phase)
    enum Status { Waiting = 0, Active, TooFast, Full };
    Q_ENUM(Status)

    static ScrollCapture *instance();
    static ScrollCapture *create(QQmlEngine *, QJSEngine *);
    ~ScrollCapture() override;

    int phase() const { return m_phase; }
    int status() const { return m_status; }
    int imageWidth() const { return m_width; }
    int imageHeight() const { return m_height; }
    int previewRevision() const { return m_previewRevision; }
    int resultRevision() const { return m_resultRevision; }
    qreal pixelRatio() const { return m_pixelRatio; }
    bool smooth() const;

    QImage preview() const { return m_preview; }
    QImage resultImage() const { return m_result; }

    // Application → session
    void begin();
    void startSource(const QRect &globalRegion, QScreen *screen);
    void end();
    // A frame from the running source (public for the demo renderer).
    void addFrame(const QImage &frame) { feed(frame); }

    // QML → session
    Q_INVOKABLE void layoutReady(const QRectF &capture, const QRectF &panel);
    Q_INVOKABLE void finish();
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void copy();
    Q_INVOKABLE void save();

signals:
    void phaseChanged();
    void progressChanged();
    void resultChanged();
    // Application hooks
    void layoutChanged(const QRectF &capture, const QRectF &panel);
    void cancelled();
    void failed(const QString &reason, bool cancelled);
    void resultReady();
    void copyRequested();
    void saveRequested();

private:
    explicit ScrollCapture(QObject *parent = nullptr);
    void setPhase(Phase phase);
    void feed(const QImage &frame);
    void onProcessed(int result, int width, int height, const QImage &preview);
    void stopSource();
    void releaseStitcher();

    QThread m_thread;
    StitchWorker *m_worker = nullptr;
    QPointer<FrameSource> m_source;

    int m_phase = Idle;
    int m_status = Waiting;
    int m_width = 0, m_height = 0;
    int m_noMatch = 0;
    int m_previewRevision = 0;
    int m_resultRevision = 0;
    qreal m_pixelRatio = 1.0;  // physical pixels per logical pixel of the frames
    int m_logicalWidth = 0;
    bool m_busy = false;
    QImage m_pending;
    QImage m_preview;
    QImage m_result;
};
