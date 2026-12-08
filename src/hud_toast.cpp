#include "hud_toast.h"

#include <QFontMetrics>
#include <QPainter>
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
    QFontMetrics fmTitle(titleFont);
    QFontMetrics fmSub(subFont);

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
    QFontMetrics fmTitle(titleFont);
    QFontMetrics fmSub(subFont);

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

ShortcutsOverlay::ShortcutsOverlay(QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedSize(412, 376);
    hide();

    anim_ = new QVariantAnimation(this);
    anim_->setDuration(180);
    anim_->setEasingCurve(QEasingCurve::OutCubic);
    connect(anim_, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        progress_ = v.toReal();
        update();
    });
    connect(anim_, &QVariantAnimation::finished, this, [this]() {
        if (progress_ <= 0.01) {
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
    move(r.center().x() - width() / 2, r.center().y() - height() / 2);
}

void ShortcutsOverlay::toggleVisible() {
    if (isVisible() && progress_ > 0.5) {
        dismiss();
        return;
    }
    recenter();
    show();
    raise();
    anim_->stop();
    anim_->setDuration(180);
    anim_->setStartValue(progress_);
    anim_->setEndValue(1.0);
    anim_->start();
}

void ShortcutsOverlay::dismiss() {
    if (!isVisible()) {
        return;
    }
    anim_->stop();
    anim_->setDuration(120);
    anim_->setStartValue(progress_);
    anim_->setEndValue(0.0);
    anim_->start();
}

void ShortcutsOverlay::paintEvent(QPaintEvent *) {
    if (progress_ <= 0.01) {
        return;
    }
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setOpacity(progress_);

    const ThemeTokens theme = themeFor(themeMode_);
    const QRectF card = rect().adjusted(12, 12, -12, -12);
    drawGlassPanel(p, card, 20.0, theme, true);

    p.setFont(uiFont(12, QFont::DemiBold));
    p.setPen(theme.textPrimary);
    p.drawText(QRectF(card.left() + 22, card.top() + 18, card.width() - 44, 24),
               Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Keyboard & Mouse Shortcuts"));

    p.setFont(uiFont(8, QFont::Normal));
    p.setPen(theme.textMuted);
    p.drawText(QRectF(card.left() + 22, card.top() + 40, card.width() - 44, 16),
               Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Click anywhere or press ? to close"));

    p.setPen(QPen(theme.divider, 1.0));
    p.drawLine(QPointF(card.left() + 20, card.top() + 64), QPointF(card.right() - 20, card.top() + 64));

    struct Row {
        const char *action;
        const char *shortcut;
    };
    const QVector<Row> rows = {
        {"Pen / Highlighter / Shapes", "1 – 6"},
        {"Toggle Pen & Eraser",        "Middle Click  /  E"},
        {"Straight Line / Perfect Shape", "Hold Shift"},
        {"Resize Active Tool",         "Scroll  /  [  ]"},
        {"Quick Context Menu",         "Right Click"},
        {"Undo / Redo",                "Ctrl+Z  /  Ctrl+Y"},
        {"Clear Canvas (Undoable)",    "Ctrl+C"},
        {"Show / Hide Floating Dock",  "Tab"},
        {"Switch Glass Theme",         "T"},
        {"Exit Umbra",                 "Esc"},
    };

    qreal y = card.top() + 76;
    const qreal rowH = 26.0;

    for (const auto &row : rows) {
        p.setFont(uiFont(9, QFont::Normal));
        p.setPen(theme.textSecondary);
        p.drawText(QRectF(card.left() + 22, y, 210, rowH), Qt::AlignLeft | Qt::AlignVCenter,
                   QString::fromUtf8(row.action));

        const QString keyText = QString::fromUtf8(row.shortcut);
        const QFont keyFont = uiFont(8, QFont::DemiBold);
        QFontMetrics fm(keyFont);
        const int pillW = fm.horizontalAdvance(keyText) + 18;
        const QRectF keyRect(card.right() - 22 - pillW, y + 3, pillW, rowH - 6);

        p.setPen(QPen(theme.glassBorderInner, 0.9));
        p.setBrush(theme.itemHover);
        p.drawRoundedRect(keyRect, 6.0, 6.0);

        p.setFont(keyFont);
        p.setPen(theme.textPrimary);
        p.drawText(keyRect, Qt::AlignCenter, keyText);

        y += rowH;
    }
}

void ShortcutsOverlay::mousePressEvent(QMouseEvent *event) {
    dismiss();
    event->accept();
}

} // namespace umbra
