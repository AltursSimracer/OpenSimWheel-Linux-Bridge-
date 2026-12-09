#!/usr/bin/env bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"

find_pfx() {
    local appid="$1"
    local bases=(
        "$HOME/.local/share/Steam"
        "$HOME/.steam/root"
        "$HOME/.steam/steam"
        "$HOME/.var/app/com.valvesoftware.Steam/.local/share/Steam"
    )
    for vdf in "$HOME/.local/share/Steam/steamapps/libraryfolders.vdf" "$HOME/.steam/steam/steamapps/libraryfolders.vdf"; do
        if [ -f "$vdf" ]; then
            while IFS= read -r path; do
                bases+=("$path")
            done < <(grep -oE '"path"[[:space:]]+"[^"]+"' "$vdf" | cut -d'"' -f4)
        fi
    done
    for base in "${bases[@]}" /run/media/*/*/SteamLibrary /run/media/*/* /mnt/*/*/SteamLibrary /mnt/*/*; do
        if [ -d "$base/steamapps/compatdata/$appid/pfx" ]; then
            echo "$base/steamapps/compatdata/$appid"
            return 0
        fi
    done
    return 1
}

install_python_embed() {
    local shm_dir="$1"
    mkdir -p "$shm_dir"
    if [ ! -f "$shm_dir/python.exe" ]; then
        EXISTING_PY=$(find "$HOME/.local/share/Steam" /run/media /mnt -maxdepth 7 -path "*/drive_c/osw_shm/python.exe" 2>/dev/null | head -n 1)
        if [ -n "$EXISTING_PY" ]; then
            echo "[INFO] Copio Python embeddable gia presente da $(dirname "$EXISTING_PY")..."
            cp -rn "$(dirname "$EXISTING_PY")"/*.exe "$(dirname "$EXISTING_PY")"/*.dll "$(dirname "$EXISTING_PY")"/*.zip "$(dirname "$EXISTING_PY")"/._pth "$shm_dir/" 2>/dev/null || true
        else
            echo "[INFO] Scaricamento Python 3.11 embeddable ufficiale per Windows..."
            curl -fL "https://www.python.org/ftp/python/3.11.9/python-3.11.9-embed-amd64.zip" -o /tmp/py_embed.zip
            unzip -qo /tmp/py_embed.zip -d "$shm_dir"
            rm -f /tmp/py_embed.zip
        fi
    fi
}

write_launcher() {
    local shm_dir="$1"
    local start_sh="$2"
    local sender_py="$3"
    cat << 'SHMEOF' > "$shm_dir/$start_sh"
#!/usr/bin/env bash
SELF_DIR="$(cd "$(dirname "$0")" && pwd)"
PFX_ROOT="$(cd "$SELF_DIR/../.." && pwd)"
APPID="$(basename "$(dirname "$PFX_ROOT")")"
export WINEPREFIX="$PFX_ROOT"
export WINEFSYNC=1
export WINEESYNC=1

WINE_BIN=""
# Attende fino a 60s se l Hub e stato aperto prima di Le Mans Ultimate
for _ in $(seq 1 60); do
for pid in $(pgrep -f "wineserver"); do
    if grep -qzE "$APPID|LMU" "/proc/$pid/environ" 2>/dev/null || readlink -f "/proc/$pid/exe" 2>/dev/null | grep -qi "LMU"; then
        CAND="$(dirname "$(readlink -f "/proc/$pid/exe")")/wine"
        if [ -x "$CAND" ]; then
            WINE_BIN="$CAND"
            break
        fi
    fi
done

# 2. Fallback: primo wineserver attivo se unico
if [ -z "$WINE_BIN" ]; then
    WS_PID=$(pgrep -f "wineserver" | head -n 1)
    if [ -n "$WS_PID" ] && [ -e "/proc/$WS_PID/exe" ]; then
        CAND="$(dirname "$(readlink -f "/proc/$WS_PID/exe")")/wine"
        [ -x "$CAND" ] && WINE_BIN="$CAND"
    fi
fi

    [ -x "$WINE_BIN" ] && break
    sleep 1
done

if [ -x "$WINE_BIN" ]; then
    exec "$WINE_BIN" "C:\osw_shm\python.exe" "C:\osw_shm\SENDER_FILE"
fi
SHMEOF
    sed -i "s/SENDER_FILE/$sender_py/g" "$shm_dir/$start_sh"
    chmod +x "$shm_dir/$start_sh"
}

APPID="2399420"
PFX_DIR=$(find_pfx "$APPID") || { echo "[ERRORE] Prefisso Steam per Le Mans Ultimate ($APPID) non trovato."; exit 1; }
SHM_DIR="$PFX_DIR/pfx/drive_c/osw_shm"

install_python_embed "$SHM_DIR"
cp -f "$SCRIPT_DIR/proton_shm/lmu_shm_sender.py" "$SHM_DIR/lmu_shm_sender.py"
write_launcher "$SHM_DIR" "start_lmu_shm.sh" "lmu_shm_sender.py"

echo "[OK] Le Mans Ultimate (LMU) ($APPID): configurato con successo in $SHM_DIR!"
ls -la "$SHM_DIR"
