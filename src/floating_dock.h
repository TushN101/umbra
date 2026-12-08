#pragma once

#include "icons.h"
#include "theme.h"

#include <QColor>
#include <QPoint>
#include <QRect>
#include <QRectF>
#include <QString>
#include <QVariantAnimation>
#include <QVector>
#include <QWidget>

namespace umbra {

class FloatingDock : public QWidget {
    Q_OBJECT

public:
    explicit FloatingDock(QWidget *parent = nullptr);

    void setActiveTool(Tool tool);
    void setActiveColor(const QColor &color);
    void setSizeRangeAndValue(int minSize, int maxSize, int value);
    void setCanUndo(bool canUndo);
    void setCanRedo(bool canRedo);
    void setHasInk(bool hasInk);
    void setHelpOpen(bool open);
    void setThemeMode(ThemeMode mode);

    void positionDefault(const QRect &parentBounds);
    void clampToBounds(const QRect &parentBounds);
    void setCollapsed(bool collapsed, bool animate = true);

    QPoint paletteAnchorInParent() const;

signals:
    void toolSelected(Tool tool);
    void colorSelected(const QColor &color);
    void paletteRequested(const QPoint &anchorBottomCenter);
    void sizeChanged(int value);
    void undoRequested();
    void redoRequested();
    void clearRequested();
    void themeToggleRequested();
    void helpRequested();
    void collapseRequested();
    void exitRequested();
    void tooltipRequested(const QRect &anchorInParent, const QString &title,
                          const QString &shortcut, const QString &hint);
    void tooltipDismissed();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    enum class ItemKind {
        Grip,
        ToolBtn,
        Swatch,
        PaletteBtn,
        Slider,
        UndoBtn,
        RedoBtn,
        ClearBtn,
        ThemeBtn,
        HelpBtn,
        CollapseBtn,
        ExitBtn
    };

    struct HitItem {
        ItemKind kind;
        QRectF rect;
        int index = 0;
        Tool tool = Tool::Pen;
        ActionGlyph glyph = ActionGlyph::Pen;
        QString tipTitle;
        QString tipShortcut;
        QString tipHint;
    };

    void rebuildLayout();
    int hitTest(const QPointF &pos) const;
    bool isItemEnabled(const HitItem &item) const;
    void updateSliderFromX(qreal x);

    ThemeMode themeMode_ = ThemeMode::Dark;
    Tool activeTool_ = Tool::Pen;
    QColor activeColor_ = Qt::white;
    int minSize_ = 1;
    int maxSize_ = 24;
    int currentSize_ = 5;
    bool canUndo_ = false;
    bool canRedo_ = false;
    bool hasInk_ = false;
    bool helpOpen_ = false;

    QVector<HitItem> items_;
    QVector<qreal> dividerXs_;
    QRectF pillRect_;
    QRectF sliderTrackRect_;
    QRectF sizeReadoutRect_;
    QRectF paletteItemRect_;

    int hoveredIndex_ = -1;
    int pressedIndex_ = -1;
    bool draggingSlider_ = false;
    bool draggingDock_ = false;
    bool hasCustomPosition_ = false;
    QPoint dragOffset_;
    QPoint restingPos_;

    bool collapsed_ = false;
    qreal visibilityProgress_ = 1.0;
    QVariantAnimation *collapseAnim_ = nullptr;
};

} // namespace umbra
