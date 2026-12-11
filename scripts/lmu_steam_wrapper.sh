#!/usr/bin/env bash
PFX_LMU=""
for cand in \
    "$HOME/.local/share/Steam/steamapps/compatdata/2399420/pfx" \
    "$HOME/.steam/root/steamapps/compatdata/2399420/pfx" \
    /run/media/*/*/SteamLibrary/steamapps/compatdata/2399420/pfx \
    /run/media/*/*/steamapps/compatdata/2399420/pfx \
    /mnt/*/SteamLibrary/steamapps/compatdata/2399420/pfx \
    /mnt/*/steamapps/compatdata/2399420/pfx; do
    if [ -d "$cand" ]; then
        PFX_LMU="$cand"
        break
    fi
done

GE_WINE=$(find "$HOME/.local/share/Steam/compatibilitytools.d" "$HOME/.steam/root/compatibilitytools.d" -maxdepth 4 -path "*/files/bin/wine" 2>/dev/null | sort -r | head -n 1)

if [ -n "$PFX_LMU" ] && [ -x "$GE_WINE" ] && [ -f "$PFX_LMU/drive_c/osw_shm/lmu_shm_sender.py" ]; then
    WINEPREFIX="$PFX_LMU" WINEFSYNC=1 WINEESYNC=1 "$GE_WINE" "C:\osw_shm\python.exe" "C:\osw_shm\lmu_shm_sender.py" >/dev/null 2>&1 &
fi

exec "$@"
