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
 * OK en «Ajuste» abre la lista de ajustes; debajo se ven los filtros del elegido. Los del
 * ajuste propio se cambian: OK en una banda entra a cambiarla (la rueda sube y baja de
 * decibelio en decibelio) y OK otra vez la fija. `subject` dice en que se esta. */
enum {
    ROW_PRESET_TITLE,
    ROW_PRESET,
    ROW_BANDS_TITLE,
    ROW_FIRST_BAND,
    BUILT_IN = EQUALIZER_PRESET_CUSTOM + 1,
    HERTZ_PER_KILOHERTZ = 1000,
    TENTHS = 10,
    HUNDREDTHS = 100
};

enum {
    MODE_VIEW,
    MODE_EDIT, /* cambiando una banda del ajuste propio */
    MODE_PICK  /* en la lista de ajustes */
};

static const char *const PRESETS[] = {"Plano", "Retro", "Graves", "Heavy",
                                      "Pop",   "Jazz",  "Único",  "Propio"};

static struct {
    EqualizerCurve curve; /* la del ajuste elegido, para ensenar sus filtros */
    EqualizerFileList files;
} equalizer;

static EqualizerChoice *choice(void)
{
    return &services.equalizer.choice;
}

static bool custom(void)
{
    return choice()->preset == EQUALIZER_PRESET_CUSTOM;
}

const char *equalizer_preset_name(void)
{
    static char stem[EQUALIZER_PRESET_NAME_CAPACITY];
    if (choice()->preset <= EQUALIZER_PRESET_CUSTOM) {
        return tr(PRESETS[choice()->preset]);
    }
    /* El archivo se llama por su nombre, sin el .txt. */
    text_copy(stem, equalizer_files_stem_length(choice()->preset_name) + 1, choice()->preset_name);
    return stem;
}

/* La curva del ajuste elegido. La de un archivo se lee de la tarjeta. */
static void read_curve(void)
{
    if (choice()->preset != EQUALIZER_PRESET_FILE) {
        equalizer.curve = equalizer_file_curve(choice());
    } else if (!equalizer_store_file_curve(choice()->preset_name, &equalizer.curve, NULL)) {
        equalizer.curve = (EqualizerCurve){0};
    }
}

static int shown_bands(void)
{
    return custom() ? EQUALIZER_CUSTOM_BANDS
                    : equalizer.curve.band_count + (equalizer.curve.preamp_set ? 1 : 0);
}

static int equalizer_count(const void *context)
{
    const PageState *state = context;
    if (state->subject == MODE_PICK) {
        return BUILT_IN + equalizer.files.count;
    }
    return shown_bands() > 0 ? ROW_FIRST_BAND + shown_bands() : ROW_BANDS_TITLE;
}

static void append_decibels(StringBuilder *value, int tenths)
{
    uint32_t size = (uint32_t)(tenths < 0 ? -tenths : tenths);
    string_builder_append(value, tenths > 0 ? "+" : tenths < 0 ? "−" : "");
    string_builder_append_unsigned(value, size / TENTHS);
    if (size % TENTHS != 0) {
        string_builder_append(value, ",");
        string_builder_append_unsigned(value, size % TENTHS);
    }
}

static void band_row(const PageState *state, int index, Row *row)
{
    int band = index - ROW_FIRST_BAND;
    bool editing = state->subject == MODE_EDIT && index == state->list.cursor;
    uint32_t hertz = EQUALIZER_CUSTOM_FREQUENCIES[band];
    *row = row_blank(ROW_SIMPLE);
    StringBuilder label = string_builder_make(row->label, sizeof row->label);
    string_builder_append_unsigned(
        &label, hertz >= HERTZ_PER_KILOHERTZ ? hertz / HERTZ_PER_KILOHERTZ : hertz);
    string_builder_append(&label, hertz >= HERTZ_PER_KILOHERTZ ? " kHz" : " Hz");
    StringBuilder value = string_builder_make(row->value, sizeof row->value);
    string_builder_append(&value, editing ? "‹ " : "");
    append_decibels(&value, choice()->custom_gains[band] * TENTHS);
    string_builder_append(&value, editing ? " dB ›" : " dB");
}

/* Un filtro de un ajuste que no se cambia aqui: tipo, frecuencia y Q, y su ganancia. La
 * preamplificacion, si el archivo la trae, va la primera. */
static void filter_row(int index, Row *row)
{
    int band = index - ROW_FIRST_BAND - (equalizer.curve.preamp_set ? 1 : 0);
    *row = row_blank(ROW_SIMPLE);
    StringBuilder label = string_builder_make(row->label, sizeof row->label);
    StringBuilder value = string_builder_make(row->value, sizeof row->value);
    if (band < 0) {
        string_builder_append(&label, tr("Preamplificación"));
        append_decibels(&value, equalizer.curve.preamp_tenths);
    } else {
        EqualizerBand filter = equalizer.curve.bands[band];
        string_builder_append(&label, filter.filter == EQUALIZER_LOW_SHELF    ? "LS "
                                      : filter.filter == EQUALIZER_HIGH_SHELF ? "HS "
                                                                              : "");
        string_builder_append_unsigned(&label, filter.frequency_hz);
        string_builder_append(&label, " Hz · Q ");
        string_builder_append_unsigned(&label, filter.q_hundredths / HUNDREDTHS);
        string_builder_append(&label, filter.q_hundredths % HUNDREDTHS < TENTHS ? ",0" : ",");
        string_builder_append_unsigned(&label, filter.q_hundredths % HUNDREDTHS);
        append_decibels(&value, filter.gain_tenths);
    }
    string_builder_append(&value, " dB");
}

/* La lista de ajustes: los de fabrica y el propio, y despues los archivos de la tarjeta. */
static void pick_row(int index, Row *row)
{
    bool file = choice()->preset == EQUALIZER_PRESET_FILE;
    *row = row_blank(ROW_SIMPLE);
    row->icon = ICON_CHECK;
    if (index < BUILT_IN) {
        text_copy(row->label, sizeof row->label, tr(PRESETS[index]));
        row->has_icon = !file && (int)choice()->preset == index;
        return;
    }
    const char *stem = equalizer.files.names[index - BUILT_IN];
    text_copy(row->label, sizeof row->label, stem);
    row->has_icon = file &&
                    text_compare_prefix(stem, choice()->preset_name,
                                        equalizer_files_stem_length(choice()->preset_name)) == 0 &&
                    stem[equalizer_files_stem_length(choice()->preset_name)] == '\0';
}

static void equalizer_row(const void *context, int index, Row *row)
{
    const PageState *state = context;
    if (state->subject == MODE_PICK) {
        pick_row(index, row);
        return;
    }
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
        text_copy(row->label, sizeof row->label,
                  custom() ? tr("Bandas del ajuste propio") : tr("Filtros"));
        break;
    default:
        if (custom()) {
            band_row(state, index, row);
        } else {
            filter_row(index, row);
        }
        break;
    }
}

static ListModel model_of(const PageState *state)
{
    return (ListModel){equalizer_count, equalizer_row, state};
}

static void equalizer_enter(PageState *state)
{
    state->subject = MODE_VIEW;
    read_curve();
    list_reset(&state->list, model_of(state));
}

static void equalizer_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    bool band = custom() && state->list.cursor >= ROW_FIRST_BAND;
    list_prepare(&view->list, &state->list, model_of(state), area);
    text_copy(view->footer, sizeof view->footer,
              state->subject == MODE_EDIT ? tr("Gira para cambiar, OK para fijar")
              : state->subject == MODE_PICK || state->list.cursor == ROW_PRESET ? tr("OK elige")
              : band ? tr("OK cambia el valor")
                     : "");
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

static void show(PageState *state, int mode, int cursor)
{
    state->subject = mode;
    list_reset(&state->list, model_of(state));
    list_jump(&state->list, model_of(state), cursor);
}

/* Lee los archivos de la tarjeta y dice en que fila de la lista de ajustes esta el que
 * suena; la primera si su archivo ya no esta. */
static int scan_current(void)
{
    char name[EQUALIZER_PRESET_NAME_CAPACITY];
    int current = (int)choice()->preset;
    equalizer_files_scan(&equalizer.files);
    for (int file = 0; current == EQUALIZER_PRESET_FILE && file < equalizer.files.count; file++) {
        equalizer_files_name(&equalizer.files, file, name);
        if (text_compare(name, choice()->preset_name) == 0) {
            current = BUILT_IN + file;
        }
    }
    return current < BUILT_IN + equalizer.files.count ? current : 0;
}

/* Abre la lista de ajustes con el cursor en el que suena. */
static void open_list(PageState *state)
{
    show(state, MODE_PICK, scan_current());
}

/* Pone el ajuste de la fila `index` de la lista; false si es un archivo que no se entiende. */
static bool choose(int index)
{
    if (index < BUILT_IN) {
        choice()->preset = (EqualizerPreset)index;
        apply();
        return true;
    }
    char name[EQUALIZER_PRESET_NAME_CAPACITY];
    EqualizerTextError error;
    equalizer_files_name(&equalizer.files, index - BUILT_IN, name);
    if (!equalizer_store_select_file(&services.equalizer, name, &error)) {
        return false;
    }
    (void)equalizer_store_save(&services.equalizer);
    return true;
}

/* El acceso del menu rapido: pasa al ajuste siguiente de la lista y, tras el ultimo, al primero.
 * Un archivo que no se entiende se salta. */
void equalizer_next_preset(void)
{
    int index = scan_current();
    do {
        index = index + 1 < BUILT_IN + equalizer.files.count ? index + 1 : 0;
    } while (!choose(index));
}

/* Elige la fila de la lista. Un archivo que no se entiende se avisa y la lista sigue. */
static void pick(PageState *state)
{
    if (!choose(state->list.cursor)) {
        notice_show(tr("Archivo no válido"));
        return;
    }
    read_curve();
    show(state, MODE_VIEW, ROW_PRESET);
}

static void press(PageState *state)
{
    if (state->subject == MODE_PICK) {
        pick(state);
    } else if (state->list.cursor == ROW_PRESET) {
        open_list(state);
    } else if (custom() && state->list.cursor >= ROW_FIRST_BAND) {
        if (state->subject == MODE_EDIT) {
            apply();
        }
        state->subject = state->subject == MODE_EDIT ? MODE_VIEW : MODE_EDIT;
    }
}

static void equalizer_input(PageState *state, InputAction action)
{
    switch (action.kind) {
    case INPUT_TURN:
        if (state->subject == MODE_EDIT) {
            turn_band(state->list.cursor - ROW_FIRST_BAND, action.direction);
        } else {
            list_move(&state->list, model_of(state), action.direction);
        }
        break;
    case INPUT_OK:
        press(state);
        break;
    case INPUT_BACK:
        if (state->subject == MODE_EDIT) {
            apply();
            state->subject = MODE_VIEW;
        } else if (state->subject == MODE_PICK) {
            show(state, MODE_VIEW, ROW_PRESET);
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
    chrome_header(canvas, state->subject == MODE_PICK ? tr("Ajuste") : tr("Ecualizador"), true);
    list_draw(&view->list, canvas);
    chrome_footer(canvas, view->footer, NULL);
}

const PageClass PAGE_EQUALIZER = {equalizer_enter, equalizer_prepare, equalizer_input,
                                  equalizer_draw};
