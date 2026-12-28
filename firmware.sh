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
cmake --build --preset corintia -- -j"$(nproc)" | grep -vE '^\[ *[0-9]+%\] (Building|Built|Linking|Generating)' || true
ls -la build/corintia/*.IMG build/corintia/neo_slot.bin
