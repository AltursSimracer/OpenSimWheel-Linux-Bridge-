#!/bin/bash
SRC="$(cd "$(dirname "$0")" && pwd)"
DST="$HOME/.local/share/OpenSimWheel"
mkdir -p "$DST/cpp/build/web"
rsync -av --exclude='config.ini' --exclude='.git' --exclude='logs/' --exclude='*.bak' --exclude='cpp/build/' --exclude='*.zip' --exclude='*.tar.gz' "$SRC/" "$DST/"
rsync -av "$SRC/web/" "$DST/cpp/build/web/"
[ -f "$SRC/cpp/build/opensimwheel_hub" ] && cp -f "$SRC/cpp/build/opensimwheel_hub" "$DST/cpp/build/"
[ -f "$SRC/cpp/build/test_osw" ] && cp -f "$SRC/cpp/build/test_osw" "$DST/cpp/build/"
echo "Sincronizzato (inclusi binari C++20 e web) da $SRC -> $DST"

