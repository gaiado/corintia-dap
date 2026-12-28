#!/usr/bin/env bash
# Capturas automáticas: abre el simulador sin ventana, pulsa una secuencia de teclas y guarda
# la pantalla. Sirve para revisar de un vistazo que ninguna página se ha roto.
#   tools/capturas.sh            escribe docs/capturas/*.png y docs/capturas/todas.png
# Usa la biblioteca de prueba de 1200 pistas (./sim.sh grande) y necesita .venv con Pillow.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$ROOT/docs/capturas"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
mkdir -p "$OUT"

# nombre=teclas. Teclas del simulador: cw, ccw, play, power, volup, voldown; :long las mantiene
# un segundo y :held casi cinco (hace falta para las acciones, que piden mantener OK más).
PAGES=(
  "00-bienvenida=BIENVENIDA"
  "00-gestos=GESTOS"
  "01-inicio="
  "02-artistas=cw,play"
  "03-albumes=cw,cw,play"
  "04-pistas=cw,cw,cw,play"
  "05-acciones=cw,cw,cw,play,cw,cw,cw,power"
  "06-letras=cw,cw,cw,play,power,cw,cw,cw,cw,cw,cw,cw,play,cw,cw,cw,cw,cw,cw,cw,cw"
  "07-segunda-letra=cw,cw,cw,play,power,cw,cw,cw,cw,cw,cw,cw,play,cw,cw,cw,cw,cw,cw,cw,cw,play,cw,cw"
  "07-salto-a-letra=cw,cw,cw,play,power,cw,cw,cw,cw,cw,cw,cw,play,cw,cw,cw,cw,cw,cw,cw,cw,play,cw,cw,play"
  "08-reproduciendo=cw,cw,play,play,play"
  "09-en-pausa=cw,cw,play,play,play,play"
  "10-lista-de-lo-que-suena=cw,cw,play,play,play,ccw,ccw,ccw,play"
  "49-reproduciendo-aleatorio=cw,cw,play,play,play,ccw,ccw"
  "11-acciones-reproduciendo=cw,cw,play,play,play,power"
  "12-posicion=cw,cw,play,play,play,power,play,cw,cw"
  "13-informacion=cw,cw,cw,play,power,cw,cw,cw,cw,cw,cw,play"
  "14-cola-reemplazada=cw,cw,play,play,play,play:long,play:long,cw,play,play"
  "15-deshacer=cw,cw,play,play,play,play:long,play:long,cw,play,play,power"
  "16-volumen=volup,volup"
  "17-energia=power:long"
  "18-configurar=ccw,play,cw,cw,cw,cw,cw,cw,cw"
  "19-buscar=play,cw,cw,cw,cw,play,play"
  "20-buscar-resultados=play,cw,cw,cw,cw,play,play,ccw,play,cw,cw"
  "21-favorita=cw,cw,play,power,cw,cw,play"
  "22-favoritas=cw,cw,play,power,cw,cw,play,play:long,cw,cw,cw,cw,play"
  "23-claro-configurar=ccw,play,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,play"
  "24-claro-inicio=ccw,play,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,play,play:long"
  "25-claro-albumes=ccw,play,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,play,play:long,cw,cw,cw,play"
  "26-claro-reproduciendo=ccw,play,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,play,play:long,cw,cw,cw,play,play,play"
  "27-claro-acciones=ccw,play,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,play,play:long,cw,cw,cw,play,power"
  "28-anclar=cw,play,power,cw,cw,play,play:long"
  "29-recientes=cw,cw,play,play,play,play:long,play:long,play:long,cw,cw,cw,cw,cw,play"
  "30-fecha-y-hora=ccw,play,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,play,cw,cw,play,cw"
  "31-ecualizador=ccw,play,cw,cw,cw,cw,cw,cw,cw,cw,play,cw,cw,cw,play,cw,cw,cw"
  "32-ingles-configurar=ccw,play,cw,cw,cw,cw,cw,cw,cw,cw,cw,play"
  "33-ingles-inicio=ccw,play,cw,cw,cw,cw,cw,cw,cw,cw,cw,play,play:long"
  "34-ingles-acciones=ccw,play,cw,cw,cw,cw,cw,cw,cw,cw,cw,play,play:long,cw,cw,cw,cw,play,power"
  "35-bluetooth-buscar=ccw,play,cw,cw,cw,cw,cw,cw,cw,play,play,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,cw"
  "36-bluetooth-conectado=ccw,play,cw,cw,cw,cw,cw,cw,cw,play,play,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,cw,play,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw,cw,ccw"
  "37-pista-favorita=cw,cw,cw,play,power,cw,cw,cw,play,play:long,cw,cw,cw,play"
  "38-pistas-favoritas=cw,cw,cw,play,power,cw,cw,cw,play,play:long,cw,cw,cw,play,play"
  "39-brillo=ccw,play,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,play,ccw,ccw"
  "40-listas-y-controles=ccw,play,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,play,cw,cw"
  "47-barra-superior=ccw,play,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,play,cw,play"
  "45-controles=ccw,play,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw"
  "46-controles-power=ccw,play,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,play"
  "41-temporizador=cw,cw,play,play,play,power:long,cw,cw,cw,play"
  "42-balance=ccw,play,cw,cw,cw,cw,cw,play,ccw,ccw,ccw"
  "43-reposo=ccw,play,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,cw,play,play:long,cw,cw,cw,play,play,play,play:long,play:long,play:long,play:long,cw"
  "50-restablecer=ccw,play,ccw,play" "44-sin-musica=VACIA"
)

# La bienvenida solo sale la primera vez: se pasa una vez y se guarda ese estado para
# empezar cada captura desde el.
SYSTEM="$ROOT/sim/data/system-grande"
rm -f "$SYSTEM/corintia.bin"
"$ROOT/sim.sh" grande --headless --frames 160 --keys play,play >/dev/null 2>&1
cp "$SYSTEM/corintia.bin" "$TMP/sin-bienvenida.bin"

names=()
for page in "${PAGES[@]}"; do
  name="${page%%=*}"; keys="${page#*=}"; names+=("$name")
  taps=$(printf '%s' "$keys" | tr ',' '\n' | grep -c . || true)
  holds=$(printf '%s' "$keys" | { grep -o ':long' || true; } | wc -l)
  helds=$(printf '%s' "$keys" | { grep -o ':held' || true; } | wc -l)
  frames=$((120 + taps * 14 + holds * 80 + helds * 310))
  args=(--headless --no-clock --frames "$frames" --screenshot "$TMP/$name.bmp")
  [ -n "$keys" ] && args+=(--keys "$keys")
  # Cada captura empieza sin nada sonando, para que las teclas lleven siempre al mismo sitio.
  (cd "$ROOT/sim/data/system-grande" 2>/dev/null && rm -f resume.bin upnext.bin settings.bin favorites.bin equalizer.bin bluetooth.bin) || true
  card=(grande)
  cp "$TMP/sin-bienvenida.bin" "$SYSTEM/corintia.bin"
  if [ "$keys" = "VACIA" ]; then
    mkdir -p "$TMP/vacia"; card=("$TMP/vacia")
    args=(--headless --no-clock --frames 220 --screenshot "$TMP/$name.bmp" --keys play,play,play:long)
  elif [ "$keys" = "BIENVENIDA" ] || [ "$keys" = "GESTOS" ]; then
    rm -f "$SYSTEM/corintia.bin"
    args=(--headless --no-clock --frames 140 --screenshot "$TMP/$name.bmp")
    [ "$keys" = "GESTOS" ] && args+=(--keys play)
  fi
  if ! "$ROOT/sim.sh" "${card[@]}" "${args[@]}" >/dev/null 2>"$TMP/$name.log"; then
    echo "falló $name:"; tail -20 "$TMP/$name.log"; exit 1
  fi
done

"$ROOT/.venv/bin/python" - "$TMP" "$OUT" "${names[@]}" <<'PY'
import sys
from pathlib import Path
from PIL import Image

source, target, names = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3:]
images = [Image.open(source / f"{name}.bmp").convert("RGB") for name in names]
for name, image in zip(names, images):
    image.save(target / f"{name}.png")
columns, gap = 11, 8
width, height = images[0].size
rows = (len(images) + columns - 1) // columns
sheet = Image.new("RGB", (columns * (width + gap) + gap, rows * (height + gap) + gap), (70, 70, 70))
for number, image in enumerate(images):
    sheet.paste(image, (gap + number % columns * (width + gap), gap + number // columns * (height + gap)))
sheet.save(target / "todas.png")
print(f"{len(images)} capturas en {target}")
PY
