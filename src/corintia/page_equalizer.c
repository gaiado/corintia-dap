#include <stddef.h>

#include "core/string_builder.h"
#include "corintia/chrome.h"
#include "corintia/lang.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/text.h"
#include "corintia/theme.h"

/* Ecualizador: los ajustes de fabrica del motor y uno propio de siete bandas.
 * OK en «Ajuste» pasa al siguiente; OK en una banda entra a cambiarla (la rueda sube y baja
 * de decibelio en decibelio) y OK otra vez la fija. `subject` es 1 mientras se cambia. */
enum {
    ROW_PRESET_TITLE,
    ROW_PRESET,
    ROW_BANDS_TITLE,
    ROW_FIRST_BAND,
    EQUALIZER_ROWS = ROW_FIRST_BAND + EQUALIZER_CUSTOM_BANDS,
    HERTZ_PER_KILOHERTZ = 1000
};

static const char *const PRESETS[] = {"Plano", "Retro", "Graves", "Heavy",
                                      "Pop",   "Jazz",  "Único",  "Propio"};

static EqualizerChoice *choice(void)
{
    return &services.equalizer.choice;
}

const char *equalizer_preset_name(void)
{
    return choice()->preset <= EQUALIZER_PRESET_CUSTOM ? tr(PRESETS[choice()->preset])
                                                       : tr("Archivo");
}

static int equalizer_count(const void *context)
{
    (void)context;
    return EQUALIZER_ROWS;
}

static void band_row(const PageState *state, int index, Row *row)
{
    int band = index - ROW_FIRST_BAND;
    bool editing = state->subject != 0 && index == state->list.cursor;
    int gain = choice()->custom_gains[band];
    uint32_t hertz = EQUALIZER_CUSTOM_FREQUENCIES[band];
    *row = row_blank(ROW_SIMPLE);
    row->dimmed = choice()->preset != EQUALIZER_PRESET_CUSTOM;
    StringBuilder label = string_builder_make(row->label, sizeof row->label);
    string_builder_append_unsigned(
        &label, hertz >= HERTZ_PER_KILOHERTZ ? hertz / HERTZ_PER_KILOHERTZ : hertz);
    string_builder_append(&label, hertz >= HERTZ_PER_KILOHERTZ ? " kHz" : " Hz");
    StringBuilder value = string_builder_make(row->value, sizeof row->value);
    string_builder_append(&value, editing ? "‹ " : "");
    string_builder_append(&value, gain > 0 ? "+" : gain < 0 ? "−" : "");
    string_builder_append_unsigned(&value, (uint32_t)(gain < 0 ? -gain : gain));
    string_builder_append(&value, editing ? " dB ›" : " dB");
}

static void equalizer_row(const void *context, int index, Row *row)
{
    const PageState *state = context;
    switch (index) {
    case ROW_PRESET_TITLE:
        *row = row_blank(ROW_SECTION);
        text_copy(row->label, sizeof row->label, tr("Ajuste"));
        break;
    case ROW_PRESET:
        *row = row_blank(ROW_SIMPLE);
        text_copy(row->label, sizeof row->label, tr("Ajuste"));
        text_copy(row->value, sizeof row->value, equalizer_preset_name());
        break;
    case ROW_BANDS_TITLE:
        *row = row_blank(ROW_SECTION);
        text_copy(row->label, sizeof row->label, tr("Bandas del ajuste propio"));
        break;
    default:
        band_row(state, index, row);
        break;
    }
}

static ListModel model_of(const PageState *state)
{
    return (ListModel){equalizer_count, equalizer_row, state};
}

static void equalizer_enter(PageState *state)
{
    list_reset(&state->list, model_of(state));
}

static void equalizer_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    list_prepare(&view->list, &state->list, model_of(state), area);
    text_copy(view->footer, sizeof view->footer,
              state->subject != 0 ? tr("Gira para cambiar, OK para fijar")
                                  : tr("OK cambia el valor"));
}

static void apply(void)
{
    (void)equalizer_store_apply(&services.equalizer);
    (void)equalizer_store_save(&services.equalizer);
}

static void turn_band(int band, int direction)
{
    int gain = choice()->custom_gains[band] + direction;
    gain = gain > EQUALIZER_GAIN_MAX_DB ? EQUALIZER_GAIN_MAX_DB : gain;
    gain = gain < EQUALIZER_GAIN_MIN_DB ? EQUALIZER_GAIN_MIN_DB : gain;
    choice()->custom_gains[band] = (int8_t)gain;
    (void)equalizer_store_apply(&services.equalizer);
}

static void press(PageState *state)
{
    if (state->list.cursor == ROW_PRESET) {
        /* De Plano a Propio; las curvas de archivo no se eligen desde aqui. */
        choice()->preset =
            (EqualizerPreset)((choice()->preset + 1) % (EQUALIZER_PRESET_CUSTOM + 1));
        apply();
        return;
    }
    if (state->subject != 0) {
        apply();
    } else {
        /* Tocar una banda es pedir el ajuste propio. */
        choice()->preset = EQUALIZER_PRESET_CUSTOM;
    }
    state->subject = !state->subject;
}

static void equalizer_input(PageState *state, InputAction action)
{
    switch (action.kind) {
    case INPUT_TURN:
        if (state->subject != 0) {
            turn_band(state->list.cursor - ROW_FIRST_BAND, action.direction);
        } else {
            list_move(&state->list, model_of(state), action.direction);
        }
        break;
    case INPUT_OK:
        press(state);
        break;
    case INPUT_BACK:
        if (state->subject != 0) {
            apply();
            state->subject = 0;
        } else {
            (void)nav_back();
        }
        break;
    default:
        break;
    }
}

static void equalizer_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    chrome_header(canvas, tr("Ecualizador"), true);
    list_draw(&view->list, canvas);
    chrome_footer(canvas, view->footer, NULL);
}

const PageClass PAGE_EQUALIZER = {equalizer_enter, equalizer_prepare, equalizer_input,
                                  equalizer_draw};
