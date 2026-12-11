#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

if ! command -v pkg-config >/dev/null 2>&1; then
  echo "ERROR: pkg-config is missing. Open the MSYS2 UCRT64 terminal and install the UCRT64 build tools." >&2
  exit 1
fi

if ! pkg-config --exists sdl3 sdl3-image; then
  echo "ERROR: SDL3 / SDL3_image development packages are missing." >&2
  echo "Run: pacman -S --needed mingw-w64-ucrt-x86_64-sdl3 mingw-w64-ucrt-x86_64-sdl3-image mingw-w64-ucrt-x86_64-pkgconf" >&2
  exit 1
fi

SDL3_VERSION="$(pkg-config --modversion sdl3)"
if [[ "$SDL3_VERSION" != "3.4.18" ]]; then
  echo "NOTE: pkg-config currently selects SDL3 ${SDL3_VERSION}, not exactly 3.4.18." >&2
  echo "For an exact 3.4.18 build, point PKG_CONFIG_PATH at the official SDL3 3.4.18 SDK's pkgconfig directory." >&2
fi

gcc -std=c11 -O2 -Wall -Wextra main.c -o SpaceMission.exe $(pkg-config --cflags --libs sdl3 sdl3-image) -lm

echo "Build complete: SpaceMission.exe"
echo "Launch with: ./SpaceMission.exe"
