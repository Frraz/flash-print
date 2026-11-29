#pragma once

#include <QImage>
#include <QRectF>
#include <QString>
#include <QVector>

#include "core/Annotation.h"

// Realistic scenes for the README and documentation screenshots
// (`flashprint --demo-render`). Not used by the app itself.
namespace showcase {

struct Scene
{
    QImage image;                          // the "desktop", physical pixels
    QRectF selection;                      // logical
    QVector<fp::Annotation> annotations;   // logical
    int selected = -1;
};

// A desktop with a browser showing an analytics dashboard, a selection over
// its content and annotations that tell a small story.
Scene dashboard(const QSize &logical, qreal dpr, bool light, const QString &lang);

// A long article page, `width` physical pixels wide, for scrolling captures.
QImage article(int width, qreal dpr, bool light);

// A desktop with a browser showing `page` scrolled to `offset` (physical
// pixels). `content` receives the page area in logical coordinates.
QImage browserDesktop(const QSize &logical, qreal dpr, bool light, const QImage &page, int offset, QRectF *content);

// Product-shot framing: gradient backdrop, rounded corners, soft shadow,
// scaled to `width` pixels.
QImage frame(const QImage &shot, bool light, int width);

} // namespace showcase
