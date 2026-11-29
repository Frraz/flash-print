#include "core/Render.h"

#include <QPainter>

namespace fp {

QImage renderSelection(const QImage &screen, qreal s, const Selection &sel, const QVector<Annotation> &annotations)
{
    if (screen.isNull() || !sel.isValid())
        return {};

    const QRect phys = QRectF(sel.rect.topLeft() * s, sel.rect.size() * s).toAlignedRect().intersected(screen.rect());
    if (phys.isEmpty())
        return {};

    QImage out(phys.size(), QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);

    QPainter p(&out);
    p.drawImage(QPoint(0, 0), screen, phys);

    p.translate(-phys.topLeft());
    p.scale(s, s);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setClipPath(sel.path());
    const RenderContext ctx{&screen, s};
    for (const Annotation &a : annotations)
        paintAnnotation(p, a, ctx);
    p.setClipping(false);

    if (sel.shape != SelShape::Rect) {
        // Anti-aliased mask so curved / free-form edges stay smooth.
        QImage mask(out.size(), QImage::Format_ARGB32_Premultiplied);
        mask.fill(Qt::transparent);
        {
            QPainter mp(&mask);
            mp.setRenderHint(QPainter::Antialiasing, true);
            mp.translate(-phys.topLeft());
            mp.scale(s, s);
            mp.fillPath(sel.path(), Qt::black);
        }
        p.resetTransform();
        p.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        p.drawImage(0, 0, mask);
    }
    p.end();
    return out;
}

} // namespace fp
