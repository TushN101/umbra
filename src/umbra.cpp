
#include "umbra.h"

#define penIconPath    ":/icon/pen.png"
#define eraserIconPath ":/icon/eraser.png"
#define penX            0
#define penY            32
#define eraserX         12
#define eraserY         29

Umbra::Umbra(QWidget *parent) : QWidget(parent) , settings("NorzOman","Umbra"){

    // -- load value from the settings
    brushSize  = settings.value("brushSize",5).toInt();
    eraserSize = settings.value("eraserSize",10).toInt();
    hasIcon    = settings.value("hasIcon",1).toInt();

    // -- setting up the window
    setAttribute(Qt::WA_TranslucentBackground);
    setWindowFlag(Qt::FramelessWindowHint);
    screen = QGuiApplication::primaryScreen();
    rect = screen->geometry();
    setGeometry(rect);

    // -- setting up the canvas
    image = QImage(this->size() , QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    setAttribute(Qt::WA_StaticContents);

    QVBoxLayout *layout = new QVBoxLayout();
    QLabel *watermark = new QLabel("UMBRA");
    watermark->setStyleSheet(
        "font-size: 24px; font-weight: 900; letter-spacing: 7px; color: rgba(255, 255, 255, 80);"
    );
    watermark->setAlignment(Qt::AlignRight | Qt::AlignBottom);
    layout->addWidget(watermark);
    qDebug() << "[debug] added watermark to the widget";
    setLayout(layout);

    // -- final setup
    changeIcon();
    brushColor = Qt::white;
}


// -- function to change icons depending on the tooltip being used --
void Umbra::changeIcon(){
    // 1 : Denotes the pen icon (default)
    // 2 : Denotes the eraser icon
    if(hasIcon == 0) {
        unsetCursor();
        return;
    }
    if(toolType == 1){
        setCursor(penCursor);
    } else if(toolType == 2){
        setCursor(eraserCursor);
    }
}


// -- function to handle key press for the shortcuts --
void Umbra::keyPressEvent(QKeyEvent *event){
    if(event->key() == Qt::Key_Escape){
        // [esc] to close the widget aka entire application
        this->close();
    }
    else if((event->modifiers() & Qt::ControlModifier) && (event->key() == Qt::Key_C)){
        // [ctrl] + [c] to clear the entire canvas
        image.fill(Qt::transparent);
        update();
    }
    else if((event->modifiers() & Qt::ControlModifier) && (event->key() == Qt::Key_Z && undoStack.size() > 0)){
        // [ctrl] + [z] to pop stack and update;
        image = undoStack.pop();
        update();
    }
}


// -- function handles the paintEvent called on update --
void Umbra::paintEvent(QPaintEvent*){
    QPainter painter(this);
    painter.drawImage(0,0,image);
}


// -- function handles single mouse press actions for dots & eraser reset & type change of toolkit --
void Umbra::mousePressEvent(QMouseEvent *event){
    //-- pushing the last saved image onto update stack --
    if(event->button() == Qt::LeftButton){
       if (undoStack.size() == undoMaxSize){
            undoStack.pop();
        }
        undoStack.push(image);
    }

    // -- handling for the left click with the type[1] aka pen --
    if(event->button() == Qt::LeftButton && toolType == 1){
        QPainter painter(&image);
        painter.setPen(QPen(brushColor , brushSize , Qt::SolidLine, Qt::RoundCap));
        painter.drawPoint(event->pos());
        lastPoint = event->pos();
        update();
    }

    // -- handling reset of the eraser pos on click to prevent line stretch erase problem --
    if(event->button() == Qt::LeftButton && toolType == 2){
        lastPoint = event->pos();
    }

    // -- handling middle click button for changing the type of tool --
    else if(event->button() == Qt::MiddleButton){
        if(toolType == 1) toolType = 2;
        else toolType = 1;
        changeIcon();
    }
}



void Umbra::mouseMoveEvent(QMouseEvent *event){

    if(event->buttons() & Qt::LeftButton && toolType == 1){
        // -- line based implementation on pen (much better) --
        QPainter painter(&image);
        painter.setPen(QPen(brushColor , brushSize , Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(lastPoint , event->pos());
        lastPoint = event->pos();
        update();
    }

    else if(event->buttons() & Qt::LeftButton && toolType == 2){
        // -- line based implementaion on eraser --
        QPainter painter(&image);
        painter.setCompositionMode(QPainter::CompositionMode_Clear);
        painter.setPen(QPen(Qt::transparent , eraserSize , Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(lastPoint , event->pos());
        lastPoint = event->pos();
        update();
    }
}

// -- function handling the right click menu --
void Umbra::contextMenuEvent(QContextMenuEvent *event){
    QMenu menu(this);

    // -- creating the size slider --
    QSlider* slider = new QSlider(Qt::Horizontal);
    if(toolType == 1){
        slider->setRange(1,10);
        slider->setValue(brushSize);
    }
    else{
        slider->setRange(10,50);
        slider->setValue(eraserSize);
    }

    slider->setFixedWidth(120);
    QWidgetAction *sliderAction = new QWidgetAction(&menu);
    sliderAction->setDefaultWidget(slider);
    menu.addAction(sliderAction);

    // -- other actions --
    QAction* colorAction = menu.addAction("Pen Color");
    QAction* clearAction = menu.addAction("Clear Canvas");
    QAction* toggleIcons = menu.addAction("Toggle Icons");
    QAction* undoAction = menu.addAction("Undo");
    menu.addSeparator();
    QAction* exitAction = menu.addAction("Exit");

    connect(slider, &QSlider::valueChanged, this , [this](int value){
        if(toolType == 1) {
            settings.setValue("brushSize",value);
            brushSize = value;
        }
        else {
            settings.setValue("eraserSize",value);
            eraserSize = value;
        }
        settings.sync();
        qDebug() << "[debug] brush size value changed to" << brushSize;
    });

    // -- block state ---
    QAction* selected = menu.exec(event->globalPos());

    if(selected == clearAction){
        image.fill(Qt::transparent);
        update();
    }

    else if (selected == colorAction) {
        QColor newColor = QColorDialog::getColor(brushColor,this,"Select Pen Color",QColorDialog::ShowAlphaChannel);
        if (newColor.isValid()) {
            brushColor = newColor;
        }
    }

    else if(selected == undoAction){
        if(!undoStack.empty()){
            image = undoStack.pop();
            update();
        }
    }

    else if(selected == toggleIcons){
        if(hasIcon == 1){
            settings.setValue("hasIcon",0);
            hasIcon = 0;
            unsetCursor();
        }
        else{
            settings.setValue("hasIcon",1);
            hasIcon = 1;
            changeIcon();
        }
        settings.sync();
    }

    else if(selected == exitAction){
        this->close();
    }

}
