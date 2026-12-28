#!/usr/bin/env bash
# Compila y abre el simulador en Linux.
#   ./sim.sh                  Corintia con la biblioteca de demostración
#   ./sim.sh ~/Música         Corintia con tu propia carpeta de música
#   ./sim.sh grande           Corintia con 1200 pistas de prueba que sí suenan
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
# Si no compila se para aqui: antes seguia y abria el simulador viejo, como si nada.
(cd "$SRC" && set +eo pipefail
 cmake --build --preset "$PRESET" -- -j"$(nproc)" | grep -vE '^\[ *[0-9]+%\] Built target'
 exit "${PIPESTATUS[0]}")

# Todo lo que se genera vive en sim/data (fuera de git).
DATA="$ROOT/sim/data"
if [ "${1:-}" = "grande" ]; then
  # 1200 pistas MP3 inventadas, con etiquetas y carátulas: sirve para probar listas largas
  # y la reproducción.
  shift; CARD="$DATA/grande"; SYSTEM="$DATA/system-grande"
  [ -d "$CARD" ] || python3 "$ROOT/NeoDial/engine/tools/make_test_library.py" \
    --output "$CARD" --tracks 1200 --covers
elif [ $# -gt 0 ] && [ -d "$1" ]; then
  CARD="$(cd "$1" && pwd)"; SYSTEM="$DATA/system-$(printf '%s' "$CARD" | cksum | cut -d' ' -f1)"; shift
else
  CARD="$DATA/vacia"; SYSTEM="$DATA/demo"
  mkdir -p "$CARD"
  [ -f "$SYSTEM/library.db" ] || python3 "$ROOT/NeoDial/engine/tools/demo_library.py" --output "$SYSTEM"
fi
mkdir -p "$SYSTEM"

exec "$(find "$BUILD" -name echo_sim -type f | head -1)" --card "$CARD" --system-dir "$SYSTEM" "$@"
