from pathlib import Path

P = dict(BG="#1b1e20", HEAD="#31363b", PANEL="#2a2e32", LINE="#40464c", TXT="#fcfcfc", DIM="#a1a9b1", OFF="#565c63")
ACC, WARN, ERR = "#3daee9", "#f67400", "#da4453"
U, S, B, T, D = 26, 12, 14, 18, 44
_n = [0]
PAL = [("#F0B46A", "#D4587A", "#3B2A7A"), ("#6FB1A0", "#2E7D6B", "#123B33"), ("#9DB4FF", "#4A5BD4", "#1B1F5E"),
       ("#F2D16B", "#D98A3A", "#6B2E12"), ("#C9C9C9", "#77808C", "#22262E"), ("#E59AC0", "#8E4FA8", "#2B1846"), ("#B7E07A", "#4E9A4A", "#173A1E")]


def t(x, y, s, size=B, fill=None, anchor="start", weight=400):
    return f'<text x="{x}" y="{y}" font-size="{size}" fill="{fill or P["TXT"]}" text-anchor="{anchor}" font-weight="{weight}">{s}</text>'


def r(x, y, w, h, fill, rx=0, extra=""):
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" {extra}/>'


def sel(x, y, w, h):
    return r(x, y, w, h, ACC, 5, f'fill-opacity=".3" stroke="{ACC}"')


def line(y, x1=0, x2=240):
    return f'<line x1="{x1}" y1="{y}" x2="{x2}" y2="{y}" stroke="{P["LINE"]}"/>'


def g(d, c, w=1.4):
    return f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'


def icon(kind, x, y, c=None):
    c = c or P["DIM"]
    cx, cy = x + 8, y + 8
    circ = lambda rr: f'<circle cx="{cx}" cy="{cy}" r="{rr}" fill="none" stroke="{c}" stroke-width="1.4"/>'
    d = {
        "person": f'<circle cx="{cx}" cy="{y + 5}" r="3.2" fill="none" stroke="{c}" stroke-width="1.4"/>' + g(f"M{x + 2} {y + 15} q6 -8 12 0", c),
        "disc": circ(6.5) + circ(1.4),
        "note": g(f"M{x + 6} {y + 12.5} v-9 l7 -1.8 v9", c) + f'<circle cx="{x + 4.2}" cy="{y + 12.5}" r="1.9" fill="none" stroke="{c}" stroke-width="1.4"/><circle cx="{x + 11.2}" cy="{y + 10.7}" r="1.9" fill="none" stroke="{c}" stroke-width="1.4"/>',
        "tag": g(f"M{x + 2} {y + 2} h6 l6.5 6.5 l-6 6 l-6.5 -6.5z", c),
        "list": g(f"M{x + 2} {y + 4} h12 M{x + 2} {y + 8} h12 M{x + 2} {y + 12} h7", c),
        "folder": g(f"M{x + 1.5} {y + 3.5} h5 l1.7 2.3 h6.3 v8 h-13z", c),
        "clock": circ(6.5) + g(f"M{cx} {cy - 3.5} v3.5 l2.6 1.6", c),
        "bars": g(f"M{x + 3.5} {y + 14} v-5 M{x + 8} {y + 14} v-11 M{x + 12.5} {y + 14} v-7", c),
        "search": f'<circle cx="{x + 7}" cy="{y + 7}" r="4.4" fill="none" stroke="{c}" stroke-width="1.4"/>' + g(f"M{x + 10.5} {y + 10.5} l4 4", c),
        "gear": circ(2.3) + f'<circle cx="{cx}" cy="{cy}" r="6" fill="none" stroke="{c}" stroke-width="1.4" stroke-dasharray="2.6 2.1"/>',
        "star": g(f"M{cx} {y + 1.5} l2 4.2 l4.5 .6 l-3.3 3.1 l.9 4.5 l-4.1 -2.3 l-4.1 2.3 l.9 -4.5 l-3.3 -3.1 l4.5 -.6z", c),
        "play": f'<path d="M{x + 4.5} {y + 3} v10 l8.5 -5z" fill="{c}"/>',
        "pause": r(x + 4, y + 3, 3, 10, c, 1) + r(x + 9.5, y + 3, 3, 10, c, 1),
        "check": g(f"M{x + 3} {y + 8.5} l3.5 3.5 l7 -7.5", c),
        "vol": g(f"M{x + 2} {y + 6} h3 l4 -3.5 v11 l-4 -3.5 h-3z M{x + 12} {y + 5} q2.4 3 0 6", c),
        "usb": g(f"M{cx} {y + 1.5} v12 M{cx} {y + 10} l-4 -2.3 v-2.3 M{cx} {y + 12} l4 -2.3 v-2.8", c) + f'<circle cx="{cx}" cy="{y + 14.3}" r="1.1" fill="{c}"/>',
        "warn": g(f"M{cx} {y + 2} l6.5 11.5 h-13z M{cx} {y + 6.5} v3.5", c),
        "bt": g(f"M{x + 4} {y + 4.5} l7 7 l-3.5 3 v-13 l3.5 3 l-7 7", c),
        "repeat": g(f"M{x + 2} {y + 7} q0 -3.5 3.5 -3.5 h7 l-2.2 -2.2 m2.2 2.2 l-2.2 2.2 M{x + 14} {y + 9} q0 3.5 -3.5 3.5 h-7 l2.2 2.2 m-2.2 -2.2 l2.2 -2.2", c),
    }
    return d[kind]


def battery(x=212, y=10):
    c = P["DIM"]
    return r(x, y, 18, 10, "none", 2, f'stroke="{c}"') + r(x + 2, y + 2, 11, 6, c) + r(x + 19, y + 3, 2, 4, c)


def head(title, back=True, state=("play",)):
    out = r(0, 0, 240, 30, P["HEAD"])
    if back:
        out += g("M14 9 l-6 6 l6 6", P["TXT"], 1.7)
    out += t(24 if back else 10, 20, title, B, weight=600) + battery()
    x = 190
    for s in state:
        out += icon(s, x, 7, ACC if s in ("play", "repeat", "bt") else P["DIM"])
        x -= 19
    return out + line(30)


def foot(text, counter=""):
    return r(0, 290, 240, 30, P["PANEL"]) + line(290) + t(10, 310, text, S, P["DIM"]) + t(230, 310, counter, S, P["DIM"], "end")


def bar(top=60, h=30):
    return r(234, 34, 3, 252, P["LINE"], 1.5) + r(234, top, 3, h, P["DIM"], 1.5)


def cover(x, y, s, pal=0, rx=3):
    _n[0] += 1
    u = f"g{_n[0]}"
    a, b, c = PAL[pal % len(PAL)]
    return (f'<defs><linearGradient id="{u}" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="{a}"/>'
            f'<stop offset=".55" stop-color="{b}"/><stop offset="1" stop-color="{c}"/></linearGradient></defs>'
            + r(x, y, s, s, f"url(#{u})", rx) + f'<circle cx="{x + s * .72}" cy="{y + s * .28}" r="{s * .14}" fill="#F7E6C4" opacity=".85"/>')


def progress(x, y, w, frac, handle=False):
    out = r(x, y, w, 4, P["LINE"], 2) + r(x, y, w * frac, 4, ACC, 2)
    if handle:
        out += f'<circle cx="{x + w * frac}" cy="{y + 2}" r="7" fill="{P["TXT"]}" stroke="{ACC}" stroke-width="2.5"/>'
    return out


H = {"s": U, "r": U, "r2": 2 * U, "sw": U, "sl": 2 * U, "rad": U}


def lst(items, y, pick=None):
    out = ""
    for i, it in enumerate(items):
        k, h = it[0], H[it[0]]
        if i == pick:
            out += sel(4, y + 1, 226, h - 2)
        by = y + 18
        if k == "s":
            out += t(10, by, it[1], S, P["DIM"], weight=600) + (t(226, by, it[2], S, P["DIM"], "end") if len(it) > 2 else "") + line(y + 25, 10, 228)
        elif k == "r":
            ic, name, right = it[1], it[2], it[3] if len(it) > 3 else ""
            fl = it[4] if len(it) > 4 else ""
            if "l" in fl:
                out += line(y, 10, 228)
            if "p" in fl:
                ic = "play"
            if ic:
                out += icon(ic, 10, y + 5, ACC if "p" in fl or "a" in fl else (P["TXT"] if i == pick else P["DIM"]))
            out += t(34 if ic else 12, by, name, B, P["DIM"] if "d" in fl else None, weight=600 if "p" in fl else 400) + t(224, by, right, S, P["DIM"], "end")
        elif k == "r2":
            x = 12
            if it[1] is not None:
                out += cover(10, y + 6, 40, it[1])
                x = 60
            out += t(x, y + 22, it[2], B) + t(x, y + 40, it[3], S, P["DIM"]) + t(224, y + 22, it[4] if len(it) > 4 else "", S, P["DIM"], "end")
        elif k == "sw":
            on = it[2]
            out += t(12, by, it[1], B) + r(196, y + 6, 28, 14, ACC if on else P["OFF"], 7) + f'<circle cx="{217 if on else 203}" cy="{y + 13}" r="5.5" fill="{P["TXT"]}"/>'
        elif k == "sl":
            out += t(12, y + 22, it[1], B) + t(224, y + 22, it[3], S, P["DIM"], "end") + progress(14, y + 36, 208, it[2], i == pick)
        elif k == "rad":
            on = it[2]
            out += f'<circle cx="19" cy="{y + 13}" r="6" fill="none" stroke="{ACC if on else P["DIM"]}" stroke-width="1.4"/>' + (f'<circle cx="19" cy="{y + 13}" r="3" fill="{ACC}"/>' if on else "") + t(34, by, it[1], B)
        y += h
    return out


def dim():
    return r(0, 30, 240, 290, "#000000", extra='opacity=".55"')


def sheet(y, title, right=""):
    return r(0, y, 240, 320 - y, P["PANEL"]) + line(y) + t(12, y + 20, title, B, weight=600) + t(228, y + 20, right, S, P["DIM"], "end") + line(y + 30)


def center(y, lines, size=S, fill=None, gap=17):
    return "".join(t(120, y + i * gap, s, size, fill or P["DIM"], "middle") for i, s in enumerate(lines))


def button(y, label):
    return sel(30, y, 180, U) + t(120, y + 18, label, B, None, "middle")


def inline(y, color, l1, l2=""):
    return r(8, y + 4, 224, 44, color, 4, f'fill-opacity=".15" stroke="{color}"') + icon("warn", 14, y + 10, color) + t(38, y + 22, l1, S) + t(38, y + 39, l2, S)


# ---------- Primer uso y estados ----------
def s_idioma():
    langs = ["Español", "English", "Português", "Français", "Deutsch", "Italiano", "Polski", "日本語", "한국어"]
    return head("Bienvenida", False, ()) + lst([("s", "Elige el idioma")] + [("rad", n, i == 0) for i, n in enumerate(langs)], 30, 1) + bar(34, 190) + foot("OK: continuar")


def s_tutorial():
    b = head("Cómo se usa", False, ())
    b += f'<circle cx="120" cy="112" r="40" fill="none" stroke="{P["OFF"]}" stroke-width="16"/><circle cx="120" cy="112" r="15" fill="{P["PANEL"]}" stroke="{P["DIM"]}"/>'
    b += g("M62 84 A64 64 0 0 1 178 84", ACC, 3) + g("M170 76 l8 8 l-10 4", ACC, 3)
    b += t(120, 200, "Gira rápido para saltar", B, None, "middle", 600) + center(220, ["Se abre el índice de letras.", "Recórrelo con calma y pulsa OK."])
    for i in range(4):
        b += f'<circle cx="{99 + i * 14}" cy="268" r="3.5" fill="{ACC if i == 1 else P["OFF"]}"/>'
    return b + foot("OK: siguiente", "2 / 4")


def s_escaneo():
    b = head("Biblioteca", False, ()) + icon("disc", 112, 78) + t(120, 124, "Leyendo la tarjeta…", B, None, "middle", 600)
    b += progress(30, 140, 180, .42) + center(166, ["2.140 de 5.031 pistas", "Quedan unos 50 segundos"]) + button(212, "Escuchar lo ya leído")
    return b + foot("Solo al cambiar la música")


def s_vacia():
    b = head("Biblioteca", False, ()) + icon("folder", 112, 88) + t(120, 134, "No hay música", B, None, "middle", 600)
    return b + center(156, ["Conecta el reproductor por USB", "y copia tu música a la tarjeta."]) + button(206, "Volver a leer la tarjeta")


def s_usb():
    b = head("Conectado por USB", False, ()) + lst([("s", "Usar la conexión para"), ("rad", "Copiar música", True), ("rad", "Tarjeta de sonido USB", False), ("rad", "Solo cargar", False)], 30, 1)
    return b + inline(144, WARN, "Expulsa las unidades en el", "ordenador antes de desconectar.") + foot("Cargando · 80 %")


def s_reposo():
    b = r(0, 0, 240, 320, "#111314") + battery(212, 10) + t(120, 116, "21:40", D, None, "middle", 300) + t(120, 140, "lunes, 28 de diciembre", S, P["DIM"], "middle")
    b += cover(20, 190, 40) + t(70, 206, "Ventana al patio", B) + t(70, 224, "Costa Norte", S, P["DIM"]) + progress(20, 244, 200, .36)
    return b + center(296, ["OK: continuar"])


def s_mensajes():
    b = head("Mapas de agua") + inline(30, ERR, "No se puede reproducir «Sal.ape»:", "formato no compatible.")
    tr = [("r", "", "3   Luz de las seis", "5:30"), ("r", "", "4   Ventana al patio", "4:02", "p"), ("r", "", "5   Sal", "3:15", "d"), ("r", "", "6   Mapa mudo", "6:10")]
    return b + lst(tr, 82, 3) + inline(186, WARN, "Batería al 5 %.", "Conecta el cargador.") + foot("FLAC 24/96 · 121 MB", "6 / 11")


def s_energia():
    it = [("r", "", "Apagar"), ("r", "", "Apagar al terminar la pista"), ("r", "", "Temporizador de apagado…"), ("r", "", "Cancelar", "", "l")]
    return head("Inicio", False) + dim() + sheet(186, "Energía") + lst(it, 216, 0)


# ---------- Biblioteca ----------
def s_inicio():
    b = r(0, 0, 240, 30, P["HEAD"]) + t(10, 20, "21:40", B, weight=600) + battery() + icon("repeat", 190, 7, ACC) + line(30)
    b += sel(4, 31, 226, 50) + cover(10, 36, 40) + t(60, 52, "Ventana al patio", B) + t(60, 70, "Costa Norte", S, P["DIM"]) + icon("play", 206, 48, ACC)
    it = [("r", "search", "Buscar…"), ("r", "person", "Artistas", "212"), ("r", "disc", "Álbumes", "486"), ("r", "note", "Pistas", "5.031"), ("r", "tag", "Géneros", "23"),
          ("r", "list", "Listas de reproducción", "14"), ("r", "folder", "Archivos"), ("r", "clock", "Recientes")]
    return b + lst(it, 82) + bar(34, 190) + foot("1:28 / 4:02 · FLAC 24/96")


ART = [("s", "L", "14"), ("r", "", "Los Faroles", "5"), ("r", "", "Luz Parda", "1"), ("s", "M", "19"), ("r", "", "Mala Hierba", "3"), ("r", "", "Manglar", "2"),
       ("r", "", "Mapas del Sur", "4"), ("r", "", "Mar de Fondo", "1"), ("r", "", "Marea", "6"), ("r", "", "Martina Rey", "2")]


def artistas(pick=8):
    return head("Artistas") + lst(ART, 30, pick) + bar(150, 16)


def s_artistas():
    return artistas() + foot("6 álbumes · 71 pistas", "108 / 212")


def s_artista():
    it = [("r", "note", "Todas las pistas", "71"), ("s", "Álbumes", "por año"), ("r2", 1, "Mareas vivas", "2023 · 12 pistas"), ("r2", 3, "Costa quieta", "2020 · 10 pistas"),
          ("r2", 2, "Sal y arena", "2017 · 11 pistas"), ("r2", 0, "Faro", "2014 · 9 pistas")]
    return head("Marea") + lst(it, 30, 2) + bar(34, 150) + foot("48 min · FLAC 24/96", "2 / 7")


def s_albumes():
    it = [("s", "M", "31"), ("r2", 0, "Mapas de agua", "Costa Norte"), ("r2", 2, "Mar abierto", "Manglar"), ("r2", 1, "Mareas vivas", "Marea"), ("r2", 3, "Marzo", "Mirlo")]
    return head("Álbumes") + lst(it, 30, 1) + bar(136, 12) + foot("2024 · 11 pistas · 46 min", "201 / 486")


def album(pick=4):
    b = head("Mapas de agua") + r(0, 31, 240, 51, P["PANEL"]) + cover(10, 36, 40, 0) + t(60, 52, "Costa Norte", B) + t(60, 70, "2024 · 11 pistas · 46 min", S, P["DIM"]) + line(82)
    it = [("r", "play", "Reproducir todo"), ("r", "bars", "Orden aleatorio"), ("r", "", "1   Marea baja", "4:12", "l"), ("r", "", "2   Papel de arroz", "3:48"),
          ("r", "", "3   Luz de las seis", "5:30"), ("r", "", "4   Ventana al patio", "4:02", "p"), ("r", "", "5   Sal", "3:15"), ("r", "", "6   Mapa mudo", "6:10")]
    return b + lst(it, 82, pick) + bar(86, 120)


def s_album():
    return album() + foot("FLAC 24/96 · 121 MB", "3 / 11")


def s_pistas():
    it = [("s", "M", "418"), ("r2", None, "Mapa mudo", "Costa Norte · Mapas de agua", "6:10"), ("r2", None, "Mar adentro", "Manglar · Mar abierto", "3:52"),
          ("r2", None, "Marea baja", "Costa Norte · Mapas de agua", "4:12"), ("r2", None, "Marea viva", "Marea · Mareas vivas", "4:40")]
    return head("Pistas") + lst(it, 30, 2) + bar(160, 8) + foot("FLAC 16/44,1 · 2019", "2.611 / 5.031")


def s_generos():
    gs = [("Ambient", 12), ("Bossa nova", 8), ("Clásica", 64), ("Electrónica", 41), ("Flamenco", 9), ("Folk", 37), ("Indie", 58), ("Jazz", 73), ("Pop", 49), ("Rock", 102)]
    return head("Géneros") + lst([("r", "", n, str(c)) for n, c in gs], 30, 7) + bar(34, 110) + foot("73 álbumes · 801 pistas", "8 / 23")


def s_listas():
    it = [("r", "star", "Favoritas", "86"), ("r", "clock", "Cola anterior", "11"), ("s", "Mis listas"), ("r", "", "Domingo", "18"), ("r", "", "Para correr", "42"),
          ("r", "", "Trabajo", "64"), ("r", "", "Viaje largo", "120"), ("s", "Importadas (.m3u)"), ("r", "", "Clásicos 90", "200"), ("r", "", "Verano", "37")]
    return head("Listas") + lst(it, 30, 4) + bar(34, 180) + foot("2 h 51 min · fijada", "4 / 14")


def s_archivos():
    it = [("r", "folder", "Bill Evans", "9"), ("r", "folder", "Chet Baker", "6"), ("r", "folder", "Miles Davis", "14"), ("r", "folder", "Thelonious Monk", "5"),
          ("r", "note", "Intro.flac", "1:12", "l"), ("r", "note", "Tema 02.mp3", "3:40"), ("r", "note", "Toma alterna.opus", "4:02"), ("r", "", "notas.txt", "", "d")]
    return head("Jazz") + lst(it, 30, 2) + bar(34, 240) + foot("14 álbumes · 163 pistas", "3 / 8")


def s_recientes():
    it = [("s", "Hoy", "3"), ("r2", 0, "Mapas de agua", "Costa Norte"), ("r2", 6, "Mil veces", "Mercurio"), ("s", "Esta semana", "5"), ("r2", 2, "Mar abierto", "Manglar"), ("r2", 5, "Más allá", "Luna Rota")]
    return head("Recientes") + lst(it, 30, 1) + bar(34, 44) + foot("Hoy, 18:02 · 11 pistas", "1 / 38")


def s_indice():
    b = artistas(None) + dim() + sheet(30, "Ir a la letra", "M · 19 artistas")
    letters = "ABCDEFGHIJKLMNÑOPQRSTUVWXYZ#"
    counts = [12, 9, 17, 8, 7, 6, 8, 4, 3, 6, 2, 14, 19, 6, 0, 5, 13, 1, 10, 18, 11, 2, 9, 3, 0, 2, 3, 14]
    for i, (ch, n) in enumerate(zip(letters, counts)):
        x, y = 10 + (i % 5) * 44, 66 + (i // 5) * 37
        if ch == "M":
            b += sel(x, y, 42, 35)
        b += t(x + 21, y + 23, ch, T, None if n else P["OFF"], "middle", 600)
    return b + foot("OK: ir · Power: cancelar")


def s_prefijos():
    b = head("Pistas") + dim() + sheet(30, "Dentro de la M", "418 pistas")
    data = [("Ma", 163, "Mapa mudo, Mar adentro…"), ("Me", 71, "Media luz, Mensaje…"), ("Mi", 96, "Miel, Mil veces…"), ("Mo", 58, "Molino, Mosaico…")]
    for i, (p, n, names) in enumerate(data):
        y = 62 + i * 54
        if i == 0:
            b += sel(4, y + 1, 232, 52)
        b += t(14, y + 33, p, T, weight=600) + t(56, y + 22, names, S, P["DIM"]) + r(56, y + 33, 130, 4, P["LINE"], 2) + r(56, y + 33, 130 * n / 163, 4, ACC, 2) + t(228, y + 40, str(n), S, P["DIM"], "end")
    return b + foot("Solo en letras muy pobladas")


def s_buscar():
    b = head("Buscar") + r(8, 36, 224, 26, P["BG"], 3, f'stroke="{ACC}"') + icon("search", 12, 41) + t(36, 54, "ma", B) + r(56, 42, 1.5, 15, ACC)
    for i, k in enumerate(["⌫", "l", "n", "r", "t", "x", "␣", "↓"]):
        x = 22 + i * 28
        if k == "r":
            b += sel(x - 13, 67, 26, 28)
        b += t(x, 86, k, B, P["DIM"] if k in "⌫␣↓" else None, "middle", 600 if k == "r" else 400)
    b += line(100)

    def hit(y, rest, right=""):
        return f'<text x="12" y="{y + 18}" font-size="{B}" fill="{P["TXT"]}"><tspan fill="{ACC}" font-weight="600">Ma</tspan>{rest}</text>' + t(224, y + 18, right, S, P["DIM"], "end")

    b += lst([("s", "Artistas", "9")], 100) + hit(126, "la Hierba") + hit(152, "nglar") + lst([("s", "Álbumes", "4")], 178) + hit(204, "pas de agua", "Costa Norte") + hit(230, "reas vivas", "Marea")
    return b + lst([("s", "Pistas", "45")], 256) + bar(34, 90) + foot("58 resultados · ↓ para verlos")


# ---------- Reproducción ----------
def tint(color):
    _n[0] += 1
    u = f"t{_n[0]}"
    return (f'<defs><linearGradient id="{u}" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{color}" stop-opacity=".45"/>'
            f'<stop offset="1" stop-color="{color}" stop-opacity="0"/></linearGradient></defs>' + r(0, 31, 240, 220, f"url(#{u})"))


def grande(paused=False, bt=False, nocover=False):
    title, artist, fmt, nxt = "Ventana al patio", "Costa Norte · Mapas de agua", "FLAC 24/96", "Sal"
    if nocover:
        title, artist, fmt, nxt = "Tema 02", "Artista desconocido", "MP3 320", "Toma alterna"
    state = ("pause" if paused else "play", "repeat") + (("bt",) if bt else ())
    b = head("Reproduciendo", True, state) + tint("#4a5158" if nocover else "#D4587A")
    if nocover:
        b += r(36, 38, 168, 168, P["PANEL"], 6, f'stroke="{P["LINE"]}"') + g("M108 146 v-50 l36 -9 v50", P["OFF"], 2) + f'<circle cx="100" cy="146" r="8.5" fill="none" stroke="{P["OFF"]}" stroke-width="2"/><circle cx="136" cy="137" r="8.5" fill="none" stroke="{P["OFF"]}" stroke-width="2"/>'
    else:
        b += cover(36, 38, 168, 0, 6)
    if paused:
        b += r(36, 38, 168, 168, "#000000", 6, 'opacity=".5"') + r(107, 106, 9, 32, P["TXT"], 2) + r(124, 106, 9, 32, P["TXT"], 2)
    b += t(120, 232, title, T, None, "middle", 600) + t(120, 250, artist, S, P["DIM"], "middle")
    b += r(10, 262, 220, 4, P["LINE"], 2) + r(10, 262, 79, 4, P["DIM"] if paused else ACC, 2)
    b += t(10, 283, "1:28", S) + t(120, 283, fmt, S, P["DIM"], "middle") + t(230, 283, "−2:34", S, P["DIM"], "end")
    return b + foot("Sigue: " + nxt, "4 / 11")


def s_grande():
    return grande()


def s_pausa():
    return grande(paused=True)


def s_bt():
    return grande(bt=True, nocover=True)


def con_lista():
    b = head("Reproduciendo", True, ("play", "repeat")) + r(0, 31, 240, 77, P["PANEL"]) + cover(10, 38, 62, 0, 4)
    b += t(82, 56, "Ventana al patio", B, weight=600) + t(82, 75, "Costa Norte", S, P["DIM"]) + t(82, 92, "Mapas de agua", S, P["DIM"]) + r(0, 105, 240, 3, P["LINE"]) + r(0, 105, 86, 3, ACC)
    it = [("s", "Lista de reproducción", "11 pistas"), ("r", "", "2   Papel de arroz", "3:48", "d"), ("r", "", "3   Luz de las seis", "5:30", "d"), ("r", "", "4   Ventana al patio", "4:02", "p"),
          ("r", "", "5   Sal", "3:15"), ("r", "", "6   Mapa mudo", "6:10"), ("r", "", "7   Orilla", "4:44")]
    return b + lst(it, 108, 4) + bar(120, 60)


def s_lista():
    return con_lista() + foot("1:28 / 4:02 · FLAC 24/96", "5 / 11")


def s_posicion():
    b = grande() + dim() + sheet(134, "Ir a una posición")
    return b + t(120, 216, "2:05", D, None, "middle", 300) + t(120, 238, "de 4:02", S, P["DIM"], "middle") + progress(16, 260, 208, .52, True) + foot("Gira: ±5 s · OK: aceptar")


def s_volumen():
    b = artistas() + r(0, 290, 240, 30, P["HEAD"]) + line(290) + icon("vol", 10, 297, P["TXT"]) + r(36, 303, 160, 4, P["LINE"], 2) + r(36, 303, 67, 4, ACC, 2)
    return b + t(230, 310, "42", B, None, "end", 600)


def s_info():
    it = [("r", "", "Título", "Ventana al patio"), ("r", "", "Artista", "Costa Norte"), ("r", "", "Álbum", "Mapas de agua"), ("r", "", "Pista", "4 de 11 · 2024"), ("r", "", "Género", "Folk"),
          ("s", "Archivo"), ("r", "", "Formato", "FLAC 24/96"), ("r", "", "Tasa de bits", "2.914 kb/s"), ("r", "", "Tamaño", "88 MB"), ("r", "", "ReplayGain", "−6,2 dB")]
    return head("Información", True, ("play",)) + lst(it, 30) + bar(34, 200) + foot("…/Mapas de agua/04.flac")


def s_acc_pista():
    it = [("r", "", "Reproducir a continuación"), ("r", "", "Añadir a la cola"), ("r", "", "Ir al artista", "›", "l"), ("r", "", "Añadir a favoritas"), ("r", "", "Añadir a una lista…"),
          ("r", "", "Ir a la letra…", "", "l"), ("r", "", "Ordenar por", "pista ›"), ("r", "", "Ir a Reproduciendo", "", "l"), ("r", "", "Ir a Inicio")]
    return album(None) + dim() + sheet(56, "Luz de las seis", "5:30") + lst(it, 86, 0)


def s_acc_rep():
    it = [("r", "", "Ir a una posición…"), ("r", "", "Información de la pista…"), ("sw", "Orden aleatorio", False), ("r", "", "Repetir", "álbum ›"), ("r", "", "Ecualizador…", "plano"),
          ("r", "", "Salida", "cable ›"), ("r", "", "Ir al álbum", "›", "l"), ("r", "", "Añadir a favoritas"), ("r", "", "Ir a Inicio", "", "l")]
    return grande() + dim() + sheet(56, "Ventana al patio", "4:02") + lst(it, 86, 0)


def s_aviso():
    b = album(4) + r(0, 264, 240, 56, P["HEAD"]) + line(264) + t(12, 286, "Cola reemplazada (11 pistas)", B)
    return b + t(12, 306, "Mantén OK para deshacer", S, ACC)


# ---------- Configuración ----------
def s_config():
    it = [("r", "vol", "Sonido"), ("r", "bars", "Ecualizador", "plano"), ("r", "bt", "Bluetooth", "Buds de Ale"), ("r", "disc", "Pantalla"), ("r", "gear", "Controles"),
          ("r", "folder", "Biblioteca"), ("r", "clock", "Fecha y hora", "21:40"), ("r", "tag", "Idioma", "Español"), ("r", "check", "Acerca de")]
    return head("Configurar") + lst(it, 30, 0) + foot("", "1 / 9")


def s_sonido():
    it = [("r", "", "Ganancia", "baja ›"), ("r", "", "Filtro del DAC", "rápido ›"), ("r", "", "ReplayGain", "por álbum ›"), ("sl", "Límite de volumen", .8, "96 de 120"),
          ("sl", "Balance", .5, "centro"), ("sw", "Reproducción sin pausas", True), ("r", "", "Pasos de volumen", "120 ›")]
    return head("Sonido") + lst(it, 30, 2) + foot("", "3 / 8")


def s_opcion():
    b = head("ReplayGain") + lst([("rad", "Desactivado", False), ("rad", "Por pista", False), ("rad", "Por álbum", True)], 30, 2) + line(112, 10, 230)
    txt = ["Iguala el volumen entre álbumes", "y respeta las diferencias entre", "las pistas de un mismo álbum.", "", "Necesita etiquetas ReplayGain", "en los archivos."]
    return b + "".join(t(12, 134 + i * 17, s, S, P["DIM"]) for i, s in enumerate(txt))


def s_eq():
    b = head("Ecualizador") + lst([("r", "", "Preajuste", "personalizado ›")], 30) + line(56, 10, 230)
    vals = [3, 2, 0, -1, -2, 0, 1, 3, 4, 2]
    labs = ["31", "", "125", "", "500", "", "2k", "", "8k", ""]
    b += line(160, 20, 220)
    for i, (v, lab) in enumerate(zip(vals, labs)):
        x, y = 30 + i * 20, 160 - v * 7
        if i == 7:
            b += sel(x - 9, 64, 18, 200)
        b += r(x - 1.5, 72, 3, 176, P["LINE"], 1.5) + r(x - 1.5, min(y, 160), 3, abs(160 - y), ACC, 1.5)
        b += f'<circle cx="{x}" cy="{y}" r="{6 if i == 7 else 4.5}" fill="{P["TXT"]}" stroke="{ACC}" stroke-width="1.5"/>' + t(x, 278, lab, S, P["DIM"], "middle")
    return b + foot("4 kHz · +3 dB", "8 / 10")


def s_bluetooth():
    it = [("sw", "Bluetooth", True), ("s", "Guardados"), ("r", "check", "Buds de Ale", "conectado", "a"), ("r", "", "Altavoz de la cocina"), ("r", "", "Coche"),
          ("s", "Disponibles", "buscando…"), ("r", "", "WH-1000XM5"), ("r", "", "JBL Flip 6")]
    return head("Bluetooth", True, ("play", "bt")) + lst(it, 30, 2) + foot("SBC · auriculares 70 %")


def s_pantalla():
    it = [("r", "", "Esquema de colores", "oscuro ›"), ("sl", "Brillo", .6, "60 %"), ("r", "", "Apagar la pantalla tras", "30 s ›"), ("r", "", "Pantalla de reposo", "reloj ›"),
          ("r", "", "Tamaño del texto", "normal ›"), ("sw", "Carátulas en las listas", True), ("sw", "Pie con detalles", True)]
    return head("Pantalla") + lst(it, 30, 1) + foot("", "2 / 7")


def s_controles():
    it = [("sw", "Índice al girar rápido", True), ("r", "", "Sensibilidad", "media ›"), ("sw", "Listas circulares", True), ("s", "Con la pantalla apagada"),
          ("r2", None, "Mantener volumen", "Cambia de pista"), ("sw", "Bloquear la rueda", True), ("sw", "OK pausa y reanuda", True), ("r", "", "Ver los gestos…", "", "l")]
    return head("Controles") + lst(it, 30, 0) + foot("", "1 / 7")


def s_bibl():
    it = [("r2", None, "Volver a leer la tarjeta", "Última lectura: hoy, 18:02"), ("r2", None, "Carpetas de música", "Toda la tarjeta"), ("sw", "Ignorar artículos", True),
          ("sw", "Agrupar recopilatorios", True), ("r2", None, "Al pulsar una pista", "Reproduce la lista desde ahí"), ("r", "", "Estadísticas de escucha…")]
    return head("Biblioteca") + lst(it, 30, 0) + foot("5.031 pistas", "1 / 6")


def s_acerca():
    b = head("Acerca de") + t(12, 56, "Corintia 0.1", T, weight=600) + t(12, 74, "Motor EchoPod · GPL-3.0", S, P["DIM"]) + line(82)
    it = [("r", "", "Tarjeta", "187 de 256 GB"), ("r", "", "Batería", "80 % · 3,92 V"), ("r", "", "Firmware", "DP3_V400"), ("r", "", "Pistas", "5.031"),
          ("r", "", "Actualizar desde la tarjeta…", "", "l"), ("r", "", "Licencias…"), ("r", "", "Restablecer…")]
    return b + lst(it, 82, 4) + foot("", "5 / 7")


def s_fecha():
    it = [("r", "", "Año", "2026"), ("r", "", "Mes", "12"), ("r", "", "Día", "‹ 28 ›"), ("r", "", "Hora", "21"), ("r", "", "Minuto", "40")]
    return head("Fecha y hora") + lst(it, 30, 2) + foot("Gira para cambiar, OK para fijar")


def s_estad():
    it = [("s", "Esta semana"), ("r", "", "Tiempo de escucha", "6 h 12 min"), ("r", "", "Pistas", "94"), ("s", "Lo más escuchado"), ("r2", 2, "Marea", "Costa Norte", "31"),
          ("r2", 4, "Mapas de agua", "La Hierba", "22"), ("r2", 1, "Domingo", "Manglar", "17")]
    return head("Estadísticas") + lst(it, 30, 4) + foot("Desde el 3 de diciembre", "3 / 5")


def s_nombre():
    b = head("Lista nueva") + r(8, 36, 224, 26, P["BG"], 3, f'stroke="{ACC}"') + t(14, 54, "Para corr", B) + r(76, 42, 1.5, 15, ACC)
    for i, k in enumerate(["⌫", "c", "d", "e", "f", "g", "␣", "✓"]):
        x = 22 + i * 28
        if k == "e":
            b += sel(x - 13, 67, 26, 28)
        b += t(x, 86, k, B, P["DIM"] if k in "⌫␣✓" else None, "middle", 600 if k == "e" else 400)
    b += line(100)
    return b + center(170, ["La pista se añadirá", "a la lista nueva."], S, P["DIM"]) + foot("✓ para crear la lista")


GROUPS = [
    ("Primer uso y estados", [
        ("Idioma", "Primer encendido.", s_idioma), ("Tutorial de gestos", "Cuatro tarjetas; se repite desde Controles.", s_tutorial),
        ("Lectura de la tarjeta", "Progreso, tiempo estimado y la opción de escuchar ya.", s_escaneo), ("Biblioteca vacía", "Qué pasa, qué hacer y un botón.", s_vacia),
        ("USB conectado", "Uso de la conexión y aviso para expulsar.", s_usb), ("Pantalla de reposo", "Al encender la pantalla. Opcional.", s_reposo),
        ("Mensajes en línea", "Error en rojo, aviso en naranja; siempre dos líneas.", s_mensajes), ("Energía", "Mantener Power 1 s.", s_energia)]),
    ("Biblioteca", [
        ("Inicio", "Lo que suena ocupa dos filas; el resto, una.", s_inicio), ("Artistas", "Diez filas exactas. Detalles a la izquierda del pie, posición a la derecha.", s_artistas),
        ("Artista", "Filas dobles con carátula de 40 px.", s_artista), ("Álbumes", "Cabecera de letra y cuatro filas dobles.", s_albumes),
        ("Álbum", "Cabecera de dos filas, dos acciones y las pistas.", s_album), ("Pistas", "Título arriba; artista y álbum debajo.", s_pistas),
        ("Géneros", "Total de álbumes a la derecha.", s_generos), ("Listas", "Favoritas y cola anterior arriba.", s_listas),
        ("Archivos", "Carpetas y archivos de la tarjeta.", s_archivos), ("Recientes", "Agrupados por fecha.", s_recientes),
        ("Índice de letras", "Solo letras: las vacías, atenuadas; el total de la elegida va en el título.", s_indice), ("Prefijos", "Segundo paso del índice.", s_prefijos),
        ("Buscar", "Teclado sin cifras; el total va en el pie.", s_buscar)]),
    ("Reproducción", [
        ("Reproduciendo", "Carátula de 168 px. La barra no lleva tirador porque aquí no se arrastra. OK siempre pausa.", s_grande),
        ("Con lista", "Girar la rueda abre la lista; Power vuelve a la vista grande. Sin temporizadores.", s_lista),
        ("En pausa", "Carátula atenuada, barra en gris e icono de pausa en la cabecera.", s_pausa),
        ("Sin carátula, por Bluetooth", "Marcador neutro; el icono de Bluetooth aparece en la cabecera.", s_bt),
        ("Ir a una posición", "El único sitio donde la barra lleva tirador.", s_posicion), ("Información", "Etiquetas y datos del archivo.", s_info),
        ("Volumen", "Ocupa el pie durante dos segundos; no tapa contenido.", s_volumen), ("Acciones de una pista", "Nueve como máximo, sin desplazamiento.", s_acc_pista),
        ("Acciones al reproducir", "Nueve, sin desplazamiento ni «Pausar»: ya lo hace OK.", s_acc_rep), ("Aviso con deshacer", "Ocupa la zona del pie, dos líneas.", s_aviso)]),
    ("Configuración", [
        ("Configurar", "Valor actual a la derecha.", s_config), ("Sonido", "Los deslizadores ocupan dos filas.", s_sonido), ("Opción única", "Con explicación.", s_opcion),
        ("Ecualizador", "Cinco etiquetas de frecuencia; la banda elegida, en el pie.", s_eq), ("Bluetooth", "Guardados y disponibles.", s_bluetooth),
        ("Pantalla", "Esquema, brillo y reposo.", s_pantalla), ("Controles", "Los valores largos pasan a la segunda línea.", s_controles),
        ("Biblioteca", "Lectura, orden y comportamiento.", s_bibl), ("Acerca de", "Estado, actualización y licencias.", s_acerca),
        ("Fecha y hora", "Una fila por campo; OK entra y la rueda cambia.", s_fecha), ("Estadísticas de escucha", "Desde Biblioteca. Solo lectura.", s_estad),
        ("Nombre de lista nueva", "El mismo teclado que Buscar, con ✓ para terminar.", s_nombre)]),
]

CRITICA = [
    ("Texto demasiado pequeño", "Había textos de 8 a 10 px. En esta pantalla un píxel mide 0,15 mm, así que esas letras tenían menos de 0,8 mm de altura de «x»: ilegibles a la distancia de la mano.", "Mínimo 12 px. Cuerpo de 14 px en todas las filas."),
    ("Dieciocho tamaños de letra", "De 8 a 56 px sin escala. Además, cada tamaño es una fuente más dentro del firmware.", "Cuatro tamaños: 12, 14, 18 y 44 (solo cifras)."),
    ("Diez alturas de fila", "Filas de 19, 20, 21, 22, 24, 26, 36, 37, 40 y 43 px según la pantalla.", "Una unidad de 26 px. Fila simple = 1, fila doble = 2, cabecera y pie = 30. Caben diez filas exactas."),
    ("La maqueta engañaba", "En el monitor las pantallas se ven más grandes que en el reproductor, y por eso el texto pequeño parecía correcto.", "Se añade una tira a tamaño real aproximado para juzgar la legibilidad."),
    ("La batería solo salía en Inicio", "En un reproductor portátil debe verse siempre.", "Batería fija en la cabecera de todas las páginas, con los iconos de estado a su izquierda."),
    ("La cabecera repetía el pie", "El contador «108 / 212» ocupaba la cabecera, donde compite con el título.", "El contador pasa al lado derecho del pie; los detalles, al izquierdo."),
    ("Un tirador que no se podía mover", "La barra de progreso tenía tirador, pero la rueda no arrastra ahí. Prometía algo falso.", "Barra sin tirador en Reproduciendo; con tirador solo en «Ir a una posición»."),
    ("El azul se usaba para adornar", "La etiqueta de formato iba en azul, que está reservado a selección, foco y progreso.", "Formato en gris. El azul queda para lo que está activo."),
    ("Reproduciendo cambiaba sola", "La lista aparecía y desaparecía con un temporizador de 5 s: el mismo defecto que ya había corregido en las filas expandibles.", "Girar abre la lista y Power la cierra. Nada se mueve sin que lo pidas."),
    ("Demasiado estado en Reproduciendo", "Aleatorio, repetir, volumen, ecualizador y salida a la vez, en letra diminuta.", "Solo se muestra lo que está activo, como icono en la cabecera. El volumen aparece al cambiarlo."),
    ("Acciones con catorce opciones", "Obligaba a leer y desplazar. Dos sobraban: «Reproducir ahora» y «Pausar» repiten lo que hace OK.", "Nueve como máximo, las que caben sin desplazar."),
    ("Etiquetas que chocaban con su valor", "«Mantener volumen · cambia pista», «Al pulsar una pista · reproduce la lista».", "Si la etiqueta y el valor no caben, el valor baja a la segunda línea."),
    ("Avisos que tapaban filas", "El volumen y las notificaciones flotaban sobre la lista.", "Ocupan la zona del pie, que es la única área transitoria."),
    ("Carátula con márgenes arbitrarios", "156 px con 42 de margen no respondía a ninguna medida.", "168 px: deja sitio justo para título, artista, barra y tiempos sobre el pie."),
    ("Peso de letra que cambiaba al seleccionar", "En algunas listas la fila elegida pasaba a negrita y el texto se movía.", "El cursor nunca cambia el peso. La seminegrita marca solo la pista que suena."),
    ("El bloqueo pedía dos pulsaciones", "Encender la pantalla y luego desbloquear.", "Pasa a ser una pantalla de reposo opcional; por defecto se vuelve a donde estabas."),
]

MEDIDAS = [
    ("Pantalla", "240 × 320 px · 36,6 × 48,8 mm · 0,15 mm por píxel"),
    ("Unidad", "26 px (4 mm): fila simple. Fila doble 52 px. Cabecera y pie 30 px"),
    ("Capacidad", "10 filas simples o 5 dobles entre cabecera y pie; nunca se muestra una fila cortada"),
    ("Márgenes", "10 px a los lados; 12 px el texto sin icono; barra de desplazamiento de 3 px"),
    ("Texto", "12 px secundario · 14 px cuerpo · 14 px seminegrita títulos · 18 px seminegrita destacados · 44 px cifras"),
    ("Altura de la «x»", "14 px ≈ 1,1 mm · 12 px ≈ 1,0 mm"),
    ("Iconos", "16 px, trazo de 1,4 px"),
    ("Carátulas", "40 px en filas dobles · 62 px en la vista con lista · 168 px en Reproduciendo"),
    ("Selección", "Azul al 30 % con borde de 1 px, esquinas de 5 px, a 4 px del borde"),
    ("Controles", "Interruptor 28 × 14 px · opción 12 px · barra 4 px · tirador 14 px"),
]

CSS = """
body{margin:0;padding:32px;background:#232629;color:#eff0f1;font-family:"Noto Sans",Inter,system-ui,sans-serif;line-height:1.5}
h1{margin:0 0 4px;font-size:28px;font-weight:600} h2{margin:44px 0 12px;font-size:20px;font-weight:600}
.lema{margin:0 0 8px;font-size:15.5px;color:#bdc3c7;max-width:880px}
.fila{display:flex;flex-wrap:wrap;gap:26px 24px;margin-top:18px;align-items:flex-start}
figure{margin:0;width:216px} figure svg{width:216px;height:288px;display:block;border-radius:7px;box-shadow:0 0 0 6px #4d5358}
figure.real{width:138px} figure.real svg{width:138px;height:184px;border-radius:4px;box-shadow:0 0 0 4px #4d5358}
figcaption{margin-top:15px;font-size:12.5px;color:#bdc3c7;line-height:1.4} figcaption b{display:block;font-size:13.5px;color:#fcfcfc}
svg text{font-family:"Noto Sans",Inter,system-ui,sans-serif}
table{border-collapse:collapse;font-size:13.5px;max-width:1160px} td,th{text-align:left;padding:7px 20px 7px 0;border-bottom:1px solid #40464c;vertical-align:top}
th{color:#a1a9b1;font-weight:600} td:first-child{color:#fcfcfc;font-weight:600}
"""


def fig(title, cap, fn, cls=""):
    return f'<figure class="{cls}"><svg viewBox="0 0 240 320">{r(0, 0, 240, 320, P["BG"])}{fn()}</svg><figcaption><b>{title}</b>{cap}</figcaption></figure>'


n = 0
secs = ""
for gname, items in GROUPS:
    figs = ""
    for title, cap, fn in items:
        n += 1
        figs += fig(f"{n}. {title}", cap, fn)
    secs += f'<h2>{gname}</h2><div class="fila">{figs}</div>'

real = "".join(fig(tl, "", fn, "real") for tl, fn in [("Inicio", s_inicio), ("Artistas", s_artistas), ("Reproduciendo", s_grande), ("Con lista", s_lista)])
tabla = lambda rows, heads: "<table><tr>" + "".join(f"<th>{h}</th>" for h in heads) + "</tr>" + "".join("<tr>" + "".join(f"<td>{c}</td>" for c in row) + "</tr>" for row in rows) + "</table>"

HTML = f"""<!DOCTYPE html><html lang="es"><head><meta charset="utf-8"><title>Corintia: segunda iteración</title><style>{CSS}</style></head><body>
<h1>Corintia <span style="font-size:14px;font-weight:400;color:#a1a9b1">segunda iteración · crítica de medidas y las {n} pantallas rehechas</span></h1>
<p class="lema">Revisión sin concesiones de tamaños, proporciones y coherencia. Todas las pantallas están redibujadas sobre una sola retícula y una sola escala de texto.</p>

<h2>Crítica: {len(CRITICA)} defectos y su corrección</h2>
{tabla(CRITICA, ["Defecto", "Por qué era un defecto", "Corrección"])}

<h2>Sistema de medidas</h2>
{tabla(MEDIDAS, ["Elemento", "Valor"])}

<h2>Tamaño real aproximado</h2>
<p class="lema" style="font-size:14px">Así de grande se ve en el reproductor si tu monitor es de 96 puntos por pulgada. Si aquí cuesta leer, en la mano también.</p>
<div class="fila">{real}</div>

<h2>Gestos</h2>
{tabla([("Rueda", "Mueve el cursor; girar rápido abre el índice. En Reproduciendo, abre la lista", "Bloqueada"), ("OK", "Abre o reproduce. En Reproduciendo, pausa", "Pausa y reanuda"),
        ("Mantener OK", "Acciones del elemento", "Nada"), ("Power (toque)", "Atrás; en Inicio, apaga la pantalla", "Enciende la pantalla"),
        ("Power (mantener 1 s)", "Menú de energía", "Menú de energía"), ("Vol + / Vol −", "Volumen; mantener lo ajusta seguido", "Volumen; mantener cambia de pista")],
       ["Control", "Pantalla encendida", "Pantalla apagada"])}
{secs}
</body></html>"""

Path(__file__).with_name("pantallas.html").write_text(HTML, encoding="utf-8")
print(n, len(HTML))
