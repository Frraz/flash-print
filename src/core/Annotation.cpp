#include "core/Annotation.h"

#include <QFontMetricsF>
#include <QImage>
#include <QLineF>
#include <QList>
#include <QMutex>
#include <QPainter>
#include <QPainterPathStroker>
#include <QtMath>

namespace fp {

namespace {

constexpr qreal kHighlighterFactor = 3.6;

QColor withAlpha(QColor c, int alpha)
{
    c.setAlpha(alpha);
    return c;
}

QPainterPath strokeOf(const QPainterPath &path, qreal width)
{
    QPainterPathStroker s;
    s.setWidth(width);
    s.setCapStyle(Qt::RoundCap);
    s.setJoinStyle(Qt::RoundJoin);
    return s.createStroke(path);
}

QPainterPath rectPath(const Annotation &a)
{
    QPainterPath path;
    const QRectF r = a.rect();
    const qreal radius = qBound<qreal>(0, a.cornerRadius, qMin(r.width(), r.height()) / 2);
    path.addRoundedRect(r, radius, radius);
    return path;
}

QPainterPath ellipsePath(const Annotation &a)
{
    QPainterPath path;
    path.addEllipse(a.rect());
    return path;
}

QPen strokePen(const Annotation &a, const QColor &color)
{
    QPen pen(color, a.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    if (a.dashed) {
        pen.setStyle(Qt::CustomDashLine);
        pen.setCapStyle(Qt::FlatCap);
        pen.setDashPattern({2.4, 1.6});
    }
    return pen;
}

// One arrow head with a swept-back notch, pointing along +d at `tip`.
void addHead(QPainterPath &path, const QPointF &tip, const QPointF &d, const QPointF &n, qreal len, qreal half)
{
    QPolygonF head;
    head << tip << tip - d * len + n * half << tip - d * len * 0.78 << tip - d * len - n * half;
    path.addPolygon(head);
    path.closeSubpath();
}

QImage blurred(const QImage &src, qreal radius)
{
    // Cheap, good-looking gaussian approximation: repeated smooth down/up-scaling.
    const qreal factor = qBound(2.0, radius / 2.0, 40.0);
    const QSize small(qMax(1, qRound(src.width() / factor)), qMax(1, qRound(src.height() / factor)));
    QImage img = src.scaled(small, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    img = img.scaled(QSize(qMax(1, small.width() * 2), qMax(1, small.height() * 2)), Qt::IgnoreAspectRatio,
                     Qt::SmoothTransformation);
    return img.scaled(src.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}

// Pixelate/blur results, reused while nothing about them changes: the editor
// repaints often (and from the render thread), the effect is costly.
struct EffectKey
{
    qint64 screen;
    QRect src;
    int mode;
    int strength;
    bool operator==(const EffectKey &o) const
    {
        return screen == o.screen && src == o.src && mode == o.mode && strength == o.strength;
    }
};

QMutex &effectMutex()
{
    static QMutex mutex;
    return mutex;
}

QList<QPair<EffectKey, QImage>> &effectCache() // most recent first
{
    static QList<QPair<EffectKey, QImage>> cache;
    return cache;
}

QImage cachedEffect(const QImage &screen, const QRect &src, BlurMode mode, qreal strength)
{
    QMutex &mutex = effectMutex();
    QList<QPair<EffectKey, QImage>> &cache = effectCache();
    constexpr int kMaxEntries = 8;
    const EffectKey key{screen.cacheKey(), src, int(mode), qRound(strength * 10)};
    {
        QMutexLocker lock(&mutex);
        for (int i = 0; i < cache.size(); ++i) {
            if (cache[i].first == key) {
                if (i > 0)
                    cache.move(i, 0);
                return cache.first().second;
            }
        }
    }
    QImage out;
    if (mode == BlurMode::Pixelate) {
        const int block = qMax(3, qRound(strength));
        out = screen.copy(src).scaled(qMax(1, src.width() / block), qMax(1, src.height() / block),
                                      Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    } else {
        out = blurred(screen.copy(src), strength);
    }
    QMutexLocker lock(&mutex);
    cache.prepend({key, out});
    while (cache.size() > kMaxEntries)
        cache.removeLast();
    return out;
}

} // namespace

void clearEffectCache()
{
    QMutexLocker lock(&effectMutex());
    effectCache().clear();
}

QColor contrastColor(const QColor &c)
{
    const qreal lum = 0.2126 * c.redF() + 0.7152 * c.greenF() + 0.0722 * c.blueF();
    return lum > 0.62 ? QColor(20, 22, 28) : QColor(255, 255, 255);
}

QFont textFont(qreal pixelSize, bool bold, bool italic)
{
    QFont f;
    f.setFamilies({QStringLiteral("Inter"), QStringLiteral("Ubuntu Sans"), QStringLiteral("Ubuntu"),
                   QStringLiteral("Cantarell"), QStringLiteral("Noto Sans"), QStringLiteral("Segoe UI"),
                   QStringLiteral("SF Pro Text"), QStringLiteral("Helvetica Neue"), QStringLiteral("Arial")});
    f.setPixelSize(qMax(1, qRound(pixelSize)));
    f.setWeight(bold ? QFont::DemiBold : QFont::Normal);
    f.setItalic(italic);
    f.setHintingPreference(QFont::PreferNoHinting);
    return f;
}

QFont textFont(const Annotation &a)
{
    return textFont(a.fontSize, a.bold, a.italic);
}

QPointF textPadding(const Annotation &a)
{
    switch (a.textStyle) {
    case TextStyle::Background: return {a.fontSize * 0.38, a.fontSize * 0.2};
    case TextStyle::Outline: return {a.fontSize * 0.14, a.fontSize * 0.1};
    case TextStyle::Plain: return {a.fontSize * 0.06, a.fontSize * 0.06};
    }
    return {};
}

QPointF textOrigin(const Annotation &a)
{
    return a.p1 + textPadding(a);
}

QRectF textBox(const Annotation &a)
{
    const QFontMetricsF fm(textFont(a));
    const QStringList lines = a.text.split(QLatin1Char('\n'));
    qreal w = a.fontSize * 0.5;
    for (const QString &line : lines)
        w = qMax(w, fm.horizontalAdvance(line));
    const qreal h = fm.height() * qMax<qsizetype>(1, lines.size());
    const QPointF pad = textPadding(a);
    return QRectF(a.p1, QSizeF(w + 2 * pad.x(), h + 2 * pad.y()));
}

QPainterPath textPath(const Annotation &a)
{
    QPainterPath path;
    const QFont f = textFont(a);
    const QFontMetricsF fm(f);
    const QPointF origin = textOrigin(a);
    const QStringList lines = a.text.split(QLatin1Char('\n'));
    qreal y = origin.y() + fm.ascent();
    for (const QString &line : lines) {
        path.addText(QPointF(origin.x(), y), f, line);
        y += fm.height();
    }
    return path;
}

qreal counterRadius(const Annotation &a)
{
    return 11.0 + a.width * 1.4;
}

QPainterPath arrowPath(const QPointF &from, const QPointF &to, qreal width, ArrowHeads heads, ArrowStyle style)
{
    QPainterPath path;
    path.setFillRule(Qt::WindingFill);
    const qreal len = QLineF(from, to).length();
    if (len < 0.5)
        return path;

    const QPointF d = (to - from) / len;
    const QPointF n(-d.y(), d.x());
    const bool headEnd = heads != ArrowHeads::None;
    const bool headStart = heads == ArrowHeads::Both;
    const qreal headLen = qMin(len * (headStart ? 0.42 : 0.8), qMax(14.0, width * 4.2));
    const qreal headHalf = headLen * 0.56;
    const bool tapered = style == ArrowStyle::Tapered && !headStart && headEnd;
    const qreal endHalf = width * 0.5;
    const qreal startHalf = tapered ? qMax(0.8, width * 0.22) : width * 0.5;

    const QPointF a = headStart ? from + d * headLen * 0.78 : from;
    const QPointF b = headEnd ? to - d * headLen * 0.78 : to;

    QPolygonF shaft;
    shaft << a + n * startHalf << b + n * endHalf << b - n * endHalf << a - n * startHalf;
    path.addPolygon(shaft);
    path.closeSubpath();
    if (!headStart)
        path.addEllipse(from, startHalf, startHalf);
    if (!headEnd)
        path.addEllipse(to, endHalf, endHalf);
    if (headEnd)
        addHead(path, to, d, n, headLen, headHalf);
    if (headStart)
        addHead(path, from, -d, -n, headLen, headHalf);
    return path;
}

QPainterPath smoothPath(const QVector<QPointF> &pts, bool smooth)
{
    QPainterPath path;
    if (pts.isEmpty())
        return path;
    path.moveTo(pts.first());
    if (pts.size() == 1) {
        path.lineTo(pts.first() + QPointF(0.01, 0.01));
        return path;
    }
    if (!smooth) {
        for (int i = 1; i < pts.size(); ++i)
            path.lineTo(pts[i]);
        return path;
    }
    for (int i = 1; i < pts.size(); ++i) {
        const QPointF mid = (pts[i - 1] + pts[i]) / 2.0;
        path.quadTo(pts[i - 1], mid);
    }
    path.lineTo(pts.last());
    return path;
}

// ---------------------------------------------------------------------------
// Options
// ---------------------------------------------------------------------------

QStringList Annotation::optionKeys(Tool tool)
{
    switch (tool) {
    case Tool::Arrow: return {QStringLiteral("arrowHeads"), QStringLiteral("arrowStyle"), QStringLiteral("shadow")};
    case Tool::Text:
        return {QStringLiteral("textStyle"), QStringLiteral("outline"), QStringLiteral("shadow"),
                QStringLiteral("bold"), QStringLiteral("italic")};
    case Tool::Rect:
        return {QStringLiteral("fill"), QStringLiteral("dashed"), QStringLiteral("cornerRadius"),
                QStringLiteral("shadow")};
    case Tool::Ellipse: return {QStringLiteral("fill"), QStringLiteral("dashed"), QStringLiteral("shadow")};
    case Tool::Pen: return {QStringLiteral("smooth"), QStringLiteral("shadow")};
    case Tool::Highlighter: return {QStringLiteral("opacity"), QStringLiteral("flatCap")};
    case Tool::Blur: return {QStringLiteral("blurMode"), QStringLiteral("intensity")};
    case Tool::Counter: return {QStringLiteral("counterOutline"), QStringLiteral("shadow")};
    case Tool::Line: return {QStringLiteral("dashed"), QStringLiteral("shadow")};
    case Tool::None: break;
    }
    return {};
}

QVariant Annotation::option(const QString &key) const
{
    if (key == QLatin1String("shadow")) return shadow;
    if (key == QLatin1String("arrowHeads")) return int(arrowHeads);
    if (key == QLatin1String("arrowStyle")) return int(arrowStyle);
    if (key == QLatin1String("fill")) return int(fill);
    if (key == QLatin1String("dashed")) return dashed;
    if (key == QLatin1String("cornerRadius")) return cornerRadius;
    if (key == QLatin1String("outline")) return outline;
    if (key == QLatin1String("bold")) return bold;
    if (key == QLatin1String("italic")) return italic;
    if (key == QLatin1String("smooth")) return smooth;
    if (key == QLatin1String("opacity")) return opacity;
    if (key == QLatin1String("flatCap")) return flatCap;
    if (key == QLatin1String("blurMode")) return int(blurMode);
    if (key == QLatin1String("intensity")) return intensity;
    if (key == QLatin1String("counterOutline")) return counterOutline;
    if (key == QLatin1String("textStyle")) return int(textStyle);
    return {};
}

bool Annotation::setOption(const QString &key, const QVariant &v)
{
    if (!v.isValid())
        return false;
    if (key == QLatin1String("shadow")) shadow = v.toBool();
    else if (key == QLatin1String("arrowHeads")) arrowHeads = ArrowHeads(qBound(0, v.toInt(), 2));
    else if (key == QLatin1String("arrowStyle")) arrowStyle = ArrowStyle(qBound(0, v.toInt(), 1));
    else if (key == QLatin1String("fill")) fill = FillMode(qBound(0, v.toInt(), 2));
    else if (key == QLatin1String("dashed")) dashed = v.toBool();
    else if (key == QLatin1String("cornerRadius")) cornerRadius = qBound(0.0, v.toReal(), 60.0);
    else if (key == QLatin1String("outline")) outline = qBound(0.0, v.toReal(), 3.0);
    else if (key == QLatin1String("bold")) bold = v.toBool();
    else if (key == QLatin1String("italic")) italic = v.toBool();
    else if (key == QLatin1String("smooth")) smooth = v.toBool();
    else if (key == QLatin1String("opacity")) opacity = qBound(0.1, v.toReal(), 0.9);
    else if (key == QLatin1String("flatCap")) flatCap = v.toBool();
    else if (key == QLatin1String("blurMode")) blurMode = BlurMode(qBound(0, v.toInt(), 1));
    else if (key == QLatin1String("intensity")) intensity = qBound(3.0, v.toReal(), 40.0);
    else if (key == QLatin1String("counterOutline")) counterOutline = v.toBool();
    else if (key == QLatin1String("textStyle")) textStyle = TextStyle(qBound(0, v.toInt(), 2));
    else return false;
    return true;
}

void Annotation::copyOptionsFrom(const Annotation &o)
{
    shadow = o.shadow;
    arrowHeads = o.arrowHeads;
    arrowStyle = o.arrowStyle;
    fill = o.fill;
    dashed = o.dashed;
    cornerRadius = o.cornerRadius;
    outline = o.outline;
    bold = o.bold;
    italic = o.italic;
    smooth = o.smooth;
    opacity = o.opacity;
    flatCap = o.flatCap;
    blurMode = o.blurMode;
    intensity = o.intensity;
    counterOutline = o.counterOutline;
}

// ---------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------

QRectF Annotation::bounds() const
{
    switch (type) {
    case Tool::Arrow: {
        const qreal m = qMax(14.0, width * 4.2) * 0.6;
        return QRectF(p1, p2).normalized().adjusted(-m, -m, m, m);
    }
    case Tool::Line:
        return QRectF(p1, p2).normalized().adjusted(-width / 2, -width / 2, width / 2, width / 2);
    case Tool::Rect:
    case Tool::Ellipse:
        return rect().adjusted(-width / 2, -width / 2, width / 2, width / 2);
    case Tool::Blur:
        return rect();
    case Tool::Pen:
    case Tool::Highlighter: {
        const qreal w = (type == Tool::Highlighter ? width * kHighlighterFactor : width) / 2;
        return smoothPath(points, smooth).boundingRect().adjusted(-w, -w, w, w);
    }
    case Tool::Text:
        return textBox(*this);
    case Tool::Counter: {
        const qreal r = counterRadius(*this) + 2;
        return QRectF(p1 - QPointF(r, r), QSizeF(2 * r, 2 * r));
    }
    case Tool::None: break;
    }
    return {};
}

bool Annotation::hitTest(const QPointF &pt, qreal tol) const
{
    switch (type) {
    case Tool::Arrow: {
        QPainterPath line;
        line.moveTo(p1);
        line.lineTo(p2);
        return strokeOf(line, width + 2 * tol).contains(pt) || arrowPath(p1, p2, width, arrowHeads, arrowStyle).contains(pt);
    }
    case Tool::Line: {
        QPainterPath line;
        line.moveTo(p1);
        line.lineTo(p2);
        return strokeOf(line, width + 2 * tol).contains(pt);
    }
    case Tool::Rect:
        return fill != FillMode::None ? rect().adjusted(-tol, -tol, tol, tol).contains(pt)
                                      : strokeOf(rectPath(*this), width + 2 * tol).contains(pt);
    case Tool::Ellipse:
        return fill != FillMode::None ? ellipsePath(*this).contains(pt) || strokeOf(ellipsePath(*this), width + 2 * tol).contains(pt)
                                      : strokeOf(ellipsePath(*this), width + 2 * tol).contains(pt);
    case Tool::Blur: return rect().adjusted(-tol, -tol, tol, tol).contains(pt);
    case Tool::Pen: return strokeOf(smoothPath(points, smooth), width + 2 * tol).contains(pt);
    case Tool::Highlighter: return strokeOf(smoothPath(points, smooth), width * kHighlighterFactor + 2 * tol).contains(pt);
    case Tool::Text: return textBox(*this).adjusted(-tol, -tol, tol, tol).contains(pt);
    case Tool::Counter: return QLineF(p1, pt).length() <= counterRadius(*this) + tol;
    case Tool::None: break;
    }
    return false;
}

void Annotation::translate(const QPointF &delta)
{
    p1 += delta;
    p2 += delta;
    for (QPointF &p : points)
        p += delta;
}

void Annotation::normalize()
{
    if (type == Tool::Rect || type == Tool::Ellipse || type == Tool::Blur) {
        const QRectF r = rect();
        p1 = r.topLeft();
        p2 = r.bottomRight();
    }
}

// ---------------------------------------------------------------------------
// Painting
// ---------------------------------------------------------------------------

void paintAnnotation(QPainter &p, const Annotation &a, const RenderContext &ctx)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    const QColor shadow(0, 0, 0, 60);

    switch (a.type) {
    case Tool::Arrow: {
        const QPainterPath path = arrowPath(a.p1, a.p2, a.width, a.arrowHeads, a.arrowStyle);
        if (path.isEmpty())
            break;
        if (a.shadow)
            p.fillPath(path.translated(0, qMax(1.0, a.width * 0.3)), shadow);
        p.setPen(QPen(a.color, qMax(1.0, a.width * 0.3), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(a.color);
        p.drawPath(path);
        break;
    }
    case Tool::Line: {
        if (QLineF(a.p1, a.p2).length() < 0.5)
            break;
        QPainterPath path;
        path.moveTo(a.p1);
        path.lineTo(a.p2);
        p.setBrush(Qt::NoBrush);
        if (a.shadow) {
            QPen sh = strokePen(a, withAlpha(Qt::black, 55));
            p.setPen(sh);
            p.drawPath(path.translated(0, qMax(1.0, a.width * 0.25)));
        }
        QPen pen = strokePen(a, a.color);
        if (!a.dashed)
            pen.setCapStyle(Qt::RoundCap);
        p.setPen(pen);
        p.drawPath(path);
        break;
    }
    case Tool::Rect:
    case Tool::Ellipse: {
        const QPainterPath path = a.type == Tool::Rect ? rectPath(a) : ellipsePath(a);
        if (a.shadow) {
            p.setBrush(a.fill == FillMode::None ? QBrush(Qt::NoBrush) : QBrush(withAlpha(Qt::black, 40)));
            p.setPen(QPen(withAlpha(Qt::black, 55), a.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPath(path.translated(0, qMax(1.0, a.width * 0.25)));
        }
        switch (a.fill) {
        case FillMode::None: p.setBrush(Qt::NoBrush); break;
        case FillMode::Translucent: p.setBrush(withAlpha(a.color, 64)); break;
        case FillMode::Solid: p.setBrush(a.color); break;
        }
        p.setPen(strokePen(a, a.color));
        p.drawPath(path);
        break;
    }
    case Tool::Pen: {
        const QPainterPath path = smoothPath(a.points, a.smooth);
        p.setBrush(Qt::NoBrush);
        if (a.shadow) {
            p.setPen(QPen(withAlpha(Qt::black, 45), a.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPath(path.translated(0, qMax(1.0, a.width * 0.25)));
        }
        p.setPen(QPen(a.color, a.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(path);
        break;
    }
    case Tool::Highlighter: {
        p.setCompositionMode(QPainter::CompositionMode_Multiply);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(withAlpha(a.color, qRound(a.opacity * 255)), a.width * kHighlighterFactor, Qt::SolidLine,
                      a.flatCap ? Qt::FlatCap : Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(smoothPath(a.points, a.smooth));
        break;
    }
    case Tool::Blur: {
        const QRectF r = a.rect();
        if (!ctx.screen || ctx.screen->isNull() || r.isEmpty())
            break;
        const qreal s = ctx.imageScale;
        const QRect src = QRectF(r.topLeft() * s, r.size() * s).toAlignedRect().intersected(ctx.screen->rect());
        if (src.isEmpty())
            break;
        const QRectF target(QPointF(src.topLeft()) / s, QSizeF(src.size()) / s);
        QPainterPath clip;
        clip.addRoundedRect(target, 4, 4);
        p.setClipPath(clip, Qt::IntersectClip);
        p.setRenderHint(QPainter::SmoothPixmapTransform, a.blurMode != BlurMode::Pixelate);
        p.drawImage(target, cachedEffect(*ctx.screen, src, a.blurMode, a.intensity * s));
        break;
    }
    case Tool::Text: {
        if (a.text.isEmpty())
            break;
        const QPainterPath path = textPath(a);
        const QColor contrast = contrastColor(a.color);
        const qreal drop = qMax(1.0, a.fontSize * 0.05);
        if (a.textStyle == TextStyle::Background) {
            const QRectF box = textBox(a);
            const qreal radius = a.fontSize * 0.34;
            p.setPen(Qt::NoPen);
            if (a.shadow) {
                p.setBrush(withAlpha(Qt::black, 55));
                p.drawRoundedRect(box.translated(0, drop), radius, radius);
            }
            p.setBrush(a.color);
            p.drawRoundedRect(box, radius, radius);
            p.fillPath(path, contrast);
        } else if (a.textStyle == TextStyle::Outline && a.outline > 0.01) {
            const qreal ow = qMax(1.0, a.fontSize * 0.075 * a.outline);
            if (a.shadow)
                p.strokePath(path.translated(0, ow * 0.6 + drop * 0.5),
                             QPen(withAlpha(Qt::black, 70), ow * 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.strokePath(path, QPen(contrast, ow * 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.fillPath(path, a.color);
        } else {
            if (a.shadow)
                p.fillPath(path.translated(0, drop), withAlpha(Qt::black, 80));
            p.fillPath(path, a.color);
        }
        break;
    }
    case Tool::Counter: {
        const qreal r = counterRadius(a);
        const QColor contrast = contrastColor(a.color);
        p.setPen(Qt::NoPen);
        if (a.shadow) {
            p.setBrush(shadow);
            p.drawEllipse(a.p1 + QPointF(0, 1.5), r + 2, r + 2);
        }
        QColor digitColor = contrast;
        if (a.counterOutline) {
            p.setBrush(contrast);
            p.drawEllipse(a.p1, r + 2, r + 2);
            p.setBrush(contrast);
            p.setPen(QPen(a.color, qMax(2.0, r * 0.16)));
            p.drawEllipse(a.p1, r - r * 0.08, r - r * 0.08);
            digitColor = a.color;
        } else {
            p.setBrush(contrast);
            p.drawEllipse(a.p1, r + 2, r + 2);
            p.setBrush(a.color);
            p.drawEllipse(a.p1, r, r);
        }
        QFont f = textFont(r * 1.15);
        f.setWeight(QFont::Bold);
        QPainterPath digits;
        digits.addText(0, 0, f, QString::number(a.number));
        digits.translate(a.p1 - digits.boundingRect().center());
        p.fillPath(digits, digitColor);
        break;
    }
    case Tool::None: break;
    }
    p.restore();
}

} // namespace fp
