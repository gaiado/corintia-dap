#!/usr/bin/env bash
# Compila rkdeveloptool con los cambios que pide el modo de recuperación del reproductor y
# lo deja en .toolchain/rkdeveloptool/rkdeveloptool. No pide permisos de administrador: las
# cabeceras de libusb que falten se bajan de la distribución (Ubuntu o Debian) y se
# desempaquetan en .toolchain/. Sigue NeoDial/engine/docs/device-recovery.md.
#   tools/rescate.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
HOME_DIR="$ROOT/.toolchain"
SOURCE="$HOME_DIR/rkdeveloptool"
REVISION=304f073752fd25c854e1bcf05d8e7f925b1f4e14   # la que fija la guía del motor

mkdir -p "$HOME_DIR/debs"
if ! pkg-config --exists libusb-1.0 2>/dev/null; then
  (cd "$HOME_DIR/debs" && apt download libusb-1.0-0-dev)
  dpkg -x "$HOME_DIR"/debs/libusb-1.0-0-dev_*.deb "$HOME_DIR/root"
  # El paquete da por hecho que vive en /usr: se le dice dónde está de verdad.
  PC="$(find "$HOME_DIR/root" -name libusb-1.0.pc)"
  sed -i "s|^prefix=.*|prefix=$HOME_DIR/root/usr|" "$PC"
  export PKG_CONFIG_PATH="$(dirname "$PC")"
  # El enlace del paquete apunta a la biblioteca del sistema, que ya está instalada.
  LIBDIR="$(dirname "$(dirname "$PC")")"
  ln -sfn "$(ls /usr/lib/*/libusb-1.0.so.0 | head -1)" "$LIBDIR/libusb-1.0.so"
fi

if [ ! -d "$SOURCE" ]; then
  git clone https://github.com/rockchip-linux/rkdeveloptool.git "$SOURCE"
  git -C "$SOURCE" checkout --quiet "$REVISION"
  python3 "$ROOT/NeoDial/engine/tools/patch_rkdeveloptool.py" "$SOURCE"
fi
cd "$SOURCE"
[ -f Makefile ] || { ./autogen.sh && ./configure; }
make CXXFLAGS="-g -O2 -Wno-error"
./rkdeveloptool -v
echo "Listo: $SOURCE/rkdeveloptool"
