#pragma once

#include "theme.h"

#include <QColor>
#include <QCursor>
#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QRectF>

namespace umbra {

enum class ActionGlyph {
    Pen,
    Highlighter,
    Line,
    Arrow,
    Rectangle,
    Ellipse,
    Eraser,
    Undo,
    Redo,
    Clear,
    Palette,
    ThemeSun,
    ThemeMoon,
    HideDock,
    ShowDock,
    CursorToggle,
    Help,
    Close
};

void paintGlyph(QPainter &painter, ActionGlyph glyph, const QRectF &bounds, const QColor &color, qreal strokeWidth = 1.75);
ActionGlyph glyphForTool(Tool tool);

QIcon createGlyphIcon(ActionGlyph glyph, const QColor &color, int logicalSize = 18, qreal dpr = 2.0);
QPixmap createAppBadgePixmap(int size = 64);

QCursor createPenCursor(const QColor &brushColor, int brushSize, qreal dpr = 1.0);
QCursor createHighlighterCursor(const QColor &brushColor, int brushSize, qreal dpr = 1.0);
QCursor createEraserCursor(int eraserSize, qreal dpr = 1.0);
QCursor createCrosshairCursor(const QColor &accentColor, qreal dpr = 1.0);

} // namespace umbra
