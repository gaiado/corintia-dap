#include <stddef.h>

#include "core/format.h"
#include "core/string_builder.h"
#include "corintia/chrome.h"
#include "corintia/draw.h"
#include "corintia/format_tag.h"
#include "corintia/lang.h"
#include "corintia/media.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/text.h"
#include "corintia/theme.h"
#include "gfx/text.h"

/* Informacion de una pista, como una ficha que se lee de un vistazo: arriba la caratula
 * con titulo, artista y album; debajo una tabla de un renglon por dato, y al final la ruta
 * del archivo entera. No hay cursor ni nada que elegir: cabe todo sin girar.
 *
 * `subject` es el numero de pista en la biblioteca. Todo se lee una vez al entrar. */
enum {
    COVER = 56,
    COVER_SLOT = 0,
    TOP = CONTENT_TOP + 8,
    TEXT_LEFT = MARGIN + COVER + 8,
    TEXT_WIDTH = SCREEN_WIDTH - MARGIN - TEXT_LEFT,
    ARTIST_TOP = TOP + 20,
    ALBUM_TOP = TOP + 36,
    SMALL_LINE = 15,
    ALBUM_LINES = 2,
    TABLE_TOP = TOP + 76,
    TABLE_ROW = 22,
    FILE_TOP = TABLE_TOP + 5 * TABLE_ROW + 8,
    FILE_LINES = 3,
    LINE_BYTES = TEXT_LINE_BYTES,
    VALUE_BYTES = 32,
    PATH_BYTES = 200,
    EXTENSION_BYTES = 8
};

typedef enum Field {
    FIELD_GENRE,
    FIELD_YEAR,
    FIELD_LENGTH,
    FIELD_NUMBER,
    FIELD_FORMAT,
    FIELD_COUNT
} Field;

static const char *const NAMES[FIELD_COUNT] = {"Género", "Año", "Duración", "Pista", "Formato"};

static struct {
    bool found;
    TrackText text;
    char album[ALBUM_LINES][LINE_BYTES];
    char values[FIELD_COUNT][VALUE_BYTES];
    char file[FILE_LINES][LINE_BYTES];
    bool playing; /* suena ahora: se sabe su formato exacto y se pinta la etiqueta */
} info;

/* La extension del archivo en mayusculas: lo que se sabe del formato sin abrirlo. */
static void extension_of(const char *path, char *text, size_t capacity)
{
    const char *dot = NULL;
    for (const char *at = path; *at != '\0'; at++) {
        dot = *at == '.' ? at + 1 : *at == '/' ? NULL : dot;
    }
    size_t length = 0;
    for (; dot != NULL && dot[length] != '\0' && length < capacity - 1; length++) {
        char letter = dot[length];
        text[length] = letter >= 'a' && letter <= 'z' ? (char)(letter - 'a' + 'A') : letter;
    }
    text[length] = '\0';
}

static void number_and_disc(const LibraryTrack *track, char *text, size_t capacity)
{
    StringBuilder builder = string_builder_make(text, capacity);
    text[0] = '\0';
    if (track->number == 0) {
        return;
    }
    string_builder_append_unsigned(&builder, track->number);
    if (track->disc > 0) {
        string_builder_append(&builder, tr(" · disco "));
        string_builder_append_unsigned(&builder, track->disc);
    }
}

static void info_enter(PageState *state)
{
    static char path[PATH_BYTES];
    LibraryTrack track;
    LibraryGroup genre;
    LibraryAlbum album;
    __builtin_memset(&info, 0, sizeof info);
    info.found = media_track((uint16_t)state->subject, &info.text) &&
                 library_read_track(library(), (uint32_t)state->subject, &track);
    if (!info.found) {
        return;
    }
    text_wrap(FONT_SMALL, info.text.album, TEXT_WIDTH, info.album, ALBUM_LINES);
    if (library_read_group(library(), LIBRARY_GENRES, track.genre, &genre)) {
        (void)library_read_string(library(), genre.name, info.values[FIELD_GENRE], VALUE_BYTES);
    }
    if (library_read_album(library(), track.album, &album) && album.year > 0) {
        StringBuilder year = string_builder_make(info.values[FIELD_YEAR], VALUE_BYTES);
        string_builder_append_unsigned(&year, album.year);
    }
    format_duration(track.duration_ms, info.values[FIELD_LENGTH], VALUE_BYTES);
    number_and_disc(&track, info.values[FIELD_NUMBER], VALUE_BYTES);
    path[0] = '\0';
    (void)library_read_string(library(), track.path, path, sizeof path);
    extension_of(path, info.values[FIELD_FORMAT], EXTENSION_BYTES);
    text_wrap(FONT_SMALL, path, SCREEN_WIDTH - 2 * MARGIN, info.file, FILE_LINES);
}

static void info_prepare(PageState *state, PageView *view)
{
    (void)view;
    PlayerStatus now = status.playback;
    info.playing = info.found && now.has_track && now.track == state->subject &&
                   now.format.codec != HAL_AUDIO_CODEC_UNKNOWN;
    if (info.found) {
        (void)cover_cache_load_half(&services.covers, COVER_SLOT, info.text.album_index);
    }
}

static void info_input(PageState *state, InputAction action)
{
    (void)state;
    if (action.kind == INPUT_BACK) {
        (void)nav_back();
    } else if (action.kind == INPUT_OK && info.playing) {
        nav_push(&PAGE_SIGNAL, (PageState){0});
    }
}

static void draw_line(Canvas *canvas, int top)
{
    canvas_fill_rect(canvas, (Rect){MARGIN, top, SCREEN_WIDTH - 2 * MARGIN, 1}, COLOR_LINE);
}

static void info_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    (void)view;
    Image image;
    Rect cover = {MARGIN, TOP, COVER, COVER};
    int right = SCREEN_WIDTH - MARGIN;
    chrome_header(canvas, tr("Información"), true);
    chrome_footer(canvas, info.playing ? tr("OK: señal") : NULL, NULL);
    if (!info.found) {
        return;
    }
    if (cover_cache_half(&services.covers, COVER_SLOT, info.text.album_index, &image) ==
        COVER_LOADED) {
        draw_image(canvas, image, cover);
    } else {
        draw_cover_placeholder(canvas, cover);
    }
    draw_text_fit(canvas, FONT_STRONG, COLOR_TEXT, TEXT_LEFT, TOP, TEXT_WIDTH, info.text.title);
    draw_text_fit(canvas, FONT_SMALL, COLOR_TEXT, TEXT_LEFT, ARTIST_TOP, TEXT_WIDTH,
                  info.text.artist);
    for (int line = 0; line < ALBUM_LINES; line++) {
        draw_text_fit(canvas, FONT_SMALL, COLOR_DIM, TEXT_LEFT, ALBUM_TOP + line * SMALL_LINE,
                      TEXT_WIDTH, info.album[line]);
    }
    draw_line(canvas, TABLE_TOP - 6);
    for (int field = 0; field < FIELD_COUNT; field++) {
        int top = TABLE_TOP + field * TABLE_ROW;
        int text_top = draw_centred_top(FONT_BODY, top, TABLE_ROW);
        const char *value = info.values[field];
        draw_text(canvas, FONT_SMALL, COLOR_DIM, MARGIN,
                  draw_centred_top(FONT_SMALL, top, TABLE_ROW), tr(NAMES[field]));
        if (field == FIELD_FORMAT && info.playing) {
            format_tag_draw(canvas, right, top + (TABLE_ROW - FORMAT_TAG_HEIGHT) / 2,
                            status.playback.format, true);
        } else {
            draw_text_right(canvas, FONT_BODY, value[0] != '\0' ? COLOR_TEXT : COLOR_DIM, right,
                            text_top, value[0] != '\0' ? value : "—");
        }
    }
    draw_line(canvas, FILE_TOP - 4);
    draw_text(canvas, FONT_SMALL, COLOR_DIM, MARGIN, FILE_TOP, tr("Archivo"));
    for (int line = 0; line < FILE_LINES; line++) {
        draw_text_fit(canvas, FONT_SMALL, COLOR_TEXT, MARGIN, FILE_TOP + (line + 1) * SMALL_LINE,
                      SCREEN_WIDTH - 2 * MARGIN, info.file[line]);
    }
}

const PageClass PAGE_TRACK_INFO = {info_enter, info_prepare, info_input, info_draw};
