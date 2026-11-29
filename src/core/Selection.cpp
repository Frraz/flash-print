#include "core/Selection.h"

#include <QPolygonF>

namespace fp {

bool Selection::isValid() const
{
    if (rect.width() < 2 || rect.height() < 2)
        return false;
    return !isFreeForm() || norm.size() >= 3;
}

QVector<QPointF> Selection::pointsIn(const QRectF &target) const
{
    QVector<QPointF> out;
    out.reserve(norm.size());
    for (const QPointF &n : norm)
        out.append(QPointF(target.left() + n.x() * target.width(), target.top() + n.y() * target.height()));
    return out;
}

QPainterPath Selection::path() const
{
    QPainterPath p;
    switch (shape) {
    case SelShape::Rect: p.addRect(rect); break;
    case SelShape::Ellipse: p.addEllipse(rect); break;
    case SelShape::Lasso:
    case SelShape::Polygon:
        if (norm.size() >= 2) {
            p.addPolygon(QPolygonF(pointsIn(rect)));
            p.closeSubpath();
        }
        break;
    }
    return p;
}

Selection Selection::fromRect(SelShape shape, const QRectF &rect)
{
    Selection s;
    s.shape = (shape == SelShape::Ellipse) ? SelShape::Ellipse : SelShape::Rect;
    s.rect = rect.normalized();
    return s;
}

Selection Selection::fromPoints(SelShape shape, const QVector<QPointF> &points)
{
    Selection s;
    s.shape = shape;
    if (points.isEmpty())
        return s;
    s.rect = QPolygonF(points).boundingRect();
    const qreal w = qMax<qreal>(s.rect.width(), 1e-6);
    const qreal h = qMax<qreal>(s.rect.height(), 1e-6);
    s.norm.reserve(points.size());
    for (const QPointF &p : points)
        s.norm.append(QPointF((p.x() - s.rect.left()) / w, (p.y() - s.rect.top()) / h));
    return s;
}

Selection Selection::resized(const Selection &from, int handle, const QPointF &pos)
{
    const QRectF r = from.rect;
    qreal l = r.left(), t = r.top(), rt = r.right(), b = r.bottom();
    switch (handle) {
    case 0: l = pos.x(); t = pos.y(); break;
    case 1: t = pos.y(); break;
    case 2: rt = pos.x(); t = pos.y(); break;
    case 3: rt = pos.x(); break;
    case 4: rt = pos.x(); b = pos.y(); break;
    case 5: b = pos.y(); break;
    case 6: l = pos.x(); b = pos.y(); break;
    case 7: l = pos.x(); break;
    default: return from;
    }
    const QRectF target(QPointF(l, t), QPointF(rt, b)); // may be flipped
    if (from.isFreeForm())
        return fromPoints(from.shape, from.pointsIn(target));
    return fromRect(from.shape, target);
}

} // namespace fp
