#!/usr/bin/env bash
cd "$(dirname "$0")"

export MESA_LOG_LEVEL=error
export RADV_DEBUG=noverbose

if [ ! -x "./cpp/build/opensimwheel_hub" ]; then
    cmake -S cpp -B cpp/build -DCMAKE_BUILD_TYPE=Release
    cmake --build cpp/build -j$(nproc)
fi

exec ./cpp/build/opensimwheel_hub "$@"
