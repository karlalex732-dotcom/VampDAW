#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
if [[ "$(uname -s)" != Darwin || "$(uname -m)" != arm64 ]]; then
  echo 'Build this target on an Apple Silicon Mac with Xcode Command Line Tools.' >&2
  exit 1
fi
xcrun --find clang++ >/dev/null
command -v cmake >/dev/null || { echo 'CMake 3.24 or newer is required.' >&2; exit 1; }
cmake -S . -B build/macos-arm64 -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 -DPLUTO_BUILD_TESTS=ON
cmake --build build/macos-arm64 --parallel 3
ctest --test-dir build/macos-arm64 --output-on-failure
bash packaging/macos/package.sh build/macos-arm64/Pluto.app
