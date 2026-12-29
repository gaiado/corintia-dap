#include <stddef.h>

#include "core/string_builder.h"
#include "corintia/chrome.h"
#include "corintia/lang.h"
#include "corintia/notice.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/text.h"
#include "corintia/theme.h"
#include "engine/equalizer_files.h"

/* Ecualizador: los ajustes de fabrica del motor, uno propio de siete bandas y las curvas
 * parametricas de la tarjeta: hasta ocho archivos .txt en la carpeta EQ, en el formato de
 * Equalizer APO (el ParametricEQ.txt de AutoEQ), que lee el motor.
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
    static char stem[EQUALIZER_PRESET_NAME_CAPACITY];
    if (choice()->preset <= EQUALIZER_PRESET_CUSTOM) {
        return tr(PRESETS[choice()->preset]);
    }
    /* El archivo se llama por su nombre, sin el .txt. */
    text_copy(stem, equalizer_files_stem_length(choice()->preset_name) + 1,
              choice()->preset_name);
    return stem;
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

/* De Plano a Propio, despues los archivos de la tarjeta, y vuelta a Plano. Un archivo que
 * no se entiende se salta y se avisa. */
static void next_preset(void)
{
    static EqualizerFileList files;
    char name[EQUALIZER_PRESET_NAME_CAPACITY];
    int file = 0;
    if (choice()->preset < EQUALIZER_PRESET_CUSTOM) {
        choice()->preset = (EqualizerPreset)(choice()->preset + 1);
        apply();
        return;
    }
    equalizer_files_scan(&files);
    if (choice()->preset == EQUALIZER_PRESET_FILE) {
        while (file < files.count) {
            equalizer_files_name(&files, file++, name);
            if (text_compare(name, choice()->preset_name) == 0) {
                break;
            }
        }
    }
    for (; file < files.count; file++) {
        EqualizerTextError error;
        equalizer_files_name(&files, file, name);
        if (equalizer_store_select_file(&services.equalizer, name, &error)) {
            (void)equalizer_store_save(&services.equalizer);
            return;
        }
        notice_show(tr("Archivo no válido"));
    }
    choice()->preset = EQUALIZER_PRESET_OFF;
    apply();
}

static void press(PageState *state)
{
    if (state->list.cursor == ROW_PRESET) {
        next_preset();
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
