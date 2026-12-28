#include <stddef.h>

#include "corintia/chrome.h"
#include "corintia/draw.h"
#include "corintia/page.h"
#include "corintia/store.h"
#include "corintia/theme.h"

/* Bienvenida: se ve una sola vez y ensena los gestos. OK la cierra para siempre. */
typedef struct Gesture {
    const char *control;
    const char *effect;
} Gesture;

static const Gesture GESTURES[] = {
    {"Rueda", "mueve el cursor"}, {"Giro rápido", "salta por letras"},
    {"OK", "abre o reproduce"},   {"Mantener OK", "más acciones"},
    {"Power", "vuelve atrás"},    {"Mantener Power", "apagar"},
    {"Vol + y −", "volumen"},     {"Mantener Vol", "cambia de pista"},
};

enum {
    GESTURE_COUNT = sizeof GESTURES / sizeof GESTURES[0],
    TITLE_TOP = HEADER_HEIGHT + 10,
    GESTURES_TOP = TITLE_TOP + 34,
    EFFECT_LEFT = 130
};

static void welcome_prepare(PageState *state, PageView *view)
{
    (void)state;
    (void)view;
}

static void welcome_input(PageState *state, InputAction action)
{
    (void)state;
    if (action.kind == INPUT_OK || action.kind == INPUT_BACK) {
        store_set_welcomed();
        (void)nav_back();
    }
}

static void welcome_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    (void)view;
    chrome_header(canvas, "Corintia", false);
    draw_text(canvas, FONT_TITLE, COLOR_TEXT, MARGIN, TITLE_TOP, "Así se maneja");
    for (int index = 0; index < GESTURE_COUNT; index++) {
        int top = GESTURES_TOP + index * ROW_HEIGHT;
        draw_text(canvas, FONT_STRONG, COLOR_TEXT, MARGIN,
                  draw_centred_top(FONT_STRONG, top, ROW_HEIGHT), GESTURES[index].control);
        draw_text(canvas, FONT_SMALL, COLOR_DIM, EFFECT_LEFT,
                  draw_centred_top(FONT_SMALL, top, ROW_HEIGHT), GESTURES[index].effect);
    }
    chrome_footer(canvas, "OK para empezar", NULL);
}

const PageClass PAGE_WELCOME = {NULL, welcome_prepare, welcome_input, welcome_draw};
