#!/usr/bin/env bash
cd "$(dirname "$0")"

export MESA_LOG_LEVEL=error
export RADV_DEBUG=noverbose

if [ ! -d "./cpp/build" ]; then
    cmake -S cpp -B cpp/build -DCMAKE_BUILD_TYPE=Release
fi

cmake --build cpp/build -j$(nproc)
exec ./cpp/build/opensimwheel_hub "$@"
