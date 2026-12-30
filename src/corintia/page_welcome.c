#include <stddef.h>

#include "corintia/chrome.h"
#include "corintia/controls.h"
#include "corintia/draw.h"
#include "corintia/lang.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/store.h"
#include "corintia/theme.h"

/* Bienvenida: se ve una sola vez y ensena los gestos. OK la cierra para siempre. */
typedef struct Gesture {
    const char *control;
    const char *effect;
} Gesture;

static const Gesture GESTURES[] = {
    {"Rueda", "mueve el cursor"}, {"Giro rápido", "salta por letras"},
    {"OK", "abre o reproduce"},   {"Mantener OK", "vuelve atrás"},
    {"Mantener más", "acciones"}, {"Mantener Power", "menú rápido"},
    {"Vol + y −", "volumen"},     {"Mantener Vol", "cambia de pista"},
};

/* Las dos filas que dependen de lo elegido en Configurar > Controles. */
enum {
    HOLD_ROW = 3,
    OTHER_ROW = 4,
    VOLUME_HOLD_ROW = 7
};

/* El toque de Power cuando no hay acciones. */
static const Gesture POWER_SLEEPS = {"Power", "apaga la pantalla"};

/* La ultima fila, cuando mantener Vol no cambia de pista. */
static const Gesture VOLUME_REPEATS = {"Mantener Vol", "volumen seguido"};

static Gesture gesture_at(int index)
{
    bool back_on_hold = controls_back() == CONTROL_HOLD_OK;
    if (index == HOLD_ROW) {
        return (Gesture){"Mantener OK", back_on_hold ? "vuelve atrás" : "acciones"};
    }
    if (index == VOLUME_HOLD_ROW && !store.options[STORE_VOLUME_SKIPS]) {
        return VOLUME_REPEATS;
    }
    if (index == OTHER_ROW && !controls_ladder()) {
        return controls_actions() == CONTROL_NONE ? POWER_SLEEPS
                                                  : (Gesture){"Power", back_on_hold ? "acciones" : "vuelve atrás"};
    }
    return GESTURES[index];
}

enum {
    GESTURE_COUNT = sizeof GESTURES / sizeof GESTURES[0],
    TITLE_TOP = HEADER_HEIGHT + 10,
    GESTURES_TOP = TITLE_TOP + 34,
    EFFECT_LEFT = 130
};

/* `subject` es el paso: primero el idioma, luego los gestos. */
enum {
    STEP_LANGUAGE,
    STEP_GESTURES,
    STEP_REVIEW = WELCOME_REVIEW,   /* desde Configurar: solo los gestos */
    STEP_PICK = WELCOME_LANGUAGE,   /* desde Configurar: solo el idioma */
    LANGUAGE_ROWS_TOP = TITLE_TOP + 40
};

static void welcome_prepare(PageState *state, PageView *view)
{
    (void)state;
    (void)view;
}

static void finish(void)
{
    WallCivil now;
    services_apply_settings();
    store_set_welcomed();
    (void)nav_back();
    if (!clock_store_now(&services.clock, services.now_ms, &now)) {
        nav_push(&PAGE_CLOCK, (PageState){0});
    }
}

static void welcome_input(PageState *state, InputAction action)
{
    if (state->subject == STEP_PICK && (action.kind == INPUT_OK || action.kind == INPUT_BACK)) {
        services_apply_settings();
        (void)nav_back();
        return;
    }
    if (state->subject == STEP_LANGUAGE || state->subject == STEP_PICK) {
        if (action.kind == INPUT_TURN) {
            lang_choose((lang_index() + lang_count() + action.direction) % lang_count());
        } else if (action.kind == INPUT_OK) {
            state->subject = STEP_GESTURES;
        }
        return;
    }
    if (state->subject == STEP_REVIEW) {
        if (action.kind == INPUT_OK || action.kind == INPUT_BACK) {
            (void)nav_back();
        }
        return;
    }
    if (action.kind == INPUT_OK) {
        finish();
    } else if (action.kind == INPUT_BACK) {
        state->subject = STEP_LANGUAGE;
    }
}

static void draw_language(Canvas *canvas, bool pick)
{
    draw_text(canvas, FONT_TITLE, COLOR_TEXT, MARGIN, TITLE_TOP, "Idioma · Language");
    for (int index = 0; index < lang_count(); index++) {
        int top = LANGUAGE_ROWS_TOP + index * ROW_HEIGHT;
        if (index == lang_index()) {
            draw_selection(canvas, (Rect){SELECTION_INSET, top + 1,
                                          SCREEN_WIDTH - 2 * SELECTION_INSET, ROW_HEIGHT - 2});
        }
        draw_text(canvas, FONT_BODY, COLOR_TEXT, TEXT_INSET,
                  draw_centred_top(FONT_BODY, top, ROW_HEIGHT), lang_name(index));
    }
    chrome_footer(canvas, pick ? tr("OK para volver") : tr("OK para seguir"), pick ? NULL : "1 / 2");
}

static void welcome_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)view;
    chrome_header(canvas, "Corintia", false);
    if (state->subject == STEP_LANGUAGE || state->subject == STEP_PICK) {
        draw_language(canvas, state->subject == STEP_PICK);
        return;
    }
    draw_text(canvas, FONT_TITLE, COLOR_TEXT, MARGIN, TITLE_TOP, tr("Así se maneja"));
    for (int index = 0; index < GESTURE_COUNT; index++) {
        int top = GESTURES_TOP + index * ROW_HEIGHT;
        draw_text(canvas, FONT_STRONG, COLOR_TEXT, MARGIN,
                  draw_centred_top(FONT_STRONG, top, ROW_HEIGHT), tr(gesture_at(index).control));
        draw_text(canvas, FONT_SMALL, COLOR_DIM, EFFECT_LEFT,
                  draw_centred_top(FONT_SMALL, top, ROW_HEIGHT), tr(gesture_at(index).effect));
    }
    bool review = state->subject == STEP_REVIEW;
    chrome_footer(canvas, review ? tr("OK para volver") : tr("OK para empezar"),
                  review ? NULL : "2 / 2");
}

const PageClass PAGE_WELCOME = {NULL, welcome_prepare, welcome_input, welcome_draw};
