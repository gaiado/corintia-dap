#!/usr/bin/env bash
# Deja el compilador ARM en .toolchain/ sin permisos de administrador (Ubuntu o Debian):
# baja los paquetes oficiales de la distribución y los desempaqueta ahí.
#   tools/toolchain.sh        prepara el compilador (una sola vez)
# Si arm-none-eabi-gcc ya está instalado en el sistema, no hace falta.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
HOME_DIR="$ROOT/.toolchain"
mkdir -p "$HOME_DIR/debs"
(cd "$HOME_DIR/debs" && apt download gcc-arm-none-eabi binutils-arm-none-eabi \
  libnewlib-arm-none-eabi libnewlib-dev)
for package in "$HOME_DIR"/debs/*.deb; do
  dpkg -x "$package" "$HOME_DIR/root"
done
# El compilador busca las cabeceras de C junto a sí mismo.
ln -sfn ../../include/newlib "$HOME_DIR/root/usr/lib/arm-none-eabi/include"
"$HOME_DIR/root/usr/bin/arm-none-eabi-gcc" --version | head -1
