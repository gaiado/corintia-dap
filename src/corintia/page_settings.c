#include <stddef.h>

#include "corintia/chrome.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/shell.h"
#include "corintia/text.h"
#include "corintia/theme.h"

/* Configurar: por ahora, lo que afecta a la reproduccion y a la biblioteca. */
typedef enum Setting {
    SETTING_PLAYBACK,
    SETTING_SHUFFLE,
    SETTING_REPEAT,
    SETTING_LIBRARY,
    SETTING_RESCAN,
    SETTING_ABOUT,
    SETTING_VERSION,
    SETTING_COUNT
} Setting;

static int settings_count(const void *context)
{
    (void)context;
    return SETTING_COUNT;
}

static void settings_row(const void *context, int index, Row *row)
{
    (void)context;
    switch ((Setting)index) {
    case SETTING_PLAYBACK:
        *row = row_blank(ROW_SECTION);
        text_copy(row->label, sizeof row->label, "Reproducción");
        break;
    case SETTING_SHUFFLE:
        *row = row_blank(ROW_TOGGLE);
        row->on = status.playback.shuffle != SHUFFLE_OFF;
        text_copy(row->label, sizeof row->label, "Aleatorio");
        break;
    case SETTING_REPEAT:
        *row = row_blank(ROW_SIMPLE);
        text_copy(row->label, sizeof row->label, "Repetir");
        text_copy(row->value, sizeof row->value,
                  status.playback.repeat == REPEAT_ALL   ? "Todo"
                  : status.playback.repeat == REPEAT_ONE ? "Una pista"
                                                         : "No");
        break;
    case SETTING_LIBRARY:
        *row = row_blank(ROW_SECTION);
        text_copy(row->label, sizeof row->label, "Biblioteca");
        break;
    case SETTING_RESCAN:
        *row = row_blank(ROW_SIMPLE);
        text_copy(row->label, sizeof row->label, "Volver a leer la tarjeta");
        break;
    case SETTING_ABOUT:
        *row = row_blank(ROW_SECTION);
        text_copy(row->label, sizeof row->label, "Acerca de");
        break;
    case SETTING_VERSION:
        *row = row_blank(ROW_SIMPLE);
        text_copy(row->label, sizeof row->label, "Corintia");
        text_copy(row->value, sizeof row->value, CORINTIA_VERSION);
        break;
    case SETTING_COUNT:
        break;
    }
}

static const ListModel MODEL = {settings_count, settings_row, NULL};

static void settings_enter(PageState *state)
{
    list_reset(&state->list, MODEL);
}

static void settings_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    list_prepare(&view->list, &state->list, MODEL, area);
}

static void change(Setting setting)
{
    switch (setting) {
    case SETTING_SHUFFLE:
        player_set_shuffle(&services.player,
                           status.playback.shuffle == SHUFFLE_OFF ? SHUFFLE_SONGS : SHUFFLE_OFF,
                           services.now_ms);
        break;
    case SETTING_REPEAT:
        player_set_repeat(&services.player,
                          (RepeatMode)((status.playback.repeat + 1) % REPEAT_MODE_COUNT));
        break;
    case SETTING_RESCAN:
        shell_rescan();
        break;
    default:
        break;
    }
}

static void settings_input(PageState *state, InputAction action)
{
    switch (action.kind) {
    case INPUT_TURN:
        list_move(&state->list, MODEL, action.direction);
        break;
    case INPUT_OK:
        change((Setting)state->list.cursor);
        break;
    case INPUT_BACK:
        (void)nav_back();
        break;
    default:
        break;
    }
}

static void settings_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    chrome_header(canvas, "Configurar", true);
    list_draw(&view->list, canvas);
    chrome_footer(canvas, NULL, NULL);
}

const PageClass PAGE_SETTINGS = {settings_enter, settings_prepare, settings_input, settings_draw};
