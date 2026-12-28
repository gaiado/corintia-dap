#pragma once

#include "corintia/fonts.h"
#include "gfx/color.h"
#include "hal/display.h"

/* Sistema de medidas y colores de Corintia (diseno/pantallas.html, «Sistema de medidas»).
 * Ningun otro archivo escribe medidas o colores a mano. */
enum {
    SCREEN_WIDTH = HAL_DISPLAY_SHORT_SIDE,
    SCREEN_HEIGHT = HAL_DISPLAY_LONG_SIDE,
    STRIP_HEIGHT = 16,

    HEADER_HEIGHT = 30,
    FOOTER_HEIGHT = 30,
    ROW_HEIGHT = 26,
    ROW_DOUBLE_HEIGHT = 2 * ROW_HEIGHT,
    CONTENT_TOP = HEADER_HEIGHT,
    CONTENT_HEIGHT = SCREEN_HEIGHT - HEADER_HEIGHT - FOOTER_HEIGHT,
    FOOTER_TOP = SCREEN_HEIGHT - FOOTER_HEIGHT,

    MARGIN = 10,
    TEXT_INSET = 12,
    ICON_GAP = 8,
    SELECTION_INSET = 4,
    SELECTION_RADIUS = 4,
    SCROLLBAR_WIDTH = 3,
    SCROLLBAR_SPACE = 9,
    PROGRESS_HEIGHT = 4,

    COVER_ROW = 40,
    COVER_STRIP = 56,
    COVER_LARGE = 168,

    ALPHA_SELECTION = 5, /* de 15 */
    ALPHA_SCRIM = 9
};

#define COLOR_VIEW COLOR_RGB(0x1b, 0x1e, 0x20)
#define COLOR_HEADER COLOR_RGB(0x31, 0x36, 0x3b)
#define COLOR_PANEL COLOR_RGB(0x2a, 0x2e, 0x32)
#define COLOR_LINE COLOR_RGB(0x40, 0x46, 0x4c)
#define COLOR_TEXT COLOR_RGB(0xfc, 0xfc, 0xfc)
#define COLOR_DIM COLOR_RGB(0xa1, 0xa9, 0xb1)
#define COLOR_OFF COLOR_RGB(0x56, 0x5c, 0x63)
#define COLOR_ACCENT COLOR_RGB(0x3d, 0xae, 0xe9)
#define COLOR_WARNING COLOR_RGB(0xf6, 0x74, 0x00)
#define COLOR_ERROR COLOR_RGB(0xda, 0x44, 0x53)
#define COLOR_BLACK COLOR_RGB(0x00, 0x00, 0x00)

/* Los cuatro tamanos de texto del diseno. */
#define FONT_SMALL (&FONT_CORINTIA_REGULAR_12)
#define FONT_BODY (&FONT_CORINTIA_REGULAR_14)
#define FONT_STRONG (&FONT_CORINTIA_SEMIBOLD_14)
#define FONT_TITLE (&FONT_CORINTIA_SEMIBOLD_18)
#define FONT_DIGITS (&FONT_CORINTIA_DIGITS_44)
