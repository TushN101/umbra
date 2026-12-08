#include "context_menu.h"
#include "icons.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPair>
#include <QSlider>
#include <QVBoxLayout>
#include <QVector>
#include <QWidgetAction>

namespace umbra {

namespace {

class SwatchStripWidget : public QWidget {
public:
    SwatchStripWidget(const QColor &activeColor, const ThemeTokens &theme,
                      std::function<void(const QColor &)> onPick, QWidget *parent = nullptr)
        : QWidget(parent), activeColor_(activeColor), theme_(theme), onPick_(std::move(onPick)) {
        setFixedSize(212, 34);
        setMouseTracking(true);
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const auto swatches = defaultSwatches();
        const int count = static_cast<int>(swatches.size());
        const qreal d = 20.0;
        const qreal gap = (width() - 24.0 - count * d) / qMax(1, count - 1);

        for (int i = 0; i < count; ++i) {
            const QRectF r(12.0 + i * (d + gap), (height() - d) / 2.0, d, d);
            const bool selected = (swatches[i].color.rgb() == activeColor_.rgb());
            const bool hovered = (i == hovered_);

            if (selected || hovered) {
                p.setPen(QPen(selected ? theme_.textPrimary : theme_.textSecondary, selected ? 1.8 : 1.1));
                p.setBrush(Qt::NoBrush);
                p.drawEllipse(r.adjusted(-2.2, -2.2, 2.2, 2.2));
            }
            p.setPen(QPen(QColor(0, 0, 0, 75), 0.9));
            p.setBrush(swatches[i].color);
            p.drawEllipse(r);
        }
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        const int idx = swatchAt(eventPosF(event));
        if (idx != hovered_) {
            hovered_ = idx;
            setCursor(idx >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
            update();
        }
    }

    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() != Qt::LeftButton) {
            return;
        }
        const int idx = swatchAt(eventPosF(event));
        const auto swatches = defaultSwatches();
        if (idx >= 0 && idx < swatches.size() && onPick_) {
            QColor picked = swatches[idx].color;
            picked.setAlpha(activeColor_.alpha());
            onPick_(picked);
        }
    }

private:
    int swatchAt(const QPointF &pos) const {
        const auto swatches = defaultSwatches();
        const int count = static_cast<int>(swatches.size());
        const qreal d = 20.0;
        const qreal gap = (width() - 24.0 - count * d) / qMax(1, count - 1);
        for (int i = 0; i < count; ++i) {
            const QRectF r(12.0 + i * (d + gap), (height() - d) / 2.0, d, d);
            if (r.adjusted(-3, -3, 3, 3).contains(pos)) {
                return i;
            }
        }
        return -1;
    }

    QColor activeColor_;
    ThemeTokens theme_;
    std::function<void(const QColor &)> onPick_;
    int hovered_ = -1;
};

QString buildMenuStyleSheet(const ThemeTokens &t) {
    auto rgba = [](const QColor &c) {
        return QStringLiteral("rgba(%1, %2, %3, %4)")
            .arg(c.red())
            .arg(c.green())
            .arg(c.blue())
            .arg(c.alpha());
    };
    return QStringLiteral(
        "QMenu {"
        "  background-color: %1;"
        "  border: 1px solid %2;"
        "  border-radius: 14px;"
        "  padding: 6px;"
        "  color: %3;"
        "  font-size: 12px;"
        "  font-weight: 500;"
        "}"
        "QMenu::item {"
        "  padding: 7px 14px 7px 10px;"
        "  border-radius: 8px;"
        "  margin: 1px 2px;"
        "  color: %3;"
        "}"
        "QMenu::item:selected {"
        "  background-color: %4;"
        "  color: #FFFFFF;"
        "}"
        "QMenu::item:disabled {"
        "  color: %5;"
        "}"
        "QMenu::separator {"
        "  height: 1px;"
        "  background: %6;"
        "  margin: 5px 10px;"
        "}"
        "QSlider::groove:horizontal {"
        "  height: 4px;"
        "  background: %7;"
        "  border-radius: 2px;"
        "}"
        "QSlider::sub-page:horizontal {"
        "  background: %4;"
        "  border-radius: 2px;"
        "}"
        "QSlider::handle:horizontal {"
        "  background: #FFFFFF;"
        "  border: 1px solid rgba(0,0,0,50);"
        "  width: 14px;"
        "  height: 14px;"
        "  margin: -5px 0;"
        "  border-radius: 7px;"
        "}"
    ).arg(rgba(t.glassBottom),
          rgba(t.glassBorderInner),
          rgba(t.textPrimary),
          rgba(t.accent),
          rgba(t.textMuted),
          rgba(t.divider),
          rgba(t.sliderTrack));
}

} // namespace

void showGlassContextMenu(QWidget *parent, const QPoint &globalPos,
                          const ContextMenuState &state,
                          const ContextMenuCallbacks &callbacks) {
    const ThemeTokens theme = themeFor(state.themeMode);
    const qreal dpr = parent ? parent->devicePixelRatioF() : 2.0;

    QMenu menu(parent);
    menu.setWindowFlags(menu.windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    menu.setAttribute(Qt::WA_TranslucentBackground);
    menu.setStyleSheet(buildMenuStyleSheet(theme));

    // 1. Live Tool Size Slider Header
    {
        auto *container = new QWidget(&menu);
        auto *vbox = new QVBoxLayout(container);
        vbox->setContentsMargins(12, 8, 12, 6);
        vbox->setSpacing(6);

        auto *topRow = new QHBoxLayout();
        topRow->setContentsMargins(0, 0, 0, 0);
        auto *titleLbl = new QLabel(QStringLiteral("%1 Size").arg(toolDisplayName(state.activeTool)), container);
        titleLbl->setStyleSheet(QStringLiteral("color: rgba(%1,%2,%3,%4); font-size: 11px; font-weight: 600;")
                                    .arg(theme.textSecondary.red())
                                    .arg(theme.textSecondary.green())
                                    .arg(theme.textSecondary.blue())
                                    .arg(theme.textSecondary.alpha()));

        auto *valLbl = new QLabel(QStringLiteral("%1 px").arg(state.currentSize), container);
        valLbl->setStyleSheet(QStringLiteral("color: rgba(%1,%2,%3,%4); font-size: 11px; font-weight: 600;")
                                  .arg(theme.textPrimary.red())
                                  .arg(theme.textPrimary.green())
                                  .arg(theme.textPrimary.blue())
                                  .arg(theme.textPrimary.alpha()));

        topRow->addWidget(titleLbl);
        topRow->addStretch();
        topRow->addWidget(valLbl);
        vbox->addLayout(topRow);

        auto *slider = new QSlider(Qt::Horizontal, container);
        slider->setRange(state.minSize, state.maxSize);
        slider->setValue(state.currentSize);
        slider->setFixedWidth(188);
        vbox->addWidget(slider);

        QObject::connect(slider, &QSlider::valueChanged, container, [valLbl, callbacks](int val) {
            valLbl->setText(QStringLiteral("%1 px").arg(val));
            if (callbacks.onSizeChanged) {
                callbacks.onSizeChanged(val);
            }
        });

        auto *sliderAction = new QWidgetAction(&menu);
        sliderAction->setDefaultWidget(container);
        menu.addAction(sliderAction);
    }

    // 2. Quick Color Swatches Row
    {
        auto *strip = new SwatchStripWidget(
            state.brushColor,
            theme,
            [&menu, callbacks](const QColor &c) {
                if (callbacks.onSwatchSelected) {
                    callbacks.onSwatchSelected(c);
                }
                menu.close();
            },
            &menu);
        auto *swatchAction = new QWidgetAction(&menu);
        swatchAction->setDefaultWidget(strip);
        menu.addAction(swatchAction);
    }

    menu.addSeparator();

    // 3. Tools Submenu + Quick Color
    QMenu *toolsMenu = menu.addMenu(createGlyphIcon(glyphForTool(state.activeTool), theme.textPrimary, 16, dpr),
                                    QStringLiteral("Tool"));
    toolsMenu->setWindowFlags(toolsMenu->windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    toolsMenu->setAttribute(Qt::WA_TranslucentBackground);
    toolsMenu->setStyleSheet(buildMenuStyleSheet(theme));

    const QVector<Tool> allTools = {
        Tool::Pen, Tool::Highlighter, Tool::Line, Tool::Arrow, Tool::Rectangle, Tool::Ellipse, Tool::Eraser
    };
    QAction *selectedToolAction = nullptr;
    QVector<QPair<QAction *, Tool>> toolActions;
    for (Tool t : allTools) {
        const QString label = (t == state.activeTool)
                                  ? QStringLiteral("%1  ✓").arg(toolDisplayName(t))
                                  : toolDisplayName(t);
        QAction *act = toolsMenu->addAction(createGlyphIcon(glyphForTool(t), theme.textPrimary, 16, dpr), label);
        toolActions.push_back({act, t});
    }

    QAction *customColorAction = menu.addAction(
        createGlyphIcon(ActionGlyph::Palette, theme.textPrimary, 16, dpr),
        QStringLiteral("Custom Color…"));

    menu.addSeparator();

    // 4. Canvas Actions
    QAction *undoAction = menu.addAction(
        createGlyphIcon(ActionGlyph::Undo, theme.textPrimary, 16, dpr),
        QStringLiteral("Undo\tCtrl+Z"));
    undoAction->setEnabled(state.canUndo);

    QAction *redoAction = menu.addAction(
        createGlyphIcon(ActionGlyph::Redo, theme.textPrimary, 16, dpr),
        QStringLiteral("Redo\tCtrl+Y"));
    redoAction->setEnabled(state.canRedo);

    QAction *clearAction = menu.addAction(
        createGlyphIcon(ActionGlyph::Clear, theme.textPrimary, 16, dpr),
        QStringLiteral("Clear Canvas\tCtrl+C"));
    clearAction->setEnabled(state.hasInk);

    menu.addSeparator();

    // 5. Preferences & Workspace Toggles
    QAction *dockAction = menu.addAction(
        createGlyphIcon(state.dockVisible ? ActionGlyph::HideDock : ActionGlyph::ShowDock, theme.textPrimary, 16, dpr),
        state.dockVisible ? QStringLiteral("Hide Floating Toolbar\tTab") : QStringLiteral("Show Floating Toolbar\tTab"));

    QAction *cursorAction = menu.addAction(
        createGlyphIcon(ActionGlyph::CursorToggle, theme.textPrimary, 16, dpr),
        state.customCursorEnabled ? QStringLiteral("Hide Custom Cursor") : QStringLiteral("Show Custom Cursor"));

    QAction *themeAction = menu.addAction(
        createGlyphIcon(state.themeMode == ThemeMode::Dark ? ActionGlyph::ThemeSun : ActionGlyph::ThemeMoon,
                        theme.textPrimary, 16, dpr),
        state.themeMode == ThemeMode::Dark ? QStringLiteral("Switch to Light Glass\tT")
                                           : QStringLiteral("Switch to Dark Glass\tT"));

    QAction *helpAction = menu.addAction(
        createGlyphIcon(ActionGlyph::Help, theme.textPrimary, 16, dpr),
        QStringLiteral("Keyboard Shortcuts\t?"));

    menu.addSeparator();

    QAction *exitAction = menu.addAction(
        createGlyphIcon(ActionGlyph::Close, theme.danger, 16, dpr),
        QStringLiteral("Exit Umbra\tEsc"));

    QAction *chosen = menu.exec(globalPos);
    if (!chosen) {
        return;
    }

    for (const auto &pair : toolActions) {
        if (pair.first == chosen) {
            selectedToolAction = chosen;
            if (callbacks.onToolSelected) {
                callbacks.onToolSelected(pair.second);
            }
            break;
        }
    }
    if (selectedToolAction) {
        return;
    }

    if (chosen == customColorAction && callbacks.onCustomColor) {
        callbacks.onCustomColor();
    } else if (chosen == undoAction && callbacks.onUndo) {
        callbacks.onUndo();
    } else if (chosen == redoAction && callbacks.onRedo) {
        callbacks.onRedo();
    } else if (chosen == clearAction && callbacks.onClear) {
        callbacks.onClear();
    } else if (chosen == dockAction && callbacks.onToggleDock) {
        callbacks.onToggleDock();
    } else if (chosen == cursorAction && callbacks.onToggleCursor) {
        callbacks.onToggleCursor();
    } else if (chosen == themeAction && callbacks.onToggleTheme) {
        callbacks.onToggleTheme();
    } else if (chosen == helpAction && callbacks.onShowShortcuts) {
        callbacks.onShowShortcuts();
    } else if (chosen == exitAction && callbacks.onExit) {
        callbacks.onExit();
    }
}

} // namespace umbra
