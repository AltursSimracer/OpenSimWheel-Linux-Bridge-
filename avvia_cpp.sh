#!/usr/bin/env bash
cd "$(dirname "$0")"

export MESA_LOG_LEVEL=error
export RADV_DEBUG=noverbose
export GTK_THEME=${GTK_THEME:-Adwaita:dark}

if [ ! -f "./cpp/build/Makefile" ]; then
    cmake -S cpp -B cpp/build -DCMAKE_BUILD_TYPE=Release
fi
cmake --build cpp/build -j$(nproc)
cp -f config.ini osw_bridge.ini cpp/build/

exec ./cpp/build/opensimwheel_hub "$@"
