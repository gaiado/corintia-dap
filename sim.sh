#!/usr/bin/env bash
# Compila y abre el simulador de NeoDial en Linux.
#   ./sim.sh                  abre con la biblioteca de demostración
#   ./sim.sh ~/Música         abre con tu propia carpeta de música
#   ./sim.sh --headless ...   pasa opciones extra al simulador
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
cd "$ROOT/NeoDial"

# NeoDial se compila oficialmente con clang; estas opciones lo hacen pasar con GCC en Linux.
if [ ! -f build/neo-sim/CMakeCache.txt ]; then
  cmake --preset neo-sim \
    -DCMAKE_C_FLAGS="-D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -Wno-error=sign-conversion -Wno-error=conversion -Wno-error=unused-variable" \
    -DCMAKE_C_STANDARD_LIBRARIES="-lm"
fi
cmake --build --preset neo-sim -- -j"$(nproc)" | grep -vE '^\[ *[0-9]+%\] Built target' || true

if [ $# -gt 0 ] && [ -d "$1" ]; then
  CARD="$1"; SYSTEM="$ROOT/sim/system"; shift
  mkdir -p "$SYSTEM"
else
  CARD="$ROOT/sim/card"; SYSTEM="$ROOT/sim/demo"
  mkdir -p "$CARD"
  [ -f "$SYSTEM/library.db" ] || python3 engine/tools/demo_library.py --output "$SYSTEM"
fi

exec build/neo-sim/engine/platform/sim/echo_sim --card "$CARD" --system-dir "$SYSTEM" "$@"
