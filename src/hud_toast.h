#pragma once

#include "theme.h"

#include <QColor>
#include <QPoint>
#include <QRectF>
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
    void reposition();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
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
    void recenter();
    bool isOpen() const { return open_; }

signals:
    void visibilityChanged(bool visible);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    QRectF cardRect() const;
    QRectF closeButtonRect() const;

    ThemeMode themeMode_ = ThemeMode::Dark;
    bool open_ = false;
    bool closeHovered_ = false;
    qreal progress_ = 0.0;
    QPoint restingPos_;
    QVariantAnimation *anim_ = nullptr;
};

} // namespace umbra
