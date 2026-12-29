#!/usr/bin/env bash
# Pone al dia el sitio de web/: copia las capturas que enseña desde docs/capturas y escribe en
# las paginas la version de CMakeLists.txt. Ejecutar tras tools/capturas.sh.
#   tools/web.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
FROM="$ROOT/docs/capturas"
TO="$ROOT/web/img"
mkdir -p "$TO"

# destino=captura
SHOTS=(
  "inicio=01-inicio"
  "reproduciendo=08-reproduciendo"
  "letras=06-letras"
  "claro=26-claro-reproduciendo"
  "filtro=31-ecualizador"
  "controles=45-controles"
)
for shot in "${SHOTS[@]}"; do
  cp "$FROM/${shot#*=}.png" "$TO/${shot%%=*}.png"
done

VERSION="$(sed -n 's/^set(ECHO_FIRMWARE_VERSION "\([^"]*\)".*/\1/p' "$ROOT/CMakeLists.txt")"
sed -i "s|<span data-version>[^<]*</span>|<span data-version>$VERSION</span>|" \
  "$ROOT/web/index.html" "$ROOT/web/en/index.html"
echo "web: ${#SHOTS[@]} capturas, version $VERSION"
