#include <stddef.h>

#include "core/string_builder.h"
#include "corintia/chrome.h"
#include "corintia/draw.h"
#include "corintia/lang.h"
#include "corintia/media.h"
#include "corintia/notice.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/store.h"
#include "corintia/text.h"
#include "corintia/theme.h"

/* Una lista de la biblioteca: artistas, albumes, pistas, generos, listas o carpetas, y lo
 * que hay dentro de cada uno. La consulta (BrowseQuery) dice cual. */

enum {
    LETTER_JUMP_MS = 140 /* lo minimo entre dos saltos de letra al girar rapido */
};

static int browse_rows(const void *context)
{
    const PageState *state = context;
    return (int)browse_count(library(), state->query);
}

static IconId icon_of(BrowseItem item)
{
    switch (item.kind) {
    case BROWSE_ITEM_FOLDER:
        return ICON_FOLDER;
    case BROWSE_ITEM_TRACK:
        return ICON_NOTE;
    case BROWSE_ITEM_ALBUM:
        return ICON_DISC;
    case BROWSE_ITEM_GROUP:
        break;
    }
    return item.group == LIBRARY_GENRES      ? ICON_TAG
           : item.group == LIBRARY_PLAYLISTS ? ICON_LINES
                                             : ICON_PERSON;
}

/* Las pistas sueltas muestran el artista debajo; dentro de un album ya se sabe. */
static bool tracks_show_artist(BrowseKind kind)
{
    return kind == BROWSE_ALL_SONGS || kind == BROWSE_GROUP_TRACKS ||
           kind == BROWSE_PLAYLIST_TRACKS;
}

static void album_row(BrowseItem item, Row *row)
{
    LibraryAlbum album;
    LibraryGroup artist;
    row->kind = ROW_DOUBLE;
    row->cover_album = item.index;
    text_copy(row->value, sizeof row->value, row->detail);
    row->detail[0] = '\0';
    if (library_read_album(library(), item.index, &album) &&
        library_read_group(library(), LIBRARY_ALBUM_ARTISTS, album.album_artist, &artist)) {
        (void)library_read_string(library(), artist.name, row->detail, sizeof row->detail);
    }
}

static void track_row(BrowseKind kind, BrowseItem item, Row *row)
{
    row->playing = status.playback.has_track && status.playback.track == item.index;
    text_copy(row->value, sizeof row->value, row->detail);
    row->detail[0] = '\0';
    if (tracks_show_artist(kind)) {
        TrackText track;
        row->kind = ROW_DOUBLE;
        if (media_track(item.index, &track)) {
            text_copy(row->detail, sizeof row->detail, track.artist);
        }
    }
}

void browse_fill_row(BrowseQuery query, BrowseItem item, Row *row)
{
    *row = row_blank(ROW_SIMPLE);
    if (!browse_item_text(
            library(), query, item,
            (BrowseText){row->label, sizeof row->label, row->detail, sizeof row->detail})) {
        return;
    }
    row->has_icon = item.kind != BROWSE_ITEM_TRACK;
    row->icon = icon_of(item);
    if (item.kind == BROWSE_ITEM_ALBUM) {
        album_row(item, row);
    } else if (item.kind == BROWSE_ITEM_TRACK) {
        track_row(query.kind, item, row);
    }
}

static void browse_row(const void *context, int index, Row *row)
{
    const PageState *state = context;
    BrowseItem item;
    *row = row_blank(ROW_SIMPLE);
    if (browse_item(library(), state->query, (uint32_t)index, &item)) {
        browse_fill_row(state->query, item, row);
    }
}

static ListModel model_of(const PageState *state)
{
    return (ListModel){browse_rows, browse_row, state};
}

void browse_open(BrowseQuery query, int position)
{
    PageState state = {.query = query};
    state.list.cursor = position;
    state.list.top = position > 2 ? position - 2 : 0;
    nav_push(&PAGE_BROWSE, state);
}

static const char *noun_of(BrowseKind kind, bool many)
{
    switch (kind) {
    case BROWSE_ARTISTS:
    case BROWSE_ALBUM_ARTISTS:
        return many ? tr("artistas") : tr("artista");
    case BROWSE_GENRES:
        return many ? tr("géneros") : tr("género");
    case BROWSE_ALBUMS:
    case BROWSE_GROUP_ALBUMS:
        return many ? tr("álbumes") : tr("álbum");
    case BROWSE_PLAYLISTS:
        return many ? tr("listas") : tr("lista");
    case BROWSE_FOLDER:
        return many ? tr("elementos") : tr("elemento");
    default:
        return many ? tr("pistas") : tr("pista");
    }
}

/* Detalles de la fila elegida para el pie; false si no hay nada mejor que el total. */
static bool selected_details(const PageState *state, char *text, size_t capacity)
{
    enum {
        MS_PER_MINUTE = 60000,
        LENGTH_TRACK_LIMIT = 100 /* mas pistas que esto no se suman */
    };
    BrowseItem item;
    LibraryAlbum album;
    LibraryGroup group;
    LibraryTrack track;
    StringBuilder builder = string_builder_make(text, capacity);
    if (!browse_item(library(), state->query, (uint32_t)state->list.cursor, &item)) {
        return false;
    }
    switch (item.kind) {
    case BROWSE_ITEM_ALBUM: {
        /* Lo que dura el album se suma leyendo cada pista de la tarjeta. Se hace una vez por
         * album y no en cada fotograma, y solo en albumes de tamano normal: en uno con miles
         * de pistas (las que no traen album van todas a uno) tardaba tanto que el aparato se
         * daba por atascado y se reiniciaba. */
        static bool summed;
        static uint32_t summed_album;
        static uint32_t summed_fingerprint;
        static uint32_t summed_ms;
        if (!library_read_album(library(), item.index, &album)) {
            return false;
        }
        string_builder_append_unsigned(&builder, album.track_count);
        if (album.track_count > LENGTH_TRACK_LIMIT) {
            string_builder_append(&builder, " ");
            string_builder_append(&builder, noun_of(BROWSE_ALL_SONGS, true));
            return true;
        }
        if (!summed || summed_album != item.index ||
            summed_fingerprint != library_fingerprint(library())) {
            summed_ms = 0;
            for (uint32_t number = 0; number < album.track_count; number++) {
                if (library_read_track(library(), album.first_track + number, &track)) {
                    summed_ms += track.duration_ms;
                }
            }
            summed = true;
            summed_album = item.index;
            summed_fingerprint = library_fingerprint(library());
        }
        string_builder_append(&builder,
                              album.track_count == 1 ? tr(" pista · ") : tr(" pistas · "));
        string_builder_append_unsigned(&builder, (summed_ms + MS_PER_MINUTE / 2) / MS_PER_MINUTE);
        string_builder_append(&builder, tr(" min"));
        return true;
    }
    case BROWSE_ITEM_GROUP:
        if (item.group == LIBRARY_PLAYLISTS ||
            !library_read_group(library(), item.group, item.index, &group)) {
            return false;
        }
        string_builder_append_unsigned(&builder, group.link_count);
        string_builder_append(&builder, group.link_count == 1 ? tr(" álbum") : tr(" álbumes"));
        return true;
    case BROWSE_ITEM_TRACK:
        if (!library_read_track(library(), item.index, &track) ||
            !library_read_album(library(), track.album, &album) ||
            !library_read_string(library(), album.title, text, capacity)) {
            return false;
        }
        return text[0] != '\0';
    case BROWSE_ITEM_FOLDER:
        break;
    }
    return false;
}

/* Por donde se iba en cada lista de Inicio (Artistas, Albumes, Pistas, Generos), para
 * volver ahi al entrar otra vez y no al principio. Dura lo que el aparato encendido y se
 * olvida si la biblioteca cambia. */
enum {
    REMEMBERED_LISTS = BROWSE_ALL_SONGS + 1
};

static uint16_t remembered_row[REMEMBERED_LISTS];
static uint32_t remembered_fingerprint;

int browse_remembered(BrowseKind kind)
{
    if ((int)kind >= REMEMBERED_LISTS || remembered_fingerprint != library_fingerprint(library())) {
        return 0;
    }
    int row = remembered_row[kind];
    return row < (int)browse_count(library(), browse_root_query(kind)) ? row : 0;
}

static void remember_row(const PageState *state)
{
    if ((int)state->query.kind >= REMEMBERED_LISTS || nav_depth() != 2) {
        return;
    }
    if (remembered_fingerprint != library_fingerprint(library())) {
        __builtin_memset(remembered_row, 0, sizeof remembered_row);
        remembered_fingerprint = library_fingerprint(library());
    }
    remembered_row[state->query.kind] = (uint16_t)state->list.cursor;
}

static void browse_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    int count = browse_rows(state);
    list_prepare(&view->list, &state->list, model_of(state), area);
    remember_row(state);
    if (!browse_title(library(), state->query, view->title, sizeof view->title)) {
        view->title[0] = '\0';
    }
    static const struct {
        BrowseKind kind;
        const char *title;
    } TITLES[] = {{BROWSE_ARTISTS, "Artistas"}, {BROWSE_ALBUM_ARTISTS, "Artistas"},
                  {BROWSE_GENRES, "Géneros"},   {BROWSE_ALBUMS, "Álbumes"},
                  {BROWSE_ALL_SONGS, "Pistas"}, {BROWSE_PLAYLISTS, "Listas"}};
    for (size_t index = 0; index < sizeof TITLES / sizeof TITLES[0]; index++) {
        if (TITLES[index].kind == state->query.kind) {
            text_copy(view->title, sizeof view->title, tr(TITLES[index].title));
        }
    }
    if (state->query.kind == BROWSE_FOLDER && nav_depth() == 2) {
        text_copy(view->title, sizeof view->title, tr("Archivos"));
    }
    if (!selected_details(state, view->footer, sizeof view->footer)) {
        text_count(view->footer, sizeof view->footer, (uint32_t)count,
                   noun_of(state->query.kind, false), noun_of(state->query.kind, true));
    }
    chrome_position(view->position, sizeof view->position, state->list.cursor + 1, count);
}

static void play_row(const PageState *state, int position)
{
    if (!media_play_row(state->query, position)) {
        notice_show(tr("No se puede reproducir"));
        return;
    }
    now_playing_open();
}

static void open_row(PageState *state)
{
    BrowseItem item;
    BrowseQuery child;
    if (!browse_item(library(), state->query, (uint32_t)state->list.cursor, &item)) {
        return;
    }
    if (item.kind == BROWSE_ITEM_TRACK) {
        play_row(state, state->list.cursor);
    } else if (browse_child(state->query, item, &child)) {
        /* Un artista o genero con un solo album abre sus pistas: una lista de una fila es
         * un OK de mas, y es el caso de casi todos los artistas. */
        BrowseItem only;
        BrowseQuery tracks;
        if (child.kind == BROWSE_GROUP_ALBUMS && browse_count(library(), child) == 1 &&
            browse_item(library(), child, 0, &only) && browse_child(child, only, &tracks)) {
            child = tracks;
        }
        browse_open(child, 0);
    }
}

bool browse_has_letters(BrowseKind kind)
{
    return kind == BROWSE_ARTISTS || kind == BROWSE_ALBUM_ARTISTS || kind == BROWSE_GENRES ||
           kind == BROWSE_ALBUMS || kind == BROWSE_ALL_SONGS;
}

/* Giro rapido sin indice: cada paso salta a la letra siguiente o anterior y la dice en el
 * pie. Con un minimo entre saltos, para que las letras se puedan leer al pasar. */
static void jump_letter(PageState *state, InputAction action)
{
    static uint32_t jumped_ms;
    char text[2] = {0};
    if (action.time_ms - jumped_ms < LETTER_JUMP_MS) {
        return;
    }
    jumped_ms = action.time_ms;
    state->list.cursor =
        letters_neighbour(state->query, state->list.cursor, action.direction, text);
    state->list.top = state->list.cursor;
    notice_show(text);
}

static void browse_input(PageState *state, InputAction action)
{
    switch (action.kind) {
    case INPUT_TURN:
        if (action.fast && browse_has_letters(state->query.kind)) {
            if (store.options[STORE_FAST_INDEX]) {
                nav_open_sheet(&SHEET_LETTERS,
                               (PageState){.query = state->query, .subject = state->list.cursor});
            } else {
                jump_letter(state, action);
            }
            break;
        }
        list_turn(&state->list, model_of(state), action.direction, action.fast);
        break;
    case INPUT_OK:
        open_row(state);
        break;
    case INPUT_ACTIONS:
        if (browse_rows(state) > 0) {
            nav_open_sheet(&SHEET_ACTIONS,
                           (PageState){.query = state->query, .subject = state->list.cursor});
        }
        break;
    case INPUT_BACK:
        (void)nav_back();
        break;
    default:
        break;
    }
}

static void browse_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    chrome_header(canvas, view->title, true);
    if (view->list.count == 0) {
        draw_empty(canvas, tr("Aquí no hay nada"));
    }
    list_draw(&view->list, canvas);
    chrome_footer(canvas, view->footer, view->position);
}

const PageClass PAGE_BROWSE = {NULL, browse_prepare, browse_input, browse_draw};
