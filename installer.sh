#!/usr/bin/env bash
set -e
[ -x "$(dirname "$0")/scripts/install_deps.sh" ] && "$(dirname "$0")/scripts/install_deps.sh"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_PKG="$SCRIPT_DIR"

INSTALL_DIR="$HOME/.local/share/OpenSimWheel"
CONFIG_DIR="$HOME/.config/OpenSimWheel"
APP_DIR="$HOME/.local/share/applications"
DESKTOP_DIR="$(xdg-user-dir DESKTOP 2>/dev/null || echo "$HOME/Desktop")"
BACKUP_DIR="$INSTALL_DIR/backup_config_$(date +%Y%m%d_%H%M%S)"

mkdir -p "$INSTALL_DIR" "$CONFIG_DIR" "$APP_DIR"

# 1. Auto-backup dei file .ini esistenti prima dell'aggiornamento
if ls "$INSTALL_DIR"/*.ini >/dev/null 2>&1; then
    mkdir -p "$BACKUP_DIR"
    cp "$INSTALL_DIR"/*.ini "$BACKUP_DIR/"
    echo "[INFO] Backup configurazioni precedenti salvato in $BACKUP_DIR"
fi

# 2. Copia file core e configurazione centrale osw_bridge.ini
mkdir -p "$INSTALL_DIR/logs"
cp -r "$SCRIPT_DIR"/avvia_cpp.sh "$SCRIPT_DIR"/uninstaller.sh "$SCRIPT_DIR"/*.ini "$SCRIPT_DIR"/LICENSE.txt "$SCRIPT_DIR"/web "$SCRIPT_DIR"/scripts "$INSTALL_DIR/"
mkdir -p "$INSTALL_DIR/cpp"
cp -r "$SCRIPT_DIR"/cpp/CMakeLists.txt "$SCRIPT_DIR"/cpp/include "$SCRIPT_DIR"/cpp/src "$SCRIPT_DIR"/cpp/third_party "$SCRIPT_DIR"/cpp/tests "$INSTALL_DIR/cpp/"
mkdir -p "$INSTALL_DIR/cpp/build"
if [ -x "$SCRIPT_DIR/cpp/build/opensimwheel_hub" ]; then
    cp -f "$SCRIPT_DIR/cpp/build/opensimwheel_hub" "$INSTALL_DIR/cpp/build/opensimwheel_hub"
else
    echo "[INFO] Compilazione nativa C++20 in corso (OpenSimWheel Hub)..."
    cmake -S "$INSTALL_DIR/cpp" -B "$INSTALL_DIR/cpp/build" -DCMAKE_BUILD_TYPE=Release
    cmake --build "$INSTALL_DIR/cpp/build" -j$(nproc)
fi
cp -f "$SCRIPT_DIR/config.ini" "$SCRIPT_DIR/osw_bridge.ini" "$INSTALL_DIR/cpp/build/"
mkdir -p "$INSTALL_DIR/cpp/build/web" && cp -rf "$SCRIPT_DIR/web/"* "$INSTALL_DIR/cpp/build/web/" 
chmod +x "$INSTALL_DIR/avvia_cpp.sh"
[ -f "$INSTALL_DIR/uninstaller.sh" ] && chmod +x "$INSTALL_DIR/uninstaller.sh"
chmod +x "$INSTALL_DIR"/scripts/*.sh 2>/dev/null || true

if [ -f "$ROOT_PKG/osw_bridge.ini" ] && [ ! -f "$CONFIG_DIR/osw_bridge.ini" ]; then
    cp "$ROOT_PKG/osw_bridge.ini" "$CONFIG_DIR/osw_bridge.ini"
fi

# 3. Pulizia doppie icone precedenti + creazione unica voce menu e icona Desktop (v1.7.1)
find "$APP_DIR" -maxdepth 1 -iname "*opensimwheel*.desktop" -delete 2>/dev/null || true
find "$HOME/.local/share/applications" -maxdepth 1 -iname "*osw*bridge*.desktop" -delete 2>/dev/null || true
if [ -d "$DESKTOP_DIR" ]; then
    find "$DESKTOP_DIR" -maxdepth 1 -iname "*opensimwheel*.desktop" -delete 2>/dev/null || true
fi
[ -d "$HOME/.local/share/opensimwheel" ] && [ "$INSTALL_DIR" != "$HOME/.local/share/opensimwheel" ] && rm -rf "$HOME/.local/share/opensimwheel"
DESKTOP_FILE="$APP_DIR/opensimwheel-linux.desktop"
cat << EOD > "$DESKTOP_FILE"
[Desktop Entry]
Version=1.7.1
Type=Application
Name=OpenSimWheel Hub
Comment=Universal Telemetry Bridge for Sim-Racing Wheels, Wi-Fi Displays & Web LiveDash
Exec=$INSTALL_DIR/avvia_cpp.sh
Path=$INSTALL_DIR
Icon=$INSTALL_DIR/web/zenity_simracing.png
Terminal=false
Categories=Game;
StartupNotify=true
EOD

chmod +x "$DESKTOP_FILE"
if [ -d "$DESKTOP_DIR" ]; then
    cp "$DESKTOP_FILE" "$DESKTOP_DIR/OpenSimWheel_Linux.desktop"
    chmod +x "$DESKTOP_DIR/OpenSimWheel_Linux.desktop"
    gio set "$DESKTOP_DIR/OpenSimWheel_Linux.desktop" metadata::trusted true 2>/dev/null || true
fi

update-desktop-database "$APP_DIR" 2>/dev/null || true
command -v kbuildsycoca6 >/dev/null 2>&1 && kbuildsycoca6 --noincremental >/dev/null 2>&1 || true
command -v kbuildsycoca5 >/dev/null 2>&1 && kbuildsycoca5 --noincremental >/dev/null 2>&1 || true

echo "[OK] OpenSimWheel Linux v1.7.1 installato in $INSTALL_DIR"

# 4. Configurazione Simulatori Proton & Ottimizzazione Kernel (Zenity 5 lingue + Fallback)
LANG_CODE="${LANG:0:2}"

apply_kernel_shm() {
    local USE_GUI="$1"
    local TMP_CONF
    TMP_CONF=$(mktemp)
    cat << 'EOF' > "$TMP_CONF"
# OpenSimWheel Linux Bridge - Shared Memory & IPC Telemetry Optimization
kernel.shmmax = 2147483648
kernel.shmall = 524288
kernel.yama.ptrace_scope = 0
EOF
    if [ "$USE_GUI" = "1" ] && command -v pkexec >/dev/null 2>&1; then
        pkexec bash -c "install -m 644 '$TMP_CONF' /etc/sysctl.d/99-opensimwheel-shm.conf && sysctl --system >/dev/null" || true
    else
        sudo install -m 644 "$TMP_CONF" /etc/sysctl.d/99-opensimwheel-shm.conf && sudo sysctl --system >/dev/null || true
    fi
    rm -f "$TMP_CONF"
}

if [ -x "$INSTALL_DIR/cpp/build/opensimwheel_hub" ] && [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]; then
    "$INSTALL_DIR/cpp/build/opensimwheel_hub" --installer-ui "$LANG_CODE" "$INSTALL_DIR" || true
elif [ -x "$ROOT_PKG/cpp/build/opensimwheel_hub" ] && [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]; then
    "$ROOT_PKG/cpp/build/opensimwheel_hub" --installer-ui "$LANG_CODE" "$ROOT_PKG" || true
fi
