
#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QScreen>
#include <QDebug>
#include <QRect>
#include <QPushButton>
#include <QPoint>
#include <QImage>
#include <QPainter>
#include <QMouseEvent>
#include <QGuiApplication>
#include <QBrush>
#include <QMenu>
#include <QSettings>
#include <QAction>
#include <QStack>
#include <QSlider>
#include <QWidgetAction>
#include <QContextMenuEvent>
#include <QCursor>
#include <QColorDialog>

#define penIconPath    ":/icon/pen.png"
#define eraserIconPath ":/icon/eraser.png"
#define penX            0
#define penY            32
#define eraserX         12
#define eraserY         29

class Umbra : public QWidget{

    Q_OBJECT

public:
    explicit Umbra(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void changeIcon();

private:
    QSettings settings;
    QImage image;
    QScreen *screen;
    QRect rect;
    QPoint lastPoint;
    QStack<QImage> undoStack;

    QColor brushColor;
    int brushSize = 5;
    int eraserSize = 10;
    int toolType = 1;
    int hasIcon = 1;
    int undoMaxSize = 15;

    QPixmap penPixmap{penIconPath};
    QCursor penCursor{penPixmap, penX, penY};

    QPixmap eraserPixmap{eraserIconPath};
    QCursor eraserCursor{eraserPixmap, eraserX, eraserY};
};
