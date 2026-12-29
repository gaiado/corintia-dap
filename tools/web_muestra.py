#!/usr/bin/env python3
"""Biblioteca de muestra para las capturas del sitio web.

    .venv/bin/python tools/web_muestra.py build/web-muestra

Escribe una tarjeta pequeña con álbumes inventados (nombres, carátulas y letra propios, sin
nada de terceros): pistas en silencio con sus etiquetas, en varios formatos para que se vean
las tres calidades de la etiqueta de formato. Necesita ffmpeg y Pillow.
"""
import random
import subprocess
import sys
from pathlib import Path

from PIL import Image, ImageDraw

# artista, álbum, año, género, formato, (tono de fondo, tono de figura), pistas
ALBUMS = [
    ("Clara Montiel", "Luz de invierno", 2021, "Folk", "flac24-96", ("#22384d", "#e8b04a"),
     ["Escarcha", "La casa del lago", "Luz de invierno", "Carta sin fecha", "Volver despacio"]),
    ("Los Viajeros Lentos", "Mapas del sur", 2018, "Rock", "flac16", ("#7a2e2e", "#f1d9a7"),
     ["Carretera 40", "Mapas del sur", "Polvo y sal", "Estación vacía", "Última parada"]),
    ("Irene Solano", "Noches de papel", 2023, "Pop", "flac24-192", ("#2b2147", "#ff7aa8"),
     ["Noches de papel", "Faroles", "Un verano corto", "Tinta azul", "Madrugada"]),
    ("Trío Almadía", "Café en la ribera", 2015, "Jazz", "mp3", ("#3d2c1e", "#d98f4e"),
     ["Café en la ribera", "Terraza", "Lluvia en el muelle", "Vals del tranvía"]),
    ("Bruma", "Horizonte", 2020, "Electrónica", "flac16", ("#0f3b3a", "#7fe0c3"),
     ["Horizonte", "Marea baja", "Señales", "Niebla", "Costa norte"]),
    ("Ana Quiroga", "Raíces", 2012, "Folk", "flac16", ("#3f4a23", "#f0e2b6"),
     ["Raíces", "El olivo", "Tierra adentro", "Canción de siega"]),
    ("Neon Harbour", "Electric Garden", 2022, "Electrónica", "flac24-96", ("#141a3a", "#58c7ff"),
     ["Electric Garden", "Glass Tide", "Afterlight", "Slow Orbit", "Night Ferry"]),
    ("The Paper Lanterns", "Blue Hour Sessions", 2019, "Jazz", "mp3", ("#1d3557", "#f4a261"),
     ["Blue Hour", "Quiet Streets", "Lantern Song", "Sunday Rain"]),
]

FORMATS = {
    "flac16": ("flac", ["-c:a", "flac", "-sample_fmt", "s16", "-ar", "44100"]),
    "flac24-96": ("flac", ["-c:a", "flac", "-sample_fmt", "s32", "-bits_per_raw_sample", "24",
                           "-ar", "96000"]),
    "flac24-192": ("flac", ["-c:a", "flac", "-sample_fmt", "s32", "-bits_per_raw_sample", "24",
                            "-ar", "192000"]),
    "mp3": ("mp3", ["-c:a", "libmp3lame", "-b:a", "320k", "-ar", "44100"]),
}

# La letra de la pista que enseña la captura; los tiempos van seguidos para que a los pocos
# segundos de empezar ya haya renglones cantados por encima.
LYRICS = (("Irene Solano", "Noches de papel", "Noches de papel"), [
    "Guardo las horas en un cajón",
    "donde no llega el ruido de la calle",
    "Noches de papel, faroles sin dueño",
    "todo lo que fuimos cabe en un cuaderno que nadie abrió",
    "Y si amanece, que nos encuentre",
    "con las ventanas abiertas al mar",
    "Noches de papel, tinta que no seca",
    "dime otra vez que vas a quedarte",
    "Guardo tu nombre en la última hoja",
    "por si mañana vuelves a pasar",
    "Noches de papel",
    "noches de papel",
])


def cover(path, colors, seed):
    """Una carátula abstracta: fondo liso y unas pocas figuras del segundo tono."""
    rng = random.Random(seed)
    size = 600
    image = Image.new("RGB", (size, size), colors[0])
    draw = ImageDraw.Draw(image)
    style = (seed * 3 + seed // 4) % 4
    if style == 0:
        for ring in range(5):
            inset = 70 + ring * 55
            draw.ellipse((inset, inset + 40, size - inset, size - inset + 40),
                         outline=colors[1], width=10)
    elif style == 1:
        for band in range(6):
            top = 90 + band * 75
            draw.rectangle((60, top, 60 + rng.randint(200, 480), top + 34), fill=colors[1])
    elif style == 2:
        draw.ellipse((150, 110, 450, 410), fill=colors[1])
        draw.rectangle((0, 400, size, size), fill=colors[0])
        draw.line((60, 400, size - 60, 400), fill=colors[1], width=8)
    else:
        for step in range(7):
            x = 70 + step * 70
            draw.polygon([(x, 480), (x + 35, 480 - rng.randint(120, 360)), (x + 70, 480)],
                         fill=colors[1])
    image.save(path, "JPEG", quality=90)


EQ_CURVE = """Preamp: -6.1 dB
Filter 1: ON LSC Fc 105 Hz Gain 5.5 dB Q 0.70
Filter 2: ON PK Fc 147 Hz Gain -2.9 dB Q 0.46
Filter 3: ON PK Fc 1361 Hz Gain -1.5 dB Q 1.63
Filter 4: ON PK Fc 3151 Hz Gain -2.6 dB Q 2.05
Filter 5: ON HSC Fc 10000 Hz Gain -2.1 dB Q 0.70
"""


def main():
    out = Path(sys.argv[1])
    for number, (artist, album, year, genre, kind, colors, tracks) in enumerate(ALBUMS):
        folder = out / artist / album
        folder.mkdir(parents=True, exist_ok=True)
        cover(folder / "cover.jpg", colors, number)
        extension, codec = FORMATS[kind]
        for index, title in enumerate(tracks, start=1):
            seconds = 150 + (number * 37 + index * 53) % 140
            target = folder / f"{index:02d} {title}.{extension}"
            if not target.exists():
                subprocess.run(
                    ["ffmpeg", "-v", "error", "-y", "-f", "lavfi", "-i",
                     "anullsrc=r=44100:cl=stereo", "-t", str(seconds), *codec,
                     "-metadata", f"title={title}", "-metadata", f"artist={artist}",
                     "-metadata", f"album={album}", "-metadata", f"album_artist={artist}",
                     "-metadata", f"date={year}", "-metadata", f"genre={genre}",
                     "-metadata", f"track={index}/{len(tracks)}", str(target)], check=True)
            if (artist, album, title) == LYRICS[0]:
                lines = "".join(f"[00:{2 * line:02d}.00]{text}\n"
                                for line, text in enumerate(LYRICS[1]))
                target.with_suffix(".lrc").write_text(lines, encoding="utf-8")
    # Una curva parametrica como las de AutoEQ, para la captura del ecualizador.
    (out / "EQ").mkdir(exist_ok=True)
    (out / "EQ" / "Mis auriculares.txt").write_text(EQ_CURVE, encoding="utf-8")
    print(f"muestra: {len(ALBUMS)} álbumes en {out}")


if __name__ == "__main__":
    main()
