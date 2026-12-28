"""Genera la tabla de traducciones de Corintia (src/corintia/strings_en.c).

    python3 tools/build_strings.py           escribe la tabla desde assets/strings_en.json
    python3 tools/build_strings.py --check   falla si falta alguna traducción o la tabla
                                             no está al día

Los textos de la interfaz están en español en el código. Este guion los busca (todo lo que
pasa por tr() y las tablas de textos), comprueba que cada uno tiene su traducción y escribe
la tabla ordenada para que tr() la recorra por bisección.
"""

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src" / "corintia"
TABLE = ROOT / "assets" / "strings_en.json"
OUTPUT = SOURCE / "strings_en.c"
LITERAL = re.compile(r'"((?:[^"\\]|\\.)*)"')
CALL = re.compile(r'\btr\("((?:[^"\\]|\\.)*)"\)')
# Archivos sin textos de interfaz.
SKIPPED = {"fonts.c", "icons.c", "strings_en.c"}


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


def table_source(translations):
    rows = sorted(translations.items(), key=lambda pair: pair[0].encode("utf-8"))
    lines = ['#include "corintia/lang.h"', "",
             "/* Generado por tools/build_strings.py desde assets/strings_en.json. */",
             "const Translation TRANSLATIONS[] = {"]
    lines += [f"    {{{c_string(spanish)}, {c_string(english)}}}," for spanish, english in rows]
    lines += ["};", "",
              "const int TRANSLATION_COUNT = sizeof TRANSLATIONS / sizeof TRANSLATIONS[0];", ""]
    return "\n".join(lines)


def main():
    translations = json.loads(TABLE.read_text(encoding="utf-8"))
    used = interface_strings()
    missing = sorted(used - translations.keys())
    unused = sorted(translations.keys() - used)
    source = table_source(translations)
    if "--check" in sys.argv:
        stale = not OUTPUT.exists() or OUTPUT.read_text(encoding="utf-8") != source
        for text in missing:
            print(f"sin traducir: {text}")
        if stale:
            print("src/corintia/strings_en.c no está al día")
        return 1 if missing or stale else 0
    OUTPUT.write_text(source, encoding="utf-8")
    print(f"{len(translations)} traducciones; {len(missing)} sin traducir; {len(unused)} sin uso")
    for text in missing:
        print(f"  falta: {text}")
    for text in unused:
        print(f"  sobra: {text}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
