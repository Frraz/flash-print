#pragma once

#include <QQuickImageProvider>

#include "app/ScrollCapture.h"

// image://capture/… : the toast thumbnail, and the scrolling capture's live
// preview ("preview/<n>") and result ("scroll/<n>"). Loaded synchronously on
// the GUI thread.
class ToastImageProvider : public QQuickImageProvider
{
public:
    ToastImageProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}
    void setImage(const QImage &img) { m_image = img; }
    QImage requestImage(const QString &id, QSize *size, const QSize &requested) override
    {
        QImage img = id.startsWith(QLatin1String("scroll/"))    ? ScrollCapture::instance()->resultImage()
                     : id.startsWith(QLatin1String("preview/")) ? ScrollCapture::instance()->preview()
                                                                : m_image;
        // sourceSize may give only one dimension (the other is 0): keep the aspect ratio.
        if (!img.isNull() && (requested.width() > 0 || requested.height() > 0)) {
            QSize target = requested;
            if (target.width() <= 0)
                target.setWidth(qMax(1, qRound(img.width() * qreal(target.height()) / img.height())));
            if (target.height() <= 0)
                target.setHeight(qMax(1, qRound(img.height() * qreal(target.width()) / img.width())));
            if (target.width() < img.width() || target.height() < img.height())
                img = img.scaled(target, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
        if (size)
            *size = img.size();
        return img;
    }

private:
    QImage m_image;
};
