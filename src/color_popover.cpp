#include "color_popover.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

namespace umbra {

namespace {
constexpr int kPanelMargin = 10;
constexpr int kPanelWidth = 252;
constexpr int kPanelHeight = 296;
} // namespace

ColorPopover::ColorPopover(QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    setFixedSize(kPanelWidth + kPanelMargin * 2, kPanelHeight + kPanelMargin * 2);
    hide();

    anim_ = new QVariantAnimation(this);
    anim_->setDuration(170);
    anim_->setEasingCurve(QEasingCurve::OutCubic);
    connect(anim_, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        animProgress_ = v.toReal();
        const int yOffset = qRound((1.0 - animProgress_) * 10.0);
        move(targetPos_.x(), targetPos_.y() + yOffset);
        update();
    });
    connect(anim_, &QVariantAnimation::finished, this, [this]() {
        if (animProgress_ <= 0.01) {
            hide();
        }
    });
}

void ColorPopover::setThemeMode(ThemeMode mode) {
    themeMode_ = mode;
    update();
}

void ColorPopover::setColor(const QColor &color) {
    if (!color.isValid()) {
        return;
    }
    const qreal h = static_cast<qreal>(color.hsvHueF());
    if (h >= 0.0) {
        hue_ = qBound(0.0, h, 1.0);
    }
    sat_ = qBound(0.0, static_cast<qreal>(color.hsvSaturationF()), 1.0);
    val_ = qBound(0.0, static_cast<qreal>(color.valueF()), 1.0);
    alpha_ = qBound(0.05, static_cast<qreal>(color.alphaF()), 1.0);
    update();
}

QColor ColorPopover::currentColor() const {
    return QColor::fromHsv(
        qBound(0, qRound(hue_ * 359.0), 359),
        qBound(0, qRound(sat_ * 255.0), 255),
        qBound(0, qRound(val_ * 255.0), 255),
        qBound(13, qRound(alpha_ * 255.0), 255)
    );
}

void ColorPopover::emitColor() {
    emit colorChanged(currentColor());
    update();
}

void ColorPopover::openAt(const QPoint &anchorBottomCenter, const QRect &bounds) {
    int x = anchorBottomCenter.x() - width() / 2;
    int y = anchorBottomCenter.y() - height();

    // Flip below anchor if not enough headroom
    if (y < bounds.top() + 8) {
        y = anchorBottomCenter.y() + 68;
    }

    x = qBound(bounds.left() + 8, x, bounds.right() - width() - 8);
    y = qBound(bounds.top() + 8, y, bounds.bottom() - height() - 8);

    targetPos_ = QPoint(x, y);
    move(targetPos_.x(), targetPos_.y() + 10);
    show();
    raise();

    anim_->stop();
    anim_->setDuration(170);
    anim_->setStartValue(0.0);
    anim_->setEndValue(1.0);
    anim_->start();
}

void ColorPopover::dismiss() {
    if (!isVisible()) {
        return;
    }
    hoverNativeBtn_ = false;
    hoverSwatch_ = -1;
    emit tooltipDismissed();

    anim_->stop();
    anim_->setDuration(120);
    anim_->setStartValue(animProgress_);
    anim_->setEndValue(0.0);
    anim_->start();
}

QRectF ColorPopover::panelRect() const {
    return QRectF(kPanelMargin, kPanelMargin, kPanelWidth, kPanelHeight);
}

QRectF ColorPopover::svRect() const {
    const QRectF p = panelRect();
    return QRectF(p.left() + 14, p.top() + 14, p.width() - 28, 128);
}

QRectF ColorPopover::hueRect() const {
    const QRectF sv = svRect();
    return QRectF(sv.left(), sv.bottom() + 14, sv.width(), 14);
}

QRectF ColorPopover::alphaRect() const {
    const QRectF hue = hueRect();
    return QRectF(hue.left(), hue.bottom() + 14, hue.width(), 14);
}

QRectF ColorPopover::swatchRect(int index) const {
    const QRectF alpha = alphaRect();
    const auto swatches = defaultSwatches();
    const int count = static_cast<int>(swatches.size());
    const qreal size = 22.0;
    const qreal gap = (alpha.width() - count * size) / qMax(1, count - 1);
    return QRectF(alpha.left() + index * (size + gap), alpha.bottom() + 16.0, size, size);
}

QRectF ColorPopover::nativeButtonRect() const {
    const QRectF p = panelRect();
    return QRectF(p.right() - 108, p.bottom() - 40, 94, 26);
}

void ColorPopover::paintCheckerboard(QPainter &painter, const QRectF &rect, qreal radius) const {
    painter.save();
    QPainterPath clip;
    clip.addRoundedRect(rect, radius, radius);
    painter.setClipPath(clip);

    const int cell = 5;
    for (int y = qFloor(rect.top()); y < qCeil(rect.bottom()); y += cell) {
        for (int x = qFloor(rect.left()); x < qCeil(rect.right()); x += cell) {
            const bool dark = (((x - qFloor(rect.left())) / cell) + ((y - qFloor(rect.top())) / cell)) % 2 == 0;
            painter.fillRect(QRectF(x, y, cell, cell), dark ? QColor(120, 120, 128, 130) : QColor(210, 210, 218, 130));
        }
    }
    painter.restore();
}

void ColorPopover::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setOpacity(qBound(0.0, animProgress_, 1.0));

    const ThemeTokens theme = themeFor(themeMode_);
    const QRectF panel = panelRect();
    drawGlassPanel(p, panel, 18.0, theme, true);

    // 1. Saturation / Value square
    const QRectF sv = svRect();
    {
        p.save();
        QPainterPath clip;
        clip.addRoundedRect(sv, 10.0, 10.0);
        p.setClipPath(clip);

        const QColor pureHue = QColor::fromHsv(qBound(0, qRound(hue_ * 359.0), 359), 255, 255);
        QLinearGradient satGrad(sv.topLeft(), sv.topRight());
        satGrad.setColorAt(0.0, Qt::white);
        satGrad.setColorAt(1.0, pureHue);
        p.fillRect(sv, satGrad);

        QLinearGradient valGrad(sv.topLeft(), sv.bottomLeft());
        valGrad.setColorAt(0.0, QColor(0, 0, 0, 0));
        valGrad.setColorAt(1.0, QColor(0, 0, 0, 255));
        p.fillRect(sv, valGrad);
        p.restore();

        p.setPen(QPen(theme.glassBorderInner, 1.0));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(sv, 10.0, 10.0);

        const QPointF handle(sv.left() + sat_ * sv.width(), sv.top() + (1.0 - val_) * sv.height());
        QColor opaque = currentColor();
        opaque.setAlpha(255);
        p.setPen(QPen(QColor(0, 0, 0, 140), 3.0));
        p.drawEllipse(handle, 6.5, 6.5);
        p.setPen(QPen(Qt::white, 2.0));
        p.setBrush(opaque);
        p.drawEllipse(handle, 6.0, 6.0);
    }

    // 2. Hue rainbow slider
    const QRectF hueR = hueRect();
    {
        QLinearGradient rainbow(hueR.topLeft(), hueR.topRight());
        rainbow.setColorAt(0.00, QColor(255, 0, 0));
        rainbow.setColorAt(0.17, QColor(255, 255, 0));
        rainbow.setColorAt(0.33, QColor(0, 255, 0));
        rainbow.setColorAt(0.50, QColor(0, 255, 255));
        rainbow.setColorAt(0.67, QColor(0, 0, 255));
        rainbow.setColorAt(0.83, QColor(255, 0, 255));
        rainbow.setColorAt(1.00, QColor(255, 0, 0));

        p.setPen(QPen(theme.glassBorderOuter, 0.8));
        p.setBrush(rainbow);
        p.drawRoundedRect(hueR, 7.0, 7.0);

        const qreal hx = hueR.left() + hue_ * hueR.width();
        const QPointF knob(qBound(hueR.left() + 7.0, hx, hueR.right() - 7.0), hueR.center().y());
        p.setPen(QPen(QColor(0, 0, 0, 120), 2.5));
        p.setBrush(Qt::white);
        p.drawEllipse(knob, 7.5, 7.5);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor::fromHsv(qBound(0, qRound(hue_ * 359.0), 359), 255, 255));
        p.drawEllipse(knob, 4.5, 4.5);
    }

    // 3. Opacity slider
    const QRectF alphaR = alphaRect();
    {
        paintCheckerboard(p, alphaR, 7.0);

        QColor solid = currentColor();
        solid.setAlpha(255);
        QColor clear = solid;
        clear.setAlpha(0);

        QLinearGradient aGrad(alphaR.topLeft(), alphaR.topRight());
        aGrad.setColorAt(0.0, clear);
        aGrad.setColorAt(1.0, solid);

        p.setPen(QPen(theme.glassBorderOuter, 0.8));
        p.setBrush(aGrad);
        p.drawRoundedRect(alphaR, 7.0, 7.0);

        const qreal ax = alphaR.left() + alpha_ * alphaR.width();
        const QPointF knob(qBound(alphaR.left() + 7.0, ax, alphaR.right() - 7.0), alphaR.center().y());
        p.setPen(QPen(QColor(0, 0, 0, 120), 2.5));
        p.setBrush(Qt::white);
        p.drawEllipse(knob, 7.5, 7.5);
        p.setPen(Qt::NoPen);
        p.setBrush(currentColor());
        p.drawEllipse(knob, 4.5, 4.5);
    }

    // 4. Quick color swatches
    const auto swatches = defaultSwatches();
    const QColor active = currentColor();
    for (int i = 0; i < swatches.size(); ++i) {
        const QRectF sr = swatchRect(i);
        const bool selected = (swatches[i].color.rgb() == active.rgb());
        const bool hovered = (hoverSwatch_ == i);

        if (selected || hovered) {
            p.setPen(QPen(selected ? theme.textPrimary : theme.textSecondary, selected ? 1.8 : 1.1));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(sr.adjusted(-2.2, -2.2, 2.2, 2.2));
        }

        p.setPen(QPen(QColor(0, 0, 0, 70), 0.9));
        p.setBrush(swatches[i].color);
        p.drawEllipse(sr);
    }

    // 5. Footer: Active swatch preview + Hex & Opacity readout + System Picker button
    const QRectF previewRect(panel.left() + 14, panel.bottom() - 39, 24, 24);
    paintCheckerboard(p, previewRect, 12.0);
    p.setPen(QPen(theme.glassBorderInner, 1.0));
    p.setBrush(active);
    p.drawEllipse(previewRect);

    p.setFont(uiFont(9, QFont::DemiBold));
    p.setPen(theme.textPrimary);
    const QString hexText = active.name(QColor::HexRgb).toUpper();
    p.drawText(QRectF(previewRect.right() + 9, panel.bottom() - 42, 92, 16), Qt::AlignLeft | Qt::AlignVCenter, hexText);

    p.setFont(uiFont(8, QFont::Normal));
    p.setPen(theme.textSecondary);
    const QString alphaPct = QStringLiteral("%1% opacity").arg(qRound(alpha_ * 100.0));
    p.drawText(QRectF(previewRect.right() + 9, panel.bottom() - 28, 92, 14), Qt::AlignLeft | Qt::AlignVCenter, alphaPct);

    const QRectF btn = nativeButtonRect();
    p.setPen(QPen(hoverNativeBtn_ ? theme.itemActiveBorder : theme.divider, 1.0));
    p.setBrush(hoverNativeBtn_ ? theme.itemHover : Qt::transparent);
    p.drawRoundedRect(btn, 8.0, 8.0);

    p.setFont(uiFont(8, QFont::Medium));
    p.setPen(theme.textPrimary);
    p.drawText(btn, Qt::AlignCenter, QStringLiteral("More Colors…"));
}

void ColorPopover::updateFromPosition(const QPointF &pos) {
    if (dragTarget_ == DragTarget::SatVal) {
        const QRectF sv = svRect();
        sat_ = qBound(0.0, (pos.x() - sv.left()) / sv.width(), 1.0);
        val_ = qBound(0.0, 1.0 - (pos.y() - sv.top()) / sv.height(), 1.0);
        emitColor();
    } else if (dragTarget_ == DragTarget::Hue) {
        const QRectF h = hueRect();
        hue_ = qBound(0.0, (pos.x() - h.left()) / h.width(), 0.9999);
        emitColor();
    } else if (dragTarget_ == DragTarget::Alpha) {
        const QRectF a = alphaRect();
        alpha_ = qBound(0.05, (pos.x() - a.left()) / a.width(), 1.0);
        emitColor();
    }
}

void ColorPopover::mousePressEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton) {
        return;
    }
    emit tooltipDismissed();
    const QPointF pos = eventPosF(event);

    if (svRect().adjusted(-4, -4, 4, 4).contains(pos)) {
        dragTarget_ = DragTarget::SatVal;
        updateFromPosition(pos);
        event->accept();
        return;
    }
    if (hueRect().adjusted(-4, -6, 4, 6).contains(pos)) {
        dragTarget_ = DragTarget::Hue;
        updateFromPosition(pos);
        event->accept();
        return;
    }
    if (alphaRect().adjusted(-4, -6, 4, 6).contains(pos)) {
        dragTarget_ = DragTarget::Alpha;
        updateFromPosition(pos);
        event->accept();
        return;
    }

    const auto swatches = defaultSwatches();
    for (int i = 0; i < swatches.size(); ++i) {
        if (swatchRect(i).adjusted(-3, -3, 3, 3).contains(pos)) {
            QColor picked = swatches[i].color;
            picked.setAlpha(qBound(13, qRound(alpha_ * 255.0), 255));
            setColor(picked);
            emitColor();
            event->accept();
            return;
        }
    }

    if (nativeButtonRect().contains(pos)) {
        emit nativePickerRequested();
        event->accept();
        return;
    }

    event->accept();
}

void ColorPopover::mouseMoveEvent(QMouseEvent *event) {
    const QPointF pos = eventPosF(event);
    if (dragTarget_ != DragTarget::None) {
        updateFromPosition(pos);
        event->accept();
        return;
    }

    const bool overBtn = nativeButtonRect().contains(pos);
    int overSwatch = -1;
    const auto swatches = defaultSwatches();
    for (int i = 0; i < swatches.size(); ++i) {
        if (swatchRect(i).adjusted(-3, -3, 3, 3).contains(pos)) {
            overSwatch = i;
            break;
        }
    }

    if (overBtn != hoverNativeBtn_ || overSwatch != hoverSwatch_) {
        hoverNativeBtn_ = overBtn;
        hoverSwatch_ = overSwatch;
        if (overSwatch >= 0) {
            const QRectF sr = swatchRect(overSwatch);
            const QRect anchor(this->pos().x() + qRound(sr.left()),
                               this->pos().y() + qRound(sr.top()),
                               qRound(sr.width()), qRound(sr.height()));
            emit tooltipRequested(anchor, QString::fromUtf8(swatches[overSwatch].name), QString(), QString());
        } else if (overBtn) {
            const QRectF br = nativeButtonRect();
            const QRect anchor(this->pos().x() + qRound(br.left()),
                               this->pos().y() + qRound(br.top()),
                               qRound(br.width()), qRound(br.height()));
            emit tooltipRequested(anchor, QStringLiteral("System Color Picker"), QString(), QString());
        } else {
            emit tooltipDismissed();
        }
        update();
    }

    if (svRect().contains(pos) || hueRect().adjusted(0, -4, 0, 4).contains(pos) ||
        alphaRect().adjusted(0, -4, 0, 4).contains(pos) || overBtn || overSwatch >= 0) {
        setCursor(Qt::PointingHandCursor);
    } else {
        setCursor(Qt::ArrowCursor);
    }
    event->accept();
}

void ColorPopover::mouseReleaseEvent(QMouseEvent *event) {
    dragTarget_ = DragTarget::None;
    event->accept();
}

void ColorPopover::leaveEvent(QEvent *) {
    hoverNativeBtn_ = false;
    hoverSwatch_ = -1;
    emit tooltipDismissed();
    update();
}

} // namespace umbra
