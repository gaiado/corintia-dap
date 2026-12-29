#!/usr/bin/env python3
"""Render de la funda deslizante del Neo para el sitio web.

    python3 tools/web_funda.py base.stl tapa.stl web/img/funda

Dibuja los dos STL (binarios, en milímetros y en las mismas coordenadas) dos veces: por detrás
con la tapa a medio deslizar (funda.png) y cerrada por delante (funda-frente.png), sobre fondo
transparente para que sirvan en el modo claro y en el oscuro. Es un
trazador pequeño hecho aquí: proyección en perspectiva, memoria de profundidad y sombreado por
cara con dos luces. Necesita numpy y Pillow.
"""
import struct
import sys

import numpy as np
from PIL import Image, ImageFilter

SIZE = 1200          # lado de la imagen final
SCALE = 3            # se dibuja SCALE veces mayor y se reduce: bordes suaves
SLIDE = 34.0         # milímetros que asoma la tapa en la vista abierta
BASE_COLOR = (0.47, 0.50, 0.54)
LID_COLOR = (0.24, 0.68, 0.91)


def load(path):
    data = open(path, "rb").read()
    count = struct.unpack("<I", data[80:84])[0]
    kind = np.dtype([("n", "<f4", 3), ("v", "<f4", (3, 3)), ("a", "<u2")])
    return np.frombuffer(data, dtype=kind, count=count, offset=84)["v"].astype(np.float64)


def camera(eye, target):
    forward = target - eye
    forward /= np.linalg.norm(forward)
    right = np.cross(forward, (0.0, 0.0, 1.0))
    right /= np.linalg.norm(right)
    return right, np.cross(right, forward), forward


def render(base, lid, slide, front, target):
    lid = lid + (0.0, slide, 0.0)
    if front:
        # Se le da la vuelta: la cara de la pantalla y la rueda queda hacia arriba.
        base, lid = (part * (-1.0, 1.0, -1.0) for part in (base, lid))
    triangles = np.concatenate([base, lid])
    colors = np.concatenate([np.tile(BASE_COLOR, (len(base), 1)), np.tile(LID_COLOR, (len(lid), 1))])

    center = (triangles.reshape(-1, 3).min(0) + triangles.reshape(-1, 3).max(0)) / 2
    eye = center + (np.array((-120.0, -150.0, 230.0)) if front else np.array((150.0, 170.0, 190.0)))
    right, up, forward = camera(eye, center)
    relative = triangles - eye
    depth = relative @ forward
    focal = 2.9
    x = (relative @ right) / depth * focal
    y = (relative @ up) / depth * focal
    side = SIZE * SCALE
    px = (x * 0.5 + 0.5) * side
    py = (0.5 - y * 0.5) * side

    normals = np.cross(triangles[:, 1] - triangles[:, 0], triangles[:, 2] - triangles[:, 0])
    normals /= np.maximum(np.linalg.norm(normals, axis=1, keepdims=True), 1e-12)
    key = np.array((0.35, 0.45, 0.82)); key /= np.linalg.norm(key)
    fill = np.array((-0.7, 0.2, 0.3)); fill /= np.linalg.norm(fill)
    facing = np.einsum("ij,ij->i", normals, eye - triangles[:, 0])
    light = 0.30 + 0.62 * np.clip(normals @ key, 0, 1) + 0.16 * np.clip(normals @ fill, 0, 1)
    shade = np.clip(colors * light[:, None], 0, 1)

    image = np.zeros((side, side, 3))
    alpha = np.zeros((side, side))
    zbuffer = np.full((side, side), np.inf)
    for index in np.nonzero(facing > 0)[0]:
        ax, bx, cx = px[index]; ay, by, cy = py[index]
        left, top = int(max(min(ax, bx, cx), 0)), int(max(min(ay, by, cy), 0))
        rightmost, bottom = int(min(max(ax, bx, cx) + 1, side)), int(min(max(ay, by, cy) + 1, side))
        if left >= rightmost or top >= bottom:
            continue
        area = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay)
        if abs(area) < 1e-9:
            continue
        gx, gy = np.meshgrid(np.arange(left, rightmost) + 0.5, np.arange(top, bottom) + 0.5)
        w0 = ((bx - gx) * (cy - gy) - (cx - gx) * (by - gy)) / area
        w1 = ((cx - gx) * (ay - gy) - (ax - gx) * (cy - gy)) / area
        w2 = 1 - w0 - w1
        z = w0 * depth[index, 0] + w1 * depth[index, 1] + w2 * depth[index, 2]
        window = zbuffer[top:bottom, left:rightmost]
        inside = (w0 >= 0) & (w1 >= 0) & (w2 >= 0) & (z < window)
        window[inside] = z[inside]
        image[top:bottom, left:rightmost][inside] = shade[index]
        alpha[top:bottom, left:rightmost][inside] = 1

    # Aristas: donde la profundidad salta, una línea oscura fina que separa las piezas.
    finite = np.where(np.isinf(zbuffer), 0, zbuffer)
    jump = np.abs(np.diff(finite, axis=0, prepend=finite[:1])) + np.abs(np.diff(finite, axis=1, prepend=finite[:, :1]))
    image *= (1 - 0.45 * np.clip((jump - 0.6) / 2.0, 0, 1) * alpha)[..., None]

    rgba = np.dstack([image, alpha])
    picture = Image.fromarray((rgba * 255).astype(np.uint8), "RGBA").resize((SIZE, SIZE), Image.LANCZOS)

    # Sombra en el suelo: la silueta de la base proyectada en z mínimo, difuminada.
    floor = triangles.reshape(-1, 3).copy()
    floor[:, 2] = triangles.reshape(-1, 3)[:, 2].min()
    floor += (4.0, -3.0, 0.0)
    rel = floor - eye
    fd = rel @ forward
    fx = ((rel @ right) / fd * focal * 0.5 + 0.5) * SIZE
    fy = (0.5 - (rel @ up) / fd * focal * 0.5) * SIZE
    shadow = Image.new("L", (SIZE, SIZE), 0)
    from PIL import ImageDraw
    draw = ImageDraw.Draw(shadow)
    for tri in range(len(triangles)):
        draw.polygon([(fx[tri * 3 + k], fy[tri * 3 + k]) for k in range(3)], fill=70)
    shadow = shadow.filter(ImageFilter.GaussianBlur(22))
    under = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    under.putalpha(shadow)
    under.alpha_composite(picture)
    box = under.getbbox()
    under.crop(box).save(target, optimize=True)
    print("funda:", target, under.crop(box).size)


def main():
    base, lid = load(sys.argv[1]), load(sys.argv[2])
    render(base, lid, SLIDE, False, sys.argv[3] + "/funda.png")
    render(base, lid, 0.0, True, sys.argv[3] + "/funda-frente.png")


if __name__ == "__main__":
    main()
