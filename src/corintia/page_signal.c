#include <stddef.h>

#include "core/format.h"
#include "core/string_builder.h"
#include "corintia/chrome.h"
#include "corintia/draw.h"
#include "corintia/format_tag.h"
#include "corintia/lang.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/theme.h"
#include "gfx/text.h"
#include "hal/system.h"
#include "library/library.h"
#include "settings/settings.h"

/* Señal: lo que esta pasando de verdad, en una tabla que se lee de un vistazo. Arriba lo
 * que trae el archivo que suena; despues lo que se le hace antes de salir (los ajustes de
 * sonido, que salen de Configurar con sus mismas palabras), y al final el aparato. No hay
 * cursor: son datos, y se leen de nuevo en cada fotograma. */
enum {
    TOP = CONTENT_TOP + 6,
    TABLE_ROW = 24,
    GAP = 8,
    VALUE_BYTES = 32,
    HALF_DB = 2,
    TENTHS = 10,
    MV_PER_VOLT = 1000,
    MV_PER_CENTIVOLT = 10
};

typedef enum Field {
    FIELD_FORMAT,
    FIELD_BITRATE,
    FIELD_LEVELLING,  /* Igualar volumen: la primera fila de settings_signal_row */
    FIELD_CORRECTION, /* lo que le aplica a esta pista */
    FIELD_SOUND,      /* y las demas filas de settings_signal_row */
    FIELD_SOUND_END = FIELD_SOUND + 3,
    FIELD_VOLUME = FIELD_SOUND_END,
    FIELD_BATTERY,
    FIELD_DARK, /* el procesador con la pantalla apagada: lo que decide cuanto dura */
    FIELD_COUNT
} Field;

static struct {
    const char *names[FIELD_COUNT];
    char values[FIELD_COUNT][VALUE_BYTES];
} signal;

/* La ganancia de la pista que suena, leida de la biblioteca una vez por pista y no en cada
 * fotograma: la biblioteca esta en la tarjeta. */
static struct {
    bool known;
    uint8_t mode;
    uint32_t track;
    int8_t half_db;
} gain;

/* Lo que Igualar volumen le quita o le pone a esta pista, en medios decibelios. */
static bool replay_gain(int *half_db)
{
    uint8_t mode = services.settings.settings.options[OPTION_REPLAY_GAIN];
    LibraryTrack track;
    LibraryAlbum album;
    if (mode == REPLAY_GAIN_OFF || !status.playback.has_track) {
        return false;
    }
    if (!gain.known || gain.mode != mode || gain.track != status.playback.track) {
        if (!library_read_track(library(), status.playback.track, &track)) {
            return false;
        }
        gain.half_db = track.replay_gain;
        if (mode == REPLAY_GAIN_ALBUM && library_read_album(library(), track.album, &album) &&
            album.replay_gain != LIBRARY_NONE) {
            gain.half_db = (int8_t)album.replay_gain;
        }
        gain.known = true;
        gain.mode = mode;
        gain.track = status.playback.track;
    }
    *half_db = gain.half_db;
    return true;
}

static void signal_enter(PageState *state)
{
    (void)state;
    gain.known = false;
}

static void append_tenths(StringBuilder *builder, uint32_t whole, uint32_t tenths)
{
    string_builder_append_unsigned(builder, whole);
    string_builder_append(builder, ",");
    string_builder_append_unsigned(builder, tenths);
}

static void signal_prepare(PageState *state, PageView *view)
{
    (void)state;
    (void)view;
    PlayerStatus now = status.playback;
    __builtin_memset(&signal, 0, sizeof signal);
    signal.names[FIELD_FORMAT] = tr("Formato");
    signal.names[FIELD_BITRATE] = tr("Tasa de bits");
    if (now.has_track && now.format.bitrate_kbps > 0) {
        format_bitrate(now.format.bitrate_kbps, signal.values[FIELD_BITRATE], VALUE_BYTES);
    }
    signal.names[FIELD_LEVELLING] =
        settings_signal_row(0, signal.values[FIELD_LEVELLING], VALUE_BYTES);
    for (int row = 0; row < FIELD_SOUND_END - FIELD_SOUND; row++) {
        signal.names[FIELD_SOUND + row] =
            settings_signal_row(row + 1, signal.values[FIELD_SOUND + row], VALUE_BYTES);
    }
    signal.names[FIELD_CORRECTION] = tr("Corrección");
    int half_db;
    if (replay_gain(&half_db)) {
        StringBuilder applied = string_builder_make(signal.values[FIELD_CORRECTION], VALUE_BYTES);
        uint32_t size = (uint32_t)(half_db < 0 ? -half_db : half_db);
        string_builder_append(&applied, half_db < 0 ? "−" : "+");
        append_tenths(&applied, size / HALF_DB, size % HALF_DB * (TENTHS / HALF_DB));
        string_builder_append(&applied, " dB");
    }
    signal.names[FIELD_VOLUME] = tr("Volumen");
    StringBuilder volume = string_builder_make(signal.values[FIELD_VOLUME], VALUE_BYTES);
    string_builder_append_unsigned(&volume, now.volume);
    string_builder_append(&volume, " / ");
    string_builder_append_unsigned(&volume, SETTINGS_VOLUME_MAX);
    signal.names[FIELD_BATTERY] = tr("Batería");
    if (status.battery_known) {
        StringBuilder power = string_builder_make(signal.values[FIELD_BATTERY], VALUE_BYTES);
        uint32_t centivolts = status.battery_millivolts / MV_PER_CENTIVOLT;
        string_builder_append_unsigned(&power, centivolts / (MV_PER_VOLT / MV_PER_CENTIVOLT));
        string_builder_append(&power, ",");
        uint32_t cents = centivolts % (MV_PER_VOLT / MV_PER_CENTIVOLT);
        if (cents < TENTHS) {
            string_builder_append(&power, "0");
        }
        string_builder_append_unsigned(&power, cents);
        string_builder_append(&power, " V · ");
        string_builder_append_unsigned(&power, status.battery_percent);
        string_builder_append(&power, " %");
    }
    signal.names[FIELD_DARK] = tr("Pantalla apagada");
    if (status.dark_mhz != 0) {
        StringBuilder dark = string_builder_make(signal.values[FIELD_DARK], VALUE_BYTES);
        uint8_t asleep = hal_system_power_info().dark_sleep_percent;
        string_builder_append_unsigned(&dark, status.dark_mhz);
        string_builder_append(&dark, " MHz");
        if (asleep != 0) {
            string_builder_append(&dark, " · ");
            string_builder_append(&dark, tr("duerme"));
            string_builder_append(&dark, " ");
            string_builder_append_unsigned(&dark, asleep);
            string_builder_append(&dark, " %");
        }
    }
}

static void signal_input(PageState *state, InputAction action)
{
    (void)state;
    if (action.kind == INPUT_BACK || action.kind == INPUT_OK) {
        (void)nav_back();
    }
}

static void signal_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    (void)view;
    int right = SCREEN_WIDTH - MARGIN;
    chrome_header(canvas, tr("Señal"), true);
    chrome_footer(canvas, NULL, NULL);
    for (int field = 0; field < FIELD_COUNT; field++) {
        int top = TOP + field * TABLE_ROW;
        const char *value = signal.values[field];
        if (field == FIELD_LEVELLING || field == FIELD_VOLUME) {
            canvas_fill_rect(canvas, (Rect){MARGIN, top - 1, SCREEN_WIDTH - 2 * MARGIN, 1},
                             COLOR_LINE);
        }
        draw_text(canvas, FONT_SMALL, COLOR_DIM, MARGIN,
                  draw_centred_top(FONT_SMALL, top, TABLE_ROW), signal.names[field]);
        if (field == FIELD_FORMAT && status.playback.has_track &&
            status.playback.format.codec != HAL_AUDIO_CODEC_UNKNOWN) {
            format_tag_draw(canvas, right, top + (TABLE_ROW - FORMAT_TAG_HEIGHT) / 2,
                            status.playback.format, true);
        } else {
            /* Un valor largo (el nombre de un archivo de ecualizador) se acorta antes de
             * pisar su etiqueta. */
            int left = MARGIN + text_width(FONT_SMALL, signal.names[field]) + GAP;
            int text_top = draw_centred_top(FONT_BODY, top, TABLE_ROW);
            if (value[0] == '\0') {
                draw_text_right(canvas, FONT_BODY, COLOR_DIM, right, text_top, "—");
            } else if (text_width(FONT_BODY, value) > right - left) {
                draw_text_fit(canvas, FONT_BODY, COLOR_TEXT, left, text_top, right - left, value);
            } else {
                draw_text_right(canvas, FONT_BODY, COLOR_TEXT, right, text_top, value);
            }
        }
    }
}

const PageClass PAGE_SIGNAL = {signal_enter, signal_prepare, signal_input, signal_draw};
