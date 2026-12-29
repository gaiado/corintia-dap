"""Genera las traducciones de Corintia: la tabla de claves y un paquete por idioma.

    python3 tools/build_strings.py           escribe src/corintia/strings_keys.c y assets/lang/*.bin
    python3 tools/build_strings.py --check   falla si falta alguna traducción o algo no está
                                             al día

Los textos de la interfaz están en español en el código. Este guion los busca (todo lo que
pasa por tr() y las tablas de textos) y escribe sus claves ordenadas, para que tr() las
encuentre por bisección. Las traducciones están en assets/strings_<idioma>.json y no van en el
código: cada idioma es un paquete que el aparato lee de su memoria interna al elegirlo.

Un paquete es el del motor (los textos que el motor enseña por su cuenta: USB, Bluetooth,
releer la tarjeta...) seguido del bloque de Corintia. Del motor solo se guardan los textos que
se ven con esta interfaz; el resto queda vacío, y así el paquete cabe en los 12 KB que el
aparato tiene para el idioma. El bloque de Corintia es «CRNT», cuántos textos, cuánto ocupa,
un desplazamiento de 16 bits por texto en el orden de las claves, y los textos.
"""

import json
import re
import struct
import sys
import types
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src" / "corintia"
ASSETS = ROOT / "assets"
PACKS = ASSETS / "lang"
OUTPUT = SOURCE / "strings_keys.c"
ENGINE = ROOT / "NeoDial" / "engine"
# Del motor se usan el catálogo de sus textos y sus traducciones. Su guion importa además el
# de las fuentes, que pide fontTools y aquí no hace falta: se le da uno vacío.
sys.path.insert(0, str(ENGINE / "tools"))
sys.modules.setdefault("glyph_pack", types.ModuleType("glyph_pack"))
import lang_pack  # noqa: E402

LITERAL = re.compile(r'"((?:[^"\\]|\\.)*)"')
CALL = re.compile(r'\btr\("((?:[^"\\]|\\.)*)"\)')
ENGINE_ID = re.compile(r"\bSTR_[A-Z0-9_]+")
# Archivos sin textos de interfaz.
SKIPPED = {"fonts.c", "icons.c", "lang.c", "strings_keys.c"}
# El español es el del código: su paquete solo lleva los textos del motor.
SPANISH = "es"
# Los idiomas que se ofrecen, además del español. El orden de los paquetes en la imagen es
# el de assets/lang/languages.json del motor; los que no se ofrecen quedan vacíos.
OFFERED = ["en", "pt", "fr", "de", "it", "zh"]
BLOCK_MAGIC = b"CRNT"
BLOCK_HEADER = struct.Struct("<4sHH")


def interface_strings():
    """Textos que pasan por tr(): los literales directos y los de las tablas de textos."""
    found = set()
    for path in sorted(SOURCE.glob("*.c")):
        if path.name in SKIPPED:
            continue
        text = path.read_text(encoding="utf-8")
        found.update(CALL.findall(text))
        # Tablas: las inicializaciones «static const … = { … };» de archivos que usan tr().
        if "tr(" not in text:
            continue
        for block in re.findall(r"static const [^;=]*=\s*\{.*?\};", text, flags=re.S):
            found.update(literal for literal in LITERAL.findall(block)
                         if re.search(r"[a-záéíóúñ]{2}", literal))
    return found


def c_string(text):
    return '"' + text + '"'


def sorted_keys(keys):
    return sorted(keys, key=lambda key: key.encode("utf-8"))


def keys_source(keys):
    lines = ['#include "corintia/lang.h"', "",
             "/* Generado por tools/build_strings.py: los textos de la interfaz, ordenados. */",
             "const char *const LANG_KEYS[] = {"]
    lines += [f"    {c_string(key)}," for key in keys]
    lines += ["};", "", "const int LANG_KEY_COUNT = sizeof LANG_KEYS / sizeof LANG_KEYS[0];", ""]
    return "\n".join(lines)


def drawable():
    """Los caracteres que tienen las fuentes de Corintia."""
    ranges = json.loads((ASSETS / "fonts.json").read_text(encoding="utf-8"))["body_ranges"]
    letters = {code for first, last in ranges for code in range(first, last + 1)}
    # Lo demás lo dibujan los paquetes de letras del motor: de los hanzi, los de GB 2312,
    # y la puntuación china.
    letters |= set(range(0x3000, 0x3031))
    for lead in range(0xB0, 0xF8):
        for trail in range(0xA1, 0xFF):
            try:
                letters.add(ord(bytes([lead, trail]).decode("gb2312")))
            except UnicodeDecodeError:
                pass
    return letters


def check_translations(code, keys, translations, problems):
    letters = drawable()
    for key in keys:
        text = translations.get(key)
        if not text:
            problems.append(f"{code}: sin traducir: {key}")
            continue
        if len(key) - len(key.lstrip()) != len(text) - len(text.lstrip()) or \
                len(key) - len(key.rstrip()) != len(text) - len(text.rstrip()):
            problems.append(f"{code}: los espacios de los extremos no coinciden: {key!r}")
        missing = sorted({character for character in text if ord(character) not in letters})
        if missing:
            problems.append(f"{code}: letras que las fuentes no tienen ({' '.join(missing)}): {key}")


def engine_ids_shown():
    """Los textos del motor que se ven con Corintia: los que nombra el código que se enlaza."""
    shown = set()
    folders = [ENGINE / "src", ENGINE / "platform", SOURCE]
    for folder in folders:
        for path in folder.rglob("*.[ch]"):
            parts = path.relative_to(ROOT).parts
            # La interfaz del motor no se enlaza, ni sus pruebas; los .def son el catálogo.
            if "tests" in parts or "app" in parts or "neodial" in parts:
                continue
            shown.update(ENGINE_ID.findall(path.read_text(encoding="utf-8", errors="replace")))
    return shown


def engine_pack(catalogue, translations, shown):
    body = bytearray(b"\0")
    offsets = []
    for name, english in catalogue:
        if name not in shown:
            offsets.append(0)
            continue
        offsets.append(len(body))
        body += (translations.get(name) or english).encode("utf-8") + b"\0"
    table = b"".join(struct.pack("<H", offset) for offset in offsets)
    size = lang_pack.HEADER.size + len(table) + len(body)
    return lang_pack.HEADER.pack(lang_pack.MAGIC, lang_pack.VERSION, len(catalogue), size) + \
        table + bytes(body)


def corintia_block(keys, translations):
    body = bytearray()
    offsets = []
    for key in keys:
        offsets.append(len(body))
        body += translations[key].encode("utf-8") + b"\0"
    table = b"".join(struct.pack("<H", offset) for offset in offsets)
    size = BLOCK_HEADER.size + len(table) + len(body)
    return BLOCK_HEADER.pack(BLOCK_MAGIC, len(keys), size) + table + bytes(body)


def build_packs(keys, problems):
    """{código: bytes} de cada idioma del motor; vacío el que no se ofrece."""
    catalogue = lang_pack.read_catalogue(ENGINE / "src" / "core" / "include" / "core")
    shown = engine_ids_shown() & {name for name, _ in catalogue}
    packs = {}
    for language in lang_pack.read_languages(ENGINE / "assets" / "lang" / "languages.json"):
        code = language["code"]
        if code != SPANISH and code not in OFFERED:
            packs[code] = b""
            continue
        engine = {}
        if code != lang_pack.ENGLISH:
            engine = lang_pack.read_translations(ENGINE / "assets" / "lang" / f"{code}.txt",
                                                 catalogue)
        pack = engine_pack(catalogue, engine, shown)
        if code != SPANISH:
            table = ASSETS / f"strings_{code}.json"
            translations = json.loads(table.read_text(encoding="utf-8")) if table.exists() else {}
            check_translations(code, keys, translations, problems)
            for key in sorted(translations.keys() - set(keys)):
                problems.append(f"{code}: sobra: {key}")
            if all(translations.get(key) for key in keys):
                pack += b"\0" * (-len(pack) % 4)
                pack += corintia_block(keys, translations)
        if len(pack) > lang_pack.PACK_LIMIT:
            problems.append(f"{code}: el paquete ocupa {len(pack):,} bytes, más de "
                            f"{lang_pack.PACK_LIMIT:,}")
        packs[code] = pack
    return packs


def main():
    keys = sorted_keys(interface_strings())
    problems = []
    packs = build_packs(keys, problems)
    source = keys_source(keys)
    if "--check" in sys.argv:
        if not OUTPUT.exists() or OUTPUT.read_text(encoding="utf-8") != source:
            problems.append("src/corintia/strings_keys.c no está al día")
        for code, pack in packs.items():
            path = PACKS / f"{code}.bin"
            if not path.exists() or path.read_bytes() != pack:
                problems.append(f"assets/lang/{code}.bin no está al día")
        for problem in problems:
            print(problem)
        return 1 if problems else 0
    OUTPUT.write_text(source, encoding="utf-8")
    PACKS.mkdir(exist_ok=True)
    for code, pack in packs.items():
        (PACKS / f"{code}.bin").write_bytes(pack)
    sizes = ", ".join(f"{code} {len(pack):,}" for code, pack in packs.items() if pack)
    print(f"{len(keys)} textos; paquetes: {sizes}")
    for problem in problems:
        print("  " + problem)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
