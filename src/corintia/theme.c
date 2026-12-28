#include "corintia/theme.h"

/* Valores de los esquemas Breeze Dark y Breeze Light de KDE; docs/colores.md dice cuales
 * y donde Corintia se aparta a proposito. */
static const Palette DARK = {
    .view = COLOR_RGB(0x14, 0x16, 0x18),
    .header = COLOR_RGB(0x29, 0x2c, 0x30),
    .panel = COLOR_RGB(0x20, 0x23, 0x26),
    .line = COLOR_RGB(0x40, 0x46, 0x4c),
    .text = COLOR_RGB(0xfc, 0xfc, 0xfc),
    .dim = COLOR_RGB(0xa1, 0xa9, 0xb1),
    .off = COLOR_RGB(0x56, 0x5c, 0x63),
    .accent = COLOR_RGB(0x3d, 0xae, 0xe9),
    .warning = COLOR_RGB(0xf6, 0x74, 0x00),
    .error = COLOR_RGB(0xda, 0x44, 0x53),
    .hires = COLOR_RGB(0xc9, 0xa2, 0x27),
    .hires_ink = COLOR_RGB(0xe2, 0xc2, 0x4f),
    .lossless = COLOR_RGB(0x2e, 0x9e, 0x5b),
    .lossless_ink = COLOR_RGB(0x5f, 0xcf, 0x8a),
};

static const Palette LIGHT = {
    .view = COLOR_RGB(0xff, 0xff, 0xff),
    .header = COLOR_RGB(0xde, 0xe0, 0xe2),
    .panel = COLOR_RGB(0xef, 0xf0, 0xf1),
    .line = COLOR_RGB(0xbc, 0xc0, 0xc4),
    .text = COLOR_RGB(0x23, 0x26, 0x29),
    .dim = COLOR_RGB(0x5d, 0x64, 0x6b),
    .off = COLOR_RGB(0xa6, 0xab, 0xb0),
    .accent = COLOR_RGB(0x1d, 0x8f, 0xd1),
    .warning = COLOR_RGB(0xc3, 0x5a, 0x00),
    .error = COLOR_RGB(0xc0, 0x2b, 0x3b),
    .hires = COLOR_RGB(0xc9, 0xa2, 0x27),
    .hires_ink = COLOR_RGB(0x7a, 0x5c, 0x00),
    .lossless = COLOR_RGB(0x2e, 0x9e, 0x5b),
    .lossless_ink = COLOR_RGB(0x1c, 0x6b, 0x3c),
};

/* Sin valor inicial a proposito: en el aparato las variables con valor inicial no caben. */
static bool use_light;

const Palette *theme_palette(void)
{
    return use_light ? &LIGHT : &DARK;
}

void theme_use_light(bool light)
{
    use_light = light;
}
