#pragma once

#include "theme.h"

#include <QPoint>
#include <QRect>
#include <QString>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>

namespace umbra {

class GlassTooltip : public QWidget {
    Q_OBJECT

public:
    explicit GlassTooltip(QWidget *parent = nullptr);

    void setThemeMode(ThemeMode mode);

    // anchorRect is in parent widget coordinates
    void requestShow(const QRect &anchorRect,
                     const QString &title,
                     const QString &shortcut = QString(),
                     const QString &hint = QString());
    void hideTooltip(bool immediate = false);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void applyGeometryAndReveal();
    void updateLayoutMetrics();

    ThemeMode themeMode_ = ThemeMode::Dark;

    QString title_;
    QString shortcut_;
    QString hint_;
    QRect anchorRect_;

    // Cached layout metrics
    int titleWidth_ = 0;
    int shortcutPillWidth_ = 0;
    int hintWidth_ = 0;
    bool placedAbove_ = true;

    QPoint targetPos_;
    qreal progress_ = 0.0;
    bool active_ = false;

    QTimer *delayTimer_ = nullptr;
    QVariantAnimation *anim_ = nullptr;
};

} // namespace umbra
