#pragma once

#include "canvas.h"
#include "color_popover.h"
#include "floating_dock.h"
#include "hud_toast.h"
#include "theme.h"

#include <QColor>
#include <QSettings>
#include <QVariantAnimation>
#include <QWidget>

class QContextMenuEvent;
class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QResizeEvent;
class QShowEvent;
class QWheelEvent;

class Umbra : public QWidget {
    Q_OBJECT

public:
    explicit Umbra(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    void loadSettings();
    void saveSettings();

    void applyTool(umbra::Tool tool, bool announce = true);
    void applyColor(const QColor &color, bool save = true);
    void applyTheme(umbra::ThemeMode mode, bool announce = true);
    void setActiveToolSize(int value, bool announce = false);

    int activeToolSize() const;
    int activeToolMinSize() const;
    int activeToolMaxSize() const;

    void refreshCursor();
    void syncDockState();
    void performUndo();
    void performRedo();
    void performClear();
    void toggleDockVisibility();
    void toggleCustomCursor();
    void openNativeColorDialog();
    void requestSmoothClose();

    QRectF watermarkRect() const;
    void paintWatermark(QPainter &painter) const;

    QSettings settings_;
    umbra::AnnotationCanvas canvas_;

    umbra::FloatingDock *dock_ = nullptr;
    umbra::ColorPopover *colorPopover_ = nullptr;
    umbra::HudToast *toast_ = nullptr;
    umbra::ShortcutsOverlay *shortcutsOverlay_ = nullptr;

    umbra::Tool activeTool_ = umbra::Tool::Pen;
    umbra::Tool previousDrawTool_ = umbra::Tool::Pen;
    umbra::ThemeMode themeMode_ = umbra::ThemeMode::Dark;

    QColor brushColor_ = Qt::white;
    int brushSize_ = 5;
    int highlighterSize_ = 24;
    int eraserSize_ = 22;

    bool customCursorEnabled_ = true;
    bool dockVisible_ = true;
    bool closing_ = false;
    bool entrancePlayed_ = false;
    bool watermarkHovered_ = false;

    qreal watermarkOpacity_ = 0.85;
    QVariantAnimation *windowFadeAnim_ = nullptr;
    QVariantAnimation *watermarkAnim_ = nullptr;
};
