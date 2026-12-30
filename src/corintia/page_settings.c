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

/* Configurar tiene dos niveles, como las preferencias de un escritorio: primero las
 * categorias, que caben en pantalla sin desplazar, y dentro de cada una sus ajustes. Asi
 * ningun ajuste queda a mas de unos pocos pasos de rueda. OK cambia el valor de la fila al
 * siguiente; los cambios se aplican y se guardan en el momento. */
typedef enum Setting {
    SETTING_NONE, /* cero: en `subject`, que no se esta moviendo ningun deslizador */
    SETTING_GAIN,
    SETTING_REPLAY_GAIN,
    SETTING_BALANCE,
    SETTING_FILTER,
    SETTING_EQUALIZER,
    SETTING_VOLUME_LIMIT,
    SETTING_SIGNAL,
    SETTING_LIGHT,
    SETTING_BRIGHTNESS,
    SETTING_SCREEN_TIMEOUT,
    SETTING_REST,
    SETTING_AUTO_OFF,
    SETTING_BAR,
    SETTING_BAR_PERCENT,
    SETTING_BAR_CLOCK,
    SETTING_BAR_PLAYBACK,
    SETTING_WRAP,
    SETTING_COVERS,
    SETTING_FAST_INDEX,
    SETTING_EASY_FAST,
    SETTING_BACK,
    SETTING_ACTIONS,
    SETTING_HOLD_TIME,
    SETTING_ACTIONS_WAIT,
    SETTING_PLAYING_WHEEL,
    SETTING_OK_ASLEEP,
    SETTING_WHEEL_LOCK,
    SETTING_VOLUME_SKIPS,
    SETTING_GESTURES,
    SETTING_RESCAN,
    SETTING_TRACKS,
    SETTING_ALBUMS,
    SETTING_LANGUAGE,
    SETTING_CLOCK,
    SETTING_START_SCREEN,
    SETTING_POWER_HOLD,
    SETTING_USB_PROMPT,
    SETTING_ABOUT,
    SETTING_RESET,
    SETTING_COUNT
} Setting;

typedef struct SettingRow {
    RowKind kind;
    const char *label;
} SettingRow;

static const SettingRow ROWS[SETTING_COUNT] = {
    [SETTING_GAIN] = {ROW_SIMPLE, "Ganancia"},
    [SETTING_REPLAY_GAIN] = {ROW_SIMPLE, "Igualar volumen"},
    [SETTING_BALANCE] = {ROW_SLIDER, "Balance"},
    [SETTING_FILTER] = {ROW_SIMPLE, "Filtro del DAC"},
    [SETTING_EQUALIZER] = {ROW_SIMPLE, "Ecualizador"},
    [SETTING_VOLUME_LIMIT] = {ROW_SIMPLE, "Volumen máximo"},
    [SETTING_SIGNAL] = {ROW_SIMPLE, "Señal"},
    [SETTING_LIGHT] = {ROW_TOGGLE, "Esquema claro"},
    [SETTING_BRIGHTNESS] = {ROW_SLIDER, "Brillo"},
    [SETTING_SCREEN_TIMEOUT] = {ROW_SIMPLE, "Apagar la pantalla"},
    [SETTING_REST] = {ROW_TOGGLE, "Pantalla de reposo"},
    [SETTING_AUTO_OFF] = {ROW_SIMPLE, "Apagado automático"},
    [SETTING_BAR] = {ROW_SECTION, "Barra superior"},
    [SETTING_BAR_PERCENT] = {ROW_TOGGLE, "Porcentaje de batería"},
    [SETTING_BAR_CLOCK] = {ROW_TOGGLE, "Hora"},
    [SETTING_BAR_PLAYBACK] = {ROW_TOGGLE, "Iconos de reproducción"},
    [SETTING_WRAP] = {ROW_TOGGLE, "Listas circulares"},
    [SETTING_COVERS] = {ROW_TOGGLE, "Carátulas en las listas"},
    [SETTING_FAST_INDEX] = {ROW_TOGGLE, "Índice al girar rápido"},
    [SETTING_EASY_FAST] = {ROW_TOGGLE, "Giro rápido más fácil"},
    [SETTING_BACK] = {ROW_SIMPLE, "Atrás"},
    [SETTING_ACTIONS] = {ROW_SIMPLE, "Acciones"},
    [SETTING_HOLD_TIME] = {ROW_SIMPLE, "Tiempo de mantener"},
    [SETTING_ACTIONS_WAIT] = {ROW_SIMPLE, "Espera para acciones"},
    [SETTING_PLAYING_WHEEL] = {ROW_SIMPLE, "Rueda al reproducir"},
    [SETTING_OK_ASLEEP] = {ROW_TOGGLE, "OK pausa a oscuras"},
    [SETTING_WHEEL_LOCK] = {ROW_TOGGLE, "Rueda quieta a oscuras"},
    [SETTING_VOLUME_SKIPS] = {ROW_TOGGLE, "Mantener Vol cambia pista"},
    [SETTING_GESTURES] = {ROW_SIMPLE, "Ver los gestos"},
    [SETTING_RESCAN] = {ROW_SIMPLE, "Volver a leer la tarjeta"},
    [SETTING_TRACKS] = {ROW_SIMPLE, "Pistas"},
    [SETTING_ALBUMS] = {ROW_SIMPLE, "Álbumes"},
    [SETTING_LANGUAGE] = {ROW_SIMPLE, "Idioma"},
    [SETTING_CLOCK] = {ROW_SIMPLE, "Fecha y hora"},
    [SETTING_START_SCREEN] = {ROW_SIMPLE, "Al encender"},
    [SETTING_POWER_HOLD] = {ROW_TOGGLE, "Encender manteniendo"},
    [SETTING_USB_PROMPT] = {ROW_TOGGLE, "Preguntar al conectar USB"},
    [SETTING_ABOUT] = {ROW_SIMPLE, "Acerca de"},
    [SETTING_RESET] = {ROW_SIMPLE, "Restablecer…"},
};

/* Las categorias, en el orden en que se ven. Bluetooth no tiene filas: abre su pagina. */
typedef enum Group {
    GROUP_SOUND,
    GROUP_BLUETOOTH,
    GROUP_SCREEN,
    GROUP_LISTS,
    GROUP_CONTROLS,
    GROUP_LIBRARY,
    GROUP_SYSTEM,
    GROUP_COUNT
} Group;

enum {
    GROUP_ROWS = 9,
    SLIDING_SHIFT = 8, /* `subject` de una categoria: ella, y encima el deslizador en curso */
    GROUP_MASK = (1 << SLIDING_SHIFT) - 1
};

typedef struct GroupInfo {
    const char *label;
    IconId icon;
    uint8_t rows[GROUP_ROWS]; /* acaba en SETTING_NONE si no las usa todas */
} GroupInfo;

static const GroupInfo GROUPS[GROUP_COUNT] = {
    [GROUP_SOUND] = {"Sonido",
                     ICON_VOLUME,
                     {SETTING_GAIN, SETTING_REPLAY_GAIN, SETTING_BALANCE, SETTING_FILTER,
                      SETTING_EQUALIZER, SETTING_VOLUME_LIMIT, SETTING_SIGNAL}},
    [GROUP_BLUETOOTH] = {"Bluetooth", ICON_BLUETOOTH, {SETTING_NONE}},
    [GROUP_SCREEN] = {"Pantalla y energía",
                      ICON_SUN,
                      {SETTING_LIGHT, SETTING_BRIGHTNESS, SETTING_SCREEN_TIMEOUT, SETTING_REST,
                       SETTING_AUTO_OFF, SETTING_BAR, SETTING_BAR_PERCENT, SETTING_BAR_CLOCK,
                       SETTING_BAR_PLAYBACK}},
    [GROUP_LISTS] = {"Navegación",
                     ICON_LINES,
                     {SETTING_WRAP, SETTING_COVERS, SETTING_FAST_INDEX, SETTING_EASY_FAST}},
    [GROUP_CONTROLS] = {"Controles",
                        ICON_WHEEL,
                        {SETTING_BACK, SETTING_ACTIONS, SETTING_HOLD_TIME, SETTING_ACTIONS_WAIT,
                         SETTING_PLAYING_WHEEL, SETTING_VOLUME_SKIPS, SETTING_OK_ASLEEP,
                         SETTING_WHEEL_LOCK, SETTING_GESTURES}},
    [GROUP_LIBRARY] = {"Biblioteca", ICON_NOTE, {SETTING_RESCAN, SETTING_TRACKS, SETTING_ALBUMS}},
    [GROUP_SYSTEM] = {"Sistema",
                      ICON_INFO,
                      {SETTING_LANGUAGE, SETTING_CLOCK, SETTING_START_SCREEN, SETTING_POWER_HOLD,
                       SETTING_USB_PROMPT, SETTING_ABOUT, SETTING_RESET}},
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
    static const char *const GAIN[] = {"Baja", "Alta"};
    enum {
        SECONDS_PER_MINUTE = 60
    };
    switch (setting) {
    case SETTING_GAIN:
        text_copy(text, capacity, tr(GAIN[settings()->gain % GAIN_LEVEL_COUNT]));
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
    case SETTING_VOLUME_LIMIT:
        if (controls_volume_limit() == SETTINGS_VOLUME_MAX) {
            text_copy(text, capacity, tr("Sin límite"));
        } else {
            text_count(text, capacity, controls_volume_limit() * 100u / SETTINGS_VOLUME_MAX, "%",
                       "%");
        }
        break;
    case SETTING_FILTER:
        text_copy(text, capacity, filter_brief(settings()->filter));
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
        text_copy(text, capacity, lang_name(lang_index()));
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
    case SETTING_START_SCREEN:
        text_copy(text, capacity,
                  settings()->start_screen == START_NOW_PLAYING ? tr("Reproduciendo")
                                                                : tr("Inicio"));
        break;
    case SETTING_ABOUT:
        text_copy(text, capacity, CORINTIA_VERSION);
        break;
    default:
        break;
    }
}

static Group group_of(const PageState *state)
{
    return (Group)(state->subject & GROUP_MASK);
}

static Setting sliding(const PageState *state)
{
    return (Setting)(state->subject >> SLIDING_SHIFT);
}

/* La espera solo cuenta cuando atras y acciones comparten OK; si no, la fila no esta. */
static bool shown(Setting setting)
{
    return setting != SETTING_ACTIONS_WAIT || controls_ladder();
}

const char *settings_signal_row(int index, char *text, size_t capacity)
{
    static const uint8_t SHOWN[] = {SETTING_REPLAY_GAIN, SETTING_GAIN, SETTING_FILTER,
                                    SETTING_EQUALIZER};
    value_text((Setting)SHOWN[index], text, capacity);
    return tr(ROWS[SHOWN[index]].label);
}

/* El ajuste de la fila `index` de la categoria, o SETTING_NONE pasado el final. */
static Setting setting_at(Group group, int index)
{
    for (int row = 0; row < GROUP_ROWS && GROUPS[group].rows[row] != SETTING_NONE; row++) {
        Setting setting = (Setting)GROUPS[group].rows[row];
        if (shown(setting) && index-- == 0) {
            return setting;
        }
    }
    return SETTING_NONE;
}

static int settings_count(const void *context)
{
    const PageState *state = context;
    int count = 0;
    while (setting_at(group_of(state), count) != SETTING_NONE) {
        count++;
    }
    return count;
}

static bool is_on(const PageState *state, Setting setting)
{
    switch (setting) {
    case SETTING_LIGHT:
        return settings()->options[OPTION_THEME] == THEME_LIGHT;
    case SETTING_WRAP:
        return store.options[STORE_WRAP_LISTS];
    case SETTING_COVERS:
        return store.options[STORE_LIST_COVERS];
    case SETTING_REST:
        return store.options[STORE_REST_SCREEN];
    case SETTING_POWER_HOLD:
        return settings()->options[OPTION_POWER_ON] == POWER_ON_HOLD;
    case SETTING_USB_PROMPT:
        return settings()->options[OPTION_USB_PROMPT] == USB_PROMPT_ON;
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
    case SETTING_VOLUME_SKIPS:
        return store.options[STORE_VOLUME_SKIPS];
    case SETTING_BRIGHTNESS:
    case SETTING_BALANCE:
        return sliding(state) == setting; /* el deslizador que se esta cambiando */
    default:
        return false;
    }
}

static void settings_row(const void *context, int index, Row *row)
{
    const PageState *state = context;
    Setting setting = setting_at(group_of(state), index);
    *row = row_blank(ROWS[setting].kind);
    text_copy(row->label, sizeof row->label, tr(ROWS[setting].label));
    row->on = is_on(state, setting);
    if (setting == SETTING_BALANCE) {
        row->level = settings()->balance;
        row->levels = SETTINGS_BALANCE_STEPS - 1;
    } else {
        row->level = (uint8_t)(settings()->brightness - SETTINGS_BRIGHTNESS_MIN);
        row->levels = SETTINGS_BRIGHTNESS_MAX - SETTINGS_BRIGHTNESS_MIN;
    }
    value_text(setting, row->value, sizeof row->value);
}

static ListModel model_of(const PageState *state)
{
    return (ListModel){settings_count, settings_row, state};
}

static void settings_enter(PageState *state)
{
    list_reset(&state->list, model_of(state));
}

/* El pie dice lo que hara OK en la fila del cursor: abrir otra pantalla, cambiar el valor
 * o, en las filas que solo informan o que ya dicen lo que hacen, nada. */
static const char *footer_of(Setting setting)
{
    switch (setting) {
    case SETTING_FILTER:
    case SETTING_EQUALIZER:
    case SETTING_SIGNAL:
    case SETTING_GESTURES:
    case SETTING_LANGUAGE:
    case SETTING_CLOCK:
    case SETTING_ABOUT:
    case SETTING_RESET:
        return "OK abre";
    case SETTING_RESCAN:
    case SETTING_TRACKS:
    case SETTING_ALBUMS:
        return "";
    default:
        return "OK cambia el valor";
    }
}

static void settings_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    list_prepare(&view->list, &state->list, model_of(state), area);
    text_copy(view->footer, sizeof view->footer,
              sliding(state) != SETTING_NONE ? tr("Gira para cambiar, OK para fijar")
                                             : tr(footer_of(setting_at(group_of(state),
                                                                       state->list.cursor))));
}

static void change(Setting setting)
{
    Settings *now = settings();
    switch (setting) {
    case SETTING_RESCAN:
        shell_rescan();
        return;
    case SETTING_RESET:
        nav_open_sheet(&SHEET_RESET, (PageState){0});
        return;
    case SETTING_CLOCK:
        nav_push(&PAGE_CLOCK, (PageState){0});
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
    case SETTING_VOLUME_LIMIT:
        controls_next_volume_limit();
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
    case SETTING_VOLUME_SKIPS:
        store_toggle_option(STORE_VOLUME_SKIPS);
        shell_apply_options();
        return;
    case SETTING_COVERS:
        store_toggle_option(STORE_LIST_COVERS);
        shell_apply_options();
        return;
    case SETTING_EQUALIZER:
        nav_push(&PAGE_EQUALIZER, (PageState){0});
        return;
    case SETTING_FILTER:
        nav_push(&PAGE_FILTER, (PageState){0});
        return;
    case SETTING_ABOUT:
        nav_push(&PAGE_ABOUT, (PageState){0});
        return;
    case SETTING_SIGNAL:
        nav_push(&PAGE_SIGNAL, (PageState){0});
        return;
    case SETTING_LANGUAGE:
        nav_push(&PAGE_WELCOME, (PageState){.subject = WELCOME_LANGUAGE});
        return;
    case SETTING_LIGHT:
        now->options[OPTION_THEME] =
            now->options[OPTION_THEME] == THEME_LIGHT ? THEME_DARK : THEME_LIGHT;
        break;
    case SETTING_START_SCREEN:
        now->start_screen =
            now->start_screen == START_NOW_PLAYING ? START_MAIN_MENU : START_NOW_PLAYING;
        break;
    case SETTING_POWER_HOLD:
        now->options[OPTION_POWER_ON] =
            now->options[OPTION_POWER_ON] == POWER_ON_HOLD ? POWER_ON_PRESS : POWER_ON_HOLD;
        break;
    case SETTING_USB_PROMPT:
        now->options[OPTION_USB_PROMPT] =
            now->options[OPTION_USB_PROMPT] == USB_PROMPT_ON ? USB_PROMPT_OFF : USB_PROMPT_ON;
        break;
    case SETTING_GAIN:
        now->gain = (GainLevel)((now->gain + 1) % GAIN_LEVEL_COUNT);
        break;
    case SETTING_REPLAY_GAIN:
        now->options[OPTION_REPLAY_GAIN] =
            (uint8_t)((now->options[OPTION_REPLAY_GAIN] + 1) % REPLAY_GAIN_COUNT);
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
    Setting moving = sliding(state);
    Setting chosen = setting_at(group_of(state), state->list.cursor);
    switch (action.kind) {
    case INPUT_TURN:
        if (moving != SETTING_NONE) {
            turn_slider(moving, action.direction);
        } else {
            list_move(&state->list, model_of(state), action.direction);
        }
        break;
    case INPUT_OK:
        if (ROWS[chosen].kind == ROW_SLIDER) {
            state->subject =
                (int)group_of(state) | (moving != SETTING_NONE ? 0 : (int)chosen << SLIDING_SHIFT);
            services_apply_settings();
        } else {
            change(chosen);
        }
        break;
    case INPUT_BACK:
        if (moving != SETTING_NONE) {
            state->subject = (int)group_of(state);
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
    chrome_header(canvas, tr(GROUPS[group_of(state)].label), true);
    list_draw(&view->list, canvas);
    chrome_footer(canvas, view->footer, NULL);
}

static const PageClass PAGE_SETTINGS_GROUP = {settings_enter, settings_prepare, settings_input,
                                              settings_draw};

/* ---- El primer nivel: las categorias, cada una con un resumen de como esta ---- */

static void group_summary(Group group, char *text, size_t capacity)
{
    switch (group) {
    case GROUP_SOUND:
        text_copy(text, capacity,
                  settings()->gain == GAIN_LOW ? tr("Ganancia baja") : tr("Ganancia alta"));
        break;
    case GROUP_BLUETOOTH:
        text_copy(text, capacity, bluetooth_summary());
        break;
    case GROUP_SCREEN:
        text_copy(text, capacity,
                  settings()->options[OPTION_THEME] == THEME_LIGHT ? tr("Claro") : tr("Oscuro"));
        break;
    case GROUP_LIBRARY:
        text_count(text, capacity, browse_count(library(), browse_root_query(BROWSE_ALL_SONGS)),
                   tr("pista"), tr("pistas"));
        break;
    case GROUP_SYSTEM:
        text_copy(text, capacity, CORINTIA_VERSION);
        break;
    default:
        break;
    }
}

static int groups_count(const void *context)
{
    (void)context;
    return GROUP_COUNT;
}

static void groups_row(const void *context, int index, Row *row)
{
    (void)context;
    *row = row_blank(ROW_SIMPLE);
    row->has_icon = true;
    row->icon = GROUPS[index].icon;
    text_copy(row->label, sizeof row->label, tr(GROUPS[index].label));
    group_summary((Group)index, row->value, sizeof row->value);
}

static const ListModel GROUPS_MODEL = {groups_count, groups_row, NULL};

static void groups_enter(PageState *state)
{
    list_reset(&state->list, GROUPS_MODEL);
}

static void position_text(const ListView *list, int count, char *text, size_t capacity)
{
    StringBuilder builder = string_builder_make(text, capacity);
    string_builder_append_unsigned(&builder, (uint32_t)list->cursor + 1);
    string_builder_append(&builder, " / ");
    string_builder_append_unsigned(&builder, (uint32_t)count);
}

static void groups_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    list_prepare(&view->list, &state->list, GROUPS_MODEL, area);
    text_copy(view->footer, sizeof view->footer, tr("OK abre"));
    position_text(&state->list, GROUP_COUNT, view->position, sizeof view->position);
}

static void groups_input(PageState *state, InputAction action)
{
    switch (action.kind) {
    case INPUT_TURN:
        list_move(&state->list, GROUPS_MODEL, action.direction);
        break;
    case INPUT_OK:
        if (state->list.cursor == GROUP_BLUETOOTH) {
            nav_push(&PAGE_BLUETOOTH, (PageState){0});
        } else {
            nav_push(&PAGE_SETTINGS_GROUP, (PageState){.subject = state->list.cursor});
        }
        break;
    case INPUT_BACK:
        (void)nav_back();
        break;
    default:
        break;
    }
}

static void groups_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    chrome_header(canvas, tr("Configurar"), true);
    list_draw(&view->list, canvas);
    chrome_footer(canvas, view->footer, view->position);
}

const PageClass PAGE_SETTINGS = {groups_enter, groups_prepare, groups_input, groups_draw};
