#!/usr/bin/env bash
# Auto-installer dipendenze di compilazione (CMake, C++, OpenGL/Mesa, GLFW, Zenity)

NEED_DEPS=0
command -v cmake >/dev/null 2>&1 || NEED_DEPS=1
command -v g++ >/dev/null 2>&1 || NEED_DEPS=1
[ ! -f /usr/include/GL/gl.h ] && [ ! -f /usr/local/include/GL/gl.h ] && NEED_DEPS=1
[ ! -f /usr/include/GLFW/glfw3.h ] && [ ! -f /usr/local/include/GLFW/glfw3.h ] && NEED_DEPS=1

[ "$NEED_DEPS" -eq 0 ] && exit 0

echo "[INFO] Installazione dipendenze di compilazione (CMake, C++, OpenGL, GLFW)..."
CMD=""
if command -v dnf >/dev/null 2>&1; then
    CMD="dnf install -y cmake gcc-c++ mesa-libGL-devel mesa-libGLU-devel libglvnd-devel glfw-devel zenity"
elif command -v apt-get >/dev/null 2>&1; then
    CMD="apt-get update && apt-get install -y cmake g++ libgl1-mesa-dev libglu1-mesa-dev libglvnd-dev libglfw3-dev zenity"
elif command -v pacman >/dev/null 2>&1; then
    CMD="pacman -S --noconfirm --needed cmake gcc mesa libglvnd glu glfw zenity"
elif command -v zypper >/dev/null 2>&1; then
    CMD="zypper install -y cmake gcc-c++ Mesa-libGL-devel glu-devel glfw-devel zenity"
else
    echo "[WARN] Package manager non riconosciuto. Assicurati di avere cmake, g++, OpenGL e GLFW installati."
    exit 0
fi

if [ -n "$DISPLAY$WAYLAND_DISPLAY" ] && command -v pkexec >/dev/null 2>&1; then
    pkexec bash -c "$CMD" || sudo bash -c "$CMD" || true
else
    sudo bash -c "$CMD" || true
fi

# Installa anche le regole udev USB HID / Arduino se mancanti
UDEV_SRC="$(dirname "$0")/99-opensimwheel.rules"
if [ -f "$UDEV_SRC" ] && [ ! -f /etc/udev/rules.d/99-opensimwheel.rules ]; then
    echo "[INFO] Installazione regole udev per volanti USB HID (PXN, Thrustmaster, Arduino)..."
    UDEV_CMD="install -m 644 '$UDEV_SRC' /etc/udev/rules.d/99-opensimwheel.rules && udevadm control --reload-rules && udevadm trigger"
    if [ -n "$DISPLAY$WAYLAND_DISPLAY" ] && command -v pkexec >/dev/null 2>&1; then
        pkexec bash -c "$UDEV_CMD" || sudo bash -c "$UDEV_CMD" || true
    else
        sudo bash -c "$UDEV_CMD" || true
    fi
fi
