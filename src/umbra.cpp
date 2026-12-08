#include "umbra.h"

#include "context_menu.h"
#include "icons.h"

#include <QApplication>
#include <QColorDialog>
#include <QContextMenuEvent>
#include <QCursor>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QScreen>
#include <QShowEvent>
#include <QWheelEvent>

using namespace umbra;

namespace {
constexpr int kMinPenSize = 1;
constexpr int kMaxPenSize = 24;
constexpr int kMinHighlighterSize = 12;
constexpr int kMaxHighlighterSize = 56;
constexpr int kMinEraserSize = 10;
constexpr int kMaxEraserSize = 64;
} // namespace

Umbra::Umbra(QWidget *parent)
    : QWidget(parent),
      settings_(QStringLiteral("NorzOman"), QStringLiteral("Umbra")),
      canvas_(30) {
    loadSettings();

    // Window setup: frameless translucent full-screen overlay above all windows
    setWindowTitle(QStringLiteral("Umbra"));
    setWindowIcon(QIcon(createAppBadgePixmap(128)));
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    // Target the monitor currently containing the cursor (multi-monitor friendly)
    QScreen *targetScreen = QGuiApplication::screenAt(QCursor::pos());
    if (!targetScreen) {
        targetScreen = QGuiApplication::primaryScreen();
    }
    if (targetScreen) {
        setGeometry(targetScreen->geometry());
    } else {
        resize(1280, 720);
    }

    canvas_.initialize(size(), devicePixelRatioF());

    // Build floating Apple-styled UI overlays
    dock_ = new FloatingDock(this);
    colorPopover_ = new ColorPopover(this);
    toast_ = new HudToast(this);
    shortcutsOverlay_ = new ShortcutsOverlay(this);

    connect(dock_, &FloatingDock::toolSelected, this, [this](Tool t) {
        applyTool(t, true);
    });
    connect(dock_, &FloatingDock::colorSelected, this, [this](const QColor &c) {
        if (activeTool_ == Tool::Eraser) {
            applyTool(previousDrawTool_, false);
        }
        applyColor(c, true);
    });
    connect(dock_, &FloatingDock::paletteRequested, this, [this](const QPoint &anchor) {
        if (colorPopover_->isVisible()) {
            colorPopover_->dismiss();
        } else {
            colorPopover_->setColor(brushColor_);
            colorPopover_->openAt(anchor, rect());
        }
    });
    connect(dock_, &FloatingDock::sizeChanged, this, [this](int val) {
        setActiveToolSize(val, false);
    });
    connect(dock_, &FloatingDock::undoRequested, this, &Umbra::performUndo);
    connect(dock_, &FloatingDock::redoRequested, this, &Umbra::performRedo);
    connect(dock_, &FloatingDock::clearRequested, this, &Umbra::performClear);
    connect(dock_, &FloatingDock::themeToggleRequested, this, [this]() {
        applyTheme(themeMode_ == ThemeMode::Dark ? ThemeMode::Light : ThemeMode::Dark, true);
    });
    connect(dock_, &FloatingDock::collapseRequested, this, &Umbra::toggleDockVisibility);
    connect(dock_, &FloatingDock::exitRequested, this, &Umbra::requestSmoothClose);

    connect(colorPopover_, &ColorPopover::colorChanged, this, [this](const QColor &c) {
        if (activeTool_ == Tool::Eraser) {
            applyTool(previousDrawTool_, false);
        }
        applyColor(c, true);
    });
    connect(colorPopover_, &ColorPopover::nativePickerRequested, this, &Umbra::openNativeColorDialog);

    // Smooth window entrance / exit fade
    windowFadeAnim_ = new QVariantAnimation(this);
    windowFadeAnim_->setEasingCurve(QEasingCurve::OutCubic);
    connect(windowFadeAnim_, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        setWindowOpacity(v.toReal());
    });
    connect(windowFadeAnim_, &QVariantAnimation::finished, this, [this]() {
        if (closing_) {
            close();
        }
    });

    // Subtle watermark dim-on-draw animation
    watermarkAnim_ = new QVariantAnimation(this);
    watermarkAnim_->setDuration(220);
    watermarkAnim_->setEasingCurve(QEasingCurve::OutCubic);
    connect(watermarkAnim_, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        watermarkOpacity_ = v.toReal();
        update(watermarkRect().adjusted(-12, -12, 12, 12).toAlignedRect());
    });

    applyTheme(themeMode_, false);
    dock_->positionDefault(rect());
    dock_->setCollapsed(!dockVisible_, false);
    syncDockState();
    refreshCursor();
}

void Umbra::loadSettings() {
    brushSize_ = qBound(kMinPenSize, settings_.value(QStringLiteral("brushSize"), 5).toInt(), kMaxPenSize);
    highlighterSize_ = qBound(kMinHighlighterSize, settings_.value(QStringLiteral("highlighterSize"), 24).toInt(), kMaxHighlighterSize);
    eraserSize_ = qBound(kMinEraserSize, settings_.value(QStringLiteral("eraserSize"), 22).toInt(), kMaxEraserSize);
    customCursorEnabled_ = settings_.value(QStringLiteral("hasIcon"), 1).toInt() != 0;
    dockVisible_ = settings_.value(QStringLiteral("dockVisible"), true).toBool();

    const int themeInt = settings_.value(QStringLiteral("themeMode"), 0).toInt();
    themeMode_ = (themeInt == static_cast<int>(ThemeMode::Light)) ? ThemeMode::Light : ThemeMode::Dark;

    const QString savedColor = settings_.value(QStringLiteral("brushColor"), QStringLiteral("#FFFFFFFF")).toString();
    QColor parsed(savedColor);
    if (parsed.isValid()) {
        brushColor_ = parsed;
    } else {
        brushColor_ = Qt::white;
    }
}

void Umbra::saveSettings() {
    settings_.setValue(QStringLiteral("brushSize"), brushSize_);
    settings_.setValue(QStringLiteral("highlighterSize"), highlighterSize_);
    settings_.setValue(QStringLiteral("eraserSize"), eraserSize_);
    settings_.setValue(QStringLiteral("hasIcon"), customCursorEnabled_ ? 1 : 0);
    settings_.setValue(QStringLiteral("dockVisible"), dockVisible_);
    settings_.setValue(QStringLiteral("themeMode"), static_cast<int>(themeMode_));
    settings_.setValue(QStringLiteral("brushColor"), brushColor_.name(QColor::HexArgb));
    settings_.sync();
}

int Umbra::activeToolSize() const {
    if (activeTool_ == Tool::Eraser) {
        return eraserSize_;
    }
    if (activeTool_ == Tool::Highlighter) {
        return highlighterSize_;
    }
    return brushSize_;
}

int Umbra::activeToolMinSize() const {
    if (activeTool_ == Tool::Eraser) {
        return kMinEraserSize;
    }
    if (activeTool_ == Tool::Highlighter) {
        return kMinHighlighterSize;
    }
    return kMinPenSize;
}

int Umbra::activeToolMaxSize() const {
    if (activeTool_ == Tool::Eraser) {
        return kMaxEraserSize;
    }
    if (activeTool_ == Tool::Highlighter) {
        return kMaxHighlighterSize;
    }
    return kMaxPenSize;
}

void Umbra::applyTool(Tool tool, bool announce) {
    if (tool != Tool::Eraser) {
        previousDrawTool_ = tool;
    }
    activeTool_ = tool;
    syncDockState();
    refreshCursor();

    if (announce && toast_) {
        const QColor dotColor = (tool == Tool::Eraser) ? QColor() : brushColor_;
        toast_->showMessage(toolDisplayName(tool),
                            QStringLiteral("%1 px").arg(activeToolSize()),
                            dotColor,
                            qBound(6, activeToolSize(), 20));
    }
}

void Umbra::applyColor(const QColor &color, bool save) {
    if (!color.isValid()) {
        return;
    }
    brushColor_ = color;
    if (save) {
        saveSettings();
    }
    syncDockState();
    refreshCursor();
}

void Umbra::applyTheme(ThemeMode mode, bool announce) {
    themeMode_ = mode;
    const ThemeTokens t = themeFor(mode);

    // Style tooltips globally to match the glass surface
    const QString tipCss = QStringLiteral(
        "QToolTip {"
        "  background-color: rgba(%1, %2, %3, 240);"
        "  color: rgba(%4, %5, %6, 245);"
        "  border: 1px solid rgba(%7, %8, %9, 90);"
        "  border-radius: 8px;"
        "  padding: 5px 9px;"
        "  font-size: 11px;"
        "  font-weight: 500;"
        "}"
    ).arg(t.glassBottom.red()).arg(t.glassBottom.green()).arg(t.glassBottom.blue())
     .arg(t.textPrimary.red()).arg(t.textPrimary.green()).arg(t.textPrimary.blue())
     .arg(t.glassBorderInner.red()).arg(t.glassBorderInner.green()).arg(t.glassBorderInner.blue());
    setStyleSheet(tipCss);

    if (dock_) dock_->setThemeMode(mode);
    if (colorPopover_) colorPopover_->setThemeMode(mode);
    if (toast_) toast_->setThemeMode(mode);
    if (shortcutsOverlay_) shortcutsOverlay_->setThemeMode(mode);

    saveSettings();
    update(watermarkRect().adjusted(-12, -12, 12, 12).toAlignedRect());

    if (announce && toast_) {
        toast_->showMessage(mode == ThemeMode::Dark ? QStringLiteral("Dark Glass")
                                                    : QStringLiteral("Light Glass"));
    }
}

void Umbra::setActiveToolSize(int value, bool announce) {
    const int clamped = qBound(activeToolMinSize(), value, activeToolMaxSize());
    if (activeTool_ == Tool::Eraser) {
        eraserSize_ = clamped;
    } else if (activeTool_ == Tool::Highlighter) {
        highlighterSize_ = clamped;
    } else {
        brushSize_ = clamped;
    }

    saveSettings();
    syncDockState();
    refreshCursor();

    if (announce && toast_) {
        const QColor dotColor = (activeTool_ == Tool::Eraser) ? QColor() : brushColor_;
        toast_->showMessage(toolDisplayName(activeTool_),
                            QStringLiteral("%1 px").arg(clamped),
                            dotColor,
                            qBound(6, clamped, 20));
    }
}

void Umbra::refreshCursor() {
    if (!customCursorEnabled_) {
        unsetCursor();
        return;
    }
    const qreal dpr = devicePixelRatioF();
    switch (activeTool_) {
        case Tool::Pen:
            setCursor(createPenCursor(brushColor_, brushSize_, dpr));
            break;
        case Tool::Highlighter:
            setCursor(createHighlighterCursor(brushColor_, highlighterSize_, dpr));
            break;
        case Tool::Eraser:
            setCursor(createEraserCursor(eraserSize_, dpr));
            break;
        case Tool::Line:
        case Tool::Arrow:
        case Tool::Rectangle:
        case Tool::Ellipse:
            setCursor(createCrosshairCursor(brushColor_, dpr));
            break;
    }
}

void Umbra::syncDockState() {
    if (!dock_) {
        return;
    }
    dock_->setActiveTool(activeTool_);
    dock_->setActiveColor(brushColor_);
    dock_->setSizeRangeAndValue(activeToolMinSize(), activeToolMaxSize(), activeToolSize());
    dock_->setCanUndo(canvas_.canUndo());
    dock_->setCanRedo(canvas_.canRedo());
    dock_->setHasInk(canvas_.hasInk());
}

void Umbra::performUndo() {
    if (canvas_.undo()) {
        syncDockState();
        update();
        toast_->showMessage(QStringLiteral("Undone"));
    }
}

void Umbra::performRedo() {
    if (canvas_.redo()) {
        syncDockState();
        update();
        toast_->showMessage(QStringLiteral("Redone"));
    }
}

void Umbra::performClear() {
    if (canvas_.clear()) {
        syncDockState();
        update();
        toast_->showMessage(QStringLiteral("Canvas Cleared"), QStringLiteral("Ctrl+Z to undo"));
    }
}

void Umbra::toggleDockVisibility() {
    dockVisible_ = !dockVisible_;
    dock_->setCollapsed(!dockVisible_, true);
    if (!dockVisible_ && colorPopover_->isVisible()) {
        colorPopover_->dismiss();
    }
    saveSettings();
    update(watermarkRect().adjusted(-12, -12, 12, 12).toAlignedRect());
    toast_->showMessage(dockVisible_ ? QStringLiteral("Toolbar Shown")
                                     : QStringLiteral("Toolbar Hidden"),
                        QStringLiteral("Tab"));
}

void Umbra::toggleCustomCursor() {
    customCursorEnabled_ = !customCursorEnabled_;
    saveSettings();
    refreshCursor();
    toast_->showMessage(customCursorEnabled_ ? QStringLiteral("Custom Cursor On")
                                             : QStringLiteral("System Cursor"));
}

void Umbra::openNativeColorDialog() {
    if (colorPopover_->isVisible()) {
        colorPopover_->dismiss();
    }
    const QColor picked = QColorDialog::getColor(
        brushColor_,
        this,
        QStringLiteral("Select Pen Color"),
        QColorDialog::ShowAlphaChannel
    );
    if (picked.isValid()) {
        if (activeTool_ == Tool::Eraser) {
            applyTool(previousDrawTool_, false);
        }
        applyColor(picked, true);
    }
}

void Umbra::requestSmoothClose() {
    if (closing_) {
        return;
    }
    closing_ = true;
    saveSettings();
    windowFadeAnim_->stop();
    windowFadeAnim_->setDuration(110);
    windowFadeAnim_->setStartValue(windowOpacity());
    windowFadeAnim_->setEndValue(0.0);
    windowFadeAnim_->start();
}

QRectF Umbra::watermarkRect() const {
    const qreal w = dockVisible_ ? 104.0 : 146.0;
    const qreal h = 28.0;
    return QRectF(width() - w - 18.0, height() - h - 16.0, w, h);
}

void Umbra::paintWatermark(QPainter &painter) const {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const qreal baseOpacity = watermarkHovered_ ? 0.96 : watermarkOpacity_;
    painter.setOpacity(baseOpacity);

    const ThemeTokens theme = themeFor(themeMode_);
    const QRectF r = watermarkRect();

    painter.setPen(QPen(watermarkHovered_ ? theme.itemActiveBorder : theme.glassBorderInner, 1.0));
    painter.setBrush(theme.watermarkBg);
    painter.drawRoundedRect(r, r.height() / 2.0, r.height() / 2.0);

    // Subtle live emerald status dot
    const QPointF dotCenter(r.left() + 14.0, r.center().y());
    painter.setPen(Qt::NoPen);
    painter.setBrush(theme.watermarkDot);
    painter.drawEllipse(dotCenter, 3.2, 3.2);

    QFont f = uiFont(8, QFont::Bold);
    f.setLetterSpacing(QFont::AbsoluteSpacing, 2.2);
    painter.setFont(f);
    painter.setPen(theme.watermarkText);

    const QString label = dockVisible_ ? QStringLiteral("UMBRA") : QStringLiteral("UMBRA  ·  TAB");
    painter.drawText(QRectF(r.left() + 24.0, r.top(), r.width() - 32.0, r.height()),
                     Qt::AlignVCenter | Qt::AlignLeft, label);
    painter.restore();
}

void Umbra::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    if (!entrancePlayed_) {
        entrancePlayed_ = true;
        setWindowOpacity(0.0);
        windowFadeAnim_->stop();
        windowFadeAnim_->setDuration(170);
        windowFadeAnim_->setStartValue(0.0);
        windowFadeAnim_->setEndValue(1.0);
        windowFadeAnim_->start();
    }
    activateWindow();
    setFocus();
}

void Umbra::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    canvas_.resize(size(), devicePixelRatioF());
    if (dock_) {
        dock_->positionDefault(rect());
    }
}

void Umbra::paintEvent(QPaintEvent *event) {
    QPainter painter(this);

    // Imperceptible 1/255 alpha backdrop prevents Windows WS_EX_LAYERED click-through
    // on fully transparent pixels while staying visually invisible on all platforms.
    painter.fillRect(event->rect(), QColor(0, 0, 0, 1));

    canvas_.paint(painter, event->rect());

    if (event->rect().intersects(watermarkRect().adjusted(-6, -6, 6, 6).toAlignedRect())) {
        paintWatermark(painter);
    }
}

void Umbra::mousePressEvent(QMouseEvent *event) {
    const QPointF pos = eventPosF(event);

    // Dismiss popups when clicking canvas
    if (colorPopover_->isVisible() && !colorPopover_->geometry().contains(pos.toPoint())) {
        colorPopover_->dismiss();
        event->accept();
        return;
    }
    if (shortcutsOverlay_->isVisible() && !shortcutsOverlay_->geometry().contains(pos.toPoint())) {
        shortcutsOverlay_->dismiss();
        event->accept();
        return;
    }

    // Clicking the bottom-right UMBRA status badge restores hidden dock (or opens shortcuts if dock visible)
    if (event->button() == Qt::LeftButton && watermarkRect().contains(pos)) {
        if (!dockVisible_) {
            toggleDockVisibility();
        } else {
            shortcutsOverlay_->toggleVisible();
        }
        event->accept();
        return;
    }

    if (event->button() == Qt::LeftButton) {
        const bool constrain = (event->modifiers() & Qt::ShiftModifier) != 0;
        const QRect dirty = canvas_.beginStroke(pos, activeTool_, brushColor_, activeToolSize(), constrain);
        if (!dirty.isEmpty()) {
            update(dirty);
        }
        syncDockState();

        // Gently dim the corner badge while actively drawing
        watermarkAnim_->stop();
        watermarkAnim_->setStartValue(watermarkOpacity_);
        watermarkAnim_->setEndValue(0.28);
        watermarkAnim_->start();
        event->accept();
        return;
    }

    // Preserve classic middle-click Pen <-> Eraser quick toggle
    if (event->button() == Qt::MiddleButton) {
        if (activeTool_ == Tool::Eraser) {
            applyTool(previousDrawTool_, true);
        } else {
            applyTool(Tool::Eraser, true);
        }
        event->accept();
    }
}

void Umbra::mouseMoveEvent(QMouseEvent *event) {
    const QPointF pos = eventPosF(event);

    if ((event->buttons() & Qt::LeftButton) && canvas_.isDrawing()) {
        const bool constrain = (event->modifiers() & Qt::ShiftModifier) != 0;
        const QRect dirty = canvas_.continueStroke(pos, constrain);
        if (!dirty.isEmpty()) {
            update(dirty);
        }
        event->accept();
        return;
    }

    // Subtle hover affordance on bottom-right status pill
    const bool overBadge = watermarkRect().contains(pos);
    if (overBadge != watermarkHovered_) {
        watermarkHovered_ = overBadge;
        if (overBadge) {
            setCursor(Qt::PointingHandCursor);
        } else {
            refreshCursor();
        }
        update(watermarkRect().adjusted(-6, -6, 6, 6).toAlignedRect());
    }
}

void Umbra::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && canvas_.isDrawing()) {
        const QRect dirty = canvas_.endStroke();
        if (!dirty.isEmpty()) {
            update(dirty);
        }
        syncDockState();

        // Restore corner badge subtly after finishing stroke
        watermarkAnim_->stop();
        watermarkAnim_->setStartValue(watermarkOpacity_);
        watermarkAnim_->setEndValue(0.75);
        watermarkAnim_->start();
        event->accept();
    }
}

void Umbra::wheelEvent(QWheelEvent *event) {
    const int delta = event->angleDelta().y();
    if (delta == 0) {
        return;
    }
    const int step = (activeTool_ == Tool::Eraser || activeTool_ == Tool::Highlighter) ? 3 : 1;
    const int dir = delta > 0 ? 1 : -1;
    setActiveToolSize(activeToolSize() + dir * step, true);
    event->accept();
}

void Umbra::keyPressEvent(QKeyEvent *event) {
    const bool ctrl = (event->modifiers() & Qt::ControlModifier) != 0;
    const bool shift = (event->modifiers() & Qt::ShiftModifier) != 0;

    if (event->key() == Qt::Key_Escape) {
        if (colorPopover_->isVisible()) {
            colorPopover_->dismiss();
            return;
        }
        if (shortcutsOverlay_->isVisible()) {
            shortcutsOverlay_->dismiss();
            return;
        }
        requestSmoothClose();
        return;
    }

    if (ctrl && event->key() == Qt::Key_Z) {
        if (shift) {
            performRedo();
        } else {
            performUndo();
        }
        return;
    }

    if (ctrl && event->key() == Qt::Key_Y) {
        performRedo();
        return;
    }

    if (ctrl && event->key() == Qt::Key_C) {
        performClear();
        return;
    }

    if (ctrl) {
        return;
    }

    switch (event->key()) {
        case Qt::Key_1:
        case Qt::Key_P:
            applyTool(Tool::Pen, true);
            break;
        case Qt::Key_2:
        case Qt::Key_H:
            applyTool(Tool::Highlighter, true);
            break;
        case Qt::Key_3:
        case Qt::Key_L:
            applyTool(Tool::Line, true);
            break;
        case Qt::Key_4:
        case Qt::Key_A:
            applyTool(Tool::Arrow, true);
            break;
        case Qt::Key_5:
        case Qt::Key_R:
            applyTool(Tool::Rectangle, true);
            break;
        case Qt::Key_6:
        case Qt::Key_O:
            applyTool(Tool::Ellipse, true);
            break;
        case Qt::Key_E:
            if (activeTool_ == Tool::Eraser) {
                applyTool(previousDrawTool_, true);
            } else {
                applyTool(Tool::Eraser, true);
            }
            break;
        case Qt::Key_BracketLeft:
            setActiveToolSize(activeToolSize() - ((activeTool_ == Tool::Pen) ? 1 : 3), true);
            break;
        case Qt::Key_BracketRight:
            setActiveToolSize(activeToolSize() + ((activeTool_ == Tool::Pen) ? 1 : 3), true);
            break;
        case Qt::Key_Tab:
            toggleDockVisibility();
            break;
        case Qt::Key_T:
            applyTheme(themeMode_ == ThemeMode::Dark ? ThemeMode::Light : ThemeMode::Dark, true);
            break;
        case Qt::Key_Question:
        case Qt::Key_Slash:
        case Qt::Key_F1:
            shortcutsOverlay_->toggleVisible();
            break;
        default:
            QWidget::keyPressEvent(event);
            break;
    }
}

void Umbra::contextMenuEvent(QContextMenuEvent *event) {
    if (colorPopover_->isVisible()) {
        colorPopover_->dismiss();
    }

    ContextMenuState state;
    state.activeTool = activeTool_;
    state.brushColor = brushColor_;
    state.minSize = activeToolMinSize();
    state.maxSize = activeToolMaxSize();
    state.currentSize = activeToolSize();
    state.canUndo = canvas_.canUndo();
    state.canRedo = canvas_.canRedo();
    state.hasInk = canvas_.hasInk();
    state.customCursorEnabled = customCursorEnabled_;
    state.dockVisible = dockVisible_;
    state.themeMode = themeMode_;

    ContextMenuCallbacks cb;
    cb.onSizeChanged = [this](int val) { setActiveToolSize(val, false); };
    cb.onToolSelected = [this](Tool t) { applyTool(t, true); };
    cb.onSwatchSelected = [this](const QColor &c) {
        if (activeTool_ == Tool::Eraser) {
            applyTool(previousDrawTool_, false);
        }
        applyColor(c, true);
    };
    cb.onCustomColor = [this, globalPos = event->globalPos()]() {
        const QPoint local = mapFromGlobal(globalPos);
        colorPopover_->setColor(brushColor_);
        colorPopover_->openAt(local, rect());
    };
    cb.onUndo = [this]() { performUndo(); };
    cb.onRedo = [this]() { performRedo(); };
    cb.onClear = [this]() { performClear(); };
    cb.onToggleCursor = [this]() { toggleCustomCursor(); };
    cb.onToggleDock = [this]() { toggleDockVisibility(); };
    cb.onToggleTheme = [this]() {
        applyTheme(themeMode_ == ThemeMode::Dark ? ThemeMode::Light : ThemeMode::Dark, true);
    };
    cb.onShowShortcuts = [this]() { shortcutsOverlay_->toggleVisible(); };
    cb.onExit = [this]() { requestSmoothClose(); };

    showGlassContextMenu(this, event->globalPos(), state, cb);
}
