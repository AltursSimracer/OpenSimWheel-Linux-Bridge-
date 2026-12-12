#!/usr/bin/env bash
# Auto-installer dipendenze multi-distro (Fedora/Nobara, Ubuntu/Debian/Mint, Arch/Manjaro, openSUSE)

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TARGET_USER="${SUDO_USER:-$USER}"

run_root() {
    local CMD_STR="$1"
    if [ "$(id -u)" -eq 0 ]; then
        bash -c "$CMD_STR"
    elif [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ] && command -v pkexec >/dev/null 2>&1; then
        pkexec bash -c "$CMD_STR" || sudo bash -c "$CMD_STR" || true
    else
        sudo bash -c "$CMD_STR" || true
    fi
}

NEED_DEPS=0
command -v cmake >/dev/null 2>&1 || NEED_DEPS=1
command -v g++ >/dev/null 2>&1 || NEED_DEPS=1
command -v pkg-config >/dev/null 2>&1 || NEED_DEPS=1
command -v openssl >/dev/null 2>&1 || NEED_DEPS=1
[ ! -f /usr/include/GL/gl.h ] && [ ! -f /usr/local/include/GL/gl.h ] && NEED_DEPS=1
[ ! -f /usr/include/GLFW/glfw3.h ] && [ ! -f /usr/local/include/GLFW/glfw3.h ] && NEED_DEPS=1

if [ "$NEED_DEPS" -ne 0 ]; then
    echo "[INFO] Installazione dipendenze di compilazione (CMake, C++, OpenGL, GLFW, OpenSSL)..."
    CMD=""
    if command -v dnf >/dev/null 2>&1; then
        CMD="dnf install -y cmake gcc-c++ pkgconf-pkg-config openssl mesa-libGL-devel mesa-libGLU-devel libglvnd-devel glfw-devel"
    elif command -v apt-get >/dev/null 2>&1; then
        CMD="apt-get update && apt-get install -y cmake g++ pkg-config openssl libgl1-mesa-dev libglu1-mesa-dev libglvnd-dev libglfw3-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libwayland-dev libxkbcommon-dev"
    elif command -v pacman >/dev/null 2>&1; then
        CMD="pacman -S --noconfirm --needed cmake gcc pkgconf openssl mesa libglvnd glu glfw"
    elif command -v zypper >/dev/null 2>&1; then
        CMD="zypper install -y cmake gcc-c++ pkg-config openssl Mesa-libGL-devel glu-devel glfw-devel"
    else
        echo "[WARN] Package manager non riconosciuto. Assicurati di avere cmake, g++, pkg-config, openssl, OpenGL e GLFW installati."
    fi
    [ -n "$CMD" ] && run_root "$CMD"
fi

# Installa regole udev USB HID / FFB / Arduino / ESP32 su qualsiasi distro
NEED_UDEV=0
for rfile in 99-opensimwheel.rules 98-pxn-vd10-pidff.rules; do
    if [ -f "$SCRIPT_DIR/$rfile" ] && [ ! -f "/etc/udev/rules.d/$rfile" ]; then
        NEED_UDEV=1
    fi
done

if [ "$NEED_UDEV" -ne 0 ]; then
    echo "[INFO] Installazione regole udev per volanti USB HID (PXN, Thrustmaster, Arduino/ESP32)..."
    UDEV_CMD=""
    for rfile in 99-opensimwheel.rules 98-pxn-vd10-pidff.rules; do
        if [ -f "$SCRIPT_DIR/$rfile" ]; then
            UDEV_CMD="${UDEV_CMD}install -m 644 '$SCRIPT_DIR/$rfile' '/etc/udev/rules.d/$rfile' && "
        fi
    done
    UDEV_CMD="${UDEV_CMD}udevadm control --reload-rules && udevadm trigger"
    run_root "$UDEV_CMD"
fi

# Aggiunge l'utente ai gruppi seriali (dialout / uucp) per Arduino ed ESP32
for grp in dialout uucp; do
    if getent group "$grp" >/dev/null 2>&1 && ! id -nG "$TARGET_USER" 2>/dev/null | grep -qw "$grp"; then
        echo "[INFO] Abilitazione permessi seriali ($grp) per $TARGET_USER..."
        run_root "usermod -aG $grp '$TARGET_USER'"
    fi
done
