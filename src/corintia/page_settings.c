#include <stddef.h>

#include "core/string_builder.h"
#include "corintia/chrome.h"
#include "corintia/lang.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/shell.h"
#include "corintia/text.h"
#include "corintia/theme.h"

/* Configurar: una sola lista con secciones. OK cambia el valor de la fila al siguiente;
 * los cambios se aplican y se guardan en el momento. */
typedef enum Setting {
    SETTING_PLAYBACK,
    SETTING_SHUFFLE,
    SETTING_REPEAT,
    SETTING_SOUND,
    SETTING_GAIN,
    SETTING_OUTPUT,
    SETTING_BLUETOOTH,
    SETTING_EQUALIZER,
    SETTING_SCREEN,
    SETTING_LANGUAGE,
    SETTING_LIGHT,
    SETTING_BRIGHTNESS,
    SETTING_SCREEN_TIMEOUT,
    SETTING_AUTO_OFF,
    SETTING_CLOCK,
    SETTING_LIBRARY,
    SETTING_RESCAN,
    SETTING_ABOUT,
    SETTING_VERSION,
    SETTING_ENGINE,
    SETTING_COUNT
} Setting;

typedef struct SettingRow {
    RowKind kind;
    const char *label;
} SettingRow;

static const SettingRow ROWS[SETTING_COUNT] = {
    [SETTING_PLAYBACK] = {ROW_SECTION, "Reproducción"},
    [SETTING_SHUFFLE] = {ROW_TOGGLE, "Aleatorio"},
    [SETTING_REPEAT] = {ROW_SIMPLE, "Repetir"},
    [SETTING_SOUND] = {ROW_SECTION, "Sonido"},
    [SETTING_GAIN] = {ROW_SIMPLE, "Ganancia"},
    [SETTING_OUTPUT] = {ROW_SIMPLE, "Salida"},
    [SETTING_BLUETOOTH] = {ROW_SIMPLE, "Bluetooth"},
    [SETTING_EQUALIZER] = {ROW_SIMPLE, "Ecualizador"},
    [SETTING_SCREEN] = {ROW_SECTION, "Pantalla y energía"},
    [SETTING_LANGUAGE] = {ROW_SIMPLE, "Idioma"},
    [SETTING_LIGHT] = {ROW_TOGGLE, "Esquema claro"},
    [SETTING_BRIGHTNESS] = {ROW_SIMPLE, "Brillo"},
    [SETTING_SCREEN_TIMEOUT] = {ROW_SIMPLE, "Apagar la pantalla"},
    [SETTING_AUTO_OFF] = {ROW_SIMPLE, "Apagado automático"},
    [SETTING_CLOCK] = {ROW_SIMPLE, "Fecha y hora"},
    [SETTING_LIBRARY] = {ROW_SECTION, "Biblioteca"},
    [SETTING_RESCAN] = {ROW_SIMPLE, "Volver a leer la tarjeta"},
    [SETTING_ABOUT] = {ROW_SECTION, "Acerca de"},
    [SETTING_VERSION] = {ROW_SIMPLE, "Corintia"},
    [SETTING_ENGINE] = {ROW_SIMPLE, "Motor"},
};

static Settings *settings(void)
{
    return &services.settings.settings;
}

static void duration_text(char *text, size_t capacity, uint32_t seconds)
{
    enum {
        SECONDS_PER_MINUTE = 60
    };
    if (seconds == 0) {
        text_copy(text, capacity, tr("Nunca"));
    } else if (seconds < SECONDS_PER_MINUTE) {
        text_count(text, capacity, seconds, "s", "s");
    } else {
        text_count(text, capacity, seconds / SECONDS_PER_MINUTE, "min", "min");
    }
}

static void value_text(Setting setting, char *text, size_t capacity)
{
    static const char *const REPEAT[] = {"No", "Una pista", "Todo"};
    static const char *const GAIN[] = {"Baja", "Alta"};
    static const char *const OUTPUT[] = {"Automática", "3,5 mm", "4,4 mm"};
    enum {
        SECONDS_PER_MINUTE = 60
    };
    switch (setting) {
    case SETTING_REPEAT:
        text_copy(text, capacity, tr(REPEAT[status.playback.repeat % REPEAT_MODE_COUNT]));
        break;
    case SETTING_GAIN:
        text_copy(text, capacity, tr(GAIN[settings()->gain % GAIN_LEVEL_COUNT]));
        break;
    case SETTING_OUTPUT:
        text_copy(text, capacity, tr(OUTPUT[settings()->output % OUTPUT_JACK_COUNT]));
        break;
    case SETTING_BLUETOOTH:
        text_copy(text, capacity, bluetooth_summary());
        break;
    case SETTING_EQUALIZER:
        text_copy(text, capacity, equalizer_preset_name());
        break;
    case SETTING_BRIGHTNESS:
        text_count(text, capacity, settings()->brightness, "", "");
        break;
    case SETTING_SCREEN_TIMEOUT:
        duration_text(text, capacity, settings_timeout_option_seconds(settings()->screen_timeout));
        break;
    case SETTING_AUTO_OFF:
        duration_text(text, capacity,
                      settings_auto_off_option_minutes(settings()->auto_off) * SECONDS_PER_MINUTE);
        break;
    case SETTING_LANGUAGE:
        text_copy(text, capacity, lang_is_english() ? "English" : "Español");
        break;
    case SETTING_CLOCK:
        text_copy(text, capacity, status.clock);
        break;
    case SETTING_VERSION:
        text_copy(text, capacity, CORINTIA_VERSION);
        break;
    case SETTING_ENGINE:
        text_copy(text, capacity, "NeoDial");
        break;
    default:
        break;
    }
}

static int settings_count(const void *context)
{
    (void)context;
    return SETTING_COUNT;
}

static void settings_row(const void *context, int index, Row *row)
{
    (void)context;
    *row = row_blank(ROWS[index].kind);
    text_copy(row->label, sizeof row->label, tr(ROWS[index].label));
    row->on = index == SETTING_SHUFFLE ? status.playback.shuffle != SHUFFLE_OFF
                                       : settings()->options[OPTION_THEME] == THEME_LIGHT;
    value_text((Setting)index, row->value, sizeof row->value);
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
    Settings *now = settings();
    switch (setting) {
    case SETTING_SHUFFLE:
        player_set_shuffle(&services.player,
                           status.playback.shuffle == SHUFFLE_OFF ? SHUFFLE_SONGS : SHUFFLE_OFF,
                           services.now_ms);
        return;
    case SETTING_REPEAT:
        player_set_repeat(&services.player,
                          (RepeatMode)((status.playback.repeat + 1) % REPEAT_MODE_COUNT));
        return;
    case SETTING_RESCAN:
        shell_rescan();
        return;
    case SETTING_CLOCK:
        nav_push(&PAGE_CLOCK, (PageState){0});
        return;
    case SETTING_BLUETOOTH:
        nav_push(&PAGE_BLUETOOTH, (PageState){0});
        return;
    case SETTING_EQUALIZER:
        nav_push(&PAGE_EQUALIZER, (PageState){0});
        return;
    case SETTING_LANGUAGE:
        now->language = lang_is_english() ? LANGUAGE_SPANISH : LANGUAGE_ENGLISH;
        break;
    case SETTING_LIGHT:
        now->options[OPTION_THEME] =
            now->options[OPTION_THEME] == THEME_LIGHT ? THEME_DARK : THEME_LIGHT;
        break;
    case SETTING_GAIN:
        now->gain = (GainLevel)((now->gain + 1) % GAIN_LEVEL_COUNT);
        break;
    case SETTING_OUTPUT:
        now->output = (OutputJack)((now->output + 1) % OUTPUT_JACK_COUNT);
        break;
    case SETTING_BRIGHTNESS:
        now->brightness = now->brightness >= SETTINGS_BRIGHTNESS_MAX
                              ? SETTINGS_BRIGHTNESS_MIN
                              : (uint8_t)(now->brightness + 1);
        break;
    case SETTING_SCREEN_TIMEOUT:
        now->screen_timeout = (uint8_t)((now->screen_timeout + 1) % SCREEN_TIMEOUT_OPTION_COUNT);
        break;
    case SETTING_AUTO_OFF:
        now->auto_off = (uint8_t)((now->auto_off + 1) % AUTO_OFF_OPTION_COUNT);
        break;
    default:
        return;
    }
    services_apply_settings();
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
    chrome_header(canvas, tr("Configurar"), true);
    list_draw(&view->list, canvas);
    chrome_footer(canvas, tr("OK cambia el valor"), NULL);
}

const PageClass PAGE_SETTINGS = {settings_enter, settings_prepare, settings_input, settings_draw};
