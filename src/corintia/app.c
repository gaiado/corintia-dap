/* Corintia: la aplicacion.
 * Une las piezas: arranca los servicios del motor, reparte los gestos entre la navegacion y
 * los atajos que valen en todas partes (volumen, energia), y decide cuando hay que volver a
 * pintar. Implementa lo que el motor pide a una interfaz: app/app.h, app/startup.h y
 * engine/card_files.h. */
#include "app/app.h"

#include <stddef.h>
#include <stdint.h>

#include "app/startup.h"
#include "core/low_battery.h"
#include "core/resident.h"
#include "core/string_builder.h"
#include "corintia/chrome.h"
#include "corintia/controls.h"
#include "corintia/draw.h"
#include "corintia/input.h"
#include "corintia/lang.h"
#include "corintia/media.h"
#include "corintia/notice.h"
#include "corintia/page.h"
#include "corintia/plays.h"
#include "corintia/services.h"
#include "corintia/shell.h"
#include "corintia/store.h"
#include "corintia/text.h"
#include "corintia/theme.h"
#include "corintia/usb.h"
#include "engine/card_files.h"
#include "gfx/strip_renderer.h"
#include "hal/audio.h"
#include "hal/bluetooth.h"
#include "hal/clock.h"
#include "hal/display.h"
#include "hal/input.h"
#include "hal/power.h"
#include "hal/system.h"

enum {
    SCAN_TEXT_BYTES = 48,
    SCAN_SHOW_MS = 250,      /* cada cuanto se repinta el avance de la lectura */
    SCAN_ESTIMATE_AFTER = 8, /* caratulas hechas antes de atreverse a estimar */

    SCAN_BAR_INSET = 32,
    SCAN_BAR_HEIGHT = 4,
    BLUETOOTH_REDRAW_MS = 500,
    MS_PER_MINUTE = 60000,
    USER_CHANGE_MS = 1500, /* un cambio de pista tan cerca de un gesto es del usuario */
    RESTART_NOTICE_MS = 400,
    STEP_GAP_MS = 1000,
    EMPTY_NOTICE_MS = 2000, /* lo que se ve el aviso de bateria agotada antes de apagar */
    LISTENED_MS = 30000,    /* lo que ha de sonar una pista para contar como escuchada */
    MS_PER_SECOND = 1000
};

static struct {
    bool dirty;
    bool lit;
    bool asleep;
    uint32_t off_at_ms;     /* 0 = sin temporizador */
    uint32_t restart_at_ms; /* 0 = no se ha pedido reiniciar */
    uint8_t off_step;
    bool off_after_track;
    uint16_t off_track;
    uint32_t bluetooth_drawn_ms;
    bool rescan_wanted;
    bool heard;
    uint16_t heard_track;
    bool counted; /* la pista que suena ya sumo su escucha */
    uint16_t counted_track;
    uint32_t last_input_ms;
    uint32_t busy_ms;    /* la ultima vez que sono o estuvo enchufado */
    uint32_t stepped_ms; /* la vuelta anterior del bucle */
    LowBattery low_battery;
    bool empty;
    uint32_t shown;
    Input input;
    FrameStats frame_stats;
    char scan_text[SCAN_TEXT_BYTES];
    char scan_left[SCAN_TEXT_BYTES];
    uint32_t scan_covers_ms; /* cuando empezaron las caratulas */
    uint32_t scan_done;
    uint32_t scan_shown_ms;
    uint32_t scan_total; /* 0 = aun no hay caratulas que contar */
} app;

static Color strip_pixels[SCREEN_WIDTH * STRIP_HEIGHT];

static void start_up(void);

ECHO_STARTUP_ENTRY const AppStartup APP_STARTUP = {
    .magic = APP_STARTUP_MAGIC, .start = start_up, .read_equalizer = equalizer_store_read_file};

const AppStartup *app_startup_borrow(void)
{
    const AppStartup *startup = hal_system_load_startup();
    if (startup != NULL && startup->magic == APP_STARTUP_MAGIC) {
        return startup;
    }
    hal_system_release_startup();
    return NULL;
}

void app_startup_return(void)
{
    hal_system_release_startup();
}

static bool run_start_up(void)
{
    const AppStartup *startup = app_startup_borrow();
    if (startup == NULL) {
        return false;
    }
    startup->start();
    app_startup_return();
    return true;
}

/* ---- Pantalla de arranque ---- */

static void render_with(void (*draw)(void *context, Canvas *canvas));

enum {
    SPLASH_COLUMNS = 3,
    SPLASH_COLUMN_WIDTH = 9,
    SPLASH_COLUMN_GAP = 5,
    SPLASH_COLUMN_HEIGHT = 44,
    SPLASH_BASE_HEIGHT = 3,
    SPLASH_MARK_WIDTH =
        SPLASH_COLUMNS * SPLASH_COLUMN_WIDTH + (SPLASH_COLUMNS + 1) * SPLASH_COLUMN_GAP,
    SPLASH_MARK_TOP = 84,
    SPLASH_NAME_TOP = SPLASH_MARK_TOP + SPLASH_COLUMN_HEIGHT + SPLASH_BASE_HEIGHT + 20,
    SPLASH_BAR_TOP = 248,
    SPLASH_STEP_TOP = SPLASH_BAR_TOP + 12,
    SPLASH_FOOT_TOP = SCREEN_HEIGHT - 22
};

static StartStep splash_step;
/* Cuando se pinto por primera vez en este arranque, para que se llegue a ver. */
static uint32_t splash_since_us;
static bool splash_shown;

enum {
    /* Lo minimo que la pantalla de arranque esta a la vista. Un encendido en frio tarda mas
     * que esto y no espera nada; un reinicio encuentra la tarjeta ya preparada y sin este
     * minimo pasaba entero mientras la luz de la pantalla aun subia: no se veia el logo. */
    SPLASH_MIN_US = 900000
};

ECHO_STARTUP_CODE static void draw_splash(void *context, Canvas *canvas)
{
    static const char *const STEPS[START_STEP_COUNT] = {
        [START_CARD] = "Preparando la tarjeta",
        [START_LIBRARY] = "Abriendo la biblioteca",
        [START_PLAYBACK] = "Recuperando lo último",
    };
    (void)context;
    canvas_clear(canvas, COLOR_VIEW);
    /* La marca: tres fustes sobre su basa. */
    int mark = (SCREEN_WIDTH - SPLASH_MARK_WIDTH) / 2;
    for (int column = 0; column < SPLASH_COLUMNS; column++) {
        int x = mark + SPLASH_COLUMN_GAP + column * (SPLASH_COLUMN_WIDTH + SPLASH_COLUMN_GAP);
        canvas_fill_rect(canvas,
                         (Rect){x, SPLASH_MARK_TOP, SPLASH_COLUMN_WIDTH, SPLASH_COLUMN_HEIGHT},
                         COLOR_ACCENT);
    }
    canvas_fill_rect(canvas,
                     (Rect){mark, SPLASH_MARK_TOP + SPLASH_COLUMN_HEIGHT + SPLASH_BASE_HEIGHT,
                            SPLASH_MARK_WIDTH, SPLASH_BASE_HEIGHT},
                     COLOR_ACCENT);
    draw_text_centred(canvas, FONT_TITLE, COLOR_TEXT, SCREEN_WIDTH / 2, SPLASH_NAME_TOP,
                      "Corintia");
    Rect bar = {SCAN_BAR_INSET, SPLASH_BAR_TOP, SCREEN_WIDTH - 2 * SCAN_BAR_INSET, SCAN_BAR_HEIGHT};
    canvas_fill_rect(canvas, bar, COLOR_LINE);
    bar.width = bar.width * ((int)splash_step + 1) / (START_STEP_COUNT + 1);
    canvas_fill_rect(canvas, bar, COLOR_ACCENT);
    draw_text_centred(canvas, FONT_SMALL, COLOR_DIM, SCREEN_WIDTH / 2, SPLASH_STEP_TOP,
                      tr(STEPS[splash_step]));
    char text[SCAN_TEXT_BYTES];
    if (splash_step > START_LIBRARY) {
        text_count(text, sizeof text, browse_count(library(), browse_root_query(BROWSE_ALL_SONGS)),
                   tr("pista"), tr("pistas"));
        draw_text(canvas, FONT_SMALL, COLOR_DIM, MARGIN, SPLASH_FOOT_TOP, text);
    }
    HalBattery battery = hal_power_battery();
    if (battery.known) {
        StringBuilder builder = string_builder_make(text, sizeof text);
        string_builder_append_unsigned(&builder, battery.percent);
        string_builder_append(&builder, " %");
        draw_text_right(canvas, FONT_SMALL, COLOR_DIM, SCREEN_WIDTH - MARGIN, SPLASH_FOOT_TOP,
                        text);
    }
}

/* Dura lo que tarde cada tramo del arranque y nada mas: no se espera para que se vea. */
ECHO_STARTUP_CODE static void show_start(StartStep step)
{
    splash_step = step;
    hal_system_keep_alive();
    render_with(draw_splash);
    if (!splash_shown) {
        splash_shown = true;
        splash_since_us = hal_clock_microseconds();
    }
}

/* Espera, si hace falta, a que la pantalla de arranque haya estado a la vista su minimo.
 * `keep_alive` atiende mientras tanto la subida de la luz. */
ECHO_STARTUP_CODE static void hold_splash(void)
{
    while (splash_shown && hal_clock_microseconds() - splash_since_us < SPLASH_MIN_US) {
        hal_system_keep_alive();
    }
    splash_shown = false;
}

ECHO_STARTUP_CODE static void start_up(void)
{
    hal_display_set_rotation(HAL_DISPLAY_PORTRAIT);
    input_init(&app.input);
    splash_shown = false;
    services_start(show_start);
    hold_splash();
    store_load();
    shell_apply_options();
    nav_start(&PAGE_HOME);
    if (!store.welcomed) {
        nav_push(&PAGE_WELCOME, (PageState){0});
    } else if (services.settings.settings.start_screen == START_NOW_PLAYING &&
               status.playback.has_track) {
        /* «Al encender: Reproduciendo», si hay algo que retomar. Atras lleva a Inicio. */
        now_playing_open();
    }
    app.last_input_ms = services.now_ms;
    app.asleep = false;
    app.dirty = true;
}

/* ---- Pintar ---- */

static void write_strip(void *context, Rect area, const Color *pixels)
{
    (void)context;
    hal_audio_service();
    hal_bluetooth_service();
    hal_display_write(area.x, area.y, area.width, area.height, pixels);
}

static void render_with(void (*draw)(void *context, Canvas *canvas))
{
    StripRenderer renderer = {
        .strip_pixels = strip_pixels,
        .screen_width = SCREEN_WIDTH,
        .screen_height = SCREEN_HEIGHT,
        .strip_height = STRIP_HEIGHT,
        .background = COLOR_VIEW,
        .drawer_paints_everything = true,
    };
    strip_renderer_render(&renderer, (FrameDrawer){.draw = draw, .context = NULL},
                          (FrameSink){.write = write_strip, .context = NULL});
    if (!app.lit) {
        app.lit = true;
        hal_display_set_power(true);
    }
}

static void draw_pages(void *context, Canvas *canvas)
{
    (void)context;
    canvas_clear(canvas, COLOR_VIEW);
    nav_draw(canvas);
    notice_draw(canvas);
}

static void draw_status(void *context, Canvas *canvas)
{
    (void)context;
    usb_status_draw(canvas);
}

static void draw_scan(void *context, Canvas *canvas)
{
    (void)context;
    canvas_clear(canvas, COLOR_VIEW);
    chrome_header(canvas, "Corintia", false);
    int middle = CONTENT_TOP + CONTENT_HEIGHT / 2;
    draw_icon(canvas, ICON_FOLDER, (SCREEN_WIDTH - ICON_SIZE) / 2, middle - 44, COLOR_ACCENT);
    draw_text_centred(canvas, FONT_TITLE, COLOR_TEXT, SCREEN_WIDTH / 2, middle - 18,
                      tr("Leyendo la tarjeta"));
    draw_text_centred(canvas, FONT_BODY, COLOR_DIM, SCREEN_WIDTH / 2, middle + 10, app.scan_text);
    draw_text_centred(canvas, FONT_SMALL, COLOR_DIM, SCREEN_WIDTH / 2, middle + 52, app.scan_left);
    if (app.scan_total > 0) {
        Rect bar = {SCAN_BAR_INSET, middle + 40, SCREEN_WIDTH - 2 * SCAN_BAR_INSET,
                    SCAN_BAR_HEIGHT};
        canvas_fill_rect(canvas, bar, COLOR_LINE);
        bar.width = (int)((uint32_t)bar.width * app.scan_done / app.scan_total);
        canvas_fill_rect(canvas, bar, COLOR_ACCENT);
    }
    chrome_footer(canvas, tr("No apagues el reproductor"), NULL);
}

static void render(void)
{
    services_refresh_status();
    nav_prepare();
    render_with(draw_pages);
}

/* Resumen de lo que se ve y cambia solo: si varia, hay que volver a pintar. */
static uint32_t shown_now(void)
{
    PlayerStatus now = status.playback;
    uint32_t seconds = nav_shows(&PAGE_NOW_PLAYING) ? now.position_ms / MS_PER_SECOND : 0;
    uint32_t mix = now.track;
    const uint32_t parts[] = {(uint32_t)now.state,
                              now.has_track,
                              now.shuffle,
                              now.repeat,
                              now.volume,
                              seconds,
                              status.battery_percent,
                              status.charging,
                              status.usb_power,
                              status.bluetooth,
                              (uint8_t)status.clock[3],
                              (uint8_t)status.clock[4],
                              notice_active(),
                              now_playing_focus()};
    for (size_t index = 0; index < sizeof parts / sizeof parts[0]; index++) {
        mix = mix * 31u + parts[index];
    }
    return mix;
}

/* ---- Tarjeta ---- */

/* La lectura dura minutos y no vuelve al bucle principal. En cada paso hay que decirle al
 * aparato que el programa sigue vivo, o lo da por colgado y reinicia; pintar, en cambio,
 * solo cada cierto tiempo, para no frenar la lectura. */
static bool scan_step_shows(bool always)
{
    uint32_t now_ms = hal_clock_milliseconds();
    hal_system_keep_alive();
    if (!always && now_ms - app.scan_shown_ms < SCAN_SHOW_MS) {
        return false;
    }
    app.scan_shown_ms = now_ms;
    return true;
}

static void show_scan_tracks(uint32_t files, uint32_t tracks)
{
    if (!scan_step_shows(files <= 1)) {
        return;
    }
    /* El motor avisa con files a cero cuando ya tiene todas las pistas; entre ese aviso y
     * la primera caratula pasan varios segundos sin mas noticias. */
    text_count(app.scan_text, sizeof app.scan_text, tracks, tr("pista"), tr("pistas"));
    text_copy(app.scan_left, sizeof app.scan_left,
              files == 0 && tracks > 0 ? tr("Preparando las carátulas…")
                                       : tr("Buscando y ordenando la música"));
    render_with(draw_scan);
}

/* Lo que falta, calculado con lo que han tardado las caratulas ya hechas. Las pistas no dan
 * para estimar: el motor no sabe cuantas hay hasta que termina de contarlas. */
static void estimate_scan(uint32_t done, uint32_t total)
{
    uint32_t now_ms = hal_clock_milliseconds();
    if (app.scan_total == 0) {
        app.scan_covers_ms = now_ms;
    }
    app.scan_done = done;
    app.scan_total = total;
    app.scan_left[0] = '\0';
    if (done < SCAN_ESTIMATE_AFTER || done >= total) {
        return;
    }
    uint32_t elapsed = now_ms - app.scan_covers_ms;
    uint32_t minutes = (uint32_t)((uint64_t)elapsed * (total - done) / done / MS_PER_MINUTE);
    if (minutes == 0) {
        text_copy(app.scan_left, sizeof app.scan_left, tr("Falta menos de un minuto"));
    } else {
        StringBuilder builder = string_builder_make(app.scan_left, sizeof app.scan_left);
        string_builder_append(&builder, tr("Faltan unos "));
        string_builder_append_unsigned(&builder, minutes + 1);
        string_builder_append(&builder, tr(" min"));
    }
}

static void show_scan_covers(uint32_t done, uint32_t total)
{
    if (!scan_step_shows(done == 0 || done >= total)) {
        return;
    }
    StringBuilder builder = string_builder_make(app.scan_text, sizeof app.scan_text);
    string_builder_append(&builder, tr("Carátulas: "));
    string_builder_append_unsigned(&builder, done);
    string_builder_append(&builder, tr(" de "));
    string_builder_append_unsigned(&builder, total);
    estimate_scan(done, total);
    render_with(draw_scan);
}

static void rescan(void)
{
    app.rescan_wanted = false;
    app.scan_text[0] = '\0';
    app.scan_left[0] = '\0';
    app.scan_total = 0;
    services_refresh_status();
    render_with(draw_scan);
    services_rescan(show_scan_tracks, show_scan_covers);
    (void)run_start_up();
}

/* ---- Lo que piden las paginas ---- */

void shell_screen_off(void)
{
    app.asleep = true;
    app.lit = false;
    hal_display_set_power(false);
}

void shell_power_off(void)
{
    services_stop();
    hal_power_off();
}

void shell_restart(void)
{
    app.restart_at_ms = (services.now_ms + RESTART_NOTICE_MS) | 1;
    notice_show(tr("Reiniciando…"));
}

/* No hay una orden de reinicio: se deja de atender al vigilante y es el quien reinicia el
 * aparato al cabo de unos segundos, con la pantalla quieta en el aviso. */
static void restart_when_due(void)
{
    if (app.restart_at_ms == 0 || (int32_t)(services.now_ms - app.restart_at_ms) < 0) {
        return;
    }
    app.restart_at_ms = 0;
    services_stop();
    hal_system_watchdog_test();
    /* Solo el simulador llega aqui: alli no hay vigilante y se cierra. */
    hal_power_off();
}

void shell_apply_options(void)
{
    list_configure(store.options[STORE_WRAP_LISTS], store.options[STORE_LIST_COVERS]);
    controls_apply(&app.input);
    input_set_easy_fast(&app.input, store.options[STORE_EASY_FAST_SPIN]);
    app.dirty = true;
}

static const uint8_t SLEEP_MINUTES[] = {0, 15, 30, 60, 90};

void shell_sleep_timer_next(void)
{
    app.off_step = (uint8_t)((app.off_step + 1) % (sizeof SLEEP_MINUTES / sizeof SLEEP_MINUTES[0]));
    uint32_t minutes = SLEEP_MINUTES[app.off_step];
    /* 0 significa "sin temporizador", asi que una hora de apagado nunca vale 0. */
    app.off_at_ms = minutes == 0 ? 0 : (services.now_ms + minutes * MS_PER_MINUTE) | 1;
}

uint32_t shell_sleep_minutes(void)
{
    if (app.off_at_ms == 0) {
        return 0;
    }
    uint32_t left = app.off_at_ms - services.now_ms;
    return (left + MS_PER_MINUTE - 1) / MS_PER_MINUTE;
}

void shell_off_after_track(bool on)
{
    app.off_after_track = on && status.playback.has_track;
    app.off_track = status.playback.track;
}

bool shell_off_after_track_on(void)
{
    return app.off_after_track;
}

/* Apaga cuando vence el temporizador o cuando la pista elegida deja de sonar. */
static void power_off_when_due(void)
{
    bool timed_out = app.off_at_ms != 0 && (int32_t)(services.now_ms - app.off_at_ms) >= 0;
    bool track_over = app.off_after_track &&
                      (!status.playback.has_track || status.playback.track != app.off_track);
    /* Si la pista cambia justo tras un gesto, la ha cambiado el usuario: se espera a que
     * acabe la nueva. */
    if (track_over && status.playback.has_track &&
        services.now_ms - app.last_input_ms < USER_CHANGE_MS) {
        app.off_track = status.playback.track;
        track_over = false;
    }
    if (timed_out || track_over) {
        app.off_at_ms = 0;
        app.off_after_track = false;
        shell_power_off();
    }
}

/* «Apagado automatico»: se apaga solo cuando lleva ese tiempo sin tocarse, sin sonar y sin
 * estar enchufado. En pausa y olvidado, si no, gastaria la bateria entera. */
static void power_off_when_idle(void)
{
    uint32_t limit = settings_auto_off_ms(&services.settings.settings);
    /* Un salto del reloj entre dos vueltas es algo que no dejo correr este bucle (enchufado
     * a un ordenador, una actualizacion): ese rato tampoco estuvo olvidado. */
    if (status.playback.state == PLAYER_PLAYING || status.usb_power ||
        services.now_ms - app.stepped_ms > STEP_GAP_MS) {
        app.busy_ms = services.now_ms;
    }
    app.stepped_ms = services.now_ms;
    uint32_t idle = services.now_ms - app.busy_ms;
    uint32_t untouched = services.now_ms - app.last_input_ms;
    if (untouched < idle) {
        idle = untouched;
    }
    if (limit != 0 && idle >= limit) {
        shell_power_off();
    }
}

/* Con la bateria agotada avisa y se apaga, guardando antes, en vez de esperar a que la
 * corte su circuito de proteccion en mitad de una escritura. */
static void power_off_when_empty(void)
{
    LowBatteryReading reading = {.known = status.battery_known,
                                 .millivolts = status.battery_millivolts,
                                 .usb_power = status.usb_power};
    if (!app.empty && low_battery_update(&app.low_battery, reading, services.now_ms)) {
        app.empty = true;
        app.off_at_ms = (services.now_ms + EMPTY_NOTICE_MS) | 1;
        notice_show(tr("Batería agotada"));
    }
}

void shell_rescan(void)
{
    app.rescan_wanted = true;
}

/* ---- Gestos ---- */

static void act(InputAction action)
{
    switch (action.kind) {
    case INPUT_VOLUME:
        /* Por encima del limite no sube; el aviso sale igual, para que se vea donde esta. */
        if (action.direction < 0 || status.playback.volume < controls_volume_limit()) {
            player_change_volume(&services.player, action.direction);
        }
        notice_volume();
        return;
    case INPUT_VOLUME_HOLD:
        player_skip(&services.player, action.direction);
        return;
    case INPUT_BACK:
        if (action.soft) {
            notice_clear(); /* la pista de «suelta: atras» ya cumplio */
        }
        break;
    case INPUT_HOLDING:
        /* Dice que hace soltar ahora y que hace seguir. */
        notice_show(tr("Suelta: atrás · Sigue: acciones"));
        return;
    case INPUT_ACTIONS:
        break;
    case INPUT_SCREEN_OFF:
        /* Sin acciones, quitar una favorita u olvidar un dispositivo se quedan en Power. */
        if (controls_actions() == CONTROL_NONE &&
            (nav_shows(&PAGE_FAVORITE_TRACKS) || nav_shows(&PAGE_BLUETOOTH))) {
            action.kind = INPUT_ACTIONS;
            break;
        }
        shell_screen_off();
        return;
    case INPUT_POWER_MENU:
        if (!nav_sheet_open()) {
            nav_open_sheet(&SHEET_POWER, (PageState){0});
            return;
        }
        break;
    default:
        break;
    }
    nav_input(action);
}

static bool works_asleep(InputKind kind)
{
    return kind == INPUT_VOLUME || kind == INPUT_VOLUME_HOLD;
}

/* Lo que, si asi se ha pedido, pasa con la pantalla apagada sin encenderla: OK pausa o
 * sigue, y la rueda no hace nada (para llevarlo en el bolsillo). */
static bool handled_in_the_dark(InputAction action)
{
    if (action.kind == INPUT_OK && store.options[STORE_OK_PAUSES_ASLEEP]) {
        player_toggle_pause(&services.player);
        return true;
    }
    return action.kind == INPUT_TURN && store.options[STORE_WHEEL_LOCKED_ASLEEP];
}

/* Despierta la pantalla un gesto completo, no la tecla al bajar: si no, el OK que la
 * enciende llegaria despues, ya con ella encendida, y ademas actuaria. */
static void read_input(void)
{
    HalKeyTransition transition;
    bool pressed = false;
    bool gestured = false;
    while (hal_input_next_transition(&transition)) {
        input_key(&app.input, transition);
        pressed = true;
    }
    input_update(&app.input, services.now_ms);
    InputAction action;
    bool was_asleep = app.asleep;
    while (input_next(&app.input, &action)) {
        if (was_asleep && handled_in_the_dark(action)) {
            continue;
        }
        gestured = true;
        /* Con la pantalla apagada el primer gesto solo la enciende; el volumen si actua. */
        if (!was_asleep || works_asleep(action.kind)) {
            act(action);
        }
    }
    if (pressed || gestured) {
        app.last_input_ms = services.now_ms;
    }
    if (gestured) {
        app.dirty = true;
        if (was_asleep && app.asleep) {
            app.asleep = false;
            if (store.options[STORE_REST_SCREEN] && !nav_shows(&PAGE_REST)) {
                nav_push(&PAGE_REST, (PageState){0});
            }
        }
    }
}

static void sleep_when_idle(void)
{
    uint32_t timeout = settings_screen_timeout_ms(&services.settings.settings);
    if (!app.asleep && timeout != 0 && services.now_ms - app.last_input_ms >= timeout) {
        shell_screen_off();
    }
}

/* Suma una escucha cuando la pista lleva medio minuto, o la mitad si es mas corta: saltar
 * de una a otra no cuenta. Volver al principio la deja lista para contar otra vez. */
static void count_listening(void)
{
    PlayerStatus now = status.playback;
    bool far = now.has_track && (now.position_ms >= LISTENED_MS ||
                                 (now.duration_ms > 0 && now.position_ms >= now.duration_ms / 2));
    if (now.track != app.counted_track) {
        /* Una pista que se retoma ya avanzada (al encender) se conto en su dia. */
        app.counted_track = now.track;
        app.counted = far;
    }
    if (!far) {
        app.counted = false;
    } else if (!app.counted && now.state == PLAYER_PLAYING) {
        app.counted = true;
        plays_note(now.track);
    }
}

/* Apunta en Recientes el album de cada pista que empieza a sonar. */
static void remember_listening(void)
{
    PlayerStatus now = status.playback;
    TrackText track;
    if (now.state != PLAYER_PLAYING || !now.has_track ||
        (app.heard && app.heard_track == now.track)) {
        return;
    }
    app.heard = true;
    app.heard_track = now.track;
    if (media_track(now.track, &track)) {
        store_note_album(track.album_index);
    }
}

/* ---- Lo que pide el motor ---- */

void app_start(void)
{
    if (!run_start_up()) {
        hal_display_set_rotation(HAL_DISPLAY_PORTRAIT);
        nav_start(&PAGE_HOME);
        app.dirty = true;
        return;
    }
    if (library_total(LIBRARY_TRACKS) == 0) {
        rescan();
    }
}

/* El motor solo busca dispositivos mientras se mira la pagina de Bluetooth, y avisa de lo
 * que pasa (conectado, no se pudo...) con un texto que aqui sale como aviso. La pantalla se
 * repinta mientras la pagina esta a la vista porque la lista cambia sola. */
static void follow_bluetooth(void)
{
    bool shown = nav_shows(&PAGE_BLUETOOTH);
    if (shown != services.bluetooth.browsing) {
        bluetooth_link_browse(&services.bluetooth, shown, services.now_ms);
    }
    if (services.bluetooth.toast_text[0] != '\0') {
        notice_show(services.bluetooth.toast_text);
        services.bluetooth.toast_text[0] = '\0';
        app.dirty = true;
    }
    if (shown && services.now_ms - app.bluetooth_drawn_ms >= BLUETOOTH_REDRAW_MS) {
        app.bluetooth_drawn_ms = services.now_ms;
        app.dirty = true;
    }
}

void app_step(void)
{
    services_step();
    read_input();
    /* El estado se lee una vez por vuelta; todo lo de abajo trabaja con esa lectura. */
    services_refresh_status();
    services_use_clock(!app.asleep);
    if (app.rescan_wanted) {
        rescan();
    }
    remember_listening();
    count_listening();
    follow_bluetooth();
    power_off_when_idle();
    power_off_when_empty();
    power_off_when_due();
    restart_when_due();
    sleep_when_idle();
    uint32_t shown = shown_now();
    if (shown != app.shown) {
        app.shown = shown;
        app.dirty = true;
    }
    if (app.dirty && !app.asleep) {
        app.dirty = false;
        render();
    }
}

void app_stop(void)
{
    services_stop();
}

const FrameStats *app_frame_stats(void)
{
    return &app.frame_stats;
}

const char *app_screen_title(void)
{
    return "Corintia";
}

int app_screen_depth(void)
{
    return nav_depth();
}

void app_show_notice(const char *title, const char *message)
{
    /* Quien llama no deja correr el bucle de la aplicacion: se pinta ahora o no se ve. Puede
     * ser antes de arrancar (una actualizacion desde la tarjeta, la bateria agotada), cuando
     * la pantalla aun no esta de pie. */
    hal_display_set_rotation(HAL_DISPLAY_PORTRAIT);
    usb_status_show(title, message);
    render_with(draw_status);
    app.dirty = true;
}

void app_wake(void)
{
    app.asleep = false;
    app.last_input_ms = services.now_ms;
    app.dirty = true;
}

void app_release_audio(void)
{
    player_release_output(&services.player);
    bluetooth_link_sleep(&services.bluetooth);
}

struct ListenHistory *app_history_to_export(void)
{
    return NULL;
}

/* ---- Enchufado a un ordenador: lo pide y lo mueve el motor ---- */

/* Empieza a leer las teclas de cero, con los gestos elegidos en Configurar > Controles.
 * Sin ellos OK no llega a pulsarse: se da por mantenido en cuanto se toca. */
static void fresh_input(void)
{
    input_init(&app.input);
    controls_apply(&app.input);
    input_set_easy_fast(&app.input, store.options[STORE_EASY_FAST_SPIN]);
}

static bool next_action(InputAction *action)
{
    HalKeyTransition transition;
    while (hal_input_next_transition(&transition)) {
        input_key(&app.input, transition);
    }
    input_update(&app.input, hal_clock_milliseconds());
    return input_next(&app.input, action);
}

void app_remember_dac_volume(uint8_t level)
{
    services.settings.settings.dac_volume = level;
    (void)settings_store_save(&services.settings);
}

uint32_t app_dac_keys_start(void)
{
    fresh_input();
    return settings_screen_timeout_ms(&services.settings.settings);
}

AppDacKey app_dac_next_key(void)
{
    InputAction action;
    return next_action(&action) ? usb_dac_key(action) : APP_DAC_KEY_NONE;
}

void app_dac_keys_stop(void)
{
    fresh_input();
}

void app_choice_show(const char *title, const StringId *options, int count, int current)
{
    usb_choice_open(title, options, count, current);
    fresh_input();
    app_wake();
}

static void draw_choice(void *context, Canvas *canvas)
{
    (void)context;
    canvas_clear(canvas, COLOR_VIEW);
    usb_choice_draw(canvas);
}

int app_choice_step(void)
{
    InputAction action;
    bool active = false;
    while (usb_choice_result() < 0 && next_action(&action)) {
        usb_choice_input(action);
        active = true;
    }
    usb_choice_prepare();
    render_with(draw_choice);
    return usb_choice_result() < 0 && active ? APP_CHOICE_ACTIVE : usb_choice_result();
}

void app_choice_close(void)
{
    fresh_input();
    app_wake();
}

void app_request_rescan(void)
{
    app.rescan_wanted = true;
}

void app_request_rescan_if_music_changed(void)
{
}

void app_show_splash(void)
{
    if (nav_depth() > 0) {
        render();
    }
}

bool app_charging(void)
{
    return status.charging;
}

bool app_idle(void)
{
    return true;
}
