#!/usr/bin/env bash
# Compila y abre el simulador en Linux.
#   ./sim.sh                  Corintia con la biblioteca de demostración
#   ./sim.sh ~/Música         Corintia con tu propia carpeta de música
#   ./sim.sh --headless ...   pasa opciones extra al simulador
#   ./sim.sh neodial ...      abre NeoDial sin cambios, como referencia
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"

if [ ! -f "$ROOT/NeoDial/engine/CMakeLists.txt" ]; then
  git -C "$ROOT" submodule update --init
fi

if [ "${1:-}" = "neodial" ]; then
  shift; SRC="$ROOT/NeoDial"; PRESET=neo-sim
else
  SRC="$ROOT"; PRESET=corintia-sim
fi
BUILD="$SRC/build/$PRESET"

# El motor se compila oficialmente con clang; estas opciones lo hacen pasar con GCC en Linux.
if [ ! -f "$BUILD/CMakeCache.txt" ]; then
  (cd "$SRC" && cmake --preset "$PRESET" \
    -DCMAKE_C_FLAGS="-D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -Wno-error=sign-conversion -Wno-error=conversion -Wno-error=unused-variable" \
    -DCMAKE_C_STANDARD_LIBRARIES="-lm")
fi
(cd "$SRC" && cmake --build --preset "$PRESET" -- -j"$(nproc)" | grep -vE '^\[ *[0-9]+%\] Built target' || true)

if [ $# -gt 0 ] && [ -d "$1" ]; then
  CARD="$1"; SYSTEM="$ROOT/sim/system"; shift
  mkdir -p "$SYSTEM"
else
  CARD="$ROOT/sim/card"; SYSTEM="$ROOT/sim/demo"
  mkdir -p "$CARD"
  [ -f "$SYSTEM/library.db" ] || python3 "$ROOT/NeoDial/engine/tools/demo_library.py" --output "$SYSTEM"
fi

exec "$(find "$BUILD" -name echo_sim -type f | head -1)" --card "$CARD" --system-dir "$SYSTEM" "$@"
