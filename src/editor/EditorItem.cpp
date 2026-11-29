#include "editor/EditorItem.h"

#include <QCursor>
#include <QFontInfo>
#include <QLineF>
#include <QPainter>
#include <QPainterPath>
#include <QSettings>
#include <QtMath>

#include "app/Settings.h"
#include "core/Render.h"
#include "core/ToolbarLayout.h"

using namespace fp;

namespace {

constexpr qreal kHandleHit = 11.0;
constexpr int kMaxUndo = 100;
const QColor kInk(18, 18, 22);          // dark contrast line
const QColor kPaper(255, 255, 255);     // light contrast line

QVector<QPointF> rectHandles(const QRectF &r)
{
    return {r.topLeft(), {r.center().x(), r.top()}, r.topRight(), {r.right(), r.center().y()},
            r.bottomRight(), {r.center().x(), r.bottom()}, r.bottomLeft(), {r.left(), r.center().y()}};
}

int handleAt(const QVector<QPointF> &handles, const QPointF &pos, qreal tol)
{
    int best = -1;
    qreal bestDist = tol;
    for (int i = 0; i < handles.size(); ++i) {
        const qreal d = QLineF(handles[i], pos).length();
        if (d <= bestDist) {
            bestDist = d;
            best = i;
        }
    }
    return best;
}

QPointF constrain45(const QPointF &from, const QPointF &to)
{
    QLineF l(from, to);
    l.setAngle(qRound(l.angle() / 45.0) * 45.0);
    return l.p2();
}

QPointF constrainSquare(const QPointF &from, const QPointF &to)
{
    const QPointF d = to - from;
    const qreal s = qMax(qAbs(d.x()), qAbs(d.y()));
    return from + QPointF(d.x() < 0 ? -s : s, d.y() < 0 ? -s : s);
}

bool isRectLike(Tool t)
{
    return t == Tool::Rect || t == Tool::Ellipse || t == Tool::Blur;
}

bool isFreehand(Tool t)
{
    return t == Tool::Pen || t == Tool::Highlighter;
}

} // namespace

EditorItem::EditorItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton);
    setAcceptHoverEvents(true);
    setFlag(ItemIsFocusScope, false);
    setOpaquePainting(true);
    setAntialiasing(true);
    setCursor(Qt::CrossCursor);
    loadStyle();
    loadToolOptions();
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

void EditorItem::setScreenImage(const QImage &image)
{
    m_screen = image.convertToFormat(QImage::Format_RGB32);
    m_screen.setDevicePixelRatio(1.0);
    // Overall brightness drives the adaptive dimming.
    qreal sum = 0;
    int n = 0;
    if (!m_screen.isNull()) {
        const int stepX = qMax(1, m_screen.width() / 48), stepY = qMax(1, m_screen.height() / 32);
        for (int y = stepY / 2; y < m_screen.height(); y += stepY) {
            const QRgb *line = reinterpret_cast<const QRgb *>(m_screen.constScanLine(y));
            for (int x = stepX / 2; x < m_screen.width(); x += stepX, ++n)
                sum += (0.2126 * qRed(line[x]) + 0.7152 * qGreen(line[x]) + 0.0722 * qBlue(line[x])) / 255.0;
        }
    }
    m_screenLuminance = n ? sum / n : 0.5;
    ++m_screenRevision;
    emit screenChanged();
    update();
}

void EditorItem::clearScreenImage()
{
    m_screen = QImage();
}

qreal EditorItem::imageScale() const
{
    if (m_screen.isNull() || width() <= 0)
        return 1.0;
    return m_screen.width() / width();
}

QImage EditorItem::renderResult() const
{
    if (!m_hasSel)
        return {};
    return renderSelection(m_screen, imageScale(), m_sel, m_anns);
}

void EditorItem::reset()
{
    m_sel = Selection();
    m_hasSel = false;
    m_anns.clear();
    m_build.clear();
    m_selectedAnn = -1;
    m_drawingIndex = -1;
    const bool wasEditing = m_editingIndex >= 0;
    m_editingIndex = -1;
    m_undo.clear();
    m_redo.clear();
    m_counterFloor = 0;
    m_windows.clear();
    m_hoverWindow = -1;
    m_showMagnifier = Settings::instance()->showMagnifier();
    // A region shape hidden from the toolbar can't be switched back: use the rectangle.
    if (!Settings::instance()->isToolbarItemShown(fp::regionItemId(int(m_selShape)))) {
        m_selShape = SelShape::Rect;
        emit selectionShapeChanged();
    }
    m_tool = Settings::instance()->rememberLastTool()
                 ? Tool(qBound(0, QSettings().value(QStringLiteral("style/lastTool"), 0).toInt(), int(kLastTool)))
                 : Tool::None;
    setDrag(Drag::None);
    setCursor(Qt::CrossCursor);
    if (wasEditing)
        emit textEditEnded();
    emit toolChanged();
    emit selectionChanged();
    emit historyChanged();
    emit annotationSelectionChanged();
    emit editingChanged();
    emit optionsChanged();
    update();
}

void EditorItem::loadDemo()
{
    reset();
    const QRectF full = boundingRect();
    m_sel = Selection::fromRect(SelShape::Rect, QRectF(full.width() * 0.18, full.height() * 0.16,
                                                       full.width() * 0.56, full.height() * 0.54));
    m_hasSel = true;
    const QRectF r = m_sel.rect;

    Annotation arrow;
    arrow.type = Tool::Arrow;
    arrow.color = QColor(255, 59, 48);
    arrow.width = 6;
    arrow.p1 = r.topLeft() + QPointF(r.width() * 0.12, r.height() * 0.18);
    arrow.p2 = r.topLeft() + QPointF(r.width() * 0.42, r.height() * 0.46);
    m_anns << arrow;

    Annotation text;
    text.type = Tool::Text;
    text.color = QColor(255, 59, 48);
    text.fontSize = 34;
    text.text = QStringLiteral("Click here!");
    text.p1 = r.topLeft() + QPointF(r.width() * 0.05, r.height() * 0.04);
    m_anns << text;

    Annotation box;
    box.type = Tool::Rect;
    box.color = QColor(10, 132, 255);
    box.width = 5;
    box.p1 = r.topLeft() + QPointF(r.width() * 0.46, r.height() * 0.42);
    box.p2 = r.topLeft() + QPointF(r.width() * 0.86, r.height() * 0.66);
    m_anns << box;

    Annotation label;
    label.type = Tool::Text;
    label.color = QColor(10, 132, 255);
    label.fontSize = 22;
    label.textStyle = TextStyle::Background;
    label.text = QStringLiteral("Editable text");
    label.p1 = r.topLeft() + QPointF(r.width() * 0.52, r.height() * 0.72);
    m_anns << label;

    for (int i = 0; i < 2; ++i) {
        Annotation c;
        c.type = Tool::Counter;
        c.color = QColor(52, 199, 89);
        c.width = 5;
        c.number = i + 1;
        c.p1 = r.topLeft() + QPointF(r.width() * (0.84 + i * 0.06), r.height() * 0.12);
        m_anns << c;
    }

    m_tool = Tool::Arrow;
    emit toolChanged();
    emit selectionChanged();
    selectAnnotation(2);
}

void EditorItem::setDemoContent(const QRectF &selection, const QVector<Annotation> &annotations, int tool,
                                int selected)
{
    reset();
    m_sel = Selection::fromRect(SelShape::Rect, selection);
    m_hasSel = true;
    m_anns = annotations;
    m_tool = Tool(qBound(0, tool, int(kLastTool)));
    emit toolChanged();
    emit selectionChanged();
    selectAnnotation(selected);
    update();
}

void EditorItem::setTool(int tool)
{
    const Tool t = Tool(qBound(0, tool, int(kLastTool)));
    finishTextEdit();
    if (m_drag == Drag::PolygonBuild)
        cancelBuild();
    selectAnnotation(-1);
    if (t == m_tool)
        return;
    m_tool = t;
    QSettings().setValue(QStringLiteral("style/lastTool"), int(t));
    emit toolChanged();
    emit optionsChanged();
    updateCursorShape(m_cursor);
    update();
}

void EditorItem::setSelectionShape(int shape)
{
    const SelShape s = SelShape(qBound(0, shape, int(SelShape::Polygon)));
    if (s == m_selShape && (!m_hasSel || m_sel.shape == s))
        return;
    finishTextEdit();
    m_selShape = s;
    if (m_hasSel && m_sel.shape != s) {
        pushUndo();
        if (s == SelShape::Rect || s == SelShape::Ellipse) {
            m_sel = Selection::fromRect(s, m_sel.rect);
        } else {
            // Free-form shapes need to be drawn: clear the region so the next drag draws one.
            m_sel = Selection();
            m_hasSel = false;
        }
        emit selectionChanged();
    }
    m_tool = Tool::None;
    emit toolChanged();
    emit selectionShapeChanged();
    saveStyle();
    update();
}

template<typename Fn>
void EditorItem::applyToSelected(Fn fn)
{
    if (m_selectedAnn < 0 || m_selectedAnn >= m_anns.size())
        return;
    pushUndo();
    fn(m_anns[m_selectedAnn]);
    if (m_editingIndex >= 0)
        emit editingChanged();
    update();
}

void EditorItem::setColor(const QColor &color)
{
    if (!color.isValid())
        return;
    m_color = color;
    applyToSelected([&](Annotation &a) { a.color = color; });
    saveStyle();
    emit styleChanged();
}

void EditorItem::setStrokeWidth(qreal width)
{
    m_strokeWidth = qBound(1.0, width, 40.0);
    if (m_selectedAnn >= 0 && m_anns[m_selectedAnn].type != Tool::Text)
        applyToSelected([&](Annotation &a) { a.width = m_strokeWidth; });
    saveStyle();
    emit styleChanged();
}

void EditorItem::setFontSize(qreal size)
{
    m_fontSize = qBound(8.0, size, 200.0);
    if (m_selectedAnn >= 0 && m_anns[m_selectedAnn].type == Tool::Text)
        applyToSelected([&](Annotation &a) { a.fontSize = m_fontSize; });
    saveStyle();
    emit styleChanged();
}

void EditorItem::setTextStyle(int style)
{
    m_textStyle = TextStyle(qBound(0, style, int(TextStyle::Plain)));
    if (m_selectedAnn >= 0 && m_anns[m_selectedAnn].type == Tool::Text)
        applyToSelected([&](Annotation &a) { a.textStyle = m_textStyle; });
    saveStyle();
    emit styleChanged();
}

int EditorItem::selectedType() const
{
    return (m_selectedAnn >= 0 && m_selectedAnn < m_anns.size()) ? int(m_anns[m_selectedAnn].type) : -1;
}

QPointF EditorItem::textOrigin() const
{
    if (m_editingIndex < 0 || m_editingIndex >= m_anns.size())
        return {};
    return fp::textOrigin(m_anns[m_editingIndex]);
}

QString EditorItem::fontFamily() const
{
    return QFontInfo(textFont(24)).family();
}

void EditorItem::undo()
{
    finishTextEdit();
    if (m_undo.isEmpty())
        return;
    m_redo.append(currentState());
    restore(m_undo.takeLast());
    emit historyChanged();
}

void EditorItem::redo()
{
    finishTextEdit();
    if (m_redo.isEmpty())
        return;
    m_undo.append(currentState());
    restore(m_redo.takeLast());
    emit historyChanged();
}

void EditorItem::deleteSelected()
{
    if (m_selectedAnn < 0 || m_editingIndex >= 0)
        return;
    pushUndo();
    m_anns.removeAt(m_selectedAnn);
    selectAnnotation(-1);
}

void EditorItem::selectAll()
{
    finishTextEdit();
    pushUndo();
    m_sel = Selection::fromRect(SelShape::Rect, boundingRect());
    m_hasSel = true;
    emit selectionStarted();
    emit selectionChanged();
    update();
}

void EditorItem::clearSelection()
{
    if (!m_hasSel && m_anns.isEmpty())
        return;
    m_sel = Selection();
    m_hasSel = false;
    m_anns.clear();
    m_selectedAnn = -1;
    emit selectionChanged();
    emit annotationSelectionChanged();
    update();
}

void EditorItem::requestCopy()
{
    finishTextEdit();
    if (m_hasSel)
        emit copyRequested();
}

void EditorItem::requestSave()
{
    finishTextEdit();
    if (m_hasSel)
        emit saveRequested();
}

void EditorItem::requestClose()
{
    emit closeRequested();
}

void EditorItem::requestScrollCapture()
{
    finishTextEdit();
    // Scrolling captures grow a rectangle downwards; other shapes can't be stitched.
    if (!m_hasSel || m_sel.shape != SelShape::Rect || m_sel.rect.width() < 16 || m_sel.rect.height() < 16)
        return;
    emit scrollCaptureRequested(m_sel.rect);
}

void EditorItem::updateEditingText(const QString &text)
{
    if (m_editingIndex < 0 || m_editingIndex >= m_anns.size())
        return;
    const Chrome before = chrome();
    const QRectF old = annotationArea(m_editingIndex);
    m_anns[m_editingIndex].text = text;
    updateChanged(before, old | annotationArea(m_editingIndex));
}

void EditorItem::finishTextEdit()
{
    if (m_editingIndex < 0)
        return;
    const int i = m_editingIndex;
    m_editingIndex = -1;
    if (i < m_anns.size() && m_anns[i].text.trimmed().isEmpty()) {
        m_anns.removeAt(i);
        if (m_editingIsNew)
            dropLastUndo();
        m_selectedAnn = -1;
        emit annotationSelectionChanged();
    }
    emit editingChanged();
    emit textEditEnded();
    update();
}

// ---------------------------------------------------------------------------
// History
// ---------------------------------------------------------------------------

EditorItem::State EditorItem::currentState() const
{
    return {m_sel, m_hasSel, m_anns};
}

void EditorItem::pushUndo()
{
    m_undo.append(currentState());
    if (m_undo.size() > kMaxUndo)
        m_undo.removeFirst();
    m_redo.clear();
    emit historyChanged();
}

void EditorItem::dropLastUndo()
{
    if (!m_undo.isEmpty())
        m_undo.removeLast();
    emit historyChanged();
}

void EditorItem::revertLastUndo()
{
    if (m_undo.isEmpty())
        return;
    restore(m_undo.takeLast());
    emit historyChanged();
}

void EditorItem::restore(const State &state)
{
    m_sel = state.sel;
    m_hasSel = state.hasSel;
    m_anns = state.anns;
    m_selectedAnn = -1;
    emit selectionChanged();
    emit annotationSelectionChanged();
    update();
}

// ---------------------------------------------------------------------------
// Interaction helpers
// ---------------------------------------------------------------------------

void EditorItem::setDrag(Drag drag)
{
    const bool was = interacting();
    m_drag = drag;
    if (was != interacting())
        emit interactingChanged();
}

void EditorItem::beginNewSelection(const QPointF &pos)
{
    pushUndo();
    selectAnnotation(-1);
    emit selectionStarted();
    m_pressPos = pos;
    switch (m_selShape) {
    case SelShape::Rect:
    case SelShape::Ellipse:
        m_sel = Selection::fromRect(m_selShape, QRectF(pos, QSizeF(0, 0)));
        m_hasSel = false;
        setDrag(Drag::NewSelection);
        break;
    case SelShape::Lasso:
        m_build = {pos};
        m_hasSel = false;
        setDrag(Drag::Lasso);
        break;
    case SelShape::Polygon:
        m_build = {pos};
        m_hasSel = false;
        setDrag(Drag::PolygonBuild);
        break;
    }
    emit selectionChanged();
    update();
}

void EditorItem::finishPolygon()
{
    const Selection s = Selection::fromPoints(SelShape::Polygon, m_build);
    m_build.clear();
    setDrag(Drag::None);
    if (s.isValid()) {
        m_sel = s;
        m_hasSel = true;
        emit selectionChanged();
    } else {
        revertLastUndo();
    }
    update();
}

void EditorItem::cancelBuild()
{
    m_build.clear();
    setDrag(Drag::None);
    revertLastUndo();
    update();
}

void EditorItem::beginTextEdit(int index, bool isNew)
{
    if (index < 0 || index >= m_anns.size())
        return;
    if (!isNew)
        pushUndo();
    selectAnnotation(index);
    m_editingIndex = index;
    m_editingIsNew = isNew;
    emit editingChanged();
    emit textEditStarted(m_anns[index].text);
    update();
}

void EditorItem::selectAnnotation(int index)
{
    if (index >= m_anns.size())
        index = -1;
    if (index == m_selectedAnn)
        return;
    m_selectedAnn = index;
    if (index >= 0) {
        // Reflect the annotation's style in the toolbar.
        const Annotation &a = m_anns[index];
        m_color = a.color;
        if (a.type == Tool::Text) {
            m_fontSize = a.fontSize;
            m_textStyle = a.textStyle;
        } else {
            m_strokeWidth = a.width;
        }
        emit styleChanged();
    }
    emit annotationSelectionChanged();
    emit optionsChanged();
    update();
}

int EditorItem::annotationAt(const QPointF &pos) const
{
    for (int i = m_anns.size() - 1; i >= 0; --i) {
        if (m_anns[i].hitTest(pos, 5))
            return i;
    }
    return -1;
}

QVector<QPointF> EditorItem::annotationHandles(const Annotation &a) const
{
    if (isLineLike(a.type))
        return {a.p1, a.p2};
    if (isRectLike(a.type)) {
        const QRectF r = a.rect();
        return {r.topLeft(), r.topRight(), r.bottomRight(), r.bottomLeft()};
    }
    return {};
}

int EditorItem::nextCounter() const
{
    int n = 0;
    for (int i = qMin(m_counterFloor, int(m_anns.size())); i < m_anns.size(); ++i) {
        if (m_anns[i].type == Tool::Counter)
            n = qMax(n, m_anns[i].number);
    }
    return n + 1;
}

void EditorItem::nudge(qreal dx, qreal dy, bool resize)
{
    if (m_selectedAnn >= 0) {
        pushUndo();
        m_anns[m_selectedAnn].translate(QPointF(dx, dy));
    } else if (m_hasSel) {
        pushUndo();
        QRectF r = m_sel.rect;
        if (resize)
            r.setBottomRight(r.bottomRight() + QPointF(dx, dy));
        else
            r.translate(dx, dy);
        if (r.width() < 2 || r.height() < 2) {
            dropLastUndo();
            return;
        }
        if (m_sel.isFreeForm())
            m_sel = Selection::fromPoints(m_sel.shape, m_sel.pointsIn(r));
        else
            m_sel.rect = r;
        emit selectionChanged();
    }
    update();
}

bool EditorItem::magnifierVisible() const
{
    if (!m_hovering || m_screen.isNull() || !m_showMagnifier)
        return false;
    switch (m_drag) {
    case Drag::None: return !m_hasSel;
    case Drag::NewSelection:
    case Drag::Lasso:
    case Drag::PolygonBuild:
    case Drag::ResizeSelection: return true;
    default: return false;
    }
}

void EditorItem::updateCursorShape(const QPointF &pos)
{
    Qt::CursorShape shape = Qt::CrossCursor;
    if (m_hasSel && m_drag == Drag::None) {
        const bool inside = m_sel.path().contains(pos);
        const int selHandle = handleAt(rectHandles(m_sel.rect), pos, kHandleHit);
        if (m_selectedAnn >= 0 && handleAt(annotationHandles(m_anns[m_selectedAnn]), pos, kHandleHit) >= 0) {
            shape = Qt::PointingHandCursor;
        } else if (selHandle >= 0) {
            if (selHandle % 4 == 0)
                shape = Qt::SizeFDiagCursor;
            else if (selHandle % 4 == 2)
                shape = Qt::SizeBDiagCursor;
            else
                shape = (selHandle == 1 || selHandle == 5) ? Qt::SizeVerCursor : Qt::SizeHorCursor;
        } else if (!isFreehand(m_tool) && annotationAt(pos) >= 0) {
            shape = Qt::SizeAllCursor;
        } else if (m_tool == Tool::None && inside) {
            shape = Qt::SizeAllCursor;
        } else if (m_tool == Tool::Text && inside) {
            shape = Qt::IBeamCursor;
        }
    }
    if (cursor().shape() != shape)
        setCursor(shape);
}

// ---------------------------------------------------------------------------
// Events
// ---------------------------------------------------------------------------

void EditorItem::mousePressEvent(QMouseEvent *e)
{
    forceActiveFocus();
    const QPointF pos = e->position();
    m_cursor = pos;
    e->accept();

    if (e->button() == Qt::RightButton) {
        if (m_editingIndex >= 0)
            finishTextEdit();
        else if (m_drag == Drag::PolygonBuild || m_drag == Drag::Lasso)
            cancelBuild();
        else if (m_selectedAnn >= 0)
            selectAnnotation(-1);
        else if (m_hasSel) {
            pushUndo();
            clearSelection();
        } else
            requestClose();
        return;
    }
    if (e->button() != Qt::LeftButton)
        return;

    if (m_editingIndex >= 0) {
        finishTextEdit();
        return;
    }

    if (m_drag == Drag::PolygonBuild) {
        if (m_build.size() >= 3 && QLineF(m_build.first(), pos).length() <= kHandleHit)
            finishPolygon();
        else
            m_build.append(pos);
        update();
        return;
    }

    m_pressPos = pos;
    m_changed = false;

    if (!m_hasSel) {
        beginNewSelection(pos);
        return;
    }

    // 1. Handles of the selected annotation
    if (m_selectedAnn >= 0) {
        const int h = handleAt(annotationHandles(m_anns[m_selectedAnn]), pos, kHandleHit);
        if (h >= 0) {
            pushUndo();
            m_handle = h;
            m_dragStartAnn = m_anns[m_selectedAnn];
            setDrag(Drag::ResizeAnnotation);
            return;
        }
    }

    // 2. Handles of the capture region
    const QVector<QPointF> handles = rectHandles(m_sel.rect);
    const int sh = handleAt(handles, pos, kHandleHit);
    if (sh >= 0) {
        pushUndo();
        m_handle = sh;
        m_handleOffset = handles[sh] - pos;
        m_dragStartSel = m_sel;
        selectAnnotation(-1);
        setDrag(Drag::ResizeSelection);
        return;
    }

    // 3. Existing annotations: select & move (text tool edits text)
    if (!isFreehand(m_tool)) {
        const int idx = annotationAt(pos);
        if (idx >= 0) {
            if (m_tool == Tool::Text && m_anns[idx].type == Tool::Text) {
                beginTextEdit(idx, false);
                return;
            }
            selectAnnotation(idx);
            pushUndo();
            m_dragStartAnn = m_anns[idx];
            setDrag(Drag::MoveAnnotation);
            return;
        }
    }
    selectAnnotation(-1);

    const bool inside = m_sel.path().contains(pos);
    if (m_tool == Tool::None) {
        if (inside) {
            pushUndo();
            m_dragStartSel = m_sel;
            setDrag(Drag::MoveSelection);
        } else {
            beginNewSelection(pos);
        }
        return;
    }
    if (!inside)
        return;

    // 4. New annotation
    Annotation a = newAnnotation(pos);

    if (m_tool == Tool::Text) {
        pushUndo();
        const QFontMetricsF fm(textFont(a.fontSize));
        a.p1 = pos - textPadding(a) - QPointF(0, fm.height() / 2);
        m_anns.append(a);
        beginTextEdit(int(m_anns.size()) - 1, true);
        return;
    }
    if (m_tool == Tool::Counter) {
        pushUndo();
        a.number = nextCounter();
        m_anns.append(a);
        update();
        return;
    }
    if (isFreehand(m_tool))
        a.points = {pos};
    pushUndo();
    m_anns.append(a);
    m_drawingIndex = int(m_anns.size()) - 1;
    setDrag(Drag::DrawAnnotation);
    update();
}

void EditorItem::mouseMoveEvent(QMouseEvent *e)
{
    const QPointF pos = e->position();
    const bool shift = e->modifiers() & Qt::ShiftModifier;
    const Chrome before = chrome();
    const int annIndex = m_drag == Drag::DrawAnnotation ? m_drawingIndex
                       : (m_drag == Drag::MoveAnnotation || m_drag == Drag::ResizeAnnotation) ? m_selectedAnn : -1;
    const QRectF annBefore = annotationArea(annIndex);
    m_cursor = pos;
    m_hovering = true;

    switch (m_drag) {
    case Drag::NewSelection: {
        const QPointF end = shift ? constrainSquare(m_pressPos, pos) : pos;
        m_sel = Selection::fromRect(m_selShape, QRectF(m_pressPos, end));
        emit selectionChanged();
        break;
    }
    case Drag::Lasso:
        if (QLineF(m_build.last(), pos).length() > 1.5)
            m_build.append(pos);
        break;
    case Drag::MoveSelection: {
        QRectF r = m_dragStartSel.rect.translated(pos - m_pressPos);
        const QRectF full = boundingRect();
        if (r.width() <= full.width()) {
            r.moveLeft(qBound(full.left(), r.left(), full.right() - r.width()));
            r.moveTop(qBound(full.top(), r.top(), full.bottom() - r.height()));
        }
        m_sel = m_dragStartSel;
        if (m_sel.isFreeForm())
            m_sel = Selection::fromPoints(m_sel.shape, m_dragStartSel.pointsIn(r));
        else
            m_sel.rect = r;
        m_changed = true;
        emit selectionChanged();
        break;
    }
    case Drag::ResizeSelection:
        m_sel = Selection::resized(m_dragStartSel, m_handle, pos + m_handleOffset);
        m_changed = true;
        emit selectionChanged();
        break;
    case Drag::DrawAnnotation: {
        if (m_drawingIndex < 0 || m_drawingIndex >= m_anns.size())
            break;
        Annotation &a = m_anns[m_drawingIndex];
        if (isLineLike(a.type))
            a.p2 = shift ? constrain45(a.p1, pos) : pos;
        else if (isRectLike(a.type))
            a.p2 = shift ? constrainSquare(a.p1, pos) : pos;
        else if (isFreehand(a.type) && QLineF(a.points.last(), pos).length() > 1.0)
            a.points.append(pos);
        m_changed = true;
        break;
    }
    case Drag::MoveAnnotation: {
        Annotation a = m_dragStartAnn;
        a.translate(pos - m_pressPos);
        m_anns[m_selectedAnn] = a;
        m_changed = true;
        break;
    }
    case Drag::ResizeAnnotation: {
        Annotation a = m_dragStartAnn;
        if (isLineLike(a.type)) {
            const QPointF anchor = m_handle == 0 ? a.p2 : a.p1;
            const QPointF p = shift ? constrain45(anchor, pos) : pos;
            (m_handle == 0 ? a.p1 : a.p2) = p;
        } else {
            const QRectF r = m_dragStartAnn.rect();
            const QPointF corners[4] = {r.topLeft(), r.topRight(), r.bottomRight(), r.bottomLeft()};
            a.p1 = corners[(m_handle + 2) % 4];
            a.p2 = shift ? constrainSquare(a.p1, pos) : pos;
        }
        m_anns[m_selectedAnn] = a;
        m_changed = true;
        break;
    }
    case Drag::PolygonBuild:
    case Drag::None:
        break;
    }
    updateChanged(before, annBefore | annotationArea(annIndex));
}

void EditorItem::mouseReleaseEvent(QMouseEvent *e)
{
    e->accept();
    if (e->button() != Qt::LeftButton)
        return;

    switch (m_drag) {
    case Drag::NewSelection:
        if (m_sel.isValid() && m_sel.rect.width() >= 3 && m_sel.rect.height() >= 3) {
            m_hasSel = true;
        } else if (const int w = windowAt(e->position()); w >= 0) {
            // A click without dragging picks the window under the cursor.
            m_sel = Selection::fromRect(SelShape::Rect, m_windows[w]);
            m_hasSel = true;
        } else {
            m_sel = Selection();
            revertLastUndo();
        }
        break;
    case Drag::Lasso: {
        const Selection s = Selection::fromPoints(SelShape::Lasso, m_build);
        m_build.clear();
        if (s.isValid() && s.rect.width() >= 3 && s.rect.height() >= 3) {
            m_sel = s;
            m_hasSel = true;
        } else {
            revertLastUndo();
        }
        break;
    }
    case Drag::PolygonBuild:
        return; // keeps building until closed
    case Drag::MoveSelection:
    case Drag::ResizeSelection:
    case Drag::MoveAnnotation:
        if (!m_changed)
            dropLastUndo();
        break;
    case Drag::ResizeAnnotation:
        if (!m_changed)
            dropLastUndo();
        else
            m_anns[m_selectedAnn].normalize();
        break;
    case Drag::DrawAnnotation: {
        const int i = m_drawingIndex;
        m_drawingIndex = -1;
        if (i < 0 || i >= m_anns.size())
            break;
        Annotation &a = m_anns[i];
        bool tiny = false;
        if (isLineLike(a.type))
            tiny = QLineF(a.p1, a.p2).length() < 6;
        else if (isRectLike(a.type))
            tiny = a.rect().width() < 3 || a.rect().height() < 3;
        if (tiny) {
            m_anns.removeAt(i);
            dropLastUndo();
        } else {
            a.normalize();
            if (!isFreehand(a.type))
                selectAnnotation(i);
        }
        break;
    }
    case Drag::None:
        break;
    }
    setDrag(Drag::None);
    emit selectionChanged();
    updateCursorShape(e->position());
    update();
}

void EditorItem::mouseDoubleClickEvent(QMouseEvent *e)
{
    e->accept();
    if (e->button() != Qt::LeftButton)
        return;
    if (m_drag == Drag::PolygonBuild) {
        finishPolygon();
        return;
    }
    if (m_hasSel && m_editingIndex < 0) {
        const int idx = annotationAt(e->position());
        if (idx >= 0 && m_anns[idx].type == Tool::Text) {
            beginTextEdit(idx, false);
            return;
        }
    }
    mousePressEvent(e);
}

void EditorItem::hoverMoveEvent(QHoverEvent *e)
{
    const Chrome before = chrome();
    m_cursor = e->position();
    m_hovering = true;
    updateCursorShape(m_cursor);
    m_hoverWindow = (!m_hasSel && m_drag == Drag::None) ? windowAt(m_cursor) : -1;
    updateChanged(before);
}

void EditorItem::hoverLeaveEvent(QHoverEvent *)
{
    m_hovering = false;
    update();
}

void EditorItem::keyPressEvent(QKeyEvent *e)
{
    const bool ctrl = e->modifiers() & (Qt::ControlModifier | Qt::MetaModifier);
    const bool shift = e->modifiers() & Qt::ShiftModifier;

    if (ctrl) {
        switch (e->key()) {
        case Qt::Key_C: requestCopy(); break;
        case Qt::Key_S: requestSave(); break;
        case Qt::Key_Z: shift ? redo() : undo(); break;
        case Qt::Key_Y: redo(); break;
        case Qt::Key_A: selectAll(); break;
        default: e->ignore(); return;
        }
        e->accept();
        return;
    }

    const qreal step = shift ? 10 : 1;
    switch (e->key()) {
    case Qt::Key_Escape:
        if (m_drag == Drag::PolygonBuild || m_drag == Drag::Lasso)
            cancelBuild();
        else if (m_selectedAnn >= 0)
            selectAnnotation(-1);
        else
            requestClose();
        break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (m_drag == Drag::PolygonBuild)
            finishPolygon();
        else
            requestCopy();
        break;
    case Qt::Key_Delete:
    case Qt::Key_Backspace: deleteSelected(); break;
    case Qt::Key_Left: nudge(-step, 0, e->modifiers() & Qt::AltModifier); break;
    case Qt::Key_Right: nudge(step, 0, e->modifiers() & Qt::AltModifier); break;
    case Qt::Key_Up: nudge(0, -step, e->modifiers() & Qt::AltModifier); break;
    case Qt::Key_Down: nudge(0, step, e->modifiers() & Qt::AltModifier); break;
    case Qt::Key_V: setTool(SelectTool); break;
    case Qt::Key_A: setTool(ArrowTool); break;
    case Qt::Key_T: setTool(TextTool); break;
    case Qt::Key_R: setTool(RectTool); break;
    case Qt::Key_E: setTool(EllipseTool); break;
    case Qt::Key_P: setTool(PenTool); break;
    case Qt::Key_H: setTool(HighlighterTool); break;
    case Qt::Key_B: setTool(BlurTool); break;
    case Qt::Key_N: setTool(CounterTool); break;
    case Qt::Key_L: setTool(LineTool); break;
    case Qt::Key_S: requestScrollCapture(); break;
    default: e->ignore(); return;
    }
    e->accept();
}

// ---------------------------------------------------------------------------
// Painting
// ---------------------------------------------------------------------------

void EditorItem::paint(QPainter *p)
{
    const QRectF full = boundingRect();
    // Only the dirty area is repainted (see updateChanged()).
    const QRectF area = p->hasClipping() ? p->clipBoundingRect().intersected(full) : full;
    if (area.isEmpty())
        return;
    if (s_debugPaint) {
        static qint64 frames = 0;
        qInfo("paint #%lld: %.0f×%.0f (%.1f%% of screen)", ++frames, area.width(), area.height(),
              100.0 * area.width() * area.height() / qMax(1.0, full.width() * full.height()));
    }
    if (m_screen.isNull()) {
        p->fillRect(area, QColor(18, 20, 26));
    } else {
        const qreal s = imageScale();
        const QRectF src(area.topLeft() * s, area.size() * s);
        p->drawImage(area, m_screen, src);
    }

    p->setRenderHint(QPainter::Antialiasing, true);

    // Region currently being shown as "selected"
    QPainterPath selPath;
    if (m_drag == Drag::Lasso || m_drag == Drag::PolygonBuild) {
        QPolygonF poly(m_build);
        if (m_drag == Drag::PolygonBuild && m_hovering)
            poly << m_cursor;
        if (poly.size() >= 3) {
            selPath.addPolygon(poly);
            selPath.closeSubpath();
        }
    } else if (m_hasSel || (m_drag == Drag::NewSelection && m_sel.rect.width() > 0)) {
        selPath = m_sel.path();
    } else if (m_hoverWindow >= 0 && m_hoverWindow < m_windows.size()) {
        selPath.addRect(m_windows[m_hoverWindow]); // window under the cursor
    }

    QPainterPath dim;
    dim.setFillRule(Qt::OddEvenFill);
    dim.addRect(area.adjusted(-1, -1, 1, 1));
    if (!selPath.isEmpty())
        dim.addPath(selPath);
    p->fillPath(dim, QColor(8, 10, 16, qRound(dimAlpha() * 255)));

    // Annotations, clipped to the region
    if (m_hasSel && !m_anns.isEmpty()) {
        p->save();
        p->setClipPath(m_sel.path());
        const RenderContext ctx{&m_screen, imageScale()};
        for (int i = 0; i < m_anns.size(); ++i) {
            if (annotationArea(i).intersects(area))
                paintAnnotation(*p, m_anns[i], ctx);
        }
        p->restore();
    }

    // Region outline
    if (m_drag == Drag::PolygonBuild && !m_build.isEmpty()) {
        QPolygonF line(m_build);
        if (m_hovering)
            line << m_cursor;
        p->setBrush(Qt::NoBrush);
        p->setPen(QPen(QColor(0, 0, 0, 110), 3.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p->drawPolyline(line);
        p->setPen(QPen(QColor(255, 255, 255, 235), 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p->drawPolyline(line);
        for (int i = 0; i < m_build.size(); ++i)
            paintHandle(*p, m_build[i], i == 0);
    } else if (!selPath.isEmpty()) {
        p->strokePath(selPath, QPen(QColor(0, 0, 0, 110), 3.2));
        p->strokePath(selPath, QPen(QColor(255, 255, 255, 235), 1.4));
    }

    const bool editingRegion = m_drag == Drag::None || m_drag == Drag::MoveSelection
                               || m_drag == Drag::ResizeSelection || m_drag == Drag::NewSelection;
    if (m_hasSel && editingRegion) {
        if (m_sel.shape != SelShape::Rect) {
            p->setBrush(Qt::NoBrush);
            p->setPen(QPen(QColor(255, 255, 255, 90), 1, Qt::DashLine));
            p->drawRect(m_sel.rect);
        }
        if (m_drag != Drag::NewSelection) {
            for (const QPointF &h : rectHandles(m_sel.rect))
                paintHandle(*p, h, false);
        }
    }

    // Selected annotation
    if (m_selectedAnn >= 0 && m_selectedAnn < m_anns.size() && m_drag != Drag::DrawAnnotation) {
        const Annotation &a = m_anns[m_selectedAnn];
        if (!isLineLike(a.type)) {
            p->setBrush(Qt::NoBrush);
            const qreal m = 4;
            const QRectF box = a.bounds().adjusted(-m, -m, m, m);
            p->setPen(QPen(QColor(0, 0, 0, 120), 2.6));
            p->drawRoundedRect(box, 4, 4);
            QPen pen(kPaper, 1.2, Qt::DashLine);
            pen.setDashPattern({4, 3});
            p->setPen(pen);
            p->drawRoundedRect(box, 4, 4);
        }
        if (m_editingIndex < 0) {
            for (const QPointF &h : annotationHandles(a))
                paintHandle(*p, h, true);
        }
    }

    if (m_hasSel || m_drag == Drag::NewSelection)
        paintSizeLabel(*p, m_sel.rect);
    else if (m_drag == Drag::Lasso && m_build.size() > 2)
        paintSizeLabel(*p, QPolygonF(m_build).boundingRect());

    if (magnifierVisible())
        paintMagnifier(*p);
}

namespace {
bool samePath(const Selection &a, const Selection &b)
{
    return a.shape == b.shape && a.rect == b.rect && a.norm == b.norm;
}
} // namespace

QRectF EditorItem::annotationArea(int index) const
{
    if (index < 0 || index >= m_anns.size())
        return {};
    const Annotation &a = m_anns[index];
    // Room for shadows, outlines, round caps and the selection box/handles.
    const qreal m = 10 + a.width * 1.5;
    return a.bounds().adjusted(-m, -m, m, m);
}

QRectF EditorItem::sizeLabelBox(const QRectF &sel) const
{
    if (sel.width() < 1 || sel.height() < 1)
        return {};
    const qreal s = imageScale();
    const QString label = QStringLiteral("%1 × %2").arg(qRound(sel.width() * s)).arg(qRound(sel.height() * s));
    QFont f = textFont(12);
    f.setWeight(QFont::Medium);
    const QFontMetricsF fm(f);
    const QSizeF size(fm.horizontalAdvance(label) + 16, fm.height() + 8);
    QPointF pos = sel.topLeft() - QPointF(0, size.height() + 8);
    if (pos.y() < 4)
        pos = sel.topLeft() + QPointF(8, 8);
    pos.setX(qBound(4.0, pos.x(), width() - size.width() - 4));
    return QRectF(pos, size);
}

QRectF EditorItem::magnifierBox() const
{
    constexpr qreal side = 15 * 8;
    QPointF origin = m_cursor + QPointF(26, 26);
    if (origin.x() + side > width() - 4)
        origin.setX(m_cursor.x() - 26 - side);
    if (origin.y() + side + 30 > height() - 4)
        origin.setY(m_cursor.y() - 26 - side - 30);
    return QRectF(origin, QSizeF(side, side));
}

EditorItem::Chrome EditorItem::chrome() const
{
    constexpr qreal m = 12; // handles, outline
    Chrome c;
    const bool showsSel = m_hasSel || (m_drag == Drag::NewSelection && m_sel.rect.width() > 0);
    if (showsSel) {
        c.selection = m_sel.rect.adjusted(-m, -m, m, m) | sizeLabelBox(m_sel.rect).adjusted(-2, -2, 2, 2);
    }
    if (m_drag == Drag::Lasso || m_drag == Drag::PolygonBuild) {
        QPolygonF poly(m_build);
        if (m_drag == Drag::PolygonBuild && m_hovering)
            poly << m_cursor;
        const QRectF b = poly.boundingRect();
        c.build = b.adjusted(-m, -m, m, m) | sizeLabelBox(b).adjusted(-2, -2, 2, 2);
    }
    if (m_hoverWindow >= 0 && m_hoverWindow < m_windows.size())
        c.window = m_windows[m_hoverWindow].adjusted(-m, -m, m, m);
    if (m_selectedAnn >= 0 && m_drag != Drag::DrawAnnotation)
        c.selected = annotationArea(m_selectedAnn);
    if (magnifierVisible())
        c.magnifier = magnifierBox().adjusted(-4, -4, 4, 34);
    return c;
}

void EditorItem::updateChanged(const Chrome &before, const QRectF &extra)
{
    const Chrome now = chrome();
    QRectF dirty = extra;
    auto changed = [&dirty](const QRectF &a, const QRectF &b) {
        if (a != b)
            dirty |= a | b;
    };
    // The region's outline and dimming change wherever its shape moved.
    if (before.selection != now.selection || !samePath(m_lastPaintedSel, m_sel))
        dirty |= before.selection | now.selection;
    m_lastPaintedSel = m_sel;
    changed(before.build, now.build);
    changed(before.window, now.window);
    changed(before.selected, now.selected);
    changed(before.magnifier, now.magnifier);
    if (dirty.isEmpty())
        return;
    const QRect r = dirty.toAlignedRect().adjusted(-2, -2, 2, 2).intersected(boundingRect().toAlignedRect());
    if (!r.isEmpty())
        update(r);
}

void EditorItem::paintHandle(QPainter &p, const QPointF &c, bool accent) const
{
    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 70));
    p.drawEllipse(c + QPointF(0, 1), 6.5, 6.5);
    // Region handles: white with ink ring. Annotation handles: inverted.
    p.setBrush(accent ? kInk : kPaper);
    p.setPen(QPen(accent ? kPaper : kInk, 1.6));
    p.drawEllipse(c, 5, 5);
    p.restore();
}

void EditorItem::paintSizeLabel(QPainter &p, const QRectF &sel) const
{
    const QRectF box = sizeLabelBox(sel);
    if (box.isEmpty())
        return;
    const qreal s = imageScale();
    const QString label = QStringLiteral("%1 × %2").arg(qRound(sel.width() * s)).arg(qRound(sel.height() * s));
    QFont f = textFont(12);
    f.setWeight(QFont::Medium);

    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(18, 20, 27, 225));
    p.drawRoundedRect(box, 7, 7);
    p.setFont(f);
    p.setPen(QColor(236, 238, 244));
    p.drawText(box, Qt::AlignCenter, label);
    p.restore();
}

void EditorItem::paintMagnifier(QPainter &p) const
{
    constexpr int cells = 15;
    constexpr qreal zoom = 8;
    const qreal side = cells * zoom;
    const qreal s = imageScale();
    const QRectF box = magnifierBox();

    const QPoint center = (m_cursor * s).toPoint();
    const QRect src(center.x() - cells / 2, center.y() - cells / 2, cells, cells);

    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 80));
    p.drawRoundedRect(box.translated(0, 3), 16, 16);

    QPainterPath clip;
    clip.addRoundedRect(box, 16, 16);
    p.setClipPath(clip);
    p.fillRect(box, QColor(12, 13, 18));
    p.setRenderHint(QPainter::SmoothPixmapTransform, false);
    p.drawImage(box, m_screen, src);
    const QRectF cell(box.left() + (cells / 2) * zoom, box.top() + (cells / 2) * zoom, zoom, zoom);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(0, 0, 0, 160), 2));
    p.drawRect(cell);
    p.setPen(QPen(QColor(255, 255, 255, 230), 1));
    p.drawRect(cell);
    p.setClipping(false);
    p.setPen(QPen(QColor(255, 255, 255, 70), 1));
    p.drawRoundedRect(box, 16, 16);

    // Coordinates + colour under cursor
    const QPoint px(qBound(0, center.x(), m_screen.width() - 1), qBound(0, center.y(), m_screen.height() - 1));
    const QColor c = m_screen.pixelColor(px);
    const QString info = QStringLiteral("%1, %2   %3").arg(px.x()).arg(px.y()).arg(c.name().toUpper());
    QFont f = textFont(11);
    f.setWeight(QFont::Medium);
    const QRectF pill(box.left(), box.bottom() + 6, side, 22);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(18, 20, 27, 230));
    p.drawRoundedRect(pill, 7, 7);
    p.setBrush(c);
    p.setPen(QPen(QColor(255, 255, 255, 120), 1));
    p.drawEllipse(QPointF(pill.left() + 12, pill.center().y()), 4.5, 4.5);
    p.setFont(f);
    p.setPen(QColor(236, 238, 244));
    p.drawText(pill.adjusted(20, 0, -4, 0), Qt::AlignVCenter | Qt::AlignLeft, info);
    p.restore();
}

// ---------------------------------------------------------------------------
// Persistence of style preferences
// ---------------------------------------------------------------------------

void EditorItem::loadStyle()
{
    QSettings s;
    const QColor c(s.value(QStringLiteral("style/color"), QStringLiteral("#FF3B30")).toString());
    if (c.isValid())
        m_color = c;
    m_strokeWidth = s.value(QStringLiteral("style/strokeWidth"), 5.0).toReal();
    m_fontSize = s.value(QStringLiteral("style/fontSize"), 24.0).toReal();
    m_textStyle = TextStyle(qBound(0, s.value(QStringLiteral("style/textStyle"), 0).toInt(), 2));
    m_selShape = SelShape(qBound(0, s.value(QStringLiteral("style/selectionShape"), 0).toInt(), 3));
}

void EditorItem::saveStyle() const
{
    QSettings s;
    s.setValue(QStringLiteral("style/color"), m_color.name());
    s.setValue(QStringLiteral("style/strokeWidth"), m_strokeWidth);
    s.setValue(QStringLiteral("style/fontSize"), m_fontSize);
    s.setValue(QStringLiteral("style/textStyle"), int(m_textStyle));
    s.setValue(QStringLiteral("style/selectionShape"), int(m_selShape));
}

// ---------------------------------------------------------------------------
// Tool options, luminance, windows
// ---------------------------------------------------------------------------

namespace {
const char *toolKey(Tool t)
{
    switch (t) {
    case Tool::Arrow: return "arrow";
    case Tool::Text: return "text";
    case Tool::Rect: return "rect";
    case Tool::Ellipse: return "ellipse";
    case Tool::Pen: return "pen";
    case Tool::Highlighter: return "highlighter";
    case Tool::Blur: return "blur";
    case Tool::Counter: return "counter";
    case Tool::Line: return "line";
    case Tool::None: break;
    }
    return "none";
}
} // namespace

void EditorItem::loadToolOptions()
{
    QSettings s;
    for (int t = int(Tool::Arrow); t <= int(kLastTool); ++t) {
        Annotation a;
        a.type = Tool(t);
        for (const QString &key : Annotation::optionKeys(a.type)) {
            const QString path = QStringLiteral("tools/%1/%2").arg(QLatin1String(toolKey(a.type)), key);
            if (s.contains(path))
                a.setOption(key, s.value(path));
        }
        m_toolOptions.insert(t, a);
    }
}

void EditorItem::saveToolOptions(Tool tool) const
{
    QSettings s;
    const Annotation a = m_toolOptions.value(int(tool));
    for (const QString &key : Annotation::optionKeys(tool))
        s.setValue(QStringLiteral("tools/%1/%2").arg(QLatin1String(toolKey(tool)), key), a.option(key));
}

Annotation EditorItem::newAnnotation(const QPointF &pos) const
{
    Annotation a;
    a.copyOptionsFrom(m_toolOptions.value(int(m_tool)));
    a.type = m_tool;
    a.color = m_color;
    a.width = m_strokeWidth;
    a.fontSize = m_fontSize;
    a.textStyle = m_textStyle;
    a.p1 = a.p2 = pos;
    return a;
}

int EditorItem::optionsTool() const
{
    const int sel = selectedType();
    return sel >= 0 ? sel : int(m_tool);
}

QVariant EditorItem::option(const QString &key) const
{
    if (key == QLatin1String("textStyle"))
        return int(m_textStyle);
    if (m_selectedAnn >= 0 && m_selectedAnn < m_anns.size())
        return m_anns[m_selectedAnn].option(key);
    return m_toolOptions.value(int(m_tool)).option(key);
}

void EditorItem::setOption(const QString &key, const QVariant &value)
{
    if (key == QLatin1String("textStyle")) {
        setTextStyle(value.toInt());
        ++m_optionsRevision;
        emit optionsChanged();
        return;
    }
    const Tool tool = Tool(optionsTool());
    if (tool == Tool::None)
        return;
    // The options also become the default for the next annotation of this tool.
    Annotation &tpl = m_toolOptions[int(tool)];
    tpl.type = tool;
    if (!tpl.setOption(key, value))
        return;
    saveToolOptions(tool);
    if (m_selectedAnn >= 0 && m_selectedAnn < m_anns.size() && m_anns[m_selectedAnn].type == tool) {
        applyToSelected([&](Annotation &a) { a.setOption(key, value); });
    }
    ++m_optionsRevision;
    emit optionsChanged();
    update();
}

void EditorItem::restartNumbering()
{
    m_counterFloor = int(m_anns.size());
    ++m_optionsRevision;
    emit optionsChanged();
}

void EditorItem::requestSettings(const QString &page)
{
    finishTextEdit();
    emit settingsRequested(page);
}

qreal EditorItem::dimAlpha() const
{
    // Dark captures get a lighter veil so their content stays readable.
    // Strong enough to make the selected area stand out clearly.
    const qreal t = qBound(0.0, (m_screenLuminance - 0.08) / 0.4, 1.0);
    return 0.48 + 0.14 * t;
}

qreal EditorItem::luminanceAt(const QRectF &rect) const
{
    if (m_screen.isNull() || rect.isEmpty())
        return 0.2;
    const qreal s = imageScale();
    const QRectF area = rect.intersected(boundingRect());
    if (area.isEmpty())
        return 0.2;
    const QPainterPath sel = m_hasSel ? m_sel.path() : QPainterPath();
    const qreal dim = dimAlpha();
    const qreal dimLum = (0.2126 * 8 + 0.7152 * 10 + 0.0722 * 16) / 255.0;
    qreal sum = 0;
    int n = 0;
    for (int iy = 0; iy < 12; ++iy) {
        for (int ix = 0; ix < 24; ++ix) {
            const QPointF pt(area.left() + (ix + 0.5) * area.width() / 24, area.top() + (iy + 0.5) * area.height() / 12);
            const QPoint px = (pt * s).toPoint();
            if (!m_screen.valid(px))
                continue;
            const QRgb c = m_screen.pixel(px);
            qreal l = (0.2126 * qRed(c) + 0.7152 * qGreen(c) + 0.0722 * qBlue(c)) / 255.0;
            if (!sel.contains(pt))
                l = l * (1 - dim) + dimLum * dim;
            sum += l;
            ++n;
        }
    }
    return n ? sum / n : 0.2;
}

void EditorItem::setWindowRects(const QVector<QRect> &rects)
{
    m_windows.clear();
    const QRectF full = boundingRect();
    for (const QRect &r : rects) {
        const QRectF clipped = QRectF(r).intersected(full);
        if (clipped.width() > 8 && clipped.height() > 8)
            m_windows << clipped;
    }
    m_hoverWindow = -1;
    emit windowsChanged();
    update();
}

int EditorItem::windowAt(const QPointF &pos) const
{
    for (int i = 0; i < m_windows.size(); ++i) {
        if (m_windows[i].contains(pos))
            return i;
    }
    return -1;
}
