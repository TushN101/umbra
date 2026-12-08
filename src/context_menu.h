#pragma once

#include "theme.h"

#include <QColor>
#include <QMenu>
#include <QPoint>
#include <functional>

namespace umbra {

struct ContextMenuState {
    Tool activeTool = Tool::Pen;
    QColor brushColor = Qt::white;
    int minSize = 1;
    int maxSize = 24;
    int currentSize = 5;
    bool canUndo = false;
    bool canRedo = false;
    bool hasInk = false;
    bool customCursorEnabled = true;
    bool dockVisible = true;
    ThemeMode themeMode = ThemeMode::Dark;
};

struct ContextMenuCallbacks {
    std::function<void(int)> onSizeChanged;
    std::function<void(Tool)> onToolSelected;
    std::function<void(const QColor &)> onSwatchSelected;
    std::function<void()> onCustomColor;
    std::function<void()> onUndo;
    std::function<void()> onRedo;
    std::function<void()> onClear;
    std::function<void()> onToggleCursor;
    std::function<void()> onToggleDock;
    std::function<void()> onToggleTheme;
    std::function<void()> onShowShortcuts;
    std::function<void()> onExit;
};

void showGlassContextMenu(QWidget *parent, const QPoint &globalPos,
                          const ContextMenuState &state,
                          const ContextMenuCallbacks &callbacks);

} // namespace umbra
