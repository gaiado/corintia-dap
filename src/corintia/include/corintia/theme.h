#pragma once

#include "gfx/color.h"
#include "hal/display.h"

/* Medidas y colores de Corintia. Ver la tabla «Sistema de medidas» de diseno/pantallas.html. */
enum {
    SCREEN_WIDTH = HAL_DISPLAY_SHORT_SIDE,
    SCREEN_HEIGHT = HAL_DISPLAY_LONG_SIDE,
    STRIP_HEIGHT = 16,
    HEADER_HEIGHT = 30,
    FOOTER_HEIGHT = 30,
    ROW_HEIGHT = 26,
    MARGIN = 10,
    TEXT_INSET = 12,
    SELECTION_INSET = 4,
    SELECTION_ALPHA = 5 /* de 15: un 30 % */
};

#define COLOR_VIEW COLOR_RGB(0x1b, 0x1e, 0x20)
#define COLOR_HEADER COLOR_RGB(0x31, 0x36, 0x3b)
#define COLOR_PANEL COLOR_RGB(0x2a, 0x2e, 0x32)
#define COLOR_LINE COLOR_RGB(0x40, 0x46, 0x4c)
#define COLOR_TEXT COLOR_RGB(0xfc, 0xfc, 0xfc)
#define COLOR_DIM COLOR_RGB(0xa1, 0xa9, 0xb1)
#define COLOR_ACCENT COLOR_RGB(0x3d, 0xae, 0xe9)
