#!/usr/bin/env bash
command -v adb >/dev/null 2>&1 && adb get-state >/dev/null 2>&1 && adb forward tcp:20779 tcp:20779 >/dev/null 2>&1 && adb shell "pgrep -f TCP-LISTEN:20779 >/dev/null || nohup socat TCP-LISTEN:20779,fork,reuseaddr UDP:127.0.0.1:20779 </dev/null >/dev/null 2>&1 &" >/dev/null 2>&1 || true
cd "$(dirname "$0")"
[ -x "$(dirname "$0")/scripts/install_deps.sh" ] && "$(dirname "$0")/scripts/install_deps.sh"

export MESA_LOG_LEVEL=error
export RADV_DEBUG=noverbose
export GTK_THEME=${GTK_THEME:-Adwaita:dark}

# Anti-Bug: termina eventuali vecchi sender Proton o istanze appese sulle porte UDP/Web
pkill -9 -f "osw_shm.*_shm_sender\.py" 2>/dev/null || true
for pid in $(pgrep -x "opensimwheel_hub" 2>/dev/null); do
    [ "$pid" != "$$" ] && kill -9 "$pid" 2>/dev/null || true
done

SKIP_FLAG="$HOME/.config/OpenSimWheel/skip_kernel_prompt"
if [ ! -f "$SKIP_FLAG" ] && [ -f /proc/sys/kernel/yama/ptrace_scope ]; then
    CUR_PTRACE=$(cat /proc/sys/kernel/yama/ptrace_scope 2>/dev/null || echo "0")
    if [ "$CUR_PTRACE" != "0" ]; then
        CHOSEN="no"
        MSG="Vuoi ottimizzare i parametri del kernel Linux (ptrace_scope=0, shmmax) per abilitare la lettura della telemetria RAM con LMU e rFactor 2?\n\n(Opzionale — richiede password di amministratore. Se scegli No, non verrà più chiesto.)"
        if [ -t 0 ]; then
            read -r -p "Ottimizzare parametri kernel per Shared Memory (ptrace_scope=0)? [s/N]: " ANS
            [[ "$ANS" =~ ^[sSyY]$ ]] && CHOSEN="yes"
        fi

        if [ "$CHOSEN" = "yes" ]; then
            TMP_SHM=$(mktemp)
            printf "# OpenSimWheel Hub - Shared Memory & IPC Telemetry\nkernel.shmmax = 2147483648\nkernel.shmall = 524288\nkernel.yama.ptrace_scope = 0\n" > "$TMP_SHM"
            if [ -t 0 ] && command -v sudo >/dev/null 2>&1; then
                sudo install -m 644 "$TMP_SHM" /etc/sysctl.d/99-opensimwheel-shm.conf && sudo sysctl --system >/dev/null || true
            elif command -v pkexec >/dev/null 2>&1; then
                pkexec bash -c "install -m 644 '$TMP_SHM' /etc/sysctl.d/99-opensimwheel-shm.conf && sysctl --system >/dev/null" || true
            fi
            rm -f "$TMP_SHM"
        else
            mkdir -p "$HOME/.config/OpenSimWheel"
            touch "$SKIP_FLAG"
        fi
    fi
fi

if [ ! -f "./cpp/build/Makefile" ]; then
    cmake -S cpp -B cpp/build -DCMAKE_BUILD_TYPE=Release
fi
cmake --build cpp/build -j$(nproc)
cp -f config.ini osw_bridge.ini cpp/build/
mkdir -p cpp/build/web && cp -rf web/* cpp/build/web/

exec ./cpp/build/opensimwheel_hub "$@"
