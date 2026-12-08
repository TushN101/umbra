#include "floating_dock.h"

#include <QPainter>
#include <QtMath>

namespace umbra {

namespace {
constexpr int kShadowPadX = 14;
constexpr int kShadowPadTop = 10;
constexpr int kShadowPadBottom = 16;
constexpr int kPillHeight = 48;
constexpr int kBtnSize = 32;
constexpr int kSwatchSize = 20;
constexpr int kSliderWidth = 74;
} // namespace

FloatingDock::FloatingDock(QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    rebuildLayout();

    collapseAnim_ = new QVariantAnimation(this);
    collapseAnim_->setDuration(200);
    collapseAnim_->setEasingCurve(QEasingCurve::OutCubic);
    connect(collapseAnim_, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        visibilityProgress_ = v.toReal();
        const int slideOffset = qRound((1.0 - visibilityProgress_) * 26.0);
        move(restingPos_.x(), restingPos_.y() + slideOffset);
        update();
    });
    connect(collapseAnim_, &QVariantAnimation::finished, this, [this]() {
        if (collapsed_ && visibilityProgress_ <= 0.01) {
            hide();
        }
    });
}

void FloatingDock::rebuildLayout() {
    items_.clear();
    dividerXs_.clear();

    const qreal top = kShadowPadTop;
    const qreal cy = top + kPillHeight / 2.0;
    qreal x = kShadowPadX + 10.0;

    // 1. Drag grip handle
    items_.push_back({ItemKind::Grip, QRectF(x, top + 6, 14, kPillHeight - 12), 0, Tool::Pen, ActionGlyph::Pen,
                      QStringLiteral("Move Toolbar"), QString(), QStringLiteral("Drag to reposition anywhere")});
    x += 18.0;

    // 2. Drawing tools
    struct ToolSpec {
        Tool tool;
        const char *title;
        const char *shortcut;
        const char *hint;
    };
    const ToolSpec toolSpecs[] = {
        {Tool::Pen,         "Pen",         "1", "Hold Shift for straight line"},
        {Tool::Highlighter, "Highlighter", "2", "Uniform translucent stroke"},
        {Tool::Line,        "Line",        "3", "Hold Shift to snap 15°"},
        {Tool::Arrow,       "Arrow",       "4", "Hold Shift to snap 15°"},
        {Tool::Rectangle,   "Rectangle",   "5", "Hold Shift for square"},
        {Tool::Ellipse,     "Ellipse",     "6", "Hold Shift for circle"},
        {Tool::Eraser,      "Eraser",      "E", "Or middle-click to toggle"},
    };
    for (int i = 0; i < static_cast<int>(sizeof(toolSpecs) / sizeof(toolSpecs[0])); ++i) {
        const auto &spec = toolSpecs[i];
        items_.push_back({ItemKind::ToolBtn,
                          QRectF(x, cy - kBtnSize / 2.0, kBtnSize, kBtnSize),
                          i,
                          spec.tool,
                          glyphForTool(spec.tool),
                          QString::fromUtf8(spec.title),
                          QString::fromUtf8(spec.shortcut),
                          QString::fromUtf8(spec.hint)});
        x += kBtnSize + 2.0;
    }

    x += 6.0;
    dividerXs_.push_back(x);
    x += 10.0;

    // 3. Curated quick color swatches (first 6) + custom multicolor spectrum button
    const auto swatches = defaultSwatches();
    const int quickCount = qMin(6, static_cast<int>(swatches.size()));
    for (int i = 0; i < quickCount; ++i) {
        items_.push_back({ItemKind::Swatch,
                          QRectF(x, cy - kSwatchSize / 2.0, kSwatchSize, kSwatchSize),
                          i,
                          Tool::Pen,
                          ActionGlyph::Palette,
                          QString::fromUtf8(swatches[i].name),
                          QString(),
                          QString()});
        x += kSwatchSize + 6.0;
    }

    paletteItemRect_ = QRectF(x, cy - kBtnSize / 2.0, kBtnSize, kBtnSize);
    items_.push_back({ItemKind::PaletteBtn,
                      paletteItemRect_,
                      0,
                      Tool::Pen,
                      ActionGlyph::Palette,
                      QStringLiteral("Custom Color"),
                      QString(),
                      QStringLiteral("HSV spectrum & opacity")});
    x += kBtnSize + 6.0;

    dividerXs_.push_back(x);
    x += 10.0;

    // 4. Stroke size slider + px readout
    const QRectF sliderHit(x, cy - 15.0, kSliderWidth, 30.0);
    sliderTrackRect_ = QRectF(x + 4.0, cy - 2.0, kSliderWidth - 8.0, 4.0);
    items_.push_back({ItemKind::Slider,
                      sliderHit,
                      0,
                      Tool::Pen,
                      ActionGlyph::Pen,
                      QStringLiteral("Tool Size"),
                      QStringLiteral("Scroll"),
                      QStringLiteral("Or press [ and ] keys")});
    x += kSliderWidth + 4.0;

    sizeReadoutRect_ = QRectF(x, cy - 12.0, 34.0, 24.0);
    x += 38.0;

    dividerXs_.push_back(x);
    x += 8.0;

    // 5. Utility action buttons (including dedicated '?' Help button)
    struct ActionSpec {
        ItemKind kind;
        ActionGlyph glyph;
        const char *title;
        const char *shortcut;
        const char *hint;
    };
    const ActionSpec actions[] = {
        {ItemKind::UndoBtn,     ActionGlyph::Undo,     "Undo",             "Ctrl+Z", ""},
        {ItemKind::RedoBtn,     ActionGlyph::Redo,     "Redo",             "Ctrl+Y", ""},
        {ItemKind::ClearBtn,    ActionGlyph::Clear,    "Clear Canvas",     "Ctrl+C", "Undoable with Ctrl+Z"},
        {ItemKind::ThemeBtn,    ActionGlyph::ThemeSun, "Switch Glass",     "T",      "Dark / Light appearance"},
        {ItemKind::HelpBtn,     ActionGlyph::Help,     "Help & Shortcuts", "?",      ""},
        {ItemKind::CollapseBtn, ActionGlyph::HideDock, "Hide Toolbar",     "Tab",    ""},
        {ItemKind::ExitBtn,     ActionGlyph::Close,    "Exit Umbra",       "Esc",    ""},
    };
    for (const auto &act : actions) {
        items_.push_back({act.kind,
                          QRectF(x, cy - kBtnSize / 2.0, kBtnSize, kBtnSize),
                          0,
                          Tool::Pen,
                          act.glyph,
                          QString::fromUtf8(act.title),
                          QString::fromUtf8(act.shortcut),
                          QString::fromUtf8(act.hint)});
        x += kBtnSize + 2.0;
    }

    x += 8.0;
    const qreal pillWidth = x - kShadowPadX;
    pillRect_ = QRectF(kShadowPadX, kShadowPadTop, pillWidth, kPillHeight);

    const int totalW = qCeil(pillWidth) + kShadowPadX * 2;
    const int totalH = kPillHeight + kShadowPadTop + kShadowPadBottom;
    setFixedSize(totalW, totalH);
}

void FloatingDock::setActiveTool(Tool tool) {
    if (activeTool_ != tool) {
        activeTool_ = tool;
        update();
    }
}

void FloatingDock::setActiveColor(const QColor &color) {
    if (activeColor_ != color) {
        activeColor_ = color;
        update();
    }
}

void FloatingDock::setSizeRangeAndValue(int minSize, int maxSize, int value) {
    minSize_ = minSize;
    maxSize_ = qMax(minSize + 1, maxSize);
    currentSize_ = qBound(minSize_, value, maxSize_);
    update();
}

void FloatingDock::setCanUndo(bool canUndo) {
    if (canUndo_ != canUndo) {
        canUndo_ = canUndo;
        update();
    }
}

void FloatingDock::setCanRedo(bool canRedo) {
    if (canRedo_ != canRedo) {
        canRedo_ = canRedo;
        update();
    }
}

void FloatingDock::setHasInk(bool hasInk) {
    if (hasInk_ != hasInk) {
        hasInk_ = hasInk;
        update();
    }
}

void FloatingDock::setHelpOpen(bool open) {
    if (helpOpen_ != open) {
        helpOpen_ = open;
        update();
    }
}

void FloatingDock::setThemeMode(ThemeMode mode) {
    if (themeMode_ != mode) {
        themeMode_ = mode;
        update();
    }
}

void FloatingDock::positionDefault(const QRect &parentBounds) {
    if (hasCustomPosition_) {
        clampToBounds(parentBounds);
        return;
    }
    const int x = parentBounds.center().x() - width() / 2;
    const int y = parentBounds.bottom() - height() - 20;
    restingPos_ = QPoint(x, y);
    if (!collapsed_) {
        move(restingPos_);
    }
}

void FloatingDock::clampToBounds(const QRect &parentBounds) {
    const int x = qBound(parentBounds.left() + 4, restingPos_.x(), parentBounds.right() - width() - 4);
    const int y = qBound(parentBounds.top() + 4, restingPos_.y(), parentBounds.bottom() - height() - 4);
    restingPos_ = QPoint(x, y);
    if (!collapsed_) {
        move(restingPos_);
    }
}

void FloatingDock::setCollapsed(bool collapsed, bool animate) {
    if (collapsed_ == collapsed && (!animate || collapseAnim_->state() != QAbstractAnimation::Running)) {
        return;
    }
    collapsed_ = collapsed;
    if (collapsed_) {
        hoveredIndex_ = -1;
        emit tooltipDismissed();
    }
    if (!animate) {
        visibilityProgress_ = collapsed_ ? 0.0 : 1.0;
        if (collapsed_) {
            hide();
        } else {
            move(restingPos_);
            show();
            raise();
        }
        update();
        return;
    }

    if (!collapsed_) {
        show();
        raise();
    }
    collapseAnim_->stop();
    collapseAnim_->setDuration(collapsed_ ? 160 : 220);
    collapseAnim_->setStartValue(visibilityProgress_);
    collapseAnim_->setEndValue(collapsed_ ? 0.0 : 1.0);
    collapseAnim_->start();
}

QPoint FloatingDock::paletteAnchorInParent() const {
    const QPoint localAnchor(qRound(paletteItemRect_.center().x()), qRound(pillRect_.top()) - 6);
    return pos() + localAnchor;
}

bool FloatingDock::isItemEnabled(const HitItem &item) const {
    if (item.kind == ItemKind::UndoBtn) {
        return canUndo_;
    }
    if (item.kind == ItemKind::RedoBtn) {
        return canRedo_;
    }
    if (item.kind == ItemKind::ClearBtn) {
        return hasInk_;
    }
    return true;
}

int FloatingDock::hitTest(const QPointF &pos) const {
    for (int i = 0; i < items_.size(); ++i) {
        const qreal pad = (items_[i].kind == ItemKind::Swatch) ? 3.0 : 0.0;
        if (items_[i].rect.adjusted(-pad, -pad, pad, pad).contains(pos)) {
            return i;
        }
    }
    return -1;
}

void FloatingDock::updateSliderFromX(qreal x) {
    const qreal t = qBound(0.0, (x - sliderTrackRect_.left()) / sliderTrackRect_.width(), 1.0);
    const int newVal = qRound(minSize_ + t * (maxSize_ - minSize_));
    if (newVal != currentSize_) {
        currentSize_ = newVal;
        emit sizeChanged(currentSize_);
        update();
    }
}

void FloatingDock::paintEvent(QPaintEvent *) {
    if (visibilityProgress_ <= 0.01) {
        return;
    }

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setOpacity(qBound(0.0, visibilityProgress_, 1.0));

    const ThemeTokens theme = themeFor(themeMode_);
    drawGlassPanel(p, pillRect_, pillRect_.height() / 2.0, theme, true);

    // Dividers
    p.setPen(QPen(theme.divider, 1.0));
    for (qreal dx : dividerXs_) {
        p.drawLine(QPointF(dx, pillRect_.top() + 12.0), QPointF(dx, pillRect_.bottom() - 12.0));
    }

    const auto swatches = defaultSwatches();

    for (int i = 0; i < items_.size(); ++i) {
        const HitItem &item = items_[i];
        const bool hovered = (i == hoveredIndex_);
        const bool pressed = (i == pressedIndex_);
        const bool enabled = isItemEnabled(item);

        switch (item.kind) {
            case ItemKind::Grip: {
                const QColor dot = hovered ? theme.textSecondary : theme.textMuted;
                p.setPen(Qt::NoPen);
                p.setBrush(dot);
                const qreal cx = item.rect.center().x();
                const qreal cy = item.rect.center().y();
                for (int r = -1; r <= 1; ++r) {
                    p.drawEllipse(QPointF(cx - 2.3, cy + r * 5.0), 1.15, 1.15);
                    p.drawEllipse(QPointF(cx + 2.3, cy + r * 5.0), 1.15, 1.15);
                }
                break;
            }
            case ItemKind::ToolBtn: {
                const bool active = (activeTool_ == item.tool);
                const QRectF pill = item.rect.adjusted(1.5, 1.5, -1.5, -1.5);
                if (active) {
                    p.setPen(QPen(theme.itemActiveBorder, 1.0));
                    p.setBrush(theme.itemActiveBg);
                    p.drawRoundedRect(pill, 10.0, 10.0);
                } else if (hovered || pressed) {
                    p.setPen(Qt::NoPen);
                    p.setBrush(theme.itemHover);
                    p.drawRoundedRect(pill, 10.0, 10.0);
                }
                const QColor glyphColor = active ? theme.accent : (hovered ? theme.textPrimary : theme.textSecondary);
                paintGlyph(p, item.glyph, pill.adjusted(5.5, 5.5, -5.5, -5.5), glyphColor, active ? 1.85 : 1.65);

                if (active) {
                    p.setPen(Qt::NoPen);
                    p.setBrush(theme.accent);
                    p.drawEllipse(QPointF(pill.center().x(), pill.bottom() - 2.2), 1.4, 1.4);
                }
                break;
            }
            case ItemKind::Swatch: {
                const QColor swColor = swatches[item.index].color;
                const bool selected = (activeTool_ != Tool::Eraser && swColor.rgb() == activeColor_.rgb());
                QRectF sr = item.rect.adjusted(2.0, 2.0, -2.0, -2.0);
                if (hovered && !selected) {
                    sr.adjust(-1.0, -1.0, 1.0, 1.0);
                }

                if (selected) {
                    p.setPen(QPen(theme.textPrimary, 1.8));
                    p.setBrush(Qt::NoBrush);
                    p.drawEllipse(sr.adjusted(-2.6, -2.6, 2.6, 2.6));
                } else if (hovered) {
                    p.setPen(QPen(theme.textSecondary, 1.1));
                    p.setBrush(Qt::NoBrush);
                    p.drawEllipse(sr.adjusted(-2.0, -2.0, 2.0, 2.0));
                }

                p.setPen(QPen(QColor(0, 0, 0, 85), 0.9));
                p.setBrush(swColor);
                p.drawEllipse(sr);
                break;
            }
            case ItemKind::PaletteBtn: {
                const QRectF pill = item.rect.adjusted(1.5, 1.5, -1.5, -1.5);
                if (hovered || pressed) {
                    p.setPen(Qt::NoPen);
                    p.setBrush(theme.itemHover);
                    p.drawRoundedRect(pill, 10.0, 10.0);
                }
                paintGlyph(p, ActionGlyph::Palette, pill.adjusted(5.0, 5.0, -5.0, -5.0), theme.textPrimary, 1.8);
                p.setPen(QPen(theme.glassBorderOuter, 0.8));
                p.setBrush(activeColor_);
                p.drawEllipse(pill.center(), 3.2, 3.2);
                break;
            }
            case ItemKind::Slider: {
                const qreal t = static_cast<qreal>(currentSize_ - minSize_) / qMax(1, maxSize_ - minSize_);
                const qreal knobX = sliderTrackRect_.left() + t * sliderTrackRect_.width();

                p.setPen(Qt::NoPen);
                p.setBrush(theme.sliderTrack);
                p.drawRoundedRect(sliderTrackRect_, 2.0, 2.0);

                const QRectF filled(sliderTrackRect_.left(), sliderTrackRect_.top(),
                                    qMax(4.0, knobX - sliderTrackRect_.left()), sliderTrackRect_.height());
                p.setBrush(theme.sliderFill);
                p.drawRoundedRect(filled, 2.0, 2.0);

                const qreal knobR = (hovered || draggingSlider_) ? 7.2 : 6.2;
                const QPointF knobCenter(knobX, sliderTrackRect_.center().y());
                p.setPen(QPen(theme.sliderKnobBorder, 1.0));
                p.setBrush(theme.sliderKnob);
                p.drawEllipse(knobCenter, knobR, knobR);
                break;
            }
            case ItemKind::UndoBtn:
            case ItemKind::RedoBtn:
            case ItemKind::ClearBtn:
            case ItemKind::ThemeBtn:
            case ItemKind::HelpBtn:
            case ItemKind::CollapseBtn:
            case ItemKind::ExitBtn: {
                const QRectF pill = item.rect.adjusted(1.5, 1.5, -1.5, -1.5);
                const bool activeHelp = (item.kind == ItemKind::HelpBtn && helpOpen_);
                if (activeHelp) {
                    p.setPen(QPen(theme.itemActiveBorder, 1.0));
                    p.setBrush(theme.itemActiveBg);
                    p.drawRoundedRect(pill, 10.0, 10.0);
                } else if (enabled && (hovered || pressed)) {
                    QColor bg = theme.itemHover;
                    if (item.kind == ItemKind::ExitBtn || item.kind == ItemKind::ClearBtn) {
                        bg = QColor(theme.danger.red(), theme.danger.green(), theme.danger.blue(), 42);
                    }
                    p.setPen(Qt::NoPen);
                    p.setBrush(bg);
                    p.drawRoundedRect(pill, 10.0, 10.0);
                }

                ActionGlyph glyph = item.glyph;
                if (item.kind == ItemKind::ThemeBtn) {
                    glyph = (themeMode_ == ThemeMode::Dark) ? ActionGlyph::ThemeSun : ActionGlyph::ThemeMoon;
                }

                QColor iconColor = activeHelp
                                       ? theme.accent
                                       : (enabled ? (hovered ? theme.textPrimary : theme.textSecondary) : theme.textMuted);
                if (!enabled) {
                    iconColor.setAlpha(75);
                } else if (hovered && (item.kind == ItemKind::ExitBtn || item.kind == ItemKind::ClearBtn)) {
                    iconColor = theme.danger;
                }
                paintGlyph(p, glyph, pill.adjusted(6.0, 6.0, -6.0, -6.0), iconColor, activeHelp ? 1.85 : 1.7);
                break;
            }
        }
    }

    // Tabular stroke-size readout (e.g. "5px")
    p.setFont(uiFont(8, QFont::DemiBold));
    p.setPen(theme.textSecondary);
    p.drawText(sizeReadoutRect_, Qt::AlignCenter, QStringLiteral("%1px").arg(currentSize_));
}

void FloatingDock::mousePressEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton) {
        event->accept();
        return;
    }

    emit tooltipDismissed();

    const QPointF pos = eventPosF(event);
    const int idx = hitTest(pos);
    pressedIndex_ = idx;

    if (idx < 0) {
        if (pillRect_.contains(pos)) {
            draggingDock_ = true;
            dragOffset_ = eventGlobalPos(event) - this->pos();
            setCursor(Qt::ClosedHandCursor);
        }
        event->accept();
        return;
    }

    const HitItem &item = items_[idx];
    if (item.kind == ItemKind::Grip) {
        draggingDock_ = true;
        dragOffset_ = eventGlobalPos(event) - this->pos();
        setCursor(Qt::ClosedHandCursor);
    } else if (item.kind == ItemKind::Slider) {
        draggingSlider_ = true;
        updateSliderFromX(pos.x());
    }

    update();
    event->accept();
}

void FloatingDock::mouseMoveEvent(QMouseEvent *event) {
    const QPointF pos = eventPosF(event);

    if (draggingDock_) {
        hasCustomPosition_ = true;
        restingPos_ = eventGlobalPos(event) - dragOffset_;
        if (parentWidget()) {
            clampToBounds(parentWidget()->rect());
        } else {
            move(restingPos_);
        }
        event->accept();
        return;
    }

    if (draggingSlider_) {
        updateSliderFromX(pos.x());
        event->accept();
        return;
    }

    const int idx = hitTest(pos);
    if (idx != hoveredIndex_) {
        hoveredIndex_ = idx;
        if (idx >= 0) {
            const HitItem &item = items_[idx];
            if (item.kind == ItemKind::Grip) {
                setCursor(Qt::OpenHandCursor);
            } else if (isItemEnabled(item)) {
                setCursor(Qt::PointingHandCursor);
            } else {
                setCursor(Qt::ArrowCursor);
            }
            const QRect anchorInParent(
                this->pos().x() + qRound(item.rect.left()),
                this->pos().y() + qRound(pillRect_.top()),
                qRound(item.rect.width()),
                qRound(pillRect_.height())
            );
            emit tooltipRequested(anchorInParent, item.tipTitle, item.tipShortcut, item.tipHint);
        } else {
            setCursor(Qt::ArrowCursor);
            emit tooltipDismissed();
        }
        update();
    }

    event->accept();
}

void FloatingDock::mouseReleaseEvent(QMouseEvent *event) {
    if (draggingDock_) {
        draggingDock_ = false;
        setCursor(Qt::ArrowCursor);
        pressedIndex_ = -1;
        update();
        event->accept();
        return;
    }

    if (draggingSlider_) {
        draggingSlider_ = false;
        pressedIndex_ = -1;
        update();
        event->accept();
        return;
    }

    const int releaseIdx = hitTest(eventPosF(event));
    if (releaseIdx >= 0 && releaseIdx == pressedIndex_) {
        const HitItem &item = items_[releaseIdx];
        if (isItemEnabled(item)) {
            switch (item.kind) {
                case ItemKind::ToolBtn:
                    emit toolSelected(item.tool);
                    break;
                case ItemKind::Swatch: {
                    const auto swatches = defaultSwatches();
                    if (item.index < swatches.size()) {
                        QColor picked = swatches[item.index].color;
                        picked.setAlpha(activeColor_.alpha());
                        emit colorSelected(picked);
                    }
                    break;
                }
                case ItemKind::PaletteBtn:
                    emit paletteRequested(paletteAnchorInParent());
                    break;
                case ItemKind::UndoBtn:
                    emit undoRequested();
                    break;
                case ItemKind::RedoBtn:
                    emit redoRequested();
                    break;
                case ItemKind::ClearBtn:
                    emit clearRequested();
                    break;
                case ItemKind::ThemeBtn:
                    emit themeToggleRequested();
                    break;
                case ItemKind::HelpBtn:
                    emit helpRequested();
                    break;
                case ItemKind::CollapseBtn:
                    emit collapseRequested();
                    break;
                case ItemKind::ExitBtn:
                    emit exitRequested();
                    break;
                default:
                    break;
            }
        }
    }

    pressedIndex_ = -1;
    update();
    event->accept();
}

void FloatingDock::leaveEvent(QEvent *) {
    hoveredIndex_ = -1;
    emit tooltipDismissed();
    update();
}

} // namespace umbra
