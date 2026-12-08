#include "icons.h"

#include <QConicalGradient>
#include <QLinearGradient>
#include <QPainterPath>
#include <QPen>
#include <QRadialGradient>
#include <QtMath>

namespace umbra {

namespace {
constexpr qreal kPi = 3.14159265358979323846;
} // namespace

ActionGlyph glyphForTool(Tool tool) {
    switch (tool) {
        case Tool::Pen:         return ActionGlyph::Pen;
        case Tool::Highlighter: return ActionGlyph::Highlighter;
        case Tool::Line:        return ActionGlyph::Line;
        case Tool::Arrow:       return ActionGlyph::Arrow;
        case Tool::Rectangle:   return ActionGlyph::Rectangle;
        case Tool::Ellipse:     return ActionGlyph::Ellipse;
        case Tool::Eraser:      return ActionGlyph::Eraser;
    }
    return ActionGlyph::Pen;
}

void paintGlyph(QPainter &painter, ActionGlyph glyph, const QRectF &bounds, const QColor &color, qreal strokeWidth) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    const qreal w = bounds.width();
    const qreal h = bounds.height();
    const qreal s = qMin(w, h);
    const QPointF c = bounds.center();
    const qreal scale = s / 20.0;

    painter.translate(c);
    painter.scale(scale, scale);

    QPen pen(color, strokeWidth / scale * (s / 20.0), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    pen.setWidthF(strokeWidth);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    switch (glyph) {
        case ActionGlyph::Pen: {
            // Precision angled Apple Pencil silhouette
            QPainterPath path;
            path.moveTo(-6.2, 6.2);
            path.lineTo(-4.8, 1.4);
            path.lineTo(3.2, -6.6);
            path.quadTo(4.7, -8.1, 6.2, -6.6);
            path.lineTo(6.6, -6.2);
            path.quadTo(8.1, -4.7, 6.6, -3.2);
            path.lineTo(-1.4, 4.8);
            path.closeSubpath();
            painter.drawPath(path);
            painter.drawLine(QPointF(1.4, -4.8), QPointF(4.8, -1.4));
            break;
        }
        case ActionGlyph::Highlighter: {
            // Chisel-tip marker + translucent highlight stroke
            QColor accentFill = color;
            accentFill.setAlpha(65);
            painter.setPen(Qt::NoPen);
            painter.setBrush(accentFill);
            painter.drawRoundedRect(QRectF(-7.2, 5.2, 14.4, 2.8), 1.4, 1.4);

            painter.setPen(pen);
            painter.setBrush(Qt::NoBrush);
            QPainterPath body;
            body.moveTo(-4.5, 4.0);
            body.lineTo(-2.5, 0.5);
            body.lineTo(3.4, -6.8);
            body.lineTo(7.0, -3.2);
            body.lineTo(0.8, 3.8);
            body.closeSubpath();
            painter.drawPath(body);
            painter.drawLine(QPointF(1.2, -4.0), QPointF(4.6, -0.6));
            break;
        }
        case ActionGlyph::Line: {
            painter.drawLine(QPointF(-6.2, 6.2), QPointF(6.2, -6.2));
            painter.setBrush(color);
            painter.setPen(Qt::NoPen);
            painter.drawEllipse(QPointF(-6.2, 6.2), 1.6, 1.6);
            painter.drawEllipse(QPointF(6.2, -6.2), 1.6, 1.6);
            break;
        }
        case ActionGlyph::Arrow: {
            painter.drawLine(QPointF(-6.2, 6.2), QPointF(6.0, -6.0));
            QPainterPath head;
            head.moveTo(0.4, -6.2);
            head.lineTo(6.2, -6.2);
            head.lineTo(6.2, -0.4);
            painter.drawPath(head);
            break;
        }
        case ActionGlyph::Rectangle: {
            painter.drawRoundedRect(QRectF(-6.5, -5.2, 13.0, 10.4), 2.2, 2.2);
            break;
        }
        case ActionGlyph::Ellipse: {
            painter.drawEllipse(QRectF(-6.6, -5.2, 13.2, 10.4));
            break;
        }
        case ActionGlyph::Eraser: {
            // Sleek tilted block eraser with divider seam + baseline
            QPainterPath body;
            body.moveTo(-2.4, 6.4);
            body.lineTo(-6.6, 2.2);
            body.quadTo(-7.6, 1.2, -6.6, 0.2);
            body.lineTo(0.2, -6.6);
            body.quadTo(1.2, -7.6, 2.2, -6.6);
            body.lineTo(6.6, -2.2);
            body.quadTo(7.6, -1.2, 6.6, -0.2);
            body.lineTo(0.2, 6.4);
            body.closeSubpath();
            painter.drawPath(body);
            painter.drawLine(QPointF(-2.8, -2.8), QPointF(2.8, 2.8));
            painter.drawLine(QPointF(-3.0, 6.4), QPointF(7.2, 6.4));
            break;
        }
        case ActionGlyph::Undo: {
            QPainterPath arc;
            arc.moveTo(-5.8, -2.2);
            arc.lineTo(1.6, -2.2);
            arc.arcTo(QRectF(-2.6, -2.2, 8.6, 8.6), 90.0, -180.0);
            arc.lineTo(-2.2, 6.4);
            painter.drawPath(arc);

            QPainterPath tip;
            tip.moveTo(-2.6, -5.6);
            tip.lineTo(-6.2, -2.2);
            tip.lineTo(-2.6, 1.2);
            painter.drawPath(tip);
            break;
        }
        case ActionGlyph::Redo: {
            QPainterPath arc;
            arc.moveTo(5.8, -2.2);
            arc.lineTo(-1.6, -2.2);
            arc.arcTo(QRectF(-6.0, -2.2, 8.6, 8.6), 90.0, 180.0);
            arc.lineTo(2.2, 6.4);
            painter.drawPath(arc);

            QPainterPath tip;
            tip.moveTo(2.6, -5.6);
            tip.lineTo(6.2, -2.2);
            tip.lineTo(2.6, 1.2);
            painter.drawPath(tip);
            break;
        }
        case ActionGlyph::Clear: {
            // Minimalist trash / clear glyph
            painter.drawLine(QPointF(-6.5, -4.2), QPointF(6.5, -4.2));
            painter.drawRoundedRect(QRectF(-2.4, -7.0, 4.8, 2.8), 1.0, 1.0);
            QPainterPath bin;
            bin.moveTo(-4.8, -4.0);
            bin.lineTo(-4.0, 5.8);
            bin.quadTo(-3.9, 6.8, -2.8, 6.8);
            bin.lineTo(2.8, 6.8);
            bin.quadTo(3.9, 6.8, 4.0, 5.8);
            bin.lineTo(4.8, -4.0);
            painter.drawPath(bin);
            painter.drawLine(QPointF(-1.6, -1.2), QPointF(-1.4, 4.0));
            painter.drawLine(QPointF(1.6, -1.2), QPointF(1.4, 4.0));
            break;
        }
        case ActionGlyph::Palette: {
            // Apple multicolor spectrum ring
            QConicalGradient ring(QPointF(0, 0), 90.0);
            ring.setColorAt(0.00, QColor(255, 69, 58));
            ring.setColorAt(0.17, QColor(255, 159, 10));
            ring.setColorAt(0.33, QColor(255, 214, 10));
            ring.setColorAt(0.50, QColor(48, 209, 88));
            ring.setColorAt(0.67, QColor(10, 132, 255));
            ring.setColorAt(0.83, QColor(191, 90, 242));
            ring.setColorAt(1.00, QColor(255, 69, 58));
            painter.setPen(QPen(QBrush(ring), 3.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(QPointF(0, 0), 6.2, 6.2);
            break;
        }
        case ActionGlyph::ThemeSun: {
            painter.drawEllipse(QPointF(0, 0), 3.4, 3.4);
            for (int i = 0; i < 8; ++i) {
                const qreal angle = i * kPi / 4.0;
                painter.drawLine(QPointF(qCos(angle) * 5.6, qSin(angle) * 5.6),
                                 QPointF(qCos(angle) * 7.4, qSin(angle) * 7.4));
            }
            break;
        }
        case ActionGlyph::ThemeMoon: {
            QPainterPath moon;
            moon.addEllipse(QPointF(0, 0), 6.2, 6.2);
            QPainterPath cutout;
            cutout.addEllipse(QPointF(2.8, -2.4), 5.2, 5.2);
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(moon.subtracted(cutout));
            break;
        }
        case ActionGlyph::HideDock: {
            QPainterPath chev;
            chev.moveTo(-5.2, -2.2);
            chev.lineTo(0.0, 3.0);
            chev.lineTo(5.2, -2.2);
            painter.drawPath(chev);
            painter.drawLine(QPointF(-5.4, 6.0), QPointF(5.4, 6.0));
            break;
        }
        case ActionGlyph::ShowDock: {
            QPainterPath chev;
            chev.moveTo(-5.2, 2.2);
            chev.lineTo(0.0, -3.0);
            chev.lineTo(5.2, 2.2);
            painter.drawPath(chev);
            break;
        }
        case ActionGlyph::CursorToggle: {
            QPainterPath cursor;
            cursor.moveTo(-4.4, -6.4);
            cursor.lineTo(-4.4, 5.4);
            cursor.lineTo(-1.0, 2.4);
            cursor.lineTo(1.8, 6.8);
            cursor.lineTo(3.6, 5.8);
            cursor.lineTo(0.8, 1.4);
            cursor.lineTo(5.2, 1.2);
            cursor.closeSubpath();
            painter.drawPath(cursor);
            break;
        }
        case ActionGlyph::Help: {
            painter.drawEllipse(QPointF(0, 0), 7.2, 7.2);
            QPainterPath q;
            q.moveTo(-2.0, -2.2);
            q.cubicTo(-2.0, -4.4, 2.2, -4.4, 2.2, -2.0);
            q.cubicTo(2.2, -0.4, 0.0, -0.2, 0.0, 1.6);
            painter.drawPath(q);
            painter.setPen(Qt::NoPen);
            painter.setBrush(color);
            painter.drawEllipse(QPointF(0.0, 4.0), 1.0, 1.0);
            break;
        }
        case ActionGlyph::Close: {
            painter.drawLine(QPointF(-5.0, -5.0), QPointF(5.0, 5.0));
            painter.drawLine(QPointF(5.0, -5.0), QPointF(-5.0, 5.0));
            break;
        }
    }

    painter.restore();
}

QIcon createGlyphIcon(ActionGlyph glyph, const QColor &color, int logicalSize, qreal dpr) {
    const int px = qRound(logicalSize * dpr);
    QPixmap pix(px, px);
    pix.fill(Qt::transparent);
    pix.setDevicePixelRatio(dpr);

    QPainter p(&pix);
    paintGlyph(p, glyph, QRectF(1, 1, logicalSize - 2, logicalSize - 2), color, 1.65);
    return QIcon(pix);
}

QPixmap createAppBadgePixmap(int size) {
    QPixmap pix(size, size);
    pix.fill(Qt::transparent);

    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF r(2, 2, size - 4, size - 4);
    const qreal rad = size * 0.24;

    // Squircle obsidian-indigo gradient backdrop
    QLinearGradient bg(r.topLeft(), r.bottomRight());
    bg.setColorAt(0.0, QColor(34, 38, 52));
    bg.setColorAt(0.55, QColor(20, 22, 32));
    bg.setColorAt(1.0, QColor(12, 13, 18));

    p.setPen(QPen(QColor(255, 255, 255, 45), qMax(1.0, size * 0.02)));
    p.setBrush(bg);
    p.drawRoundedRect(r, rad, rad);

    // Subtle luminous blue-violet glow sweep behind stylus mark
    QRadialGradient glow(QPointF(size * 0.62, size * 0.36), size * 0.45);
    glow.setColorAt(0.0, QColor(10, 132, 255, 95));
    glow.setColorAt(1.0, QColor(10, 132, 255, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(glow);
    p.drawRoundedRect(r, rad, rad);

    // Crisp flowing ink ribbon + stylus nib
    QPainterPath ribbon;
    ribbon.moveTo(size * 0.22, size * 0.72);
    ribbon.cubicTo(size * 0.34, size * 0.80, size * 0.56, size * 0.62, size * 0.76, size * 0.70);
    QLinearGradient inkGrad(QPointF(size * 0.2, size * 0.7), QPointF(size * 0.8, size * 0.7));
    inkGrad.setColorAt(0.0, QColor(10, 132, 255));
    inkGrad.setColorAt(0.5, QColor(100, 210, 255));
    inkGrad.setColorAt(1.0, QColor(255, 255, 255));
    p.setPen(QPen(QBrush(inkGrad), size * 0.075, Qt::SolidLine, Qt::RoundCap));
    p.setBrush(Qt::NoBrush);
    p.drawPath(ribbon);

    paintGlyph(p, ActionGlyph::Pen, QRectF(size * 0.24, size * 0.16, size * 0.52, size * 0.52), Qt::white, 1.9);
    return pix;
}

QCursor createPenCursor(const QColor &brushColor, int brushSize, qreal dpr) {
    // Precision dual-contrast dot + crisp crosshair ticks so tip is unmistakable on any background
    const qreal clampedDpr = qBound(1.0, dpr, 3.0);
    const int dotDiameter = qBound(4, brushSize, 26);
    const int logicalSize = qMax(28, dotDiameter + 16);
    const int px = qRound(logicalSize * clampedDpr);

    QPixmap pix(px, px);
    pix.fill(Qt::transparent);
    pix.setDevicePixelRatio(clampedDpr);

    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QPointF c(logicalSize / 2.0, logicalSize / 2.0);
    const qreal r = dotDiameter / 2.0;

    // Subtle dark outer halo for visibility on white backgrounds
    p.setPen(QPen(QColor(0, 0, 0, 185), 2.4));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(c, r + 1.1, r + 1.1);

    // Crisp white inner ring
    p.setPen(QPen(QColor(255, 255, 255, 235), 1.2));
    p.drawEllipse(c, r + 0.5, r + 0.5);

    // Active color fill dot
    QColor fill = brushColor;
    fill.setAlpha(qMax(120, brushColor.alpha()));
    p.setPen(Qt::NoPen);
    p.setBrush(fill);
    p.drawEllipse(c, qMax(1.8, r - 0.3), qMax(1.8, r - 0.3));

    // Four delicate precision ticks when brush is small
    if (dotDiameter <= 14) {
        const qreal t0 = r + 3.2;
        const qreal t1 = r + 6.2;
        auto drawTick = [&](QPointF a, QPointF b) {
            p.setPen(QPen(QColor(0, 0, 0, 165), 2.2, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(a, b);
            p.setPen(QPen(QColor(255, 255, 255, 230), 1.0, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(a, b);
        };
        drawTick(QPointF(c.x() - t1, c.y()), QPointF(c.x() - t0, c.y()));
        drawTick(QPointF(c.x() + t0, c.y()), QPointF(c.x() + t1, c.y()));
        drawTick(QPointF(c.x(), c.y() - t1), QPointF(c.x(), c.y() - t0));
        drawTick(QPointF(c.x(), c.y() + t0), QPointF(c.x(), c.y() + t1));
    }

    const int hot = logicalSize / 2;
    return QCursor(pix, hot, hot);
}

QCursor createHighlighterCursor(const QColor &brushColor, int brushSize, qreal dpr) {
    const qreal clampedDpr = qBound(1.0, dpr, 3.0);
    const int d = qBound(14, brushSize, 52);
    const int logicalSize = d + 10;
    const int px = qRound(logicalSize * clampedDpr);

    QPixmap pix(px, px);
    pix.fill(Qt::transparent);
    pix.setDevicePixelRatio(clampedDpr);

    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QPointF c(logicalSize / 2.0, logicalSize / 2.0);
    const qreal r = d / 2.0;

    QColor tint = brushColor;
    tint.setAlpha(72);
    p.setPen(Qt::NoPen);
    p.setBrush(tint);
    p.drawEllipse(c, r, r);

    p.setPen(QPen(QColor(0, 0, 0, 150), 2.0));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(c, r, r);

    p.setPen(QPen(QColor(255, 255, 255, 210), 1.0));
    p.drawEllipse(c, r - 0.8, r - 0.8);

    // Center pinpoint
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 230));
    p.drawEllipse(c, 1.5, 1.5);

    const int hot = logicalSize / 2;
    return QCursor(pix, hot, hot);
}

QCursor createEraserCursor(int eraserSize, qreal dpr) {
    // True-to-size dual-contrast ring matching exact eraser diameter
    const qreal clampedDpr = qBound(1.0, dpr, 3.0);
    const int d = qBound(12, eraserSize, 64);
    const int logicalSize = d + 10;
    const int px = qRound(logicalSize * clampedDpr);

    QPixmap pix(px, px);
    pix.fill(Qt::transparent);
    pix.setDevicePixelRatio(clampedDpr);

    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QPointF c(logicalSize / 2.0, logicalSize / 2.0);
    const qreal r = d / 2.0;

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 32));
    p.drawEllipse(c, r, r);

    p.setPen(QPen(QColor(0, 0, 0, 175), 2.4));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(c, r, r);

    p.setPen(QPen(QColor(255, 255, 255, 240), 1.2, Qt::DashLine));
    p.drawEllipse(c, r - 0.6, r - 0.6);

    const int hot = logicalSize / 2;
    return QCursor(pix, hot, hot);
}

QCursor createCrosshairCursor(const QColor &accentColor, qreal dpr) {
    const qreal clampedDpr = qBound(1.0, dpr, 3.0);
    const int logicalSize = 26;
    const int px = qRound(logicalSize * clampedDpr);

    QPixmap pix(px, px);
    pix.fill(Qt::transparent);
    pix.setDevicePixelRatio(clampedDpr);

    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal c = logicalSize / 2.0;
    auto line = [&](QPointF a, QPointF b) {
        p.setPen(QPen(QColor(0, 0, 0, 180), 2.8, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(a, b);
        p.setPen(QPen(Qt::white, 1.3, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(a, b);
    };
    line(QPointF(c - 9.0, c), QPointF(c - 3.0, c));
    line(QPointF(c + 3.0, c), QPointF(c + 9.0, c));
    line(QPointF(c, c - 9.0), QPointF(c, c - 3.0));
    line(QPointF(c, c + 3.0), QPointF(c, c + 9.0));

    p.setPen(Qt::NoPen);
    p.setBrush(accentColor);
    p.drawEllipse(QPointF(c, c), 1.7, 1.7);

    const int hot = logicalSize / 2;
    return QCursor(pix, hot, hot);
}

} // namespace umbra
