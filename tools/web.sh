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
SHOTS=(
  "inicio=160="
  "albumes=260=cw,cw,play"
  "reproduciendo=420=cw,cw,play,cw,cw,cw,cw,play,play"
  "letra=860=cw,cw,play,cw,cw,cw,cw,cw,cw,play,play,play:held,cw,cw,cw,cw,cw,cw,play"
  "indice=700=cw,cw,cw,play,play:held,cw,cw,cw,cw,cw,cw,play,cw,cw,cw,cw,cw,cw,cw,cw"
  "buscar=400=play,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,play"
  "acciones=420=cw,cw,play,cw,cw,play:held"
  "filtro=340=ccw,play,play,cw,cw,cw,play,cw,cw"
  "ecualizador=520=ccw,play,play,cw,cw,cw,cw,play,play,cw,cw,cw,cw,cw,cw,cw,cw,play"
  "senal=1100=power,power,cw,cw,play,cw,play,play,play:held,cw,cw,cw,cw,cw,play,play"
)
count=0
REST_ON="ccw,play,cw,cw,play,cw,cw,cw,play" # Configurar > Pantalla y energia > Pantalla de reposo

# Una pasada del simulador; con destino, guarda la pantalla ampliada cuatro veces.
run() { # cuadros teclas [destino] [con reloj: un cuarto argumento vacio]
  find "$SYSTEM" -maxdepth 1 \( -name resume.bin -o -name upnext.bin -o -name equalizer.bin \) -delete
  "$ROOT/sim.sh" "$CARD" ${2:+--keys "$2"} --headless ${4---no-clock} --frames "$1" \
    --screenshot "$TMP/shot.bmp" >/dev/null 2>&1
  [ -n "${3:-}" ] || return 0
  "$PY" - "$TMP/shot.bmp" "$3" <<'PY'
import sys
from PIL import Image
image = Image.open(sys.argv[1]).convert("RGB")
image = image.resize((image.width * 4, image.height * 4), Image.NEAREST)
image.quantize(colors=256, dither=Image.Dither.NONE).save(sys.argv[2], optimize=True)
PY
  count=$((count + 1))
}

# Todas las capturas en el esquema oscuro y, despues, en el claro: la pagina enseña las del
# modo en que se este viendo.
shoot_all() { # carpeta
  mkdir -p "$1"
  find "$1" -maxdepth 1 -name '*.png' -delete
  for shot in "${SHOTS[@]}"; do
    name="${shot%%=*}"; rest="${shot#*=}"
    run "${rest%%=*}" "${rest#*=}" "$1/$name.png"
    # La letra viene apagada de fabrica: su captura la enciende, y otra pasada igual la
    # deja como estaba para las capturas siguientes.
    [ "$name" != letra ] || run "${rest%%=*}" "${rest#*=}"
  done
  # El reposo es la hora: la unica captura con reloj, y por eso cambia en cada pasada. Se
  # activa la opcion, se pone musica y se apaga y enciende la pantalla; despues se desactiva.
  run 900 "$REST_ON,play:long,play:long,cw,cw,cw,play,cw,cw,cw,cw,play,play,power,power" "$1/reposo.png" ""
  run 300 "$REST_ON"
}
shoot_all "$OUT"
run 300 "ccw,play,cw,cw,play,play" # Configurar > Pantalla y energia > Esquema claro
shoot_all "$OUT/claro"

VERSION="$(sed -n 's/^set(ECHO_FIRMWARE_VERSION "\([^"]*\)".*/\1/p' "$ROOT/CMakeLists.txt")"
sed -i "s|<span data-version>[^<]*</span>|<span data-version>$VERSION</span>|" \
  "$ROOT/web/index.html" "$ROOT/web/en/index.html"
echo "web: $count capturas, version $VERSION"
