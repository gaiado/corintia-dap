#pragma once

#include <stdbool.h>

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

    ALPHA_SELECTION = 5, /* de 15 */
    ALPHA_SCRIM = 9
};

/* Colores: esquema Breeze oscuro o claro. Se leen de la paleta en uso. */
typedef struct Palette {
    Color view;   /* fondo de las listas */
    Color header; /* cabecera y avisos */
    Color panel;  /* pie y hojas */
    Color line;   /* separadores */
    Color text;
    Color dim; /* texto secundario */
    Color off; /* controles apagados y texto inactivo */
    Color accent;
    Color warning;
    Color error;
    /* Calidad del sonido en Reproduciendo: relleno de la etiqueta y tinta sobre el fondo. */
    Color hires;
    Color hires_ink;
    Color lossless;
    Color lossless_ink;
} Palette;

const Palette *theme_palette(void);
void theme_use_light(bool light);

#define COLOR_VIEW (theme_palette()->view)
#define COLOR_HEADER (theme_palette()->header)
#define COLOR_PANEL (theme_palette()->panel)
#define COLOR_LINE (theme_palette()->line)
#define COLOR_TEXT (theme_palette()->text)
#define COLOR_DIM (theme_palette()->dim)
#define COLOR_OFF (theme_palette()->off)
#define COLOR_ACCENT (theme_palette()->accent)
#define COLOR_WARNING (theme_palette()->warning)
#define COLOR_ERROR (theme_palette()->error)
#define COLOR_HIRES (theme_palette()->hires)
#define COLOR_HIRES_INK (theme_palette()->hires_ink)
#define COLOR_LOSSLESS (theme_palette()->lossless)
#define COLOR_LOSSLESS_INK (theme_palette()->lossless_ink)
/* Fijos en los dos esquemas: el velo y lo que se pinta sobre el. */
#define COLOR_BLACK COLOR_RGB(0x00, 0x00, 0x00)
#define COLOR_WHITE COLOR_RGB(0xfc, 0xfc, 0xfc)

/* Los cuatro tamanos de texto del diseno. */
#define FONT_SMALL (&FONT_CORINTIA_REGULAR_12)
#define FONT_BODY (&FONT_CORINTIA_REGULAR_14)
#define FONT_STRONG (&FONT_CORINTIA_SEMIBOLD_14)
#define FONT_TITLE (&FONT_CORINTIA_SEMIBOLD_18)
#define FONT_DIGITS (&FONT_CORINTIA_DIGITS_44)
