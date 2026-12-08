#!/usr/bin/env bash
set -euo pipefail

APPDIR="${1:?Usage: package_linux.sh <AppDir> <OutputDir> [Version]}"
OUTDIR="${2:?Usage: package_linux.sh <AppDir> <OutputDir> [Version]}"
VERSION="${3:-1.0.0}"

mkdir -p "$OUTDIR"

# Locate qmake6 / qmake from installed Qt6
QMAKE_BIN="${QMAKE:-}"
if [[ -z "$QMAKE_BIN" ]]; then
    if [[ -n "${Qt6_DIR:-}" && -x "${Qt6_DIR}/../../../bin/qmake6" ]]; then
        QMAKE_BIN="$(realpath "${Qt6_DIR}/../../../bin/qmake6")"
    elif [[ -n "${Qt6_DIR:-}" && -x "${Qt6_DIR}/../../../bin/qmake" ]]; then
        QMAKE_BIN="$(realpath "${Qt6_DIR}/../../../bin/qmake")"
    elif command -v qmake6 >/dev/null 2>&1; then
        QMAKE_BIN="$(command -v qmake6)"
    elif command -v qmake >/dev/null 2>&1; then
        QMAKE_BIN="$(command -v qmake)"
    else
        echo "ERROR: Could not locate qmake/qmake6." >&2
        exit 1
    fi
fi

echo "Using QMAKE: $QMAKE_BIN"

TOOLS_DIR="$(mktemp -d)"
trap 'rm -rf "$TOOLS_DIR"' EXIT

echo "Downloading linuxdeploy and linuxdeploy-plugin-qt..."
curl -fsSL -o "$TOOLS_DIR/linuxdeploy-x86_64.AppImage" \
    "https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage"
curl -fsSL -o "$TOOLS_DIR/linuxdeploy-plugin-qt-x86_64.AppImage" \
    "https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage"
curl -fsSL -o "$TOOLS_DIR/appimagetool-x86_64.AppImage" \
    "https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage"

chmod +x \
    "$TOOLS_DIR/linuxdeploy-x86_64.AppImage" \
    "$TOOLS_DIR/linuxdeploy-plugin-qt-x86_64.AppImage" \
    "$TOOLS_DIR/appimagetool-x86_64.AppImage"

export APPIMAGE_EXTRACT_AND_RUN=1
export QMAKE="$QMAKE_BIN"

QT_PLUGINS_DIR="$("$QMAKE_BIN" -query QT_INSTALL_PLUGINS)"

# Dynamically include available X11 (xcb) and native Wayland platform plugins
PLATFORM_LIST=()
for plug in libqxcb.so libqwayland-generic.so libqwayland-egl.so libqwayland.so; do
    if [[ -f "$QT_PLUGINS_DIR/platforms/$plug" ]]; then
        PLATFORM_LIST+=("$plug")
    fi
done
if [[ ${#PLATFORM_LIST[@]} -gt 0 ]]; then
    EXTRA_PLATFORM_PLUGINS="$(IFS=';'; echo "${PLATFORM_LIST[*]}")"
    export EXTRA_PLATFORM_PLUGINS
    echo "Bundling platform plugins: $EXTRA_PLATFORM_PLUGINS"
fi

QT_SUBPLUGIN_LIST=()
for dir in wayland-shell-integration wayland-decoration-client wayland-graphics-integration-client xcbglintegrations; do
    if [[ -d "$QT_PLUGINS_DIR/$dir" ]]; then
        QT_SUBPLUGIN_LIST+=("$dir")
    fi
done
if [[ ${#QT_SUBPLUGIN_LIST[@]} -gt 0 ]]; then
    EXTRA_QT_PLUGINS="$(IFS=';'; echo "${QT_SUBPLUGIN_LIST[*]}")"
    export EXTRA_QT_PLUGINS
    echo "Bundling Qt plugin groups: $EXTRA_QT_PLUGINS"
fi

# Deploy binary, desktop entry, icon, and Qt libraries into AppDir (without creating AppImage yet so we can prune first)
PATH="$TOOLS_DIR:$PATH" "$TOOLS_DIR/linuxdeploy-x86_64.AppImage" \
    --appdir "$APPDIR" \
    --executable "$APPDIR/usr/bin/Umbra" \
    --desktop-file "$APPDIR/usr/share/applications/umbra.desktop" \
    --icon-file "$APPDIR/usr/share/icons/hicolor/256x256/apps/umbra.png" \
    --plugin qt

# Also copy Qt's lightweight offscreen platform plugin (~180 KB) so headless CI smoke tests work across distros
if [[ -f "$QT_PLUGINS_DIR/platforms/libqoffscreen.so" ]]; then
    cp -f "$QT_PLUGINS_DIR/platforms/libqoffscreen.so" "$APPDIR/usr/plugins/platforms/"
fi

# Aggressive, safe size pruning: remove unused modules, translations, and unneeded plugin categories
echo "Pruning unused Qt plugins, translations, and libraries..."
rm -rf \
    "$APPDIR/usr/translations" \
    "$APPDIR/usr/qml" \
    "$APPDIR/usr/plugins/imageformats" \
    "$APPDIR/usr/plugins/iconengines" \
    "$APPDIR/usr/plugins/tls" \
    "$APPDIR/usr/plugins/networkinformation" \
    "$APPDIR/usr/plugins/sqldrivers" \
    "$APPDIR/usr/plugins/printsupport" \
    "$APPDIR/usr/plugins/platformthemes" \
    "$APPDIR/usr/plugins/generic" \
    "$APPDIR/usr/plugins/egldeviceintegrations"

# Remove unneeded Qt shared libs if indirectly pulled by plugins we pruned
find "$APPDIR/usr/lib" -maxdepth 1 -type f \( \
    -name "libQt6Svg*.so*" -o \
    -name "libQt6Network*.so*" -o \
    -name "libQt6Qml*.so*" -o \
    -name "libQt6Quick*.so*" -o \
    -name "libQt6Pdf*.so*" -o \
    -name "libQt6Sql*.so*" -o \
    -name "libQt6VirtualKeyboard*.so*" \
\) -delete || true

# Never bundle core GPU/system libraries that must match the host distro (Ubuntu/Fedora)
find "$APPDIR/usr/lib" -maxdepth 1 \( \
    -name "libstdc++.so*" -o \
    -name "libgcc_s.so*" -o \
    -name "libGL.so*" -o \
    -name "libGLX.so*" -o \
    -name "libGLdispatch.so*" -o \
    -name "libEGL.so*" -o \
    -name "libdrm.so*" -o \
    -name "libgbm.so*" -o \
    -name "libwayland-client.so*" -o \
    -name "libwayland-server.so*" -o \
    -name "libwayland-egl.so*" -o \
    -name "libwayland-cursor.so*" -o \
    -name "libX11.so*" -o \
    -name "libX11-xcb.so*" -o \
    -name "libxcb.so*" -o \
    -name "libfontconfig.so*" -o \
    -name "libfreetype.so*" \
\) -delete || true

# Strip debug symbols from executable and bundled shared libraries
echo "Stripping debug symbols..."
find "$APPDIR/usr" -type f \( -name "*.so*" -o -path "*/bin/Umbra" \) -exec strip --strip-unneeded {} + 2>/dev/null || true

# Ensure clean qt.conf next to binary so bundled Qt plugins are always found regardless of host Qt
cat > "$APPDIR/usr/bin/qt.conf" <<'EOF'
[Paths]
Prefix = ..
Plugins = plugins
Libraries = lib
EOF

# Write clean AppRun launcher (remove linuxdeploy's symlink first so we don't overwrite usr/bin/Umbra!)
rm -f "$APPDIR/AppRun"
cat > "$APPDIR/AppRun" <<'EOF'
#!/usr/bin/env bash
set -e
HERE="$(dirname "$(readlink -f "${0}")")"
export LD_LIBRARY_PATH="${HERE}/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="${HERE}/usr/plugins"
export XDG_DATA_DIRS="${HERE}/usr/share:${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
# Prefer native Wayland when running on Wayland, fall back gracefully to XCB
if [[ -z "${QT_QPA_PLATFORM:-}" ]]; then
    export QT_QPA_PLATFORM="wayland;xcb"
fi
exec "${HERE}/usr/bin/Umbra" "$@"
EOF
chmod +x "$APPDIR/AppRun"

# 1. Build universal single-file AppImage (modern static FUSE3 runtime + fast, compact zstd compression)
APPIMAGE_PATH="$OUTDIR/Umbra-v${VERSION}-linux-x86_64.AppImage"
echo "Building AppImage: $APPIMAGE_PATH"
ARCH=x86_64 "$TOOLS_DIR/appimagetool-x86_64.AppImage" --comp zstd "$APPDIR" "$APPIMAGE_PATH"
chmod +x "$APPIMAGE_PATH"

# 2. Build portable FUSE-less .tar.xz bundle (ideal for keyboard shortcuts / minimal setups)
PORTABLE_DIR="$OUTDIR/Umbra"
rm -rf "$PORTABLE_DIR"
mkdir -p "$PORTABLE_DIR"
cp -a "$APPDIR/usr" "$PORTABLE_DIR/"
cp -a "$APPDIR/AppRun" "$PORTABLE_DIR/Umbra"
cp -f "LICENSE" "$PORTABLE_DIR/LICENSE"

TARBALL_PATH="$OUTDIR/Umbra-v${VERSION}-linux-x86_64.tar.xz"
echo "Building portable tarball: $TARBALL_PATH"
tar -C "$OUTDIR" -cJf "$TARBALL_PATH" "Umbra"
rm -rf "$PORTABLE_DIR"

echo "Linux packaging complete:"
ls -lh "$APPIMAGE_PATH" "$TARBALL_PATH"
du -sh "$APPDIR"
