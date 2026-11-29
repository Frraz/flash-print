#pragma once

#include <QColor>
#include <QFont>
#include <QPainterPath>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QVariant>
#include <QVector>

class QPainter;
class QImage;

namespace fp {

// Order matters: mirrors EditorItem::ToolKind exposed to QML.
// New tools go at the end: the index is persisted (last used tool).
enum class Tool { None = 0, Arrow, Text, Rect, Ellipse, Pen, Highlighter, Blur, Counter, Line };
constexpr Tool kLastTool = Tool::Line;
// Tools defined by two end points (p1 → p2).
constexpr bool isLineLike(Tool t) { return t == Tool::Arrow || t == Tool::Line; }
enum class TextStyle { Outline = 0, Background, Plain };
enum class ArrowHeads { End = 0, Both, None };
enum class ArrowStyle { Tapered = 0, Uniform };
enum class FillMode { None = 0, Translucent, Solid };
enum class BlurMode { Pixelate = 0, Gaussian };

struct Annotation
{
    Tool type = Tool::None;
    QColor color = QColor(255, 59, 48);
    qreal width = 5;            // stroke width (logical px)
    QPointF p1, p2;             // arrow ends / rect corners / text top-left / counter centre
    QVector<QPointF> points;    // pen & highlighter
    QString text;
    qreal fontSize = 24;
    TextStyle textStyle = TextStyle::Outline;
    int number = 1;

    // Per-tool options (see optionKeys())
    bool shadow = true;
    ArrowHeads arrowHeads = ArrowHeads::End;
    ArrowStyle arrowStyle = ArrowStyle::Tapered;
    FillMode fill = FillMode::None;
    bool dashed = false;
    qreal cornerRadius = 6;
    qreal outline = 1.0;        // text outline thickness multiplier
    bool bold = true;
    bool italic = false;
    bool smooth = true;
    qreal opacity = 0.45;       // highlighter
    bool flatCap = false;       // highlighter
    BlurMode blurMode = BlurMode::Pixelate;
    qreal intensity = 10;       // pixel block / blur radius (logical px)
    bool counterOutline = false;

    QRectF rect() const { return QRectF(p1, p2).normalized(); }
    QRectF bounds() const;
    bool hitTest(const QPointF &pt, qreal tolerance) const;
    void translate(const QPointF &delta);
    void normalize();           // rect-like: p1 = top-left, p2 = bottom-right

    // Generic option access, used by the tool-options UI and persistence.
    QVariant option(const QString &key) const;
    bool setOption(const QString &key, const QVariant &value);
    static QStringList optionKeys(Tool tool);
    void copyOptionsFrom(const Annotation &other);
};

struct RenderContext
{
    const QImage *screen = nullptr; // original (un-annotated) capture, physical pixels
    qreal imageScale = 1.0;         // physical pixels per logical pixel
};

void paintAnnotation(QPainter &p, const Annotation &a, const RenderContext &ctx);
// Pixelate/blur results are cached while editing; frees them (after a capture closes).
void clearEffectCache();

// Text helpers (shared with the inline QML text editor so both line up exactly)
QFont textFont(qreal pixelSize, bool bold = true, bool italic = false);
QFont textFont(const Annotation &a);
QPointF textPadding(const Annotation &a);
QPointF textOrigin(const Annotation &a);   // top-left of the first line
QRectF textBox(const Annotation &a);
QPainterPath textPath(const Annotation &a);
qreal counterRadius(const Annotation &a);

QColor contrastColor(const QColor &c);
QPainterPath arrowPath(const QPointF &from, const QPointF &to, qreal width,
                       ArrowHeads heads = ArrowHeads::End, ArrowStyle style = ArrowStyle::Tapered);
QPainterPath smoothPath(const QVector<QPointF> &points, bool smooth = true);

} // namespace fp
