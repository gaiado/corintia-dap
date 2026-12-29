#!/usr/bin/env bash
# Todo lo que debe pasar antes de subir un cambio: traducciones y recursos al día, el
# simulador compila y arranca, las pruebas de regresion pasan y el firmware enlaza y cabe en
# el reproductor.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
python3 tools/build_strings.py --check
if [ -x .venv/bin/python ]; then
  .venv/bin/python tools/build_assets.py --check >/dev/null
fi
./sim.sh --headless --frames 60 >/dev/null
# Que lo que ya funcionaba siga funcionando (apagados, ajustes guardados, pantallas clave).
if [ -x .venv/bin/python ]; then
  tested="$(tools/regresion.sh 2>&1)" || { echo "$tested"; exit 1; }
  echo "$tested" | tail -1
fi
report="$(./firmware.sh 2>&1)" || { echo "$report" | tail -20; echo "el firmware no compila"; exit 1; }
echo "$report" | grep -E "code window|resident tables|loaded total"
if echo "$report" | grep -E "(code window|resident tables|loaded total|start-up code).*OVER"; then
  echo "el firmware no cabe"; exit 1
fi
echo "todo en orden"
