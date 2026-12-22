#!/bin/sh
set -e
cd "$(dirname "$0")"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build build -j"$(nproc)"
./build/flight_test
echo "Launching PERIGEE Phase 0 (F1 help, Esc quit)"
./build/perigee "$@"
