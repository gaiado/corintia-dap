"""Genera las fuentes y los iconos de Corintia con el generador de fuentes del motor.

    .venv/bin/python tools/build_assets.py           escribe src/corintia/fonts.c e icons.c
    .venv/bin/python tools/build_assets.py --check   falla si los archivos no están al día

Las fuentes salen de assets/fonts.json (Inter, incluida en NeoDial/engine/assets/fonts).
Los iconos se dibujan aquí, en una rejilla de 16 unidades, y se guardan como una fuente
más: cada icono es un glifo del área de uso privado (U+E000 en adelante).
"""

import argparse
import json
import math
import sys
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
ENGINE = ROOT / "NeoDial" / "engine"
sys.path.insert(0, str(ENGINE / "tools"))

font_build = __import__("font_build")

CONFIG = ROOT / "assets" / "fonts.json"
FACES = ENGINE / "assets" / "fonts"
STYLE = ROOT / ".clang-format"
SOURCE = ROOT / "src" / "corintia"
INCLUDE = SOURCE / "include" / "corintia"

ICON_SIZE = 16
ICON_FIRST = 0xE000
SCALE = 8
STROKE = 1.5


class Pen:
    """Dibuja en unidades de icono sobre un lienzo ampliado, para suavizar al reducir."""

    def __init__(self):
        self.image = Image.new("L", (ICON_SIZE * SCALE, ICON_SIZE * SCALE), 0)
        self.draw = ImageDraw.Draw(self.image)

    @staticmethod
    def _points(points):
        return [(x * SCALE, y * SCALE) for x, y in points]

    def line(self, *points, width=STROKE, closed=False):
        scaled = self._points(points + (points[0],) if closed else points)
        self.draw.line(scaled, fill=255, width=round(width * SCALE), joint="curve")
        radius = width * SCALE / 2
        for x, y in scaled:
            self.draw.ellipse((x - radius, y - radius, x + radius, y + radius), fill=255)

    def polygon(self, *points):
        self.draw.polygon(self._points(points), fill=255)

    def ring(self, cx, cy, radius, width=STROKE):
        outer = radius + width / 2
        self.draw.ellipse(self._box(cx, cy, outer), outline=255, width=round(width * SCALE))

    def dot(self, cx, cy, radius):
        self.draw.ellipse(self._box(cx, cy, radius), fill=255)

    def arc(self, cx, cy, radius, start, end, width=STROKE):
        outer = radius + width / 2
        self.draw.arc(self._box(cx, cy, outer), start, end, fill=255, width=round(width * SCALE))

    def rect(self, left, top, right, bottom, radius=0.0):
        box = (left * SCALE, top * SCALE, right * SCALE, bottom * SCALE)
        self.draw.rounded_rectangle(box, radius=radius * SCALE, fill=255)

    @staticmethod
    def _box(cx, cy, radius):
        return ((cx - radius) * SCALE, (cy - radius) * SCALE,
                (cx + radius) * SCALE, (cy + radius) * SCALE)


def person(p):
    p.ring(8, 5, 2.6)
    p.arc(8, 15.5, 5.6, 200, 340)


def disc(p):
    p.ring(8, 8, 6)
    p.dot(8, 8, 1.6)


def note(p):
    p.line((6.2, 12), (6.2, 3.6), (13.2, 2.2), (13.2, 10.4))
    p.dot(4.6, 12.2, 2.3)
    p.dot(11.6, 10.6, 2.3)


def tag(p):
    p.line((2.2, 2.2), (8, 2.2), (14, 8.2), (8.2, 14), (2.2, 8), closed=True)
    p.dot(5.4, 5.4, 1.1)


def lines(p):
    p.line((2.5, 4), (13.5, 4))
    p.line((2.5, 8), (13.5, 8))
    p.line((2.5, 12), (9, 12))


def folder(p):
    p.line((1.8, 3.6), (6.4, 3.6), (8, 5.8), (14.2, 5.8), (14.2, 13), (1.8, 13), closed=True)


def clock(p):
    p.ring(8, 8, 6)
    p.line((8, 4.6), (8, 8), (10.6, 9.6))


def shuffle(p):
    p.line((2, 4.5), (4.5, 4.5), (10, 11.5), (13.5, 11.5))
    p.line((2, 11.5), (4.5, 11.5), (10, 4.5), (13.5, 4.5))
    p.line((11.8, 2.8), (13.6, 4.5), (11.8, 6.2))
    p.line((11.8, 9.8), (13.6, 11.5), (11.8, 13.2))


def search(p):
    p.ring(7, 7, 4.2)
    p.line((10.3, 10.3), (14, 14), width=1.8)


def gear(p):
    p.ring(8, 8, 3.2)
    for step in range(8):
        angle = math.radians(step * 45)
        p.line((8 + 4.6 * math.cos(angle), 8 + 4.6 * math.sin(angle)),
               (8 + 6.4 * math.cos(angle), 8 + 6.4 * math.sin(angle)), width=2.0)


def star(p):
    points = []
    for step in range(10):
        angle = math.radians(-90 + step * 36)
        radius = 6.6 if step % 2 == 0 else 2.9
        points.append((8 + radius * math.cos(angle), 8.4 + radius * math.sin(angle)))
    p.line(*points, width=1.3, closed=True)


def star_filled(p):
    points = []
    for step in range(10):
        angle = math.radians(-90 + step * 36)
        radius = 7.2 if step % 2 == 0 else 3.2
        points.append((8 + radius * math.cos(angle), 8.4 + radius * math.sin(angle)))
    p.polygon(*points)


def play(p):
    p.polygon((4.5, 2.6), (13.5, 8), (4.5, 13.4))


def pause(p):
    p.rect(3.8, 3, 6.8, 13, 0.6)
    p.rect(9.2, 3, 12.2, 13, 0.6)


def check(p):
    p.line((2.8, 8.6), (6.4, 12.2), (13.4, 4.2), width=1.8)


def volume(p):
    p.polygon((1.6, 5.8), (4.6, 5.8), (8.6, 2.4), (8.6, 13.6), (4.6, 10.2), (1.6, 10.2))
    p.arc(8.6, 8, 2.6, -50, 50)
    p.arc(8.6, 8, 5.2, -45, 45)


def usb(p):
    p.line((8, 2), (8, 13))
    p.line((8, 10.4), (4.2, 8.2), (4.2, 6.2))
    p.line((8, 11.8), (11.8, 9.6), (11.8, 7))
    p.dot(8, 13.6, 1.5)
    p.polygon((6.4, 3.4), (8, 0.8), (9.6, 3.4))


def warning(p):
    p.line((8, 2), (14.4, 13.4), (1.6, 13.4), closed=True)
    p.line((8, 6.4), (8, 9.6))
    p.dot(8, 11.6, 0.9)


def bluetooth(p):
    p.line((4.2, 4.6), (11.4, 11.2), (8, 14.4), (8, 1.6), (11.4, 4.8), (4.2, 11.4), width=1.4)


def repeat(p):
    p.line((2.4, 7.2), (2.4, 6), (4.4, 4), (12.6, 4))
    p.line((10.8, 2.2), (12.8, 4), (10.8, 5.8))
    p.line((13.6, 8.8), (13.6, 10), (11.6, 12), (3.4, 12))
    p.line((5.2, 10.2), (3.2, 12), (5.2, 13.8))


def back(p):
    p.line((10, 2.8), (4.8, 8), (10, 13.2), width=1.8)


def forward(p):
    p.line((6, 3.6), (10.4, 8), (6, 12.4), width=1.5)


def power(p):
    p.arc(8, 8.6, 5.4, -55, 235)
    p.line((8, 2), (8, 8))


def moon(p):
    p.arc(8, 8, 5.6, 35, 285)
    p.arc(11.6, 4.6, 5.2, 78, 196)


def track_end(p):
    p.polygon((3, 3.2), (10.4, 8), (3, 12.8))
    p.line((12.4, 3.4), (12.4, 12.6))


def track_start(p):
    p.polygon((13, 3.2), (5.6, 8), (13, 12.8))
    p.line((3.6, 3.4), (3.6, 12.6))


def close(p):
    p.line((4, 4), (12, 12))
    p.line((12, 4), (4, 12))


def more(p):
    for x in (3.4, 8, 12.6):
        p.dot(x, 8, 1.4)


def sun(p):
    p.ring(8, 8, 2.8)
    for dx, dy in ((0, 1), (1, 0), (0, -1), (-1, 0)):
        p.line((8 + dx * 5.2, 8 + dy * 5.2), (8 + dx * 6.6, 8 + dy * 6.6))
    for dx, dy in ((1, 1), (1, -1), (-1, 1), (-1, -1)):
        p.line((8 + dx * 3.7, 8 + dy * 3.7), (8 + dx * 4.7, 8 + dy * 4.7))


def wheel(p):
    """La rueda del aparato con su boton: los controles."""
    p.ring(8, 8, 6)
    p.ring(8, 8, 2.2)


def info(p):
    p.ring(8, 8, 6)
    p.dot(8, 5, 1.0)
    p.line((8, 7.6), (8, 11.4))


def restart(p):
    """Una flecha que da la vuelta: reiniciar."""
    p.arc(8, 8.6, 4.8, -35, 270)
    p.polygon((7.6, 0.8), (11.6, 3.8), (7.6, 6.8))


def bars(p):
    """Tres barras que crecen: lo que mas ha sonado."""
    p.rect(2.4, 9.4, 5.2, 13.4, 0.6)
    p.rect(6.6, 6.0, 9.4, 13.4, 0.6)
    p.rect(10.8, 2.6, 13.6, 13.4, 0.6)


ICONS = [
    ("person", person), ("disc", disc), ("note", note), ("tag", tag), ("lines", lines),
    ("folder", folder), ("clock", clock), ("shuffle", shuffle), ("search", search),
    ("gear", gear), ("star", star), ("star_filled", star_filled), ("play", play),
    ("pause", pause), ("check", check), ("volume", volume),
    ("bluetooth", bluetooth), ("repeat", repeat), ("back", back),
    ("power", power), ("moon", moon),
    ("track_end", track_end), ("close", close), ("more", more), ("track_start", track_start),
    ("sun", sun), ("wheel", wheel), ("info", info), ("bars", bars), ("restart", restart),
]


def icon_glyph(codepoint, paint):
    pen = Pen()
    paint(pen)
    small = pen.image.resize((ICON_SIZE, ICON_SIZE), Image.LANCZOS)
    quantized = small.point(font_build.quantize_alpha)
    ink = quantized.getbbox()
    if ink is None:
        return font_build.empty_glyph(codepoint, ICON_SIZE)
    cropped = quantized.crop(ink)
    return font_build.GlyphImage(codepoint, cropped.width, cropped.height, ink[0],
                                 ICON_SIZE - ink[1], ICON_SIZE, list(cropped.tobytes()))


def place_tables(source):
    """Deja en la memoria residente del aparato solo las tablas que assets/fonts.json nombra.

    El generador del motor las marca todas; la memoria residente son 18 KB y el resto va
    con el código, que también es escaso. El reparto se ajusta mirando el informe de tamaño
    que imprime la compilación del firmware."""
    resident = {name.upper() for name in
                json.loads(CONFIG.read_text(encoding="utf-8"))["resident"]}
    lines = []
    for line in source.split("\n"):
        if line.startswith("ECHO_RESIDENT static const"):
            table = line.split()[-3].split("[")[0]
            if table.rsplit("_", 1)[0] not in resident:
                line = line[len("ECHO_RESIDENT "):]
        lines.append(line)
    return "\n".join(lines)


def build_fonts():
    config = json.loads(CONFIG.read_text(encoding="utf-8"))
    return [font_build.build_font(spec, config[spec["ranges"]], FACES)
            for spec in config["fonts"]]


def fonts_outputs():
    fonts = build_fonts()
    header = font_build.header_source([font.name for font in fonts])
    source = place_tables(font_build.fonts_source(fonts))
    source = source.replace('#include "fonts/fonts.h"', '#include "corintia/fonts.h"')
    return fonts, {SOURCE / "fonts.c": source, INCLUDE / "fonts.h": header}


def icons_outputs():
    glyphs = [icon_glyph(ICON_FIRST + number, paint) for number, (_, paint) in enumerate(ICONS)]
    font = font_build.FontData("corintia_icons_16", ICON_SIZE, 0, glyphs)
    source = place_tables(font_build.fonts_source([font]))
    source = source.replace('#include "fonts/fonts.h"', '#include "corintia/icons.h"')
    names = ",\n".join(f"    ICON_{name.upper()}" for name, _ in ICONS)
    header = "\n".join([
        "#pragma once", "", '#include "gfx/font.h"', "",
        "/* Generado por tools/build_assets.py. Cada icono es un glifo de FONT_CORINTIA_ICONS_16. */",
        "typedef enum IconId {", names + ",", "    ICON_COUNT", "} IconId;", "",
        "enum {", f"    ICON_SIZE = {ICON_SIZE},", f"    ICON_FIRST_CODEPOINT = 0x{ICON_FIRST:X}",
        "};", "", "extern const Font FONT_CORINTIA_ICONS_16;", ""])
    return font, {SOURCE / "icons.c": source, INCLUDE / "icons.h": header}


def table_bytes(font):
    _, bitmap = font_build.glyph_table(font.glyphs)
    return len(bitmap) + 8 * len(font.glyphs)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check", action="store_true")
    arguments = parser.parse_args()
    fonts, outputs = fonts_outputs()
    icons, icon_outputs = icons_outputs()
    outputs.update(icon_outputs)
    outputs = {path: font_build.formatted(text, STYLE) for path, text in outputs.items()}
    if arguments.check:
        stale = [path for path, text in outputs.items()
                 if not path.exists() or path.read_text(encoding="utf-8") != text]
        for path in stale:
            print(f"desactualizado: {path.relative_to(ROOT)}")
        return 1 if stale else 0
    for path, text in outputs.items():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
    total = 0
    for font in [*fonts, icons]:
        size = table_bytes(font)
        total += size
        print(f"{font.name}: {len(font.glyphs)} glifos, {size} bytes")
    print(f"total: {total} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
