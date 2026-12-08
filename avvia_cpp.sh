#!/usr/bin/env bash
cd "$(dirname "$0")"

export MESA_LOG_LEVEL=error
export RADV_DEBUG=noverbose
export GTK_THEME=${GTK_THEME:-Adwaita:dark}

# Sblocco automatico Kernel Shared Memory & ptrace_scope=0 per LMU/rF2/Proton
if [ -f /proc/sys/kernel/yama/ptrace_scope ]; then
    CUR_PTRACE=$(cat /proc/sys/kernel/yama/ptrace_scope 2>/dev/null || echo "0")
    if [ "$CUR_PTRACE" != "0" ] || [ ! -f /etc/sysctl.d/99-opensimwheel-shm.conf ]; then
        echo "[OSW] Attivazione accesso Kernel Shared Memory (ptrace_scope=0, shmmax)..."
        TMP_SHM=$(mktemp)
        printf "# OpenSimWheel Hub - Shared Memory & IPC Telemetry\nkernel.shmmax = 2147483648\nkernel.shmall = 524288\nkernel.yama.ptrace_scope = 0\n" > "$TMP_SHM"
        if [ -t 0 ] && command -v sudo >/dev/null 2>&1; then
            sudo install -m 644 "$TMP_SHM" /etc/sysctl.d/99-opensimwheel-shm.conf && sudo sysctl --system >/dev/null || true
        elif command -v pkexec >/dev/null 2>&1; then
            pkexec bash -c "install -m 644 '$TMP_SHM' /etc/sysctl.d/99-opensimwheel-shm.conf && sysctl --system >/dev/null" || true
        fi
        rm -f "$TMP_SHM"
    fi
fi

if [ ! -f "./cpp/build/Makefile" ]; then
    cmake -S cpp -B cpp/build -DCMAKE_BUILD_TYPE=Release
fi
cmake --build cpp/build -j$(nproc)
cp -f config.ini osw_bridge.ini cpp/build/
mkdir -p cpp/build/web && cp -rf web/* cpp/build/web/

exec ./cpp/build/opensimwheel_hub "$@"
