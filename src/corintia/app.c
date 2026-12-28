/* Corintia: esqueleto de la interfaz.
 * Arranca el motor (ajustes, reloj, ecualizador, biblioteca y reproductor), lee la rueda y
 * los botones, y muestra una pagina de prueba con los totales de la biblioteca.
 * Implementa lo que el motor pide a una interfaz: app/app.h, app/startup.h y
 * engine/card_files.h. El arranque sigue el de src/neodial/app.c de NeoDial (GPL-3.0-or-later). */
#include "app/app.h"

#include <stddef.h>
#include <stdint.h>

#include "app/startup.h"
#include "core/i18n.h"
#include "core/resident.h"
#include "core/string_builder.h"
#include "corintia/input.h"
#include "corintia/theme.h"
#include "engine/card_files.h"
#include "engine/clock_store.h"
#include "engine/equalizer_store.h"
#include "engine/library_rescan.h"
#include "engine/library_store.h"
#include "engine/player.h"
#include "engine/settings_store.h"
#include "fonts/fonts.h"
#include "gfx/canvas.h"
#include "gfx/strip_renderer.h"
#include "gfx/text.h"
#include "hal/audio.h"
#include "hal/bluetooth.h"
#include "hal/clock.h"
#include "hal/display.h"
#include "hal/input.h"
#include "hal/language.h"
#include "hal/power.h"
#include "hal/system.h"

typedef struct TotalRow {
    const char *name;
    LibrarySection section;
} TotalRow;

static const TotalRow TOTALS[] = {
    {"Artistas", LIBRARY_ARTISTS},  {"Álbumes", LIBRARY_ALBUMS},
    {"Pistas", LIBRARY_TRACKS},     {"Géneros", LIBRARY_GENRES},
    {"Listas", LIBRARY_PLAYLISTS},  {"Carpetas", LIBRARY_FOLDERS},
};

enum {
    TOTAL_COUNT = sizeof TOTALS / sizeof TOTALS[0]
};

typedef struct CorintiaApp {
    uint32_t now_ms;
    bool dirty;
    bool lit;
    bool rescan_wanted;
    int cursor;
    const char *last_input;
    Input input;
    SettingsStore settings;
    ClockStore clock;
    EqualizerStore equalizer;
    LibraryStore library;
    Player player;
    FrameStats frame_stats;
} CorintiaApp;

static CorintiaApp app;
static Color strip_pixels[SCREEN_WIDTH * STRIP_HEIGHT];

const CardFile INTERFACE_CARD_FILES[] = {{NULL, 0}};
const uint32_t INTERFACE_CARD_FILE_COUNT = 0;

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

ECHO_STARTUP_CODE static void start_engine(void)
{
    const uint8_t *pack;
    uint32_t size;
    if (!hal_language_pack(LANGUAGE_ENGLISH, &pack, &size) || !i18n_attach(pack, size)) {
        i18n_detach();
    }
    (void)card_files_prepare(NULL);
    settings_store_load(&app.settings);
    clock_store_start(&app.clock, &app.settings.settings, hal_clock_milliseconds());
    equalizer_store_load(&app.equalizer);
    library_store_open(&app.library);
    player_init(&app.player, &app.library.library);
    settings_store_restore_playback(&app.settings, &app.player, hal_clock_microseconds());
    player_restore(&app.player);
    settings_store_apply_hardware(&app.settings.settings);
    equalizer_store_apply(&app.equalizer);
}

ECHO_STARTUP_CODE static void start_up(void)
{
    app = (CorintiaApp){.now_ms = hal_clock_milliseconds(), .dirty = true, .last_input = ""};
    hal_power_confirm_start(false);
    hal_display_set_rotation(HAL_DISPLAY_PORTRAIT);
    input_init(&app.input);
    start_engine();
}

/* y es el borde superior de la linea; text_draw espera la linea base. */
static void draw_text(Canvas *canvas, const Font *font, Color color, int x, int y, const char *text)
{
    text_draw(canvas, (TextStyle){font, color}, (Point){x, y + font->ascent}, text);
}

static void draw_text_right(Canvas *canvas, const Font *font, Color color, int right, int y,
                            const char *text)
{
    draw_text(canvas, font, color, right - text_width(font, text), y, text);
}

static int centred(const Font *font, int top, int height)
{
    return top + (height - font_line_height(font)) / 2;
}

static void draw_frame(void *context, Canvas *canvas)
{
    (void)context;
    const Font *body = &FONT_INTER_REGULAR_16;
    const Font *title = &FONT_INTER_SEMIBOLD_16;
    const Font *small = &FONT_INTER_REGULAR_12;

    canvas_clear(canvas, COLOR_VIEW);
    canvas_fill_rect(canvas, (Rect){0, 0, SCREEN_WIDTH, HEADER_HEIGHT}, COLOR_HEADER);
    canvas_fill_rect(canvas, (Rect){0, HEADER_HEIGHT, SCREEN_WIDTH, 1}, COLOR_LINE);
    draw_text(canvas, title, COLOR_TEXT, MARGIN, centred(title, 0, HEADER_HEIGHT), "Corintia");
    draw_text_right(canvas, small, COLOR_DIM, SCREEN_WIDTH - MARGIN,
                    centred(small, 0, HEADER_HEIGHT), CORINTIA_VERSION);

    const Library *library = &app.library.library;
    for (int row = 0; row < TOTAL_COUNT; row++) {
        int top = HEADER_HEIGHT + 1 + row * ROW_HEIGHT;
        if (row == app.cursor) {
            Rect bar = {SELECTION_INSET, top + 1, SCREEN_WIDTH - 2 * SELECTION_INSET,
                        ROW_HEIGHT - 2};
            canvas_blend_rect(canvas, bar, COLOR_ACCENT, SELECTION_ALPHA);
        }
        char count[12];
        StringBuilder builder = string_builder_make(count, sizeof count);
        string_builder_append_unsigned(
            &builder, app.library.available ? library_count(library, TOTALS[row].section) : 0);
        draw_text(canvas, body, COLOR_TEXT, TEXT_INSET, centred(body, top, ROW_HEIGHT),
                  TOTALS[row].name);
        draw_text_right(canvas, small, COLOR_DIM, SCREEN_WIDTH - TEXT_INSET,
                        centred(small, top, ROW_HEIGHT), count);
    }

    int footer = SCREEN_HEIGHT - FOOTER_HEIGHT;
    canvas_fill_rect(canvas, (Rect){0, footer, SCREEN_WIDTH, FOOTER_HEIGHT}, COLOR_PANEL);
    canvas_fill_rect(canvas, (Rect){0, footer, SCREEN_WIDTH, 1}, COLOR_LINE);
    draw_text(canvas, small, COLOR_DIM, MARGIN, centred(small, footer, FOOTER_HEIGHT),
              app.library.available ? app.last_input : "Sin biblioteca");
}

static void write_strip(void *context, Rect area, const Color *pixels)
{
    (void)context;
    hal_audio_service();
    hal_bluetooth_service();
    hal_display_write(area.x, area.y, area.width, area.height, pixels);
}

static void render(void)
{
    StripRenderer renderer = {
        .strip_pixels = strip_pixels,
        .screen_width = SCREEN_WIDTH,
        .screen_height = SCREEN_HEIGHT,
        .strip_height = STRIP_HEIGHT,
        .background = COLOR_VIEW,
        .drawer_paints_everything = true,
    };
    strip_renderer_render(&renderer, (FrameDrawer){.draw = draw_frame, .context = NULL},
                          (FrameSink){.write = write_strip, .context = NULL});
    if (!app.lit) {
        app.lit = true;
        hal_display_set_power(true);
    }
}

static void rescan_library(void)
{
    player_release_output(&app.player);
    library_store_close(&app.library);
    (void)library_rescan_run((RescanProgress){NULL, NULL});
    app.rescan_wanted = false;
    (void)run_start_up();
}

static void act(InputAction action)
{
    switch (action.kind) {
    case INPUT_TURN:
        app.cursor = (app.cursor + action.direction + TOTAL_COUNT) % TOTAL_COUNT;
        app.last_input = action.fast ? "Giro rápido" : "Giro";
        break;
    case INPUT_OK:
        app.last_input = "OK";
        break;
    case INPUT_ACTIONS:
        app.last_input = "Mantener OK: acciones";
        break;
    case INPUT_BACK:
        app.last_input = "Power: atrás";
        break;
    case INPUT_POWER_MENU:
        app.last_input = "Mantener Power: energía";
        break;
    case INPUT_VOLUME:
        player_change_volume(&app.player, action.direction);
        app.last_input = action.direction > 0 ? "Volumen +" : "Volumen -";
        break;
    case INPUT_VOLUME_HOLD:
        app.last_input = action.direction > 0 ? "Mantener Vol+" : "Mantener Vol-";
        break;
    }
}

static void read_input(void)
{
    HalKeyTransition transition;
    while (hal_input_next_transition(&transition)) {
        input_key(&app.input, transition);
    }
    input_update(&app.input, app.now_ms);
    InputAction action;
    while (input_next(&app.input, &action)) {
        act(action);
        app.dirty = true;
    }
}

void app_start(void)
{
    if (!run_start_up()) {
        app = (CorintiaApp){.dirty = true, .last_input = ""};
        hal_display_set_rotation(HAL_DISPLAY_PORTRAIT);
        return;
    }
    if (library_count(&app.library.library, LIBRARY_TRACKS) == 0) {
        rescan_library();
    }
}

void app_step(void)
{
    hal_audio_service();
    hal_bluetooth_service();
    app.now_ms = hal_clock_milliseconds();
    player_update(&app.player, app.now_ms);
    clock_store_step(&app.clock, app.now_ms);
    read_input();
    if (app.rescan_wanted) {
        rescan_library();
        app.dirty = true;
    }
    if (app.dirty) {
        app.dirty = false;
        render();
    }
}

void app_stop(void)
{
    settings_store_capture(&app.settings, player_status(&app.player));
    (void)settings_store_save(&app.settings);
    (void)player_save(&app.player);
}

const FrameStats *app_frame_stats(void)
{
    return &app.frame_stats;
}

const char *app_screen_title(void)
{
    return "Inicio";
}

int app_screen_depth(void)
{
    return 1;
}

void app_show_notice(const char *title, const char *message)
{
    (void)title;
    (void)message;
    app.dirty = true;
}

void app_wake(void)
{
    app.dirty = true;
}

void app_release_audio(void)
{
    player_release_output(&app.player);
}

struct ListenHistory *app_history_to_export(void)
{
    return NULL;
}

void app_remember_dac_volume(uint8_t level)
{
    (void)level;
}

uint32_t app_dac_keys_start(void)
{
    return 0;
}

AppDacKey app_dac_next_key(void)
{
    return APP_DAC_KEY_NONE;
}

void app_dac_keys_stop(void)
{
}

void app_choice_show(const char *title, const StringId *options, int count, int current)
{
    (void)title;
    (void)options;
    (void)count;
    (void)current;
}

int app_choice_step(void)
{
    return -1;
}

void app_choice_close(void)
{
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
    render();
}

bool app_charging(void)
{
    return false;
}

bool app_idle(void)
{
    return true;
}
