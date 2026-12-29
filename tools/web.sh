#!/usr/bin/env bash
# Pone al dia el sitio de web/: saca sus capturas del simulador y escribe en las paginas la
# version de CMakeLists.txt.
#   tools/web.sh
# Las capturas usan una biblioteca de muestra propia (tools/web_muestra.py: albumes
# inventados con caratula y una letra), no la de pruebas, y se guardan ampliadas cuatro veces
# sin suavizar: la pantalla del Neo es de 240 x 320 y a su tamaño se ve pobre en una web.
# Necesita ffmpeg y .venv con Pillow.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CARD="$ROOT/build/web-muestra"
OUT="$ROOT/web/img"
PY="$ROOT/.venv/bin/python"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
mkdir -p "$OUT"

"$PY" "$ROOT/tools/web_muestra.py" "$CARD"
SYSTEM="$ROOT/sim/data/system-$(printf '%s' "$CARD" | cksum | cut -d' ' -f1)"
# Se empieza de cero: biblioteca recien leida, ajustes de fabrica y la bienvenida pasada.
mkdir -p "$SYSTEM"
find "$SYSTEM" -mindepth 1 -delete
"$ROOT/sim.sh" "$CARD" --headless --frames 260 --keys play,play >/dev/null 2>&1

# nombre=cuadros=teclas. Los cuadros dan tiempo a que la pista avance (la letra).
LIGHT="ccw,play,cw,cw,play,play" # Configurar > Pantalla y energia > Esquema claro
SHOTS=(
  "inicio=160="
  "albumes=260=cw,cw,play"
  "reproduciendo=420=cw,cw,play,cw,cw,cw,cw,play,play"
  "letra=660=cw,cw,play,cw,cw,cw,cw,cw,cw,play,play"
  "indice=460=cw,cw,cw,play,power,cw,cw,cw,cw,cw,cw,cw,play,cw,cw,cw,cw,cw,cw,cw,cw"
  "buscar=400=play,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,play"
  "acciones=300=cw,cw,play,cw,cw,power"
  "filtro=340=ccw,play,play,cw,cw,cw,play,cw,cw"
  "ecualizador=320=ccw,play,play,cw,cw,cw,cw,play"
  "controles=300=ccw,play,cw,cw,cw,cw,play"
  "energia=300=power:long"
  "-=300=$LIGHT"
  "claro-inicio=160="
  "claro-reproduciendo=420=cw,cw,play,cw,cw,cw,cw,cw,cw,play,cw,play"
  "-=300=$LIGHT"
)
count=0
for shot in "${SHOTS[@]}"; do
  name="${shot%%=*}"; rest="${shot#*=}"; frames="${rest%%=*}"; keys="${rest#*=}"
  find "$SYSTEM" -maxdepth 1 \( -name resume.bin -o -name upnext.bin \) -delete
  "$ROOT/sim.sh" "$CARD" ${keys:+--keys "$keys"} --headless --no-clock --frames "$frames" \
    --screenshot "$TMP/shot.bmp" >/dev/null 2>&1
  [ "$name" = "-" ] && continue
  "$PY" - "$TMP/shot.bmp" "$OUT/$name.png" <<'PY'
import sys
from PIL import Image
image = Image.open(sys.argv[1]).convert("RGB")
image = image.resize((image.width * 4, image.height * 4), Image.NEAREST)
image.quantize(colors=256, dither=Image.Dither.NONE).save(sys.argv[2], optimize=True)
PY
  count=$((count + 1))
done

VERSION="$(sed -n 's/^set(ECHO_FIRMWARE_VERSION "\([^"]*\)".*/\1/p' "$ROOT/CMakeLists.txt")"
sed -i "s|<span data-version>[^<]*</span>|<span data-version>$VERSION</span>|" \
  "$ROOT/web/index.html" "$ROOT/web/en/index.html"
echo "web: $count capturas, version $VERSION"
