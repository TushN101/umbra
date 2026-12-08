#pragma once

#include <QColor>
#include <QFont>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPoint>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <QVector>
#include <QtGlobal>

namespace umbra {

enum class Tool {
    Pen = 0,
    Highlighter = 1,
    Line = 2,
    Arrow = 3,
    Rectangle = 4,
    Ellipse = 5,
    Eraser = 6
};

enum class ThemeMode {
    Dark = 0,
    Light = 1
};

struct ColorSwatch {
    const char *name;
    QColor color;
};

inline QVector<ColorSwatch> defaultSwatches() {
    return {
        {"Pure White",    QColor(255, 255, 255)},
        {"Coral Red",     QColor(255,  69,  58)},
        {"Solar Amber",   QColor(255, 214,  10)},
        {"Emerald",       QColor( 48, 209,  88)},
        {"Electric Blue", QColor( 10, 132, 255)},
        {"Orchid Purple", QColor(191,  90, 242)},
        {"Graphite",      QColor( 28,  28,  30)},
    };
}

struct ThemeTokens {
    QColor glassTop;
    QColor glassBottom;
    QColor glassBorderOuter;
    QColor glassBorderInner;
    QColor shadowColor;

    QColor textPrimary;
    QColor textSecondary;
    QColor textMuted;

    QColor itemHover;
    QColor itemActiveBg;
    QColor itemActiveBorder;
    QColor accent;
    QColor danger;
    QColor divider;

    QColor sliderTrack;
    QColor sliderFill;
    QColor sliderKnob;
    QColor sliderKnobBorder;

    QColor watermarkBg;
    QColor watermarkText;
    QColor watermarkDot;
};

inline ThemeTokens themeFor(ThemeMode mode) {
    if (mode == ThemeMode::Light) {
        return {
            /* glassTop         */ QColor(248, 248, 252, 236),
            /* glassBottom      */ QColor(235, 236, 242, 230),
            /* glassBorderOuter */ QColor(0, 0, 0, 34),
            /* glassBorderInner */ QColor(255, 255, 255, 190),
            /* shadowColor      */ QColor(0, 0, 0, 48),

            /* textPrimary      */ QColor(24, 24, 28, 245),
            /* textSecondary    */ QColor(68, 68, 76, 220),
            /* textMuted        */ QColor(120, 120, 130, 190),

            /* itemHover        */ QColor(0, 0, 0, 16),
            /* itemActiveBg     */ QColor(10, 132, 255, 34),
            /* itemActiveBorder */ QColor(10, 132, 255, 110),
            /* accent           */ QColor(0, 122, 255),
            /* danger           */ QColor(255, 59, 48),
            /* divider          */ QColor(0, 0, 0, 22),

            /* sliderTrack      */ QColor(0, 0, 0, 28),
            /* sliderFill       */ QColor(0, 122, 255),
            /* sliderKnob       */ QColor(255, 255, 255),
            /* sliderKnobBorder */ QColor(0, 0, 0, 40),

            /* watermarkBg      */ QColor(246, 246, 250, 175),
            /* watermarkText    */ QColor(28, 28, 34, 195),
            /* watermarkDot     */ QColor(48, 209, 88),
        };
    }

    // Default: Apple Dark Smoked Glass
    return {
        /* glassTop         */ QColor(36, 36, 42, 232),
        /* glassBottom      */ QColor(22, 22, 26, 238),
        /* glassBorderOuter */ QColor(0, 0, 0, 145),
        /* glassBorderInner */ QColor(255, 255, 255, 36),
        /* shadowColor      */ QColor(0, 0, 0, 115),

        /* textPrimary      */ QColor(248, 248, 252, 245),
        /* textSecondary    */ QColor(186, 186, 196, 220),
        /* textMuted        */ QColor(128, 128, 140, 185),

        /* itemHover        */ QColor(255, 255, 255, 22),
        /* itemActiveBg     */ QColor(255, 255, 255, 36),
        /* itemActiveBorder */ QColor(255, 255, 255, 58),
        /* accent           */ QColor(10, 132, 255),
        /* danger           */ QColor(255, 69, 58),
        /* divider          */ QColor(255, 255, 255, 26),

        /* sliderTrack      */ QColor(255, 255, 255, 36),
        /* sliderFill       */ QColor(10, 132, 255),
        /* sliderKnob       */ QColor(255, 255, 255),
        /* sliderKnobBorder */ QColor(0, 0, 0, 60),

        /* watermarkBg      */ QColor(22, 22, 26, 170),
        /* watermarkText    */ QColor(245, 245, 250, 210),
        /* watermarkDot     */ QColor(48, 209, 88),
    };
}

inline QFont uiFont(int pointSize, QFont::Weight weight = QFont::Medium) {
    QFont font;
#if defined(Q_OS_MACOS)
    font.setFamily(QStringLiteral(".AppleSystemUIFont"));
#elif defined(Q_OS_WIN)
    font.setFamily(QStringLiteral("Segoe UI Variable Text"));
#else
    font.setFamily(QStringLiteral("Inter"));
#endif
    font.setPointSize(pointSize);
    font.setWeight(weight);
    font.setStyleStrategy(QFont::PreferAntialias);
    return font;
}

inline void drawGlassPanel(QPainter &painter, const QRectF &rect, qreal radius, const ThemeTokens &theme, bool drawShadow = true) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (drawShadow) {
        // Soft multi-layered ambient + key elevation shadow (avoids QGraphicsDropShadowEffect glitches)
        struct ShadowLayer {
            qreal spread;
            qreal yOffset;
            qreal alphaScale;
        };
        constexpr ShadowLayer layers[] = {
            {7.0, 5.0, 0.16},
            {4.0, 3.0, 0.24},
            {1.5, 1.5, 0.34},
        };
        for (const auto &layer : layers) {
            QRectF sRect = rect.adjusted(-layer.spread, -layer.spread + layer.yOffset,
                                         layer.spread, layer.spread + layer.yOffset);
            QColor c = theme.shadowColor;
            c.setAlpha(static_cast<int>(c.alpha() * layer.alphaScale));
            painter.setPen(Qt::NoPen);
            painter.setBrush(c);
            painter.drawRoundedRect(sRect, radius + layer.spread * 0.55, radius + layer.spread * 0.55);
        }
    }

    // Translucent vertical glass gradient
    QLinearGradient grad(rect.topLeft(), rect.bottomLeft());
    grad.setColorAt(0.0, theme.glassTop);
    grad.setColorAt(1.0, theme.glassBottom);

    painter.setPen(Qt::NoPen);
    painter.setBrush(grad);
    painter.drawRoundedRect(rect, radius, radius);

    // Subtle specular top-edge sheen
    QRectF innerRect = rect.adjusted(0.75, 0.75, -0.75, -0.75);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(theme.glassBorderInner, 1.0));
    painter.drawRoundedRect(innerRect, qMax(0.0, radius - 0.75), qMax(0.0, radius - 0.75));

    // Crisp outer hairline border
    painter.setPen(QPen(theme.glassBorderOuter, 1.0));
    painter.drawRoundedRect(rect.adjusted(0.25, 0.25, -0.25, -0.25), radius, radius);

    painter.restore();
}

inline QString toolDisplayName(Tool tool) {
    switch (tool) {
        case Tool::Pen:         return QStringLiteral("Pen");
        case Tool::Highlighter: return QStringLiteral("Highlighter");
        case Tool::Line:        return QStringLiteral("Line");
        case Tool::Arrow:       return QStringLiteral("Arrow");
        case Tool::Rectangle:   return QStringLiteral("Rectangle");
        case Tool::Ellipse:     return QStringLiteral("Ellipse");
        case Tool::Eraser:      return QStringLiteral("Eraser");
    }
    return QStringLiteral("Pen");
}

inline QPointF eventPosF(const QMouseEvent *event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return event->position();
#else
    return event->localPos();
#endif
}

inline QPoint eventGlobalPos(const QMouseEvent *event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return event->globalPosition().toPoint();
#else
    return event->globalPos();
#endif
}

} // namespace umbra
