#!/usr/bin/env bash
# Compila el firmware de Corintia para el Fosi DAP Neo y muestra cuánto ocupa.
# Necesita arm-none-eabi-gcc: instalado en el sistema o preparado con tools/toolchain.sh.
# Deja la imagen en build/corintia/ (DP3_Vnnn.IMG y neo_slot.bin).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
if [ -d "$ROOT/.toolchain/root/usr/bin" ]; then
  PATH="$ROOT/.toolchain/root/usr/bin:$PATH"
fi
command -v arm-none-eabi-gcc >/dev/null || { echo "Falta arm-none-eabi-gcc: ejecuta tools/toolchain.sh"; exit 1; }
if [ ! -f "$ROOT/NeoDial/engine/CMakeLists.txt" ]; then
  git -C "$ROOT" submodule update --init
fi
cd "$ROOT"
[ -f build/corintia/CMakeCache.txt ] || cmake --preset corintia >/dev/null
# El filtro solo quita el ruido; lo que decide si ha ido bien es la compilación.
set +e
cmake --build --preset corintia -- -j"$(nproc)" 2>&1 | grep -vE '^\[ *[0-9]+%\] (Building|Built|Linking|Generating)'
built=${PIPESTATUS[0]}
set -e
[ "$built" -eq 0 ] || { echo "El firmware no compila"; exit 1; }
ls -la build/corintia/*.IMG build/corintia/neo_slot.bin
