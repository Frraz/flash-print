#pragma once

#include <QHash>
#include <QImage>
#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

#include "core/Annotation.h"
#include "core/Selection.h"

// The capture canvas: frozen screenshot, dimming, selection editing and
// vector annotations. Toolbars live in QML on top of it.
class EditorItem : public QQuickPaintedItem
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Editor)

    Q_PROPERTY(int tool READ tool WRITE setTool NOTIFY toolChanged)
    Q_PROPERTY(int selectionShape READ selectionShape WRITE setSelectionShape NOTIFY selectionShapeChanged)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY styleChanged)
    Q_PROPERTY(qreal strokeWidth READ strokeWidth WRITE setStrokeWidth NOTIFY styleChanged)
    Q_PROPERTY(qreal fontSize READ fontSize WRITE setFontSize NOTIFY styleChanged)
    Q_PROPERTY(int textStyle READ textStyle WRITE setTextStyle NOTIFY styleChanged)
    Q_PROPERTY(bool hasSelection READ hasSelection NOTIFY selectionChanged)
    Q_PROPERTY(QRectF selectionRect READ selectionRect NOTIFY selectionChanged)
    Q_PROPERTY(bool interacting READ interacting NOTIFY interactingChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY historyChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY historyChanged)
    Q_PROPERTY(int selectedType READ selectedType NOTIFY annotationSelectionChanged)
    Q_PROPERTY(bool editingText READ editingText NOTIFY editingChanged)
    Q_PROPERTY(QPointF textOrigin READ textOrigin NOTIFY editingChanged)
    Q_PROPERTY(QString fontFamily READ fontFamily CONSTANT)
    Q_PROPERTY(int optionsTool READ optionsTool NOTIFY optionsChanged)
    Q_PROPERTY(int optionsRevision READ optionsRevision NOTIFY optionsChanged)
    Q_PROPERTY(int screenRevision READ screenRevision NOTIFY screenChanged)
    Q_PROPERTY(bool hasWindows READ hasWindows NOTIFY windowsChanged)

public:
    enum ToolKind { SelectTool = 0, ArrowTool, TextTool, RectTool, EllipseTool, PenTool, HighlighterTool, BlurTool, CounterTool, LineTool };
    Q_ENUM(ToolKind)
    enum ShapeKind { RectShape = 0, EllipseShape, LassoShape, PolygonShape };
    Q_ENUM(ShapeKind)
    enum TextStyleKind { OutlineText = 0, BackgroundText, PlainText };
    Q_ENUM(TextStyleKind)

    explicit EditorItem(QQuickItem *parent = nullptr);

    void paint(QPainter *painter) override;

    void setScreenImage(const QImage &image);
    void clearScreenImage();
    QImage renderResult() const;
    void loadDemo();
    // Demo renderer: a ready-made selection with annotations.
    void setDemoContent(const QRectF &selection, const QVector<fp::Annotation> &annotations, int tool, int selected);

    int tool() const { return int(m_tool); }
    void setTool(int tool);
    int selectionShape() const { return int(m_selShape); }
    void setSelectionShape(int shape);
    QColor color() const { return m_color; }
    void setColor(const QColor &color);
    qreal strokeWidth() const { return m_strokeWidth; }
    void setStrokeWidth(qreal width);
    qreal fontSize() const { return m_fontSize; }
    void setFontSize(qreal size);
    int textStyle() const { return int(m_textStyle); }
    void setTextStyle(int style);

    bool hasSelection() const { return m_hasSel; }
    QRectF selectionRect() const { return m_hasSel ? m_sel.rect : QRectF(); }
    bool interacting() const { return m_drag != Drag::None; }
    bool canUndo() const { return !m_undo.isEmpty(); }
    bool canRedo() const { return !m_redo.isEmpty(); }
    int selectedType() const;
    bool editingText() const { return m_editingIndex >= 0; }
    QPointF textOrigin() const;
    QString fontFamily() const;
    int optionsTool() const;
    int optionsRevision() const { return m_optionsRevision; }
    int screenRevision() const { return m_screenRevision; }

    void setWindowRects(const QVector<QRect> &rects);
    bool hasWindows() const { return !m_windows.isEmpty(); }

    // Tool options for the selected annotation, or for the current tool.
    Q_INVOKABLE QVariant option(const QString &key) const;
    Q_INVOKABLE void setOption(const QString &key, const QVariant &value);
    Q_INVOKABLE void restartNumbering();
    // Average perceived luminance (0..1) of what is drawn under `rect`.
    Q_INVOKABLE qreal luminanceAt(const QRectF &rect) const;
    // page: a settings page key ("toolbar", "about"…), or empty for the last one.
    Q_INVOKABLE void requestSettings(const QString &page = {});

    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void deleteSelected();
    Q_INVOKABLE void reset();
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE void requestCopy();
    Q_INVOKABLE void requestSave();
    Q_INVOKABLE void requestClose();
    // Starts a scrolling capture of the (rectangular) selection.
    Q_INVOKABLE void requestScrollCapture();
    Q_INVOKABLE void updateEditingText(const QString &text);
    Q_INVOKABLE void finishTextEdit();

signals:
    void toolChanged();
    void selectionShapeChanged();
    void styleChanged();
    void selectionChanged();
    void interactingChanged();
    void historyChanged();
    void annotationSelectionChanged();
    void editingChanged();
    void textEditStarted(const QString &text);
    void textEditEnded();
    void selectionStarted();
    void copyRequested();
    void saveRequested();
    void closeRequested();
    void scrollCaptureRequested(const QRectF &rect);
    void settingsRequested(const QString &page);
    void optionsChanged();
    void screenChanged();
    void windowsChanged();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void hoverMoveEvent(QHoverEvent *event) override;
    void hoverLeaveEvent(QHoverEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    enum class Drag { None, NewSelection, Lasso, PolygonBuild, MoveSelection, ResizeSelection,
                      DrawAnnotation, MoveAnnotation, ResizeAnnotation };

    struct State {
        fp::Selection sel;
        bool hasSel = false;
        QVector<fp::Annotation> anns;
    };

    qreal imageScale() const;
    void setDrag(Drag drag);
    void pushUndo();
    void dropLastUndo();
    void revertLastUndo();
    void restore(const State &state);
    State currentState() const;

    void beginNewSelection(const QPointF &pos);
    void finishPolygon();
    void cancelBuild();
    void beginTextEdit(int index, bool isNew);
    void selectAnnotation(int index);
    int annotationAt(const QPointF &pos) const;
    QVector<QPointF> annotationHandles(const fp::Annotation &a) const;
    int nextCounter() const;
    void nudge(qreal dx, qreal dy, bool resize);
    template<typename Fn> void applyToSelected(Fn fn);
    void updateCursorShape(const QPointF &pos);
    bool magnifierVisible() const;

    // Partial repaints: only what changed is painted and uploaded to the GPU,
    // instead of the whole (often 4K) screen on every mouse move.
    struct Chrome {
        QRectF selection, build, window, selected, magnifier;
    };
    Chrome chrome() const;
    void updateChanged(const Chrome &before, const QRectF &extra = {});
    QRectF annotationArea(int index) const;
    QRectF sizeLabelBox(const QRectF &sel) const;
    QRectF magnifierBox() const;

    void paintHandle(QPainter &p, const QPointF &c, bool accent) const;
    void paintSizeLabel(QPainter &p, const QRectF &sel) const;
    void paintMagnifier(QPainter &p) const;
    void loadStyle();
    void saveStyle() const;
    void loadToolOptions();
    void saveToolOptions(fp::Tool tool) const;
    fp::Annotation newAnnotation(const QPointF &pos) const;
    qreal dimAlpha() const;
    int windowAt(const QPointF &pos) const;

    QImage m_screen;
    fp::Selection m_sel;
    bool m_hasSel = false;
    QVector<fp::Annotation> m_anns;

    fp::Tool m_tool = fp::Tool::None;
    fp::SelShape m_selShape = fp::SelShape::Rect;
    QColor m_color = QColor(255, 59, 48);
    qreal m_strokeWidth = 5;
    qreal m_fontSize = 24;
    fp::TextStyle m_textStyle = fp::TextStyle::Outline;

    Drag m_drag = Drag::None;
    QPointF m_pressPos;
    QPointF m_cursor;
    bool m_hovering = false;
    bool m_changed = false;
    int m_handle = -1;
    QPointF m_handleOffset;
    fp::Selection m_dragStartSel;
    fp::Annotation m_dragStartAnn;
    QVector<QPointF> m_build;
    int m_drawingIndex = -1;
    int m_selectedAnn = -1;
    int m_editingIndex = -1;
    bool m_editingIsNew = false;

    QVector<State> m_undo;
    QVector<State> m_redo;

    QHash<int, fp::Annotation> m_toolOptions; // per-tool option templates
    int m_optionsRevision = 0;
    int m_screenRevision = 0;
    int m_counterFloor = 0;
    qreal m_screenLuminance = 0.5;
    bool m_showMagnifier = true;
    QVector<QRectF> m_windows;
    int m_hoverWindow = -1;
    fp::Selection m_lastPaintedSel;
    static inline const bool s_debugPaint = qEnvironmentVariableIsSet("FP_DEBUG_PAINT");
};
