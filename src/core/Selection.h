#pragma once

#include <QPainterPath>
#include <QRectF>
#include <QVector>

namespace fp {

// Order matters: mirrors EditorItem::ShapeKind exposed to QML.
enum class SelShape { Rect = 0, Ellipse, Lasso, Polygon };

// A capture region. Free-form shapes keep their points normalised to the
// bounding rect, so resizing the rect scales the shape naturally.
struct Selection
{
    SelShape shape = SelShape::Rect;
    QRectF rect;
    QVector<QPointF> norm;

    bool isFreeForm() const { return shape == SelShape::Lasso || shape == SelShape::Polygon; }
    bool isValid() const;
    QPainterPath path() const;
    QVector<QPointF> pointsIn(const QRectF &target) const; // target may be un-normalised (flipped)

    static Selection fromRect(SelShape shape, const QRectF &rect);
    static Selection fromPoints(SelShape shape, const QVector<QPointF> &points);
    // Resize by dragging one of the 8 bounding-box handles (0 = top-left, clockwise).
    static Selection resized(const Selection &from, int handle, const QPointF &pos);
};

} // namespace fp
