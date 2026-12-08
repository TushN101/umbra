#pragma once

#include "theme.h"

#include <QColor>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QPointF>
#include <QRect>
#include <QSize>
#include <deque>

namespace umbra {

class AnnotationCanvas {
public:
    explicit AnnotationCanvas(int maxHistory = 30);

    void initialize(const QSize &logicalSize, qreal dpr);
    void resize(const QSize &logicalSize, qreal dpr);

    // Stroke lifecycle — each method returns the dirty logical rect to repaint
    QRect beginStroke(const QPointF &pos, Tool tool, const QColor &color, int size, bool constrain = false);
    QRect continueStroke(const QPointF &pos, bool constrain = false);
    QRect endStroke();
    bool isDrawing() const { return drawing_; }

    // History & canvas ops
    bool clear();
    bool undo();
    bool redo();

    bool canUndo() const { return !undoStack_.empty(); }
    bool canRedo() const { return !redoStack_.empty(); }
    bool hasInk() const { return hasInk_; }

    void paint(QPainter &painter, const QRect &clipRect) const;
    QImage compositedImage() const;

private:
    void pushUndoSnapshot();
    QImage createBlankBuffer(const QSize &logicalSize, qreal dpr) const;
    QPointF constrainPoint(const QPointF &origin, const QPointF &target, Tool tool) const;
    void drawShape(QPainter &painter, Tool tool, const QPointF &start, const QPointF &end,
                   const QColor &color, int size) const;
    QRect rectForPoints(const QPointF &a, const QPointF &b, int padding) const;
    bool computeHasInk(const QImage &img) const;

    int maxHistory_;
    QSize logicalSize_;
    qreal dpr_ = 1.0;

    QImage committed_;
    QImage liveOverlay_; // Used for uniform-opacity highlighter & shape preview

    std::deque<QImage> undoStack_;
    std::deque<QImage> redoStack_;

    bool drawing_ = false;
    bool hasInk_ = false;
    Tool activeTool_ = Tool::Pen;
    QColor activeColor_ = Qt::white;
    int activeSize_ = 5;

    QPointF strokeStart_;
    QPointF lastRawPoint_;
    QPointF lastMidPoint_;
    QPainterPath liveFreehandPath_;
    QRect lastOverlayDirtyRect_;
};

} // namespace umbra
