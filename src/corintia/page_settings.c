#include <stddef.h>

#include "core/string_builder.h"
#include "corintia/chrome.h"
#include "corintia/controls.h"
#include "corintia/lang.h"
#include "corintia/notice.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/shell.h"
#include "corintia/store.h"
#include "corintia/text.h"
#include "corintia/theme.h"
#include "hal/time.h"

/* Configurar: una sola lista con secciones. OK cambia el valor de la fila al siguiente;
 * los cambios se aplican y se guardan en el momento. */
typedef enum Setting {
    SETTING_PLAYBACK,
    SETTING_SHUFFLE,
    SETTING_REPEAT,
    SETTING_SOUND,
    SETTING_GAIN,
    SETTING_OUTPUT,
    SETTING_REPLAY_GAIN,
    SETTING_BALANCE,
    SETTING_FILTER,
    SETTING_BLUETOOTH,
    SETTING_EQUALIZER,
    SETTING_SCREEN,
    SETTING_LANGUAGE,
    SETTING_LIGHT,
    SETTING_BRIGHTNESS,
    SETTING_SCREEN_TIMEOUT,
    SETTING_REST,
    SETTING_AUTO_OFF,
    SETTING_CLOCK,
    SETTING_BAR,
    SETTING_BAR_PERCENT,
    SETTING_BAR_CLOCK,
    SETTING_BAR_PLAYBACK,
    SETTING_LISTS,
    SETTING_WRAP,
    SETTING_COVERS,
    SETTING_CONTROLS,
    SETTING_BACK,
    SETTING_ACTIONS,
    SETTING_HOLD_TIME,
    SETTING_ACTIONS_WAIT,
    SETTING_PLAYING_WHEEL,
    SETTING_FAST_INDEX,
    SETTING_OK_ASLEEP,
    SETTING_EASY_FAST,
    SETTING_WHEEL_LOCK,
    SETTING_GESTURES,
    SETTING_LIBRARY,
    SETTING_RESCAN,
    SETTING_TRACKS,
    SETTING_ALBUMS,
    SETTING_ABOUT,
    SETTING_VERSION,
    SETTING_CLOCK_CHIP,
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
    [SETTING_REPLAY_GAIN] = {ROW_SIMPLE, "Igualar volumen"},
    [SETTING_BALANCE] = {ROW_SLIDER, "Balance"},
    [SETTING_FILTER] = {ROW_SIMPLE, "Filtro del DAC"},
    [SETTING_BLUETOOTH] = {ROW_SIMPLE, "Bluetooth"},
    [SETTING_EQUALIZER] = {ROW_SIMPLE, "Ecualizador"},
    [SETTING_SCREEN] = {ROW_SECTION, "Pantalla y energía"},
    [SETTING_LANGUAGE] = {ROW_SIMPLE, "Idioma"},
    [SETTING_LIGHT] = {ROW_TOGGLE, "Esquema claro"},
    [SETTING_BRIGHTNESS] = {ROW_SLIDER, "Brillo"},
    [SETTING_SCREEN_TIMEOUT] = {ROW_SIMPLE, "Apagar la pantalla"},
    [SETTING_REST] = {ROW_TOGGLE, "Pantalla de reposo"},
    [SETTING_AUTO_OFF] = {ROW_SIMPLE, "Apagado automático"},
    [SETTING_CLOCK] = {ROW_SIMPLE, "Fecha y hora"},
    [SETTING_BAR] = {ROW_SECTION, "Barra superior"},
    [SETTING_BAR_PERCENT] = {ROW_TOGGLE, "Porcentaje de batería"},
    [SETTING_BAR_CLOCK] = {ROW_TOGGLE, "Hora"},
    [SETTING_BAR_PLAYBACK] = {ROW_TOGGLE, "Iconos de reproducción"},
    [SETTING_LISTS] = {ROW_SECTION, "Listas"},
    [SETTING_WRAP] = {ROW_TOGGLE, "Listas circulares"},
    [SETTING_COVERS] = {ROW_TOGGLE, "Carátulas en las listas"},
    [SETTING_CONTROLS] = {ROW_SECTION, "Controles"},
    [SETTING_BACK] = {ROW_SIMPLE, "Atrás"},
    [SETTING_ACTIONS] = {ROW_SIMPLE, "Acciones"},
    [SETTING_HOLD_TIME] = {ROW_SIMPLE, "Tiempo de mantener"},
    [SETTING_ACTIONS_WAIT] = {ROW_SIMPLE, "Espera para acciones"},
    [SETTING_PLAYING_WHEEL] = {ROW_SIMPLE, "Rueda al reproducir"},
    [SETTING_FAST_INDEX] = {ROW_TOGGLE, "Índice al girar rápido"},
    [SETTING_OK_ASLEEP] = {ROW_TOGGLE, "OK pausa a oscuras"},
    [SETTING_EASY_FAST] = {ROW_TOGGLE, "Giro rápido más fácil"},
    [SETTING_WHEEL_LOCK] = {ROW_TOGGLE, "Rueda quieta a oscuras"},
    [SETTING_GESTURES] = {ROW_SIMPLE, "Ver los gestos…"},
    [SETTING_LIBRARY] = {ROW_SECTION, "Biblioteca"},
    [SETTING_RESCAN] = {ROW_SIMPLE, "Volver a leer la tarjeta"},
    [SETTING_TRACKS] = {ROW_SIMPLE, "Pistas"},
    [SETTING_ALBUMS] = {ROW_SIMPLE, "Álbumes"},
    [SETTING_ABOUT] = {ROW_SECTION, "Acerca de"},
    [SETTING_VERSION] = {ROW_SIMPLE, "Corintia"},
    [SETTING_CLOCK_CHIP] = {ROW_SIMPLE, "Probar el reloj"},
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

/* Centro, o cuantos pasos hacia la izquierda (I) o la derecha (D). */
static void balance_text(char *text, size_t capacity)
{
    int offset = settings()->balance - SETTINGS_BALANCE_CENTER;
    if (offset == 0) {
        text_copy(text, capacity, tr("Centro"));
        return;
    }
    StringBuilder builder = string_builder_make(text, capacity);
    string_builder_append(&builder, offset < 0 ? tr("Izq. ") : tr("Der. "));
    string_builder_append_unsigned(&builder, (uint32_t)(offset < 0 ? -offset : offset));
}

static void value_text(Setting setting, char *text, size_t capacity)
{
    static const char *const REPLAY_GAIN[] = {"No", "Por pista", "Por álbum"};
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
    case SETTING_REPLAY_GAIN:
        text_copy(text, capacity,
                  tr(REPLAY_GAIN[settings()->options[OPTION_REPLAY_GAIN] % REPLAY_GAIN_COUNT]));
        break;
    case SETTING_BALANCE:
        balance_text(text, capacity);
        break;
    case SETTING_BACK:
        text_copy(text, capacity, controls_gesture_name(controls_back()));
        break;
    case SETTING_ACTIONS:
        text_copy(text, capacity, controls_gesture_name(controls_actions()));
        break;
    case SETTING_HOLD_TIME:
        text_copy(text, capacity, controls_hold_time_name());
        break;
    case SETTING_ACTIONS_WAIT:
        text_copy(text, capacity, controls_actions_wait_name());
        break;
    case SETTING_PLAYING_WHEEL:
        text_copy(text, capacity, controls_playing_wheel_name());
        break;
    case SETTING_FILTER:
        text_count(text, capacity, settings()->filter + 1u, "", "");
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
    case SETTING_TRACKS:
        text_count(text, capacity, browse_count(library(), browse_root_query(BROWSE_ALL_SONGS)), "",
                   "");
        break;
    case SETTING_ALBUMS:
        text_count(text, capacity, browse_count(library(), browse_root_query(BROWSE_ALBUMS)), "",
                   "");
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

static bool is_on(const PageState *state, Setting setting)
{
    switch (setting) {
    case SETTING_SHUFFLE:
        return status.playback.shuffle != SHUFFLE_OFF;
    case SETTING_LIGHT:
        return settings()->options[OPTION_THEME] == THEME_LIGHT;
    case SETTING_WRAP:
        return store.options[STORE_WRAP_LISTS];
    case SETTING_COVERS:
        return store.options[STORE_LIST_COVERS];
    case SETTING_REST:
        return store.options[STORE_REST_SCREEN];
    case SETTING_BAR_PERCENT:
        return store.options[STORE_BAR_PERCENT];
    case SETTING_BAR_CLOCK:
        return store.options[STORE_BAR_CLOCK];
    case SETTING_BAR_PLAYBACK:
        return store.options[STORE_BAR_PLAYBACK];
    case SETTING_FAST_INDEX:
        return store.options[STORE_FAST_INDEX];
    case SETTING_OK_ASLEEP:
        return store.options[STORE_OK_PAUSES_ASLEEP];
    case SETTING_EASY_FAST:
        return store.options[STORE_EASY_FAST_SPIN];
    case SETTING_WHEEL_LOCK:
        return store.options[STORE_WHEEL_LOCKED_ASLEEP];
    case SETTING_BRIGHTNESS:
    case SETTING_BALANCE:
        return state->subject == (int)setting; /* el deslizador que se esta cambiando */
    default:
        return false;
    }
}

static void settings_row(const void *context, int index, Row *row)
{
    const PageState *state = context;
    *row = row_blank(ROWS[index].kind);
    text_copy(row->label, sizeof row->label, tr(ROWS[index].label));
    row->on = is_on(state, (Setting)index);
    if (index == SETTING_BALANCE) {
        row->level = settings()->balance;
        row->levels = SETTINGS_BALANCE_STEPS - 1;
    } else {
        row->level = (uint8_t)(settings()->brightness - SETTINGS_BRIGHTNESS_MIN);
        row->levels = SETTINGS_BRIGHTNESS_MAX - SETTINGS_BRIGHTNESS_MIN;
    }
    value_text((Setting)index, row->value, sizeof row->value);
}

static ListModel model_of(const PageState *state)
{
    return (ListModel){settings_count, settings_row, state};
}

static void settings_enter(PageState *state)
{
    list_reset(&state->list, model_of(state));
}

static void settings_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    list_prepare(&view->list, &state->list, model_of(state), area);
    text_copy(view->footer, sizeof view->footer,
              state->subject != 0 ? tr("Gira para cambiar, OK para fijar")
                                  : tr("OK cambia el valor"));
}

/* Pregunta al aparato si tiene chip de reloj y dice que ha respondido: las direcciones del
 * bus que contestan y, si el reloj lo hace, sus nueve registros tal cual. Es para averiguar
 * donde esta el reloj del Neo; no cambia nada. */
static void probe_clock(void)
{
    static const char HEX[] = "0123456789ABCDEF";
    HalTimeProbe probe;
    char text[64];
    hal_time_probe(&probe);
    StringBuilder builder = string_builder_make(text, sizeof text);
    string_builder_append(&builder, probe.answered ? "R:" : "Bus:");
    const uint8_t *bytes = probe.answered ? probe.registers : probe.found;
    int count = probe.answered ? HAL_TIME_PROBE_REGISTERS : probe.count;
    for (int index = 0; index < count; index++) {
        string_builder_append_char(&builder, ' ');
        string_builder_append_char(&builder, HEX[bytes[index] >> 4]);
        string_builder_append_char(&builder, HEX[bytes[index] & 0xF]);
    }
    if (count == 0) {
        string_builder_append(&builder, " —");
    }
    notice_show(text);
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
    case SETTING_CLOCK_CHIP:
        probe_clock();
        return;
    case SETTING_GESTURES:
        nav_push(&PAGE_WELCOME, (PageState){.subject = WELCOME_REVIEW});
        return;
    case SETTING_WRAP:
        store_toggle_option(STORE_WRAP_LISTS);
        shell_apply_options();
        return;
    case SETTING_REST:
        store_toggle_option(STORE_REST_SCREEN);
        return;
    case SETTING_BAR_PERCENT:
        store_toggle_option(STORE_BAR_PERCENT);
        return;
    case SETTING_BAR_CLOCK:
        store_toggle_option(STORE_BAR_CLOCK);
        return;
    case SETTING_BAR_PLAYBACK:
        store_toggle_option(STORE_BAR_PLAYBACK);
        return;
    case SETTING_BACK:
        /* Si las acciones estaban en Power, ceden el sitio y se avisa. */
        if (controls_switch_back()) {
            notice_show(tr("Acciones pasa a Mantener OK"));
        }
        shell_apply_options();
        return;
    case SETTING_ACTIONS:
        if (controls_switch_actions()) {
            notice_show(tr("Atrás pasa a Mantener OK"));
        }
        shell_apply_options();
        return;
    case SETTING_HOLD_TIME:
        controls_next_hold_time();
        shell_apply_options();
        return;
    case SETTING_ACTIONS_WAIT:
        controls_next_actions_wait();
        shell_apply_options();
        return;
    case SETTING_PLAYING_WHEEL:
        controls_next_playing_wheel();
        return;
    case SETTING_FAST_INDEX:
        store_toggle_option(STORE_FAST_INDEX);
        return;
    case SETTING_OK_ASLEEP:
        store_toggle_option(STORE_OK_PAUSES_ASLEEP);
        return;
    case SETTING_EASY_FAST:
        store_toggle_option(STORE_EASY_FAST_SPIN);
        shell_apply_options();
        return;
    case SETTING_WHEEL_LOCK:
        store_toggle_option(STORE_WHEEL_LOCKED_ASLEEP);
        return;
    case SETTING_COVERS:
        store_toggle_option(STORE_LIST_COVERS);
        shell_apply_options();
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
    case SETTING_REPLAY_GAIN:
        now->options[OPTION_REPLAY_GAIN] =
            (uint8_t)((now->options[OPTION_REPLAY_GAIN] + 1) % REPLAY_GAIN_COUNT);
        break;
    case SETTING_FILTER:
        now->filter = (uint8_t)((now->filter + 1) % DAC_FILTER_COUNT);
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

static uint8_t stepped(int value, int direction, int low, int high)
{
    value += direction;
    return (uint8_t)(value > high ? high : value < low ? low : value);
}

/* Un deslizador (brillo o balance) se nota al momento mientras se gira y se guarda al
 * fijarlo. `subject` dice cual se esta cambiando; 0, ninguno. */
static void turn_slider(Setting setting, int direction)
{
    if (setting == SETTING_BALANCE) {
        settings()->balance =
            stepped(settings()->balance, direction, 0, SETTINGS_BALANCE_STEPS - 1);
    } else {
        settings()->brightness = stepped(settings()->brightness, direction, SETTINGS_BRIGHTNESS_MIN,
                                         SETTINGS_BRIGHTNESS_MAX);
    }
    settings_store_apply_hardware(settings());
}

static void settings_input(PageState *state, InputAction action)
{
    bool sliding = state->subject != 0;
    switch (action.kind) {
    case INPUT_TURN:
        if (sliding) {
            turn_slider((Setting)state->subject, action.direction);
        } else {
            list_move(&state->list, model_of(state), action.direction);
        }
        break;
    case INPUT_OK:
        if (ROWS[state->list.cursor].kind == ROW_SLIDER) {
            state->subject = sliding ? 0 : state->list.cursor;
            services_apply_settings();
        } else {
            change((Setting)state->list.cursor);
        }
        break;
    case INPUT_BACK:
        if (sliding) {
            state->subject = 0;
            services_apply_settings();
        } else {
            (void)nav_back();
        }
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
    chrome_footer(canvas, view->footer, NULL);
}

const PageClass PAGE_SETTINGS = {settings_enter, settings_prepare, settings_input, settings_draw};
