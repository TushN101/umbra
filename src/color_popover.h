#pragma once

#include "theme.h"

#include <QColor>
#include <QPoint>
#include <QVariantAnimation>
#include <QWidget>

namespace umbra {

class ColorPopover : public QWidget {
    Q_OBJECT

public:
    explicit ColorPopover(QWidget *parent = nullptr);

    void setColor(const QColor &color);
    QColor color() const { return currentColor(); }

    void setThemeMode(ThemeMode mode);
    void openAt(const QPoint &anchorBottomCenter, const QRect &bounds);
    void dismiss();

signals:
    void colorChanged(const QColor &color);
    void nativePickerRequested();
    void dismissed();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    enum class DragTarget {
        None,
        SatVal,
        Hue,
        Alpha
    };

    QColor currentColor() const;
    void emitColor();
    void updateFromPosition(const QPointF &pos);
    void paintCheckerboard(QPainter &painter, const QRectF &rect, qreal radius) const;

    QRectF panelRect() const;
    QRectF svRect() const;
    QRectF hueRect() const;
    QRectF alphaRect() const;
    QRectF swatchRect(int index) const;
    QRectF nativeButtonRect() const;

    ThemeMode themeMode_ = ThemeMode::Dark;
    qreal hue_ = 0.0;        // 0..1
    qreal sat_ = 0.0;        // 0..1
    qreal val_ = 1.0;        // 0..1
    qreal alpha_ = 1.0;      // 0..1
    DragTarget dragTarget_ = DragTarget::None;
    bool hoverNativeBtn_ = false;
    int hoverSwatch_ = -1;

    QVariantAnimation *anim_ = nullptr;
    qreal animProgress_ = 1.0;
    QPoint targetPos_;
};

} // namespace umbra
