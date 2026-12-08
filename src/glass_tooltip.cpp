#include "glass_tooltip.h"

#include <QFontMetrics>
#include <QPainter>
#include <QtMath>

namespace umbra {

namespace {
constexpr int kShadowPadX = 10;
constexpr int kShadowPadTop = 8;
constexpr int kShadowPadBottom = 12;
constexpr int kInnerPadX = 11;
constexpr int kInnerPadY = 7;
constexpr int kShortcutGap = 8;
constexpr int kHintGap = 3;
constexpr int kAnchorGap = 6;
} // namespace

GlassTooltip::GlassTooltip(QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    hide();

    delayTimer_ = new QTimer(this);
    delayTimer_->setSingleShot(true);
    delayTimer_->setInterval(150);
    connect(delayTimer_, &QTimer::timeout, this, &GlassTooltip::applyGeometryAndReveal);

    anim_ = new QVariantAnimation(this);
    anim_->setEasingCurve(QEasingCurve::OutCubic);
    connect(anim_, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        progress_ = v.toReal();
        const int drift = qRound((1.0 - progress_) * (placedAbove_ ? 4.0 : -4.0));
        move(targetPos_.x(), targetPos_.y() + drift);
        update();
    });
    connect(anim_, &QVariantAnimation::finished, this, [this]() {
        if (!active_ && progress_ <= 0.01) {
            hide();
        }
    });
}

void GlassTooltip::setThemeMode(ThemeMode mode) {
    if (themeMode_ != mode) {
        themeMode_ = mode;
        update();
    }
}

void GlassTooltip::requestShow(const QRect &anchorRect,
                               const QString &title,
                               const QString &shortcut,
                               const QString &hint) {
    if (title.isEmpty()) {
        hideTooltip();
        return;
    }

    const bool sameContent = (active_ && title_ == title && shortcut_ == shortcut &&
                              hint_ == hint && anchorRect_ == anchorRect);
    if (sameContent) {
        return;
    }

    title_ = title;
    shortcut_ = shortcut;
    hint_ = hint;
    anchorRect_ = anchorRect;
    active_ = true;

    // If already visible, reposition immediately for effortless scrubbing across adjacent controls
    if (isVisible() && progress_ > 0.35) {
        delayTimer_->stop();
        applyGeometryAndReveal();
    } else {
        delayTimer_->start();
    }
}

void GlassTooltip::hideTooltip(bool immediate) {
    delayTimer_->stop();
    active_ = false;
    if (!isVisible()) {
        progress_ = 0.0;
        return;
    }
    anim_->stop();
    if (immediate) {
        progress_ = 0.0;
        hide();
        return;
    }
    anim_->setDuration(90);
    anim_->setStartValue(progress_);
    anim_->setEndValue(0.0);
    anim_->start();
}

void GlassTooltip::updateLayoutMetrics() {
    const QFont titleFont = uiFont(9, QFont::Medium);
    const QFont keyFont = uiFont(8, QFont::DemiBold);
    const QFont hintFont = uiFont(8, QFont::Normal);

    const QFontMetrics fmTitle(titleFont);
    const QFontMetrics fmKey(keyFont);
    const QFontMetrics fmHint(hintFont);

    titleWidth_ = fmTitle.horizontalAdvance(title_);
    shortcutPillWidth_ = shortcut_.isEmpty() ? 0 : (fmKey.horizontalAdvance(shortcut_) + 12);
    hintWidth_ = hint_.isEmpty() ? 0 : fmHint.horizontalAdvance(hint_);

    const int topRowW = titleWidth_ + (shortcutPillWidth_ > 0 ? (kShortcutGap + shortcutPillWidth_) : 0);
    const int contentW = qMax(topRowW, hintWidth_);
    const int topRowH = qMax(fmTitle.height(), 18);
    const int contentH = topRowH + (hint_.isEmpty() ? 0 : (kHintGap + fmHint.height()));

    const int cardW = contentW + kInnerPadX * 2;
    const int cardH = contentH + kInnerPadY * 2;
    resize(cardW + kShadowPadX * 2, cardH + kShadowPadTop + kShadowPadBottom);
}

void GlassTooltip::applyGeometryAndReveal() {
    if (!active_ || !parentWidget()) {
        return;
    }

    updateLayoutMetrics();

    const QRect bounds = parentWidget()->rect();
    const int cardH = height() - kShadowPadTop - kShadowPadBottom;
    const int desiredAboveY = anchorRect_.top() - kAnchorGap - cardH - kShadowPadTop;

    placedAbove_ = (desiredAboveY >= bounds.top() + 6);
    int y = placedAbove_
                ? desiredAboveY
                : (anchorRect_.bottom() + kAnchorGap - kShadowPadTop);

    int x = anchorRect_.center().x() - width() / 2;
    x = qBound(bounds.left() + 6 - kShadowPadX, x, bounds.right() - width() + kShadowPadX - 6);
    y = qBound(bounds.top() + 4, y, bounds.bottom() - height() - 4);

    targetPos_ = QPoint(x, y);

    if (!isVisible()) {
        progress_ = 0.0;
        move(targetPos_.x(), targetPos_.y() + (placedAbove_ ? 4 : -4));
        show();
    } else {
        move(targetPos_);
    }
    raise();

    anim_->stop();
    if (progress_ < 0.99) {
        anim_->setDuration(130);
        anim_->setStartValue(progress_);
        anim_->setEndValue(1.0);
        anim_->start();
    } else {
        update();
    }
}

void GlassTooltip::paintEvent(QPaintEvent *) {
    if (progress_ <= 0.01) {
        return;
    }

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setOpacity(qBound(0.0, progress_, 1.0));

    const ThemeTokens theme = themeFor(themeMode_);
    const QRectF card(kShadowPadX, kShadowPadTop,
                      width() - kShadowPadX * 2,
                      height() - kShadowPadTop - kShadowPadBottom);
    drawGlassPanel(p, card, 10.0, theme, true);

    const QFont titleFont = uiFont(9, QFont::Medium);
    const QFont keyFont = uiFont(8, QFont::DemiBold);
    const QFont hintFont = uiFont(8, QFont::Normal);
    const QFontMetrics fmTitle(titleFont);
    const QFontMetrics fmHint(hintFont);

    const qreal topRowH = qMax(static_cast<qreal>(fmTitle.height()), 18.0);
    const qreal x0 = card.left() + kInnerPadX;
    const qreal y0 = card.top() + kInnerPadY;

    // Primary label
    p.setFont(titleFont);
    p.setPen(theme.textPrimary);
    p.drawText(QRectF(x0, y0, titleWidth_ + 2, topRowH), Qt::AlignLeft | Qt::AlignVCenter, title_);

    // Optional keyboard shortcut keycap pill
    if (!shortcut_.isEmpty()) {
        const QRectF keyRect(x0 + titleWidth_ + kShortcutGap, y0 + (topRowH - 18.0) / 2.0,
                             shortcutPillWidth_, 18.0);
        p.setPen(QPen(theme.glassBorderInner, 0.85));
        p.setBrush(theme.itemHover);
        p.drawRoundedRect(keyRect, 5.0, 5.0);

        p.setFont(keyFont);
        p.setPen(theme.textSecondary);
        p.drawText(keyRect, Qt::AlignCenter, shortcut_);
    }

    // Optional concise secondary hint
    if (!hint_.isEmpty()) {
        p.setFont(hintFont);
        p.setPen(theme.textMuted);
        p.drawText(QRectF(x0, y0 + topRowH + kHintGap, hintWidth_ + 4, fmHint.height()),
                   Qt::AlignLeft | Qt::AlignVCenter, hint_);
    }
}

} // namespace umbra
