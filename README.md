# Umbra

<img width="800" height="600" alt="media" src="https://github.com/user-attachments/assets/7ac63b4a-8c2b-4385-9fba-9884e7ec6fa9" />


Umbra is a lightweight, fast C++/Qt utility for annotating directly over any window. Designed for presentations, live demos, code walkthroughs, screenshots, and quick visual notes, Umbra runs standalone out of the box on **Linux (X11 & Wayland — Ubuntu, Fedora, and more)** and **Windows** with no Qt installation required.

---

## Highlights

- **Apple-Inspired Frosted Glass UI** — Draggable, collapsible floating toolbar dock, frosted HSV + opacity color popover, smooth HUD feedback toasts, adaptive Dark / Light glass themes, and a whisper-quiet active badge that dims while you draw.
- **Silky-Smooth HiDPI Rendering** — Quadratic Bézier freehand ink smoothing, full fractional HiDPI scaling, dirty-region partial repaints, and uniform-opacity highlighter compositing (no blotchy overlaps).
- **Rich Annotation Toolkit** — Pen, Highlighter, Line, Arrow, Rounded Rectangle, Ellipse, and true-to-size Ring Eraser — hold **Shift** for straight lines, 15° angle snapping, or perfect squares/circles.
- **Full History & Persistence** — 30-step Undo & Redo (`Ctrl+Z` / `Ctrl+Y`), undoable Clear Canvas (`Ctrl+C`), and persistent tool sizes, colors, cursor preferences, and theme via `QSettings`.
- **Standalone Cross-Platform Packages** — Lean, stripped standalone builds (~15–24 MB) automated via GitHub Actions and verified in fresh Ubuntu 24.04 and Fedora 41 containers without Qt installed.

---

## Installation (No Qt Required)

Download the latest standalone package from the **Releases** page:

### Linux (Ubuntu, Fedora, and major x86_64 distros)

Two standalone formats are provided (built against GLIBC 2.35 for broad compatibility across Ubuntu 22.04/24.04+, Fedora 38–42+, Debian 12+, and derivatives, bundling both **X11/XCB** and native **Wayland** support):

1. **Single-File AppImage** (`Umbra-vX.Y.Z-linux-x86_64.AppImage`):
   ```bash
   chmod +x Umbra-vX.Y.Z-linux-x86_64.AppImage
   ./Umbra-vX.Y.Z-linux-x86_64.AppImage
   ```
2. **Portable Archive** (`Umbra-vX.Y.Z-linux-x86_64.tar.xz` — no FUSE needed):
   ```bash
   tar -xf Umbra-vX.Y.Z-linux-x86_64.tar.xz
   ./Umbra/Umbra
   ```

Bind a desktop keyboard shortcut (e.g. `Super + Shift + A`) directly to the AppImage or `/path/to/Umbra/Umbra` for instant annotation anywhere.

### Windows (Windows 10 / 11 x64)

1. Download and extract `Umbra-vX.Y.Z-windows-x64.zip`.
2. Run `Umbra.exe` directly — all Qt and MSVC runtime DLLs are bundled.

---

## Controls & Shortcuts

| Action | Shortcut / Input |
| :--- | :--- |
| **Draw / Annotate** | Left Click + Drag |
| **Quick Context Menu** | Right Click anywhere |
| **Toggle Pen ↔ Eraser** | Middle Click or `E` |
| **Pen / Highlighter** | `1` (`P`) / `2` (`H`) |
| **Line / Arrow / Rectangle / Ellipse** | `3` (`L`) / `4` (`A`) / `5` (`R`) / `6` (`O`) |
| **Straight Line / 15° Snap / Square / Circle** | Hold `Shift` while drawing |
| **Resize Active Tool** | Mouse Scroll Wheel or `[` / `]` |
| **Undo / Redo** | `Ctrl + Z` / `Ctrl + Y` (or `Ctrl + Shift + Z`) |
| **Clear Canvas (Undoable)** | `Ctrl + C` |
| **Show / Hide Floating Toolbar** | `Tab` |
| **Switch Dark / Light Glass Theme** | `T` |
| **Keyboard Shortcuts Overlay** | `?` or `F1` |
| **Exit Umbra** | `Esc` |

---

## Building from Source

Requires CMake 3.16+, a C++17 compiler, and Qt 6 (or Qt 5) Widgets:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/Umbra
```

### Packaging Architecture

- **Windows (`.github/workflows/build.yml` + `packaging/package_windows.ps1`)**: Compiles with MSVC + LTO (`/O2 /OPT:REF /OPT:ICF`), deploys strictly required Qt6 Widgets binaries via `windeployqt --no-translations --no-opengl-sw --no-compiler-runtime`, bundles only the 3 small MSVC CRT DLLs (`~700 KB` vs `~25 MB` redistributable), prunes unused plugins, and runs a standalone smoke test.
- **Linux (`.github/workflows/build.yml` + `packaging/package_linux.sh`)**: Builds on Ubuntu 22.04 (GLIBC 2.35) with LTO and symbol stripping, bundles Qt6 Widgets + XCB + native Wayland plugins via `linuxdeploy` + `linuxdeploy-plugin-qt`, prunes unused translations/QML/plugins while keeping system GPU/display drivers unbundled, outputs both `.AppImage` and `.tar.xz`, and smoke-tests both inside clean **Ubuntu 24.04** and **Fedora 41** containers.

---

## License

MIT License — see [LICENSE](LICENSE).
