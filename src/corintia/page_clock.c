#include <stddef.h>

#include "core/string_builder.h"
#include "corintia/chrome.h"
#include "corintia/lang.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/text.h"
#include "corintia/theme.h"

/* Fecha y hora. OK entra a cambiar la fila elegida (la rueda sube y baja el valor) y OK otra
 * vez lo fija. `subject` es 1 mientras se cambia un valor. */
typedef enum ClockField {
    CLOCK_YEAR,
    CLOCK_MONTH,
    CLOCK_DAY,
    CLOCK_HOUR,
    CLOCK_MINUTE,
    CLOCK_ZONE, /* para que la hora cuadre al sincronizar con un ordenador */
    CLOCK_FIELD_COUNT
} ClockField;

typedef struct FieldRange {
    const char *label;
    int low;
    int high;
} FieldRange;

static const FieldRange FIELDS[CLOCK_FIELD_COUNT] = {
    {"Año", 2025, 2099}, {"Mes", 1, 12},    {"Día", 1, 31},
    {"Hora", 0, 23},     {"Minuto", 0, 59}, {"Zona horaria", 1, TIME_ZONE_OPTION_COUNT - 1}};

enum {
    ZONE_BYTES = 12
};

static const WallCivil FIRST_DAY = {.year = 2026, .month = 1, .day = 1};

static WallCivil draft;
static uint8_t draft_zone;

static int value_of(ClockField field)
{
    switch (field) {
    case CLOCK_YEAR:
        return draft.year;
    case CLOCK_MONTH:
        return draft.month;
    case CLOCK_DAY:
        return draft.day;
    case CLOCK_HOUR:
        return draft.hour;
    case CLOCK_ZONE:
        return draft_zone;
    default:
        return draft.minute;
    }
}

static void set_value(ClockField field, int value)
{
    switch (field) {
    case CLOCK_YEAR:
        draft.year = (uint16_t)value;
        break;
    case CLOCK_MONTH:
        draft.month = (uint8_t)value;
        break;
    case CLOCK_DAY:
        draft.day = (uint8_t)value;
        break;
    case CLOCK_HOUR:
        draft.hour = (uint8_t)value;
        break;
    case CLOCK_ZONE:
        draft_zone = (uint8_t)value;
        break;
    default:
        draft.minute = (uint8_t)value;
        break;
    }
}

static int clock_count(const void *context)
{
    (void)context;
    return CLOCK_FIELD_COUNT + 1; /* los campos y, al final, la fila para salir */
}

static void clock_row(const void *context, int index, Row *row)
{
    const PageState *state = context;
    bool editing = state->subject != 0 && index == state->list.cursor;
    *row = row_blank(ROW_SIMPLE);
    if (index == CLOCK_FIELD_COUNT) {
        text_copy(row->label, sizeof row->label, tr("Listo"));
        row->divider = true;
        return;
    }
    text_copy(row->label, sizeof row->label, tr(FIELDS[index].label));
    StringBuilder value = string_builder_make(row->value, sizeof row->value);
    string_builder_append(&value, editing ? "‹ " : "");
    if (index == CLOCK_ZONE) {
        char zone[ZONE_BYTES] = "—";
        if (draft_zone != TIME_ZONE_UNSET) {
            wall_clock_zone_text(draft_zone, zone, sizeof zone);
        }
        string_builder_append(&value, zone);
    } else {
        if (value_of((ClockField)index) < 10) {
            string_builder_append_char(&value, '0');
        }
        string_builder_append_unsigned(&value, (uint32_t)value_of((ClockField)index));
    }
    string_builder_append(&value, editing ? " ›" : "");
}

static ListModel model_of(const PageState *state)
{
    return (ListModel){clock_count, clock_row, state};
}

static void clock_enter(PageState *state)
{
    if (!clock_store_now(&services.clock, services.now_ms, &draft)) {
        draft = FIRST_DAY;
    }
    draft.second = 0;
    draft_zone = services.settings.settings.options[OPTION_TIME_ZONE];
    list_reset(&state->list, model_of(state));
}

static void clock_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    list_prepare(&view->list, &state->list, model_of(state), area);
    text_copy(view->footer, sizeof view->footer,
              state->subject != 0                       ? tr("Gira para cambiar, OK para fijar")
              : state->list.cursor == CLOCK_FIELD_COUNT ? tr("OK para seguir")
                                                        : tr("OK cambia el valor"));
}

/* Cambia el valor dando la vuelta en los extremos; un dia que no existe baja al ultimo. */
static void turn_value(ClockField field, int direction)
{
    FieldRange range = FIELDS[field];
    if (field == CLOCK_ZONE && draft_zone == TIME_ZONE_UNSET) {
        draft_zone = WALL_CLOCK_ZONE_UTC; /* sin zona elegida se empieza a contar desde UTC */
        return;
    }
    int value = value_of(field) + direction;
    set_value(field, value > range.high ? range.low : value < range.low ? range.high : value);
    while (!wall_clock_civil_valid(&draft) && draft.day > 1) {
        draft.day--;
    }
}

static void commit(void)
{
    Settings *settings = &services.settings.settings;
    (void)clock_store_set(&services.clock, settings, &draft, draft_zone, services.now_ms);
    (void)settings_store_save(&services.settings);
}

static void clock_input(PageState *state, InputAction action)
{
    bool editing = state->subject != 0;
    switch (action.kind) {
    case INPUT_TURN:
        if (editing) {
            turn_value((ClockField)state->list.cursor, action.direction);
        } else {
            list_move(&state->list, model_of(state), action.direction);
        }
        break;
    case INPUT_OK:
        if (state->list.cursor == CLOCK_FIELD_COUNT) {
            (void)nav_back();
            return;
        }
        if (editing) {
            commit();
        }
        state->subject = !editing;
        break;
    case INPUT_BACK:
        if (editing) {
            state->subject = 0;
            clock_enter(state);
        } else {
            (void)nav_back();
        }
        break;
    default:
        break;
    }
}

static void clock_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    chrome_header(canvas, tr("Fecha y hora"), true);
    list_draw(&view->list, canvas);
    chrome_footer(canvas, view->footer, NULL);
}

const PageClass PAGE_CLOCK = {clock_enter, clock_prepare, clock_input, clock_draw};
