#include "hud_toast.h"

#include "icons.h"

#include <QFontMetrics>
#include <QPainter>
#include <QStringList>
#include <QVector>

namespace umbra {

HudToast::HudToast(QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    hide();

    fadeAnim_ = new QVariantAnimation(this);
    fadeAnim_->setEasingCurve(QEasingCurve::OutCubic);
    connect(fadeAnim_, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        opacity_ = v.toReal();
        update();
    });
    connect(fadeAnim_, &QVariantAnimation::finished, this, [this]() {
        if (opacity_ <= 0.01) {
            hide();
        }
    });

    holdTimer_ = new QTimer(this);
    holdTimer_->setSingleShot(true);
    holdTimer_->setInterval(950);
    connect(holdTimer_, &QTimer::timeout, this, [this]() {
        fadeAnim_->stop();
        fadeAnim_->setDuration(260);
        fadeAnim_->setStartValue(opacity_);
        fadeAnim_->setEndValue(0.0);
        fadeAnim_->start();
    });
}

void HudToast::setThemeMode(ThemeMode mode) {
    themeMode_ = mode;
    update();
}

void HudToast::showMessage(const QString &title, const QString &subtitle, const QColor &dotColor, int dotDiameter) {
    title_ = title;
    subtitle_ = subtitle;
    dotColor_ = dotColor;
    dotDiameter_ = dotDiameter;

    const QFont titleFont = uiFont(10, QFont::DemiBold);
    const QFont subFont = uiFont(9, QFont::Normal);
    const QFontMetrics fmTitle(titleFont);
    const QFontMetrics fmSub(subFont);

    int contentW = fmTitle.horizontalAdvance(title_);
    if (!subtitle_.isEmpty()) {
        contentW += 12 + fmSub.horizontalAdvance(subtitle_);
    }
    if (dotDiameter_ > 0) {
        contentW += qBound(12, dotDiameter_, 26) + 12;
    }

    const int w = qBound(124, contentW + 44, 380);
    const int h = 50;
    resize(w, h);
    reposition();

    show();
    raise();

    fadeAnim_->stop();
    fadeAnim_->setDuration(130);
    fadeAnim_->setStartValue(opacity_);
    fadeAnim_->setEndValue(1.0);
    fadeAnim_->start();
    holdTimer_->start();
}

void HudToast::reposition() {
    if (!parentWidget()) {
        return;
    }
    const QRect p = parentWidget()->rect();
    move(p.center().x() - width() / 2, p.top() + 26);
}

void HudToast::paintEvent(QPaintEvent *) {
    if (opacity_ <= 0.01) {
        return;
    }
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setOpacity(opacity_);

    const ThemeTokens theme = themeFor(themeMode_);
    const QRectF pill = rect().adjusted(8, 6, -8, -8);
    drawGlassPanel(p, pill, pill.height() / 2.0, theme, true);

    const QFont titleFont = uiFont(10, QFont::DemiBold);
    const QFont subFont = uiFont(9, QFont::Medium);
    const QFontMetrics fmTitle(titleFont);
    const QFontMetrics fmSub(subFont);

    const int dotSlot = dotDiameter_ > 0 ? (qBound(10, dotDiameter_, 22) + 10) : 0;
    const int titleW = fmTitle.horizontalAdvance(title_);
    const int subW = subtitle_.isEmpty() ? 0 : (10 + fmSub.horizontalAdvance(subtitle_));
    const int totalW = dotSlot + titleW + subW;

    qreal x = pill.center().x() - totalW / 2.0;
    const qreal cy = pill.center().y();

    if (dotDiameter_ > 0) {
        const qreal d = qBound(4.0, static_cast<qreal>(dotDiameter_), 20.0);
        const QPointF dc(x + d / 2.0, cy);
        if (dotColor_.isValid()) {
            p.setPen(QPen(theme.glassBorderInner, 1.2));
            p.setBrush(dotColor_);
            p.drawEllipse(dc, d / 2.0, d / 2.0);
        } else {
            p.setPen(QPen(theme.textPrimary, 1.4, Qt::DashLine));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(dc, d / 2.0, d / 2.0);
        }
        x += qBound(10, dotDiameter_, 22) + 10;
    }

    p.setFont(titleFont);
    p.setPen(theme.textPrimary);
    p.drawText(QRectF(x, pill.top(), titleW + 4, pill.height()), Qt::AlignLeft | Qt::AlignVCenter, title_);
    x += titleW;

    if (!subtitle_.isEmpty()) {
        p.setFont(subFont);
        p.setPen(theme.textSecondary);
        p.drawText(QRectF(x + 10, pill.top(), subW, pill.height()), Qt::AlignLeft | Qt::AlignVCenter, subtitle_);
    }
}

// ---------------------------------------------------------------------------

namespace {

struct ShortcutEntry {
    const char *label;
    QStringList keys; // Rendered as crisp individual keycap pills
};

void drawKeycapsRightAligned(QPainter &p, qreal rightEdge, qreal rowTop, qreal rowHeight,
                             const QStringList &keys, const ThemeTokens &theme) {
    const QFont keyFont = uiFont(8, QFont::DemiBold);
    const QFontMetrics fm(keyFont);
    const qreal capH = 20.0;
    const qreal capY = rowTop + (rowHeight - capH) / 2.0;

    qreal x = rightEdge;
    for (int i = static_cast<int>(keys.size()) - 1; i >= 0; --i) {
        const QString &tok = keys[i];
        if (tok == QStringLiteral("/") || tok == QStringLiteral("+")) {
            const int sepW = fm.horizontalAdvance(tok) + 6;
            x -= sepW;
            p.setFont(uiFont(8, QFont::Normal));
            p.setPen(theme.textMuted);
            p.drawText(QRectF(x, capY, sepW, capH), Qt::AlignCenter, tok);
            continue;
        }
        const int capW = qMax(22, fm.horizontalAdvance(tok) + 12);
        x -= capW;
        const QRectF capRect(x, capY, capW, capH);

        p.setPen(QPen(theme.glassBorderInner, 0.9));
        p.setBrush(theme.itemHover);
        p.drawRoundedRect(capRect, 6.0, 6.0);

        p.setFont(keyFont);
        p.setPen(theme.textPrimary);
        p.drawText(capRect, Qt::AlignCenter, tok);
        x -= 4.0;
    }
}

} // namespace

ShortcutsOverlay::ShortcutsOverlay(QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    setFixedSize(616, 412);
    hide();

    anim_ = new QVariantAnimation(this);
    anim_->setDuration(180);
    anim_->setEasingCurve(QEasingCurve::OutCubic);
    connect(anim_, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        progress_ = v.toReal();
        const int ySlide = qRound((1.0 - progress_) * 10.0);
        move(restingPos_.x(), restingPos_.y() + ySlide);
        update();
    });
    connect(anim_, &QVariantAnimation::finished, this, [this]() {
        if (!open_ && progress_ <= 0.01) {
            hide();
        }
    });
}

void ShortcutsOverlay::setThemeMode(ThemeMode mode) {
    themeMode_ = mode;
    update();
}

void ShortcutsOverlay::recenter() {
    if (!parentWidget()) {
        return;
    }
    const QRect r = parentWidget()->rect();
    restingPos_ = QPoint(
        qMax(r.left() + 8, r.center().x() - width() / 2),
        qMax(r.top() + 8, r.center().y() - height() / 2)
    );
    if (isVisible()) {
        move(restingPos_);
    }
}

void ShortcutsOverlay::toggleVisible() {
    if (open_) {
        dismiss();
        return;
    }
    open_ = true;
    closeHovered_ = false;
    recenter();
    move(restingPos_.x(), restingPos_.y() + 10);
    show();
    raise();
    emit visibilityChanged(true);

    anim_->stop();
    anim_->setDuration(180);
    anim_->setStartValue(progress_);
    anim_->setEndValue(1.0);
    anim_->start();
}

void ShortcutsOverlay::dismiss() {
    if (!open_ && !isVisible()) {
        return;
    }
    open_ = false;
    closeHovered_ = false;
    emit visibilityChanged(false);

    anim_->stop();
    anim_->setDuration(120);
    anim_->setStartValue(progress_);
    anim_->setEndValue(0.0);
    anim_->start();
}

QRectF ShortcutsOverlay::cardRect() const {
    return QRectF(rect()).adjusted(14.0, 12.0, -14.0, -16.0);
}

QRectF ShortcutsOverlay::closeButtonRect() const {
    const QRectF c = cardRect();
    return QRectF(c.right() - 46.0, c.top() + 18.0, 28.0, 28.0);
}

void ShortcutsOverlay::paintEvent(QPaintEvent *) {
    if (progress_ <= 0.01) {
        return;
    }
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setOpacity(qBound(0.0, progress_, 1.0));

    const ThemeTokens theme = themeFor(themeMode_);
    const QRectF card = cardRect();
    drawGlassPanel(p, card, 20.0, theme, true);

    // Header badge + title + subtitle
    const QRectF badgeRect(card.left() + 22.0, card.top() + 19.0, 30.0, 30.0);
    p.setPen(QPen(theme.itemActiveBorder, 1.0));
    p.setBrush(theme.itemActiveBg);
    p.drawRoundedRect(badgeRect, 9.0, 9.0);
    paintGlyph(p, ActionGlyph::Help, badgeRect.adjusted(6.0, 6.0, -6.0, -6.0), theme.accent, 1.8);

    p.setFont(uiFont(12, QFont::DemiBold));
    p.setPen(theme.textPrimary);
    p.drawText(QRectF(badgeRect.right() + 12.0, card.top() + 16.0, 340.0, 20.0),
               Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Umbra Help & Shortcuts"));

    p.setFont(uiFont(8, QFont::Normal));
    p.setPen(theme.textMuted);
    p.drawText(QRectF(badgeRect.right() + 12.0, card.top() + 36.0, 360.0, 16.0),
               Qt::AlignLeft | Qt::AlignVCenter,
               QStringLiteral("Quick reference for tools, gestures, and controls"));

    // Interactive close (×) button
    const QRectF closeBtn = closeButtonRect();
    p.setPen(Qt::NoPen);
    p.setBrush(closeHovered_ ? theme.itemHover : Qt::transparent);
    p.drawRoundedRect(closeBtn, 9.0, 9.0);
    paintGlyph(p, ActionGlyph::Close, closeBtn.adjusted(7.0, 7.0, -7.0, -7.0),
               closeHovered_ ? theme.textPrimary : theme.textSecondary, 1.7);

    // Header divider
    const qreal bodyTop = card.top() + 66.0;
    p.setPen(QPen(theme.divider, 1.0));
    p.drawLine(QPointF(card.left() + 20.0, bodyTop), QPointF(card.right() - 20.0, bodyTop));

    // Two-column shortcut groups
    const QVector<ShortcutEntry> leftRows = {
        {"Pen",                  {QStringLiteral("1"), QStringLiteral("/"), QStringLiteral("P")}},
        {"Highlighter",          {QStringLiteral("2"), QStringLiteral("/"), QStringLiteral("H")}},
        {"Line",                 {QStringLiteral("3"), QStringLiteral("/"), QStringLiteral("L")}},
        {"Arrow",                {QStringLiteral("4"), QStringLiteral("/"), QStringLiteral("A")}},
        {"Rectangle",            {QStringLiteral("5"), QStringLiteral("/"), QStringLiteral("R")}},
        {"Ellipse",              {QStringLiteral("6"), QStringLiteral("/"), QStringLiteral("O")}},
        {"Toggle Eraser",        {QStringLiteral("E"), QStringLiteral("/"), QStringLiteral("Mid-Click")}},
        {"Straight / Square",    {QStringLiteral("Shift")}},
    };

    const QVector<ShortcutEntry> rightRows = {
        {"Resize Tool",          {QStringLiteral("Scroll"), QStringLiteral("/"), QStringLiteral("[ ]")}},
        {"Undo",                 {QStringLiteral("Ctrl"), QStringLiteral("+"), QStringLiteral("Z")}},
        {"Redo",                 {QStringLiteral("Ctrl"), QStringLiteral("+"), QStringLiteral("Y")}},
        {"Clear Canvas",         {QStringLiteral("Ctrl"), QStringLiteral("+"), QStringLiteral("C")}},
        {"Context Menu",         {QStringLiteral("Right-Click")}},
        {"Show / Hide Toolbar",  {QStringLiteral("Tab")}},
        {"Dark / Light Glass",   {QStringLiteral("T")}},
        {"Help / Exit",          {QStringLiteral("?"), QStringLiteral("/"), QStringLiteral("Esc")}},
    };

    const qreal colGap = 28.0;
    const qreal colW = (card.width() - 44.0 - colGap) / 2.0;
    const qreal leftX = card.left() + 22.0;
    const qreal rightX = leftX + colW + colGap;

    // Subtle vertical divider between columns
    const qreal midX = leftX + colW + colGap / 2.0;
    p.setPen(QPen(theme.divider, 1.0));
    p.drawLine(QPointF(midX, bodyTop + 14.0), QPointF(midX, card.bottom() - 48.0));

    auto drawColumn = [&](qreal x, const QString &heading, const QVector<ShortcutEntry> &rows) {
        QFont headFont = uiFont(8, QFont::Bold);
        headFont.setLetterSpacing(QFont::AbsoluteSpacing, 0.9);
        p.setFont(headFont);
        p.setPen(theme.textMuted);
        p.drawText(QRectF(x, bodyTop + 12.0, colW, 18.0), Qt::AlignLeft | Qt::AlignVCenter, heading);

        qreal y = bodyTop + 34.0;
        const qreal rowH = 29.0;
        for (const auto &row : rows) {
            p.setFont(uiFont(9, QFont::Normal));
            p.setPen(theme.textSecondary);
            p.drawText(QRectF(x, y, colW - 88.0, rowH), Qt::AlignLeft | Qt::AlignVCenter,
                       QString::fromUtf8(row.label));
            drawKeycapsRightAligned(p, x + colW, y, rowH, row.keys, theme);
            y += rowH;
        }
    };

    drawColumn(leftX, QStringLiteral("DRAWING & SHAPES"), leftRows);
    drawColumn(rightX, QStringLiteral("CANVAS & WORKSPACE"), rightRows);

    // Footer tip bar
    const qreal footerY = card.bottom() - 38.0;
    p.setPen(QPen(theme.divider, 1.0));
    p.drawLine(QPointF(card.left() + 20.0, footerY), QPointF(card.right() - 20.0, footerY));

    p.setFont(uiFont(8, QFont::Normal));
    p.setPen(theme.textMuted);
    p.drawText(QRectF(card.left() + 22.0, footerY + 2.0, card.width() - 44.0, 34.0),
               Qt::AlignCenter,
               QStringLiteral("Tip: Drag the toolbar grip to reposition  ·  Clear Canvas is undoable  ·  Press Esc or ? to close"));
}

void ShortcutsOverlay::mouseMoveEvent(QMouseEvent *event) {
    const bool overClose = closeButtonRect().contains(eventPosF(event));
    if (overClose != closeHovered_) {
        closeHovered_ = overClose;
        setCursor(overClose ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
    event->accept();
}

void ShortcutsOverlay::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && closeButtonRect().contains(eventPosF(event))) {
        dismiss();
    }
    event->accept();
}

void ShortcutsOverlay::leaveEvent(QEvent *) {
    if (closeHovered_) {
        closeHovered_ = false;
        setCursor(Qt::ArrowCursor);
        update();
    }
}

} // namespace umbra
