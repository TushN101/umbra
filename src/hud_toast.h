#pragma once

#include "theme.h"

#include <QColor>
#include <QString>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>

namespace umbra {

class HudToast : public QWidget {
    Q_OBJECT

public:
    explicit HudToast(QWidget *parent = nullptr);

    void setThemeMode(ThemeMode mode);
    void showMessage(const QString &title, const QString &subtitle = QString(),
                     const QColor &dotColor = QColor(), int dotDiameter = 0);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void reposition();

    ThemeMode themeMode_ = ThemeMode::Dark;
    QString title_;
    QString subtitle_;
    QColor dotColor_;
    int dotDiameter_ = 0;

    qreal opacity_ = 0.0;
    QVariantAnimation *fadeAnim_ = nullptr;
    QTimer *holdTimer_ = nullptr;
};

class ShortcutsOverlay : public QWidget {
    Q_OBJECT

public:
    explicit ShortcutsOverlay(QWidget *parent = nullptr);

    void setThemeMode(ThemeMode mode);
    void toggleVisible();
    void dismiss();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    void recenter();

    ThemeMode themeMode_ = ThemeMode::Dark;
    qreal progress_ = 0.0;
    QVariantAnimation *anim_ = nullptr;
};

} // namespace umbra
