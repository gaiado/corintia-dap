#!/usr/bin/env bash
# Pruebas de regresion de Corintia en el simulador: comprueban que lo que ya funcionaba
# sigue funcionando. No tocan el firmware ni ocupan nada en el: corren en el ordenador.
#   tools/regresion.sh               pasa las pruebas
#   tools/regresion.sh --actualizar  ademas guarda las pantallas de ahora como referencia
# Que mira:
#   - Apagado automatico: se apaga a los 5 minutos quieto; no enchufado ni sonando.
#   - Bateria agotada: avisa y se apaga; no enchufado ni con carga.
#   - Ajustes guardados: lo elegido se recuerda y un archivo de la version anterior se lee
#     con los valores de fabrica de entonces.
#   - Pantallas clave, punto por punto contra tools/regresion/*.png.
# Una pantalla que cambia a proposito (un texto, una medida) hace fallar su comparacion: se
# mira la imagen nueva en build/regresion/ y, si es lo que se queria, --actualizar.
# Necesita ffmpeg y .venv con Pillow, como tools/web.sh, cuya biblioteca de muestra usa.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CARD="$ROOT/build/regresion-muestra"
REFS="$ROOT/tools/regresion"
OUT="$ROOT/build/regresion"
PY="$ROOT/.venv/bin/python"
UPDATE=0
[ "${1:-}" != "--actualizar" ] || UPDATE=1
[ -x "$PY" ] || { echo "regresion: falta .venv con Pillow"; exit 1; }

"$PY" "$ROOT/tools/web_muestra.py" "$CARD" >/dev/null
SYSTEM="$ROOT/sim/data/system-$(printf '%s' "$CARD" | cksum | cut -d' ' -f1)"
STORE="$SYSTEM/corintia.bin"
mkdir -p "$SYSTEM" "$REFS" "$OUT"
find "$OUT" -maxdepth 1 -type f -delete

failed=0
passed=0
ok() { passed=$((passed + 1)); }
fail() { failed=$((failed + 1)); echo "  FALLA: $1"; }

# Una pasada del simulador sin ventana y sin reloj; lo que imprime queda en $OUT/salida.txt.
sim() { # cuadros [opciones...]
  local frames="$1"; shift
  find "$SYSTEM" -maxdepth 1 \( -name resume.bin -o -name upnext.bin -o -name equalizer.bin \) -delete
  "$ROOT/sim.sh" "$CARD" --headless --no-clock --frames "$frames" "$@" >"$OUT/salida.txt" 2>&1 || {
    tail -15 "$OUT/salida.txt"; echo "regresion: el simulador no compila o no arranca"; exit 1
  }
}

# De fabrica: biblioteca recien leida, sin ajustes guardados y con la bienvenida pasada.
factory() {
  find "$SYSTEM" -mindepth 1 -delete
  sim 260 --keys play,play
}

# El cuadro en que se apago solo, o nada si no se apago.
off_frame() { sed -n 's/^power off at frame \([0-9]*\)$/\1/p' "$OUT/salida.txt"; }

expect_on() { # nombre
  [ -z "$(off_frame)" ] && ok || fail "$1: se apago y no debia"
}

expect_off() { # nombre desde hasta (cuadros de 16 ms)
  local frame; frame="$(off_frame)"
  if [ -n "$frame" ] && [ "$frame" -ge "$2" ] && [ "$frame" -le "$3" ]; then
    ok
  else
    fail "$1: debia apagarse entre los cuadros $2 y $3 (se apago en: ${frame:-nunca})"
  fi
}

# Guarda la pantalla del simulador como PNG.
shoot() { # nombre cuadros teclas [opciones...]
  local name="$1" frames="$2" keys="$3"; shift 3
  sim "$frames" ${keys:+--keys "$keys"} "$@" --screenshot "$OUT/$name.bmp"
  "$PY" - "$OUT/$name.bmp" "$OUT/$name.png" <<'PY'
import sys
from PIL import Image
Image.open(sys.argv[1]).convert("RGB").save(sys.argv[2], optimize=True)
PY
  find "$OUT" -maxdepth 1 -name "$name.bmp" -delete
}

# Si dos imagenes son iguales punto por punto.
same() { # una otra
  "$PY" - "$1" "$2" <<'PY'
import sys
from PIL import Image, ImageChops
one, other = (Image.open(path).convert("RGB") for path in sys.argv[1:3])
sys.exit(0 if one.size == other.size and ImageChops.difference(one, other).getbbox() is None else 1)
PY
}

# La pantalla tiene que ser la imagen dada: si lo es, se borra; si no, se queda para mirarla.
expect_same() { # nombre referencia
  if [ -f "$2" ] && same "$OUT/$1.png" "$2"; then
    ok; find "$OUT" -maxdepth 1 -name "$1.png" -delete
  else
    fail "$1: la pantalla no es la esperada (mira build/regresion/$1.png)"
  fi
}

# Compara la pantalla con su referencia, o la guarda como referencia con --actualizar.
screen() { # nombre cuadros teclas [opciones...]
  shoot "$@"
  if [ "$UPDATE" -eq 1 ]; then
    cp "$OUT/$1.png" "$REFS/$1.png"
  fi
  expect_same "$1" "$REFS/$1.png"
}

MINUTE=3750 # cuadros de 16 ms en un minuto
NOW_PLAYING="cw,cw,play,cw,cw,cw,cw,cw,cw,play,play" # la pista de muestra que trae letra
LYRICS="$NOW_PLAYING,play:held,cw,cw,cw,cw,cw,cw,play" # ...y «Letra de la cancion»

echo "Apagado automatico (de fabrica, 5 minutos)"
factory
sim $((MINUTE * 5 - 200));             expect_on "quieto, antes de los 5 minutos"
sim $((MINUTE * 5 + 600));             expect_off "quieto 5 minutos" $((MINUTE * 5 - 60)) $((MINUTE * 5 + 60))
sim $((MINUTE * 5 + 600)) --charging;  expect_on "enchufado"
sim $((MINUTE * 5 + 600)) --keys "$NOW_PLAYING"; expect_on "con musica sonando"

echo "Bateria agotada"
sim 2000 --battery 0;                  expect_off "agotada" 150 400
sim 2000 --battery 0 --charging;       expect_on "agotada pero enchufada"
sim 2000 --battery 1;                  expect_on "casi agotada"

echo "Pantallas"
factory
screen inicio 160 ""
screen albumes 260 "cw,cw,play"
screen reproduciendo 420 "cw,cw,play,cw,cw,cw,cw,play,play"
screen indice 700 "cw,cw,cw,play,play:held,cw,cw,cw,cw,cw,cw,play,cw,cw,cw,cw,cw,cw,cw,cw"
screen buscar 400 "play,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,play"
screen acciones 420 "cw,cw,play,cw,cw,play:held"
screen configurar 200 "ccw,play"
screen filtro 340 "ccw,play,play,cw,cw,cw,play,cw,cw"
screen ecualizador 520 "ccw,play,play,cw,cw,cw,cw,play,play,cw,cw,cw,cw,cw,cw,cw,cw,play"
screen senal 1100 "power,power,cw,cw,play,cw,play,play,play:held,cw,cw,cw,cw,cw,play,play"
screen agotada 200 "" --battery 0 # el aviso, antes de apagarse
screen cargando 160 "" --battery 17 --charging # el rayo en la bateria
screen energia 300 "power:long" # el cursor empieza en apagar la pantalla, no en un acceso
screen accesos 600 "power:long,ccw,ccw,ccw,ccw,play,cw,play,cw,play" # ganancia, ecualizador y brillo cambian sin cerrar

echo "Ajustes guardados"
factory
screen letra-apagada 860 "$NOW_PLAYING"   # de fabrica, la caratula
screen letra-encendida 860 "$LYRICS"      # se enciende desde las acciones...
screen letra-recordada 860 "$NOW_PLAYING" # ...y se recuerda
# El mismo archivo, como si lo hubiera escrito la version anterior (CRN4): alli la letra
# venia encendida, y al actualizar queda apagada sin tocar lo demas.
printf '4' | dd of="$STORE" bs=1 seek=3 conv=notrunc 2>/dev/null
shoot anterior 860 "$NOW_PLAYING"
expect_same anterior "$REFS/letra-apagada.png"

if [ "$failed" -ne 0 ]; then
  echo "regresion: $failed de $((passed + failed)) pruebas fallan"
  exit 1
fi
[ "$UPDATE" -eq 0 ] || echo "regresion: referencias guardadas en tools/regresion/"
echo "regresion: $passed pruebas en orden"
