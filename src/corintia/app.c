/* Corintia: esqueleto de la interfaz. Solo pinta el fondo y una cabecera vacia.
 * Implementa lo que el motor pide a una interfaz: app/app.h, app/startup.h y
 * engine/card_files.h. Las funciones sin cuerpo se iran llenando por tareas. */
#include "app/app.h"

#include <stddef.h>
#include <stdint.h>

#include "app/startup.h"
#include "core/resident.h"
#include "engine/card_files.h"
#include "gfx/canvas.h"
#include "gfx/strip_renderer.h"
#include "hal/audio.h"
#include "hal/display.h"
#include "hal/power.h"
#include "hal/system.h"

enum {
    SCREEN_WIDTH = HAL_DISPLAY_SHORT_SIDE,
    SCREEN_HEIGHT = HAL_DISPLAY_LONG_SIDE,
    STRIP_HEIGHT = 16,
    HEADER_HEIGHT = 30
};

#define COLOR_VIEW COLOR_RGB(0x1b, 0x1e, 0x20)
#define COLOR_HEADER COLOR_RGB(0x31, 0x36, 0x3b)
#define COLOR_LINE COLOR_RGB(0x40, 0x46, 0x4c)
#define COLOR_ACCENT COLOR_RGB(0x3d, 0xae, 0xe9)

typedef struct CorintiaApp {
    bool dirty;
    bool lit;
    FrameStats frame_stats;
} CorintiaApp;

static CorintiaApp app;
static Color strip_pixels[SCREEN_WIDTH * STRIP_HEIGHT];

const CardFile INTERFACE_CARD_FILES[] = {{NULL, 0}};
const uint32_t INTERFACE_CARD_FILE_COUNT = 0;

ECHO_STARTUP_CODE static void start_up(void)
{
    app = (CorintiaApp){.dirty = true};
    hal_power_confirm_start(false);
    hal_display_set_rotation(HAL_DISPLAY_PORTRAIT);
}

ECHO_STARTUP_ENTRY const AppStartup APP_STARTUP = {
    .magic = APP_STARTUP_MAGIC, .start = start_up, .read_equalizer = NULL};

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

static void draw_frame(void *context, Canvas *canvas)
{
    (void)context;
    canvas_clear(canvas, COLOR_VIEW);
    canvas_fill_rect(canvas, (Rect){0, 0, SCREEN_WIDTH, HEADER_HEIGHT}, COLOR_HEADER);
    canvas_fill_rect(canvas, (Rect){0, HEADER_HEIGHT, SCREEN_WIDTH, 1}, COLOR_LINE);
    canvas_fill_rect(canvas, (Rect){10, 12, 60, 6}, COLOR_ACCENT);
}

static void write_strip(void *context, Rect area, const Color *pixels)
{
    (void)context;
    hal_audio_service();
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

void app_start(void)
{
    const AppStartup *startup = app_startup_borrow();
    if (startup != NULL) {
        startup->start();
        app_startup_return();
    } else {
        app = (CorintiaApp){.dirty = true};
        hal_display_set_rotation(HAL_DISPLAY_PORTRAIT);
    }
}

void app_step(void)
{
    hal_audio_service();
    if (app.dirty) {
        app.dirty = false;
        render();
    }
}

void app_stop(void)
{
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
