#include "canvas.h"

#include <QLineF>
#include <QtMath>
#include <algorithm>
#include <cmath>

namespace umbra {

namespace {
constexpr qreal kPi = 3.14159265358979323846;
} // namespace

AnnotationCanvas::AnnotationCanvas(int maxHistory)
    : maxHistory_(std::max(1, maxHistory)) {}

QImage AnnotationCanvas::createBlankBuffer(const QSize &logicalSize, qreal dpr) const {
    const qreal safeDpr = qBound(1.0, dpr, 4.0);
    const QSize pixelSize(
        qMax(1, qRound(logicalSize.width() * safeDpr)),
        qMax(1, qRound(logicalSize.height() * safeDpr))
    );
    QImage img(pixelSize, QImage::Format_ARGB32_Premultiplied);
    img.setDevicePixelRatio(safeDpr);
    img.fill(Qt::transparent);
    return img;
}

void AnnotationCanvas::initialize(const QSize &logicalSize, qreal dpr) {
    logicalSize_ = logicalSize;
    dpr_ = qBound(1.0, dpr, 4.0);
    committed_ = createBlankBuffer(logicalSize_, dpr_);
    liveOverlay_ = createBlankBuffer(logicalSize_, dpr_);
    undoStack_.clear();
    redoStack_.clear();
    drawing_ = false;
    hasInk_ = false;
}

void AnnotationCanvas::resize(const QSize &logicalSize, qreal dpr) {
    if (logicalSize.isEmpty()) {
        return;
    }
    const qreal safeDpr = qBound(1.0, dpr, 4.0);
    if (logicalSize == logicalSize_ && qFuzzyCompare(safeDpr, dpr_) && !committed_.isNull()) {
        return;
    }

    QImage resized = createBlankBuffer(logicalSize, safeDpr);
    if (!committed_.isNull()) {
        QPainter p(&resized);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.drawImage(QPointF(0, 0), committed_);
    }

    logicalSize_ = logicalSize;
    dpr_ = safeDpr;
    committed_ = std::move(resized);
    liveOverlay_ = createBlankBuffer(logicalSize_, dpr_);
}

void AnnotationCanvas::pushUndoSnapshot() {
    if (static_cast<int>(undoStack_.size()) >= maxHistory_) {
        // Evict the OLDEST entry (FIFO), never the most recent
        undoStack_.pop_front();
    }
    undoStack_.push_back(committed_.copy());
    redoStack_.clear();
}

QPointF AnnotationCanvas::constrainPoint(const QPointF &origin, const QPointF &target, Tool tool) const {
    const qreal dx = target.x() - origin.x();
    const qreal dy = target.y() - origin.y();

    if (tool == Tool::Rectangle || tool == Tool::Ellipse) {
        const qreal side = qMax(qAbs(dx), qAbs(dy));
        return QPointF(
            origin.x() + (dx >= 0 ? side : -side),
            origin.y() + (dy >= 0 ? side : -side)
        );
    }

    // Snap lines/arrows/pen-shift to 15-degree increments
    const qreal dist = std::hypot(dx, dy);
    if (dist < 1.0) {
        return target;
    }
    const qreal angle = qAtan2(dy, dx);
    constexpr qreal step = kPi / 12.0; // 15 deg
    const qreal snapped = qRound(angle / step) * step;
    return QPointF(origin.x() + dist * qCos(snapped), origin.y() + dist * qSin(snapped));
}

QRect AnnotationCanvas::rectForPoints(const QPointF &a, const QPointF &b, int padding) const {
    const qreal minX = qMin(a.x(), b.x()) - padding;
    const qreal minY = qMin(a.y(), b.y()) - padding;
    const qreal maxX = qMax(a.x(), b.x()) + padding;
    const qreal maxY = qMax(a.y(), b.y()) + padding;
    return QRect(
        qFloor(minX),
        qFloor(minY),
        qCeil(maxX - minX) + 2,
        qCeil(maxY - minY) + 2
    ).intersected(QRect(QPoint(0, 0), logicalSize_));
}

void AnnotationCanvas::drawShape(QPainter &painter, Tool tool, const QPointF &start, const QPointF &end,
                                 const QColor &color, int size) const {
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, size, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    switch (tool) {
        case Tool::Line:
        case Tool::Pen: {
            painter.drawLine(start, end);
            break;
        }
        case Tool::Arrow: {
            QLineF shaft(start, end);
            const qreal len = shaft.length();
            if (len < 1.5) {
                painter.drawPoint(start);
                break;
            }
            const qreal maxHead = qMin(46.0, len * 0.45);
            const qreal headLen = qMin(maxHead, qMax(8.0, size * 3.4));
            const qreal headAngle = qDegreesToRadians(28.0);
            const qreal angle = qAtan2(end.y() - start.y(), end.x() - start.x());

            // Shorten shaft slightly so rounded cap doesn't poke past the crisp chevron vertex
            const QPointF shaftEnd(
                end.x() - qCos(angle) * (size * 0.45),
                end.y() - qSin(angle) * (size * 0.45)
            );
            painter.drawLine(start, shaftEnd);

            const QPointF wing1(
                end.x() - headLen * qCos(angle - headAngle),
                end.y() - headLen * qSin(angle - headAngle)
            );
            const QPointF wing2(
                end.x() - headLen * qCos(angle + headAngle),
                end.y() - headLen * qSin(angle + headAngle)
            );

            QPainterPath head;
            head.moveTo(wing1);
            head.lineTo(end);
            head.lineTo(wing2);
            painter.drawPath(head);
            break;
        }
        case Tool::Rectangle: {
            const QRectF r = QRectF(start, end).normalized();
            const qreal radius = qMin(8.0, qMin(r.width(), r.height()) * 0.15);
            painter.drawRoundedRect(r, radius, radius);
            break;
        }
        case Tool::Ellipse: {
            const QRectF r = QRectF(start, end).normalized();
            painter.drawEllipse(r);
            break;
        }
        default:
            break;
    }
}

QRect AnnotationCanvas::beginStroke(const QPointF &pos, Tool tool, const QColor &color, int size, bool constrain) {
    pushUndoSnapshot();

    drawing_ = true;
    activeTool_ = tool;
    activeColor_ = color;
    activeSize_ = qMax(1, size);
    strokeStart_ = pos;
    lastRawPoint_ = pos;
    lastMidPoint_ = pos;
    lastOverlayDirtyRect_ = QRect();

    // Shift + Pen enters laser-straight line mode for the stroke
    if (tool == Tool::Pen && constrain) {
        activeTool_ = Tool::Line;
    }

    if (activeTool_ == Tool::Pen) {
        QPainter p(&committed_);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(QPen(activeColor_, activeSize_, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPoint(pos);
        hasInk_ = true;
        return rectForPoints(pos, pos, activeSize_ + 4);
    }

    if (activeTool_ == Tool::Eraser) {
        // Single-click dot erase (fixes original bug where clicking without dragging did nothing)
        QPainter p(&committed_);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setCompositionMode(QPainter::CompositionMode_Clear);
        p.setPen(QPen(Qt::transparent, activeSize_, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPoint(pos);
        return rectForPoints(pos, pos, activeSize_ + 4);
    }

    if (activeTool_ == Tool::Highlighter) {
        liveOverlay_.fill(Qt::transparent);
        liveFreehandPath_ = QPainterPath(pos);
        QPainter p(&liveOverlay_);
        p.setRenderHint(QPainter::Antialiasing, true);
        QColor solid = activeColor_;
        solid.setAlpha(255);
        p.setPen(QPen(solid, activeSize_, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPoint(pos);
        lastOverlayDirtyRect_ = rectForPoints(pos, pos, activeSize_ + 6);
        hasInk_ = true;
        return lastOverlayDirtyRect_;
    }

    // Shape tools: preview on liveOverlay_
    liveOverlay_.fill(Qt::transparent);
    QPainter p(&liveOverlay_);
    drawShape(p, activeTool_, strokeStart_, pos, activeColor_, activeSize_);
    lastOverlayDirtyRect_ = rectForPoints(strokeStart_, pos, activeSize_ * 4 + 16);
    hasInk_ = true;
    return lastOverlayDirtyRect_;
}

QRect AnnotationCanvas::continueStroke(const QPointF &pos, bool constrain) {
    if (!drawing_) {
        return {};
    }

    if (activeTool_ == Tool::Pen) {
        const QPointF mid = (lastRawPoint_ + pos) * 0.5;
        QPainterPath segment;
        segment.moveTo(lastMidPoint_);
        segment.quadTo(lastRawPoint_, mid);

        QPainter p(&committed_);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(QPen(activeColor_, activeSize_, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(segment);

        QRect dirty = rectForPoints(lastMidPoint_, mid, activeSize_ + 4)
                          .united(rectForPoints(lastRawPoint_, pos, activeSize_ + 4));
        lastMidPoint_ = mid;
        lastRawPoint_ = pos;
        hasInk_ = true;
        return dirty;
    }

    if (activeTool_ == Tool::Eraser) {
        const QPointF mid = (lastRawPoint_ + pos) * 0.5;
        QPainterPath segment;
        segment.moveTo(lastMidPoint_);
        segment.quadTo(lastRawPoint_, mid);

        QPainter p(&committed_);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setCompositionMode(QPainter::CompositionMode_Clear);
        p.setPen(QPen(Qt::transparent, activeSize_, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(segment);

        QRect dirty = rectForPoints(lastMidPoint_, mid, activeSize_ + 4)
                          .united(rectForPoints(lastRawPoint_, pos, activeSize_ + 4));
        lastMidPoint_ = mid;
        lastRawPoint_ = pos;
        return dirty;
    }

    if (activeTool_ == Tool::Highlighter) {
        // Render full-opacity path on liveOverlay_, then paint() composites it uniformly at translucent alpha
        const QPointF mid = (lastRawPoint_ + pos) * 0.5;
        QPainterPath segment;
        segment.moveTo(lastMidPoint_);
        segment.quadTo(lastRawPoint_, mid);

        QPainter p(&liveOverlay_);
        p.setRenderHint(QPainter::Antialiasing, true);
        QColor solid = activeColor_;
        solid.setAlpha(255);
        p.setPen(QPen(solid, activeSize_, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(segment);

        QRect dirty = rectForPoints(lastMidPoint_, mid, activeSize_ + 6)
                          .united(rectForPoints(lastRawPoint_, pos, activeSize_ + 6));
        lastOverlayDirtyRect_ = lastOverlayDirtyRect_.united(dirty);
        lastMidPoint_ = mid;
        lastRawPoint_ = pos;
        hasInk_ = true;
        return dirty;
    }

    // Shape preview: clear previous overlay dirty rect and redraw crisp preview
    const QPointF endPt = constrain ? constrainPoint(strokeStart_, pos, activeTool_) : pos;
    if (!lastOverlayDirtyRect_.isEmpty()) {
        QPainter clearP(&liveOverlay_);
        clearP.setCompositionMode(QPainter::CompositionMode_Clear);
        clearP.fillRect(lastOverlayDirtyRect_, Qt::transparent);
    } else {
        liveOverlay_.fill(Qt::transparent);
    }

    QPainter p(&liveOverlay_);
    drawShape(p, activeTool_, strokeStart_, endPt, activeColor_, activeSize_);

    const int margin = activeTool_ == Tool::Arrow ? (activeSize_ * 5 + 48) : (activeSize_ + 12);
    QRect newDirty = rectForPoints(strokeStart_, endPt, margin);
    QRect combinedDirty = lastOverlayDirtyRect_.united(newDirty);
    lastOverlayDirtyRect_ = newDirty;
    lastRawPoint_ = endPt;
    hasInk_ = true;
    return combinedDirty;
}

QRect AnnotationCanvas::endStroke() {
    if (!drawing_) {
        return {};
    }
    drawing_ = false;

    QRect dirty = lastOverlayDirtyRect_;

    if (activeTool_ == Tool::Pen || activeTool_ == Tool::Eraser) {
        // Finish the tail from lastMidPoint_ to lastRawPoint_ for zero lag at stroke end
        if (lastMidPoint_ != lastRawPoint_) {
            QPainter p(&committed_);
            p.setRenderHint(QPainter::Antialiasing, true);
            if (activeTool_ == Tool::Eraser) {
                p.setCompositionMode(QPainter::CompositionMode_Clear);
                p.setPen(QPen(Qt::transparent, activeSize_, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            } else {
                p.setPen(QPen(activeColor_, activeSize_, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            }
            p.drawLine(lastMidPoint_, lastRawPoint_);
            dirty = dirty.united(rectForPoints(lastMidPoint_, lastRawPoint_, activeSize_ + 4));
        }
        if (activeTool_ == Tool::Eraser) {
            hasInk_ = computeHasInk(committed_);
        }
    } else if (activeTool_ == Tool::Highlighter) {
        // Composite highlighter scratch layer once at translucent opacity (no blotchy self-overlaps)
        QPainter p(&committed_);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        const qreal opacity = qBound(0.18, (static_cast<qreal>(activeColor_.alpha()) / 255.0) * 0.36, 0.48);
        p.setOpacity(opacity);
        p.drawImage(QPointF(0, 0), liveOverlay_);
        liveOverlay_.fill(Qt::transparent);
    } else {
        // Commit live shape overlay to main canvas
        QPainter p(&committed_);
        p.drawImage(QPointF(0, 0), liveOverlay_);
        liveOverlay_.fill(Qt::transparent);
    }

    lastOverlayDirtyRect_ = QRect();
    return dirty;
}

bool AnnotationCanvas::clear() {
    if (!hasInk_ && !drawing_) {
        return false;
    }
    if (drawing_) {
        drawing_ = false;
        liveOverlay_.fill(Qt::transparent);
    }
    pushUndoSnapshot();
    committed_.fill(Qt::transparent);
    hasInk_ = false;
    return true;
}

bool AnnotationCanvas::undo() {
    if (undoStack_.empty()) {
        return false;
    }
    if (drawing_) {
        drawing_ = false;
        liveOverlay_.fill(Qt::transparent);
    }
    redoStack_.push_back(committed_.copy());
    if (static_cast<int>(redoStack_.size()) > maxHistory_) {
        redoStack_.pop_front();
    }
    committed_ = std::move(undoStack_.back());
    undoStack_.pop_back();
    hasInk_ = computeHasInk(committed_);
    return true;
}

bool AnnotationCanvas::redo() {
    if (redoStack_.empty()) {
        return false;
    }
    if (drawing_) {
        drawing_ = false;
        liveOverlay_.fill(Qt::transparent);
    }
    undoStack_.push_back(committed_.copy());
    if (static_cast<int>(undoStack_.size()) > maxHistory_) {
        undoStack_.pop_front();
    }
    committed_ = std::move(redoStack_.back());
    redoStack_.pop_back();
    hasInk_ = computeHasInk(committed_);
    return true;
}

void AnnotationCanvas::paint(QPainter &painter, const QRect &clipRect) const {
    if (committed_.isNull()) {
        return;
    }

    const QRect logicalBounds(QPoint(0, 0), logicalSize_);
    const QRect target = clipRect.isEmpty() ? logicalBounds : clipRect.intersected(logicalBounds);
    if (target.isEmpty()) {
        return;
    }

    const QRectF source(
        target.x() * dpr_,
        target.y() * dpr_,
        target.width() * dpr_,
        target.height() * dpr_
    );
    painter.drawImage(target, committed_, source);

    if (drawing_ && !liveOverlay_.isNull()) {
        painter.save();
        if (activeTool_ == Tool::Highlighter) {
            const qreal opacity = qBound(0.18, (static_cast<qreal>(activeColor_.alpha()) / 255.0) * 0.36, 0.48);
            painter.setOpacity(opacity);
        }
        painter.drawImage(target, liveOverlay_, source);
        painter.restore();
    }
}

QImage AnnotationCanvas::compositedImage() const {
    QImage out = committed_.copy();
    if (drawing_ && !liveOverlay_.isNull()) {
        QPainter p(&out);
        if (activeTool_ == Tool::Highlighter) {
            p.setOpacity(qBound(0.18, (static_cast<qreal>(activeColor_.alpha()) / 255.0) * 0.36, 0.48));
        }
        p.drawImage(QPointF(0, 0), liveOverlay_);
    }
    return out;
}

bool AnnotationCanvas::computeHasInk(const QImage &img) const {
    if (img.isNull()) {
        return false;
    }
    // Fast scan across 32-bit ARGB pixels (stops immediately on first non-zero pixel)
    const int h = img.height();
    const int w = img.width();
    for (int y = 0; y < h; ++y) {
        const auto *row = reinterpret_cast<const quint32 *>(img.constScanLine(y));
        for (int x = 0; x < w; ++x) {
            if (row[x] != 0) {
                return true;
            }
        }
    }
    return false;
}

} // namespace umbra
