#!/bin/bash
SRC="$(cd "$(dirname "$0")" && pwd)"
DST="$HOME/.local/share/OpenSimWheel"
mkdir -p "$DST"
rsync -av --exclude='config.ini' --exclude='.git' --exclude='logs/' --exclude='*.bak' --exclude='cpp/build/' --exclude='*.zip' --exclude='*.tar.gz' "$SRC/" "$DST/"
echo "Sincronizzato da $SRC -> $DST"
