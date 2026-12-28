#include <stddef.h>

#include "core/format.h"
#include "core/string_builder.h"
#include "corintia/chrome.h"
#include "corintia/lang.h"
#include "corintia/media.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/text.h"
#include "corintia/theme.h"

/* Informacion de una pista. `subject` es el numero de pista en la biblioteca. */
typedef enum InfoField {
    INFO_TITLE,
    INFO_ARTIST,
    INFO_ALBUM,
    INFO_GENRE,
    INFO_LENGTH,
    INFO_FILE,
    INFO_FIELD_COUNT
} InfoField;

static const char *const NAMES[INFO_FIELD_COUNT] = {"Título",       "Artista",  "Álbum",
                                                    "Género y año", "Duración", "Archivo"};

static int info_count(const void *context)
{
    (void)context;
    return INFO_FIELD_COUNT;
}

static void genre_and_year(const LibraryTrack *track, char *text, size_t capacity)
{
    LibraryGroup genre;
    LibraryAlbum album;
    StringBuilder builder = string_builder_make(text, capacity);
    if (library_read_group(library(), LIBRARY_GENRES, track->genre, &genre)) {
        (void)library_read_string(library(), genre.name, text, capacity);
        builder.length = 0;
        while (text[builder.length] != '\0') {
            builder.length++;
        }
    }
    if (library_read_album(library(), track->album, &album) && album.year > 0) {
        string_builder_append(&builder, builder.length > 0 ? " · " : "");
        string_builder_append_unsigned(&builder, album.year);
    }
}

static void info_row(const void *context, int index, Row *row)
{
    const PageState *state = context;
    TrackText text;
    LibraryTrack track;
    *row = row_blank(ROW_DOUBLE);
    text_copy(row->detail, sizeof row->detail, tr(NAMES[index]));
    if (!media_track((uint16_t)state->subject, &text) ||
        !library_read_track(library(), (uint32_t)state->subject, &track)) {
        return;
    }
    switch ((InfoField)index) {
    case INFO_TITLE:
        text_copy(row->label, sizeof row->label, text.title);
        break;
    case INFO_ARTIST:
        text_copy(row->label, sizeof row->label, text.artist);
        break;
    case INFO_ALBUM:
        text_copy(row->label, sizeof row->label, text.album);
        break;
    case INFO_GENRE:
        genre_and_year(&track, row->label, sizeof row->label);
        break;
    case INFO_LENGTH:
        format_duration(track.duration_ms, row->label, sizeof row->label);
        break;
    case INFO_FILE:
        (void)library_read_string(library(), track.path, row->label, sizeof row->label);
        break;
    case INFO_FIELD_COUNT:
        break;
    }
}

static ListModel model_of(const PageState *state)
{
    return (ListModel){info_count, info_row, state};
}

static void info_enter(PageState *state)
{
    list_reset(&state->list, model_of(state));
}

static void info_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    list_prepare(&view->list, &state->list, model_of(state), area);
    chrome_position(view->position, sizeof view->position, state->list.cursor + 1,
                    INFO_FIELD_COUNT);
}

static void info_input(PageState *state, InputAction action)
{
    if (action.kind == INPUT_TURN) {
        list_move(&state->list, model_of(state), action.direction);
    } else if (action.kind == INPUT_BACK) {
        (void)nav_back();
    }
}

static void info_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    chrome_header(canvas, tr("Información"), true);
    list_draw(&view->list, canvas);
    chrome_footer(canvas, NULL, view->position);
}

const PageClass PAGE_TRACK_INFO = {info_enter, info_prepare, info_input, info_draw};
