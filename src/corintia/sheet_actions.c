#include <stddef.h>

#include "core/string_builder.h"
#include "corintia/controls.h"
#include "corintia/lang.h"
#include "corintia/lrc.h"
#include "corintia/media.h"
#include "corintia/notice.h"
#include "corintia/services.h"
#include "corintia/sheet.h"
#include "corintia/shell.h"
#include "corintia/store.h"
#include "corintia/text.h"

/* Hojas de acciones: lo que se puede hacer con la fila elegida (mantener OK), con lo que
 * suena (mantener OK en Reproduciendo) y con el aparato (mantener Power). */
typedef enum Action {
    ACTION_PLAY,
    ACTION_PLAY_SHUFFLED,
    ACTION_PLAY_NEXT,
    ACTION_ADD_TO_QUEUE,
    ACTION_SHUFFLE,
    ACTION_REPEAT,
    ACTION_OPEN_ALBUM,
    ACTION_OPEN_ARTIST,
    ACTION_FAVORITE,
    ACTION_FAVORITE_TRACK,
    ACTION_PIN,
    ACTION_TRACK_INFO,
    ACTION_LYRICS,
    ACTION_SEEK,
    ACTION_LETTERS,
    ACTION_NOW_PLAYING,
    ACTION_HOME,
    ACTION_RESET_SETTINGS,
    ACTION_RESET_FACTORY,
    ACTION_GAIN, /* los accesos del menu rapido: cambian en el sitio */
    ACTION_EQUALIZER,
    ACTION_BRIGHTNESS,
    ACTION_BLUETOOTH,
    ACTION_SCREEN_OFF,
    ACTION_POWER_OFF,
    ACTION_RESTART,
    ACTION_OFF_AFTER_TRACK,
    ACTION_SLEEP_TIMER,
    ACTION_CANCEL
} Action;

enum {
    ACTION_CAPACITY = 12 /* si pasan de las que caben, la hoja se desplaza */
};

static struct {
    Action actions[ACTION_CAPACITY];
    int count;
    BrowseItem item;
    BrowseQuery child; /* la lista que abre la fila: lo que se ancla a Inicio */
    uint16_t album;    /* el album al que se refiere «favoritas» */
    char title[PAGE_TITLE_BYTES];
    char detail[PAGE_POSITION_BYTES]; /* a la derecha del titulo: la bateria en el menu rapido */
} sheet;

static void add(Action action)
{
    if (sheet.count < ACTION_CAPACITY) {
        sheet.actions[sheet.count++] = action;
    }
}

static const char *repeat_name(RepeatMode repeat)
{
    return repeat == REPEAT_ALL ? tr("Todo") : repeat == REPEAT_ONE ? tr("Una pista") : tr("No");
}

static int action_count(const void *context)
{
    (void)context;
    return sheet.count;
}

/* En el menu rapido (mantener Power) cada fila lleva icono. Arriba van los accesos, que cambian un ajuste sin
 * cerrar la hoja y ensenan a la derecha como esta; debajo, lo que apaga, y lo que apaga mas
 * tarde en su propio grupo. */
static void power_row_look(Action action, int index, Row *row)
{
    static const IconId ICONS[] = {
        [ACTION_GAIN - ACTION_GAIN] = ICON_VOLUME,
        [ACTION_EQUALIZER - ACTION_GAIN] = ICON_LINES,
        [ACTION_BRIGHTNESS - ACTION_GAIN] = ICON_SUN,
        [ACTION_BLUETOOTH - ACTION_GAIN] = ICON_BLUETOOTH,
        [ACTION_SCREEN_OFF - ACTION_GAIN] = ICON_MOON,
        [ACTION_POWER_OFF - ACTION_GAIN] = ICON_POWER,
        [ACTION_RESTART - ACTION_GAIN] = ICON_RESTART,
        [ACTION_OFF_AFTER_TRACK - ACTION_GAIN] = ICON_TRACK_END,
        [ACTION_SLEEP_TIMER - ACTION_GAIN] = ICON_CLOCK,
        [ACTION_CANCEL - ACTION_GAIN] = ICON_CLOSE,
    };
    enum {
        SIGNAL_GAIN = 1, /* las filas de settings_signal_row */
        SIGNAL_EQUALIZER = 3
    };
    if (action < ACTION_GAIN) {
        return;
    }
    row->has_icon = true;
    row->icon = ICONS[action - ACTION_GAIN];
    row->dimmed = action == ACTION_CANCEL;
    if (index > 0 && (action == ACTION_SCREEN_OFF || sheet.actions[index - 1] == ACTION_RESTART)) {
        row->divider = true;
    }
    if (action == ACTION_GAIN || action == ACTION_EQUALIZER) {
        (void)settings_signal_row(action == ACTION_GAIN ? SIGNAL_GAIN : SIGNAL_EQUALIZER,
                                  row->value, sizeof row->value);
    } else if (action == ACTION_BRIGHTNESS) {
        text_count(row->value, sizeof row->value, services.settings.settings.brightness, "", "");
    } else if (action == ACTION_BLUETOOTH) {
        text_copy(row->value, sizeof row->value, bluetooth_summary());
    }
}

static void action_row(const void *context, int index, Row *row)
{
    static const char *const LABELS[] = {
        [ACTION_PLAY] = "Reproducir",
        [ACTION_PLAY_SHUFFLED] = "Reproducir en aleatorio",
        [ACTION_PLAY_NEXT] = "Reproducir a continuación",
        [ACTION_ADD_TO_QUEUE] = "Añadir a la cola",
        [ACTION_SHUFFLE] = "Aleatorio",
        [ACTION_REPEAT] = "Repetir",
        [ACTION_OPEN_ALBUM] = "Ver el álbum",
        [ACTION_OPEN_ARTIST] = "Ver el artista",
        [ACTION_FAVORITE] = "Álbum a favoritas",
        [ACTION_FAVORITE_TRACK] = "Pista a favoritas",
        [ACTION_PIN] = "Anclar a Inicio",
        [ACTION_TRACK_INFO] = "Información",
        [ACTION_LYRICS] = "Letra de la canción",
        [ACTION_SEEK] = "Ir a una posición…",
        [ACTION_LETTERS] = "Ir a la letra…",
        [ACTION_NOW_PLAYING] = "Ir a Reproduciendo",
        [ACTION_HOME] = "Ir a Inicio",
        [ACTION_RESET_SETTINGS] = "Solo los ajustes",
        [ACTION_RESET_FACTORY] = "De fábrica, con asistente",
        [ACTION_GAIN] = "Ganancia",
        [ACTION_EQUALIZER] = "Ecualizador",
        [ACTION_BRIGHTNESS] = "Brillo",
        [ACTION_BLUETOOTH] = "Bluetooth",
        [ACTION_SCREEN_OFF] = "Apagar la pantalla",
        [ACTION_POWER_OFF] = "Apagar",
        [ACTION_RESTART] = "Reiniciar",
        [ACTION_OFF_AFTER_TRACK] = "Apagar al acabar la pista",
        [ACTION_SLEEP_TIMER] = "Temporizador",
        [ACTION_CANCEL] = "Cancelar",
    };
    (void)context;
    Action action = sheet.actions[index];
    *row = row_blank(ROW_SIMPLE);
    text_copy(row->label, sizeof row->label, tr(LABELS[action]));
    row->divider =
        index > 0 &&
        (action == ACTION_LETTERS || action == ACTION_NOW_PLAYING || action == ACTION_CANCEL ||
         (action == ACTION_HOME && sheet.actions[index - 1] != ACTION_NOW_PLAYING &&
          sheet.actions[index - 1] != ACTION_LETTERS));
    power_row_look(action, index, row);
    if (action == ACTION_SHUFFLE) {
        row->kind = ROW_TOGGLE;
        row->on = status.playback.shuffle != SHUFFLE_OFF;
    } else if (action == ACTION_LYRICS) {
        row->kind = ROW_TOGGLE;
        row->on = now_playing_lyrics_wanted();
    } else if (action == ACTION_FAVORITE &&
               favorites_store_contains_album(&services.favorites, sheet.album)) {
        text_copy(row->label, sizeof row->label, tr("Quitar álbum de favoritas"));
    } else if (action == ACTION_FAVORITE_TRACK && store_track_favorite(sheet.item.index)) {
        text_copy(row->label, sizeof row->label, tr("Quitar pista de favoritas"));
    } else if (action == ACTION_PIN && store_pinned(sheet.child)) {
        text_copy(row->label, sizeof row->label, tr("Quitar de Inicio"));
    } else if (action == ACTION_OFF_AFTER_TRACK && shell_off_after_track_on()) {
        text_copy(row->label, sizeof row->label, tr("No apagar al acabar"));
    } else if (action == ACTION_SLEEP_TIMER) {
        if (shell_sleep_minutes() == 0) {
            text_copy(row->value, sizeof row->value, tr("No"));
        } else {
            text_count(row->value, sizeof row->value, shell_sleep_minutes(), "min", "min");
        }
    } else if (action == ACTION_REPEAT) {
        text_copy(row->value, sizeof row->value, repeat_name(status.playback.repeat));
    }
}

static const ListModel MODEL = {action_count, action_row, NULL};

static void add_endings(bool from_now_playing)
{
    if (status.playback.has_track && !from_now_playing) {
        add(ACTION_NOW_PLAYING);
    }
    add(ACTION_HOME);
}

/* Acciones para la fila `subject` de la lista `query`. */
static void row_actions_enter(PageState *state)
{
    char detail[MEDIA_TEXT_BYTES];
    sheet.count = 0;
    sheet.detail[0] = '\0';
    sheet.title[0] = '\0';
    if (browse_item(library(), state->query, (uint32_t)state->subject, &sheet.item)) {
        (void)browse_item_text(
            library(), state->query, sheet.item,
            (BrowseText){sheet.title, sizeof sheet.title, detail, sizeof detail});
    }
    /* Una pista ya se reproduce con OK: su menu empieza por lo que OK no hace. */
    if (sheet.item.kind != BROWSE_ITEM_TRACK) {
        add(ACTION_PLAY);
    }
    if (sheet.item.kind == BROWSE_ITEM_TRACK) {
        add(ACTION_PLAY_NEXT);
        add(ACTION_ADD_TO_QUEUE);
        add(ACTION_FAVORITE_TRACK);
        add(ACTION_OPEN_ALBUM);
        add(ACTION_OPEN_ARTIST);
        add(ACTION_TRACK_INFO);
    } else {
        add(ACTION_PLAY_SHUFFLED);
    }
    if (sheet.item.kind == BROWSE_ITEM_ALBUM) {
        sheet.album = sheet.item.index;
        add(ACTION_FAVORITE);
    }
    if (sheet.item.kind != BROWSE_ITEM_TRACK &&
        browse_child(state->query, sheet.item, &sheet.child)) {
        add(ACTION_PIN);
    }
    if (browse_has_letters(state->query.kind)) {
        add(ACTION_LETTERS);
    }
    add_endings(false);
    list_reset(&state->list, MODEL);
}

static void playing_actions_enter(PageState *state)
{
    TrackText track;
    sheet.count = 0;
    sheet.detail[0] = '\0';
    sheet.item = (BrowseItem){BROWSE_ITEM_TRACK, LIBRARY_TRACKS, status.playback.track};
    text_copy(sheet.title, sizeof sheet.title,
              media_track(status.playback.track, &track) ? track.title : tr("Reproduciendo"));
    add(ACTION_SEEK);
    /* Con la barra de iconos a la vista, aleatorio y repetir ya estan en ella: repetirlos
     * aqui solo alarga la hoja. Sin barra, este es el unico sitio donde cambiarlos. */
    if (controls_playing_wheel() != CONTROL_WHEEL_ACTIONS) {
        add(ACTION_SHUFFLE);
        add(ACTION_REPEAT);
    }
    add(ACTION_OPEN_ALBUM);
    add(ACTION_OPEN_ARTIST);
    add(ACTION_FAVORITE_TRACK);
    sheet.album = track.album_index;
    add(ACTION_FAVORITE);
    add(ACTION_TRACK_INFO);
    /* Solo si la pista trae letra: se elige verla a ella o a la caratula. */
    if (lrc_any()) {
        add(ACTION_LYRICS);
    }
    add_endings(true);
    list_reset(&state->list, MODEL);
}

static void power_enter(PageState *state)
{
    sheet.count = 0;
    sheet.detail[0] = '\0';
    text_copy(sheet.title, sizeof sheet.title, tr("Menú rápido"));
    if (status.battery_known) {
        StringBuilder battery = string_builder_make(sheet.detail, sizeof sheet.detail);
        string_builder_append_unsigned(&battery, status.battery_percent);
        string_builder_append(&battery, " %");
    }
    add(ACTION_GAIN);
    add(ACTION_EQUALIZER);
    add(ACTION_BRIGHTNESS);
    add(ACTION_BLUETOOTH);
    add(ACTION_SCREEN_OFF);
    add(ACTION_POWER_OFF);
    add(ACTION_RESTART);
    if (status.playback.has_track) {
        add(ACTION_OFF_AFTER_TRACK);
    }
    add(ACTION_SLEEP_TIMER);
    add(ACTION_CANCEL);
    list_reset(&state->list, MODEL);
    /* El cursor empieza donde siempre, en apagar la pantalla: Power y OK sigue haciendo lo
     * mismo, y un OK de mas no cambia la ganancia. Los accesos quedan un giro hacia atras. */
    state->list.cursor = ACTION_SCREEN_OFF - ACTION_GAIN;
}

/* Confirmar la vuelta a los valores de fabrica. Cancelar va primero: un OK de mas no borra
 * nada. Hay dos alcances: solo los ajustes, o tambien el asistente del primer arranque
 * (idioma, gestos y hora), que deja el aparato como recien instalado. Ninguno toca la
 * musica ni lo guardado: favoritas, anclados y recientes siguen ahi. */
static void reset_enter(PageState *state)
{
    sheet.count = 0;
    sheet.detail[0] = '\0';
    text_copy(sheet.title, sizeof sheet.title, tr("Restablecer"));
    add(ACTION_CANCEL);
    add(ACTION_RESET_SETTINGS);
    add(ACTION_RESET_FACTORY);
    list_reset(&state->list, MODEL);
}

static void actions_prepare(PageState *state, PageView *view)
{
    sheet_prepare(view, &state->list, MODEL, sheet.title);
    text_copy(view->position, sizeof view->position, sheet.detail);
}

static void play_item(const PageState *state, bool shuffled)
{
    bool started;
    BrowseQuery tracks;
    if (sheet.item.kind == BROWSE_ITEM_TRACK) {
        started = media_play_row(state->query, state->subject);
    } else {
        uint32_t count = media_tracks_of(state->query, sheet.item, &tracks)
                             ? browse_count(library(), tracks)
                             : 0;
        int first = shuffled && count > 0 ? (int)(services.now_ms % count) : 0;
        started = count > 0 && media_play(tracks, first, shuffled);
    }
    if (!started) {
        notice_show(tr("No se puede reproducir"));
        return;
    }
    now_playing_open();
}

static void queue_notice(PlayerUpNextResult result, const char *added)
{
    switch (result) {
    case PLAYER_UP_NEXT_ADDED:
    case PLAYER_UP_NEXT_STARTED:
        notice_show(added);
        break;
    case PLAYER_UP_NEXT_FULL:
        notice_show(tr("La cola está llena"));
        break;
    case PLAYER_UP_NEXT_FAILED:
        notice_show(tr("No se puede añadir"));
        break;
    }
}

static void open_related(Action action)
{
    TrackText track;
    if (!media_track(sheet.item.index, &track)) {
        return;
    }
    if (action == ACTION_OPEN_ALBUM) {
        browse_open(media_album_tracks(track.album_index), 0);
        return;
    }
    BrowseQuery albums;
    BrowseItem artist = {BROWSE_ITEM_GROUP, LIBRARY_ARTISTS, track.artist_index};
    if (browse_child(browse_root_query(BROWSE_ARTISTS), artist, &albums)) {
        browse_open(albums, 0);
    }
}

static void run(const PageState *state, Action action)
{
    uint32_t seed = services.now_ms;
    switch (action) {
    case ACTION_PLAY:
        play_item(state, false);
        break;
    case ACTION_PLAY_SHUFFLED:
        play_item(state, true);
        break;
    case ACTION_PLAY_NEXT:
        queue_notice(player_play_next(&services.player, sheet.item.index),
                     tr("Sonará a continuación"));
        break;
    case ACTION_ADD_TO_QUEUE:
        queue_notice(player_add_to_up_next(&services.player, sheet.item.index),
                     tr("Añadida a la cola"));
        break;
    case ACTION_OPEN_ALBUM:
    case ACTION_OPEN_ARTIST:
        open_related(action);
        break;
    case ACTION_FAVORITE:
        switch (favorites_store_toggle_album(&services.favorites, sheet.album).change) {
        case FAVORITE_ADDED:
            notice_show(tr("Álbum añadido a favoritas"));
            break;
        case FAVORITE_REMOVED:
            notice_show(tr("Álbum quitado de favoritas"));
            break;
        case FAVORITE_FULL:
            notice_show(tr("Favoritas está llena"));
            break;
        }
        break;
    case ACTION_FAVORITE_TRACK: {
        bool was = store_track_favorite(sheet.item.index);
        if (!store_toggle_track(sheet.item.index)) {
            notice_show(tr("Favoritas está llena"));
        } else {
            notice_show(was ? tr("Pista quitada de favoritas") : tr("Pista añadida a favoritas"));
        }
        break;
    }
    case ACTION_PIN:
        if (!store_toggle_pin(sheet.child)) {
            notice_show(tr("Inicio ya tiene tres anclados"));
        } else {
            notice_show(store_pinned(sheet.child) ? tr("Anclado a Inicio")
                                                  : tr("Quitado de Inicio"));
        }
        break;
    case ACTION_TRACK_INFO:
        nav_push(&PAGE_TRACK_INFO, (PageState){.subject = sheet.item.index});
        break;
    case ACTION_SEEK:
        nav_open_sheet(&SHEET_SEEK, (PageState){0});
        break;
    case ACTION_LETTERS:
        nav_open_sheet(&SHEET_LETTERS, *state);
        break;
    case ACTION_NOW_PLAYING:
        now_playing_open();
        break;
    case ACTION_HOME:
        nav_home();
        break;
    case ACTION_RESET_SETTINGS:
        services_reset_settings();
        store_reset_preferences();
        shell_apply_options();
        notice_show(tr("Ajustes restablecidos"));
        break;
    case ACTION_RESET_FACTORY:
        services_reset_settings();
        store_reset_preferences();
        store_forget_welcome();
        shell_apply_options();
        nav_home();
        nav_push(&PAGE_WELCOME, (PageState){0});
        break;
    case ACTION_GAIN:
    case ACTION_BRIGHTNESS: {
        Settings *now = &services.settings.settings;
        if (action == ACTION_GAIN) {
            now->gain = (GainLevel)((now->gain + 1) % GAIN_LEVEL_COUNT);
        } else {
            now->brightness = now->brightness < SETTINGS_BRIGHTNESS_MAX
                                  ? (uint8_t)(now->brightness + 1)
                                  : SETTINGS_BRIGHTNESS_MIN;
        }
        services_apply_settings();
        break;
    }
    case ACTION_EQUALIZER:
        equalizer_next_preset();
        break;
    case ACTION_BLUETOOTH:
        bluetooth_link_set_enabled(&services.bluetooth, !services.bluetooth.saved.enabled,
                                   services.now_ms);
        break;
    case ACTION_SCREEN_OFF:
        shell_screen_off();
        break;
    case ACTION_RESTART:
        shell_restart();
        break;
    case ACTION_POWER_OFF:
        shell_power_off();
        break;
    case ACTION_OFF_AFTER_TRACK:
        shell_off_after_track(!shell_off_after_track_on());
        notice_show(shell_off_after_track_on() ? tr("Se apagará al acabar la pista")
                                               : tr("Ya no se apagará"));
        break;
    case ACTION_SLEEP_TIMER:
        shell_sleep_timer_next();
        break;
    case ACTION_LYRICS:
        store_toggle_option(STORE_LYRICS);
        break;
    case ACTION_SHUFFLE:
        player_set_shuffle(&services.player,
                           status.playback.shuffle == SHUFFLE_OFF ? SHUFFLE_SONGS : SHUFFLE_OFF,
                           seed);
        break;
    case ACTION_REPEAT:
        player_set_repeat(&services.player,
                          (RepeatMode)((status.playback.repeat + 1) % REPEAT_MODE_COUNT));
        break;
    case ACTION_CANCEL:
        break;
    }
}

static void actions_input(PageState *state, InputAction action)
{
    switch (action.kind) {
    case INPUT_TURN:
        list_move(&state->list, MODEL, action.direction);
        break;
    case INPUT_OK: {
        Action chosen = sheet.actions[state->list.cursor];
        PageState copy = *state;
        /* Aleatorio, Repetir, el temporizador y los accesos del menu rapido cambian en el sitio;
         * lo demas cierra la hoja. */
        if (chosen != ACTION_SHUFFLE && chosen != ACTION_REPEAT && chosen != ACTION_SLEEP_TIMER &&
            (chosen < ACTION_GAIN || chosen > ACTION_BLUETOOTH)) {
            nav_close_sheet();
        }
        run(&copy, chosen);
        break;
    }
    case INPUT_BACK:
    case INPUT_POWER_MENU:
        nav_close_sheet();
        break;
    default:
        break;
    }
}

static void actions_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    sheet_draw(view, canvas);
}

const PageClass SHEET_ACTIONS = {row_actions_enter, actions_prepare, actions_input, actions_draw};
const PageClass SHEET_PLAYING = {playing_actions_enter, actions_prepare, actions_input,
                                 actions_draw};
const PageClass SHEET_RESET = {reset_enter, actions_prepare, actions_input, actions_draw};
const PageClass SHEET_POWER = {power_enter, actions_prepare, actions_input, actions_draw};
