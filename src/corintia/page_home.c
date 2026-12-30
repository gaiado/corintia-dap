#include <stddef.h>

#include "corintia/chrome.h"
#include "corintia/draw.h"
#include "corintia/lang.h"
#include "corintia/media.h"
#include "corintia/notice.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/shell.h"
#include "corintia/store.h"
#include "corintia/text.h"
#include "corintia/theme.h"

/* Inicio: la entrada a todo. Arriba, lo que suena (si hay algo) y lo que el usuario ha
 * anclado; debajo, las entradas fijas. */
typedef enum HomeEntry {
    HOME_NOW_PLAYING,
    HOME_SEARCH,
    HOME_PIN, /* y los siguientes, uno por anclado */
    HOME_ARTISTS = HOME_PIN + STORE_PIN_CAPACITY,
    HOME_ALBUMS,
    HOME_TRACKS,
    HOME_GENRES,
    HOME_PLAYLISTS,
    HOME_FAVORITES,
    HOME_RECENTS,
    HOME_MOST_PLAYED,
    HOME_FILES,
    HOME_SHUFFLE_ALL,
    HOME_RESCAN, /* solo con la biblioteca vacia */
    HOME_SETTINGS,
    HOME_ENTRY_COUNT
} HomeEntry;

enum {
    EMPTY_NOTE_HEIGHT = 92 /* sitio del aviso de biblioteca vacia, encima de la lista */
};

typedef struct HomeRow {
    const char *label;
    IconId icon;
    BrowseKind browse;
    LibrarySection section;
    bool counted;
} HomeRow;

static const HomeRow ROWS[HOME_ENTRY_COUNT] = {
    [HOME_SEARCH] = {"Buscar…", ICON_SEARCH, 0, 0, false},
    [HOME_ARTISTS] = {"Artistas", ICON_PERSON, BROWSE_ARTISTS, LIBRARY_ARTISTS, true},
    [HOME_ALBUMS] = {"Álbumes", ICON_DISC, BROWSE_ALBUMS, LIBRARY_ALBUMS, true},
    [HOME_TRACKS] = {"Pistas", ICON_NOTE, BROWSE_ALL_SONGS, LIBRARY_TRACKS, true},
    [HOME_GENRES] = {"Géneros", ICON_TAG, BROWSE_GENRES, LIBRARY_GENRES, true},
    [HOME_PLAYLISTS] = {"Listas", ICON_LINES, BROWSE_PLAYLISTS, LIBRARY_PLAYLISTS, true},
    [HOME_FAVORITES] = {"Favoritas", ICON_STAR, 0, 0, false},
    [HOME_RECENTS] = {"Recientes", ICON_CLOCK, 0, 0, false},
    [HOME_MOST_PLAYED] = {"Más escuchadas", ICON_BARS, 0, 0, false},
    [HOME_FILES] = {"Archivos", ICON_FOLDER, BROWSE_FOLDER, LIBRARY_FOLDERS, false},
    [HOME_SHUFFLE_ALL] = {"Aleatorio", ICON_SHUFFLE, 0, 0, false},
    [HOME_RESCAN] = {"Volver a leer la tarjeta", ICON_FOLDER, 0, 0, false},
    [HOME_SETTINGS] = {"Configurar", ICON_GEAR, 0, 0, false},
};

/* Sin musica, Inicio se queda en lo unico que sirve: volver a leer la tarjeta y Configurar. */
static bool empty(void)
{
    return library_total(LIBRARY_TRACKS) == 0;
}

static bool shown(HomeEntry entry)
{
    if (empty() || entry == HOME_RESCAN) {
        return empty() && (entry == HOME_RESCAN || entry == HOME_SETTINGS);
    }
    if (entry == HOME_NOW_PLAYING) {
        return status.playback.has_track;
    }
    if (entry >= HOME_PIN && entry < HOME_ARTISTS) {
        return entry - HOME_PIN < store.pin_count;
    }
    return true;
}

static int home_count(const void *context)
{
    (void)context;
    int count = 0;
    for (int entry = 0; entry < HOME_ENTRY_COUNT; entry++) {
        count += shown((HomeEntry)entry);
    }
    return count;
}

static HomeEntry entry_at(int index)
{
    for (int entry = 0; entry < HOME_ENTRY_COUNT; entry++) {
        if (shown((HomeEntry)entry) && index-- == 0) {
            return (HomeEntry)entry;
        }
    }
    return HOME_SETTINGS;
}

static bool is_pin(HomeEntry entry)
{
    return entry >= HOME_PIN && entry < HOME_ARTISTS;
}

static bool browses(HomeEntry entry)
{
    return ROWS[entry].label != NULL && (ROWS[entry].counted || entry == HOME_FILES);
}

static void home_row(const void *context, int index, Row *row)
{
    (void)context;
    HomeEntry entry = entry_at(index);
    if (entry == HOME_NOW_PLAYING) {
        TrackText track;
        *row = row_blank(ROW_DOUBLE);
        if (media_track(status.playback.track, &track)) {
            row->cover_album = track.album_index;
            text_copy(row->label, sizeof row->label, track.title);
            text_copy(row->detail, sizeof row->detail, track.artist);
        }
        return;
    }
    *row = row_blank(ROW_SIMPLE);
    row->has_icon = true;
    if (is_pin(entry)) {
        row->icon = ICON_STAR_FILLED;
        (void)browse_title(library(), store.pins[entry - HOME_PIN], row->label, sizeof row->label);
        return;
    }
    row->icon = ROWS[entry].icon;
    row->divider = entry == HOME_SHUFFLE_ALL || (entry == HOME_ARTISTS && store.pin_count > 0);
    row->divider = row->divider && !empty();
    text_copy(row->label, sizeof row->label, tr(ROWS[entry].label));
    if (ROWS[entry].counted) {
        text_count(row->value, sizeof row->value, library_total(ROWS[entry].section), "", "");
    }
}

static const ListModel MODEL = {home_count, home_row, NULL};

static int index_of(HomeEntry entry)
{
    int index = 0;
    for (int before = 0; before < (int)entry; before++) {
        index += shown((HomeEntry)before);
    }
    return index;
}

/* `subject` recuerda la entrada elegida, no su numero de fila: las filas de arriba aparecen
 * y desaparecen (lo que suena, lo anclado) y el cursor no debe moverse de entrada. */
static void home_enter(PageState *state)
{
    list_reset(&state->list, MODEL);
    state->subject = entry_at(state->list.cursor);
}

static void home_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    if (empty()) {
        area.y += EMPTY_NOTE_HEIGHT;
        area.height -= EMPTY_NOTE_HEIGHT;
    }
    if (shown((HomeEntry)state->subject)) {
        state->list.cursor = index_of((HomeEntry)state->subject);
    } else {
        state->subject = entry_at(state->list.cursor);
    }
    list_prepare(&view->list, &state->list, MODEL, area);
    if (library_total(LIBRARY_TRACKS) == 0) {
        text_copy(view->footer, sizeof view->footer, tr("No hay música en la tarjeta"));
    } else {
        text_count(view->footer, sizeof view->footer, library_total(LIBRARY_TRACKS), tr("pista"),
                   tr("pistas"));
    }
    chrome_position(view->position, sizeof view->position, state->list.cursor + 1,
                    home_count(NULL));
}

static void shuffle_all(void)
{
    uint32_t tracks = library_total(LIBRARY_TRACKS);
    if (tracks == 0 ||
        !media_play(browse_root_query(BROWSE_ALL_SONGS), (int)(services.now_ms % tracks), true)) {
        notice_show(tr("No hay música en la tarjeta"));
        return;
    }
    now_playing_open();
}

static void open_entry(HomeEntry entry)
{
    if (is_pin(entry)) {
        browse_open(store.pins[entry - HOME_PIN], 0);
        return;
    }
    if (browses(entry)) {
        browse_open(browse_root_query(ROWS[entry].browse), browse_remembered(ROWS[entry].browse));
        return;
    }
    switch (entry) {
    case HOME_NOW_PLAYING:
        now_playing_open();
        break;
    case HOME_SEARCH:
        nav_push(&PAGE_SEARCH, (PageState){0});
        break;
    case HOME_FAVORITES:
        nav_push(&PAGE_ALBUM_SET, (PageState){.subject = ALBUM_SET_FAVORITES});
        break;
    case HOME_RECENTS:
        nav_push(&PAGE_ALBUM_SET, (PageState){.subject = ALBUM_SET_RECENTS});
        break;
    case HOME_MOST_PLAYED:
        nav_push(&PAGE_MOST_PLAYED, (PageState){0});
        break;
    case HOME_SHUFFLE_ALL:
        shuffle_all();
        break;
    case HOME_RESCAN:
        shell_rescan();
        break;
    case HOME_SETTINGS:
        nav_push(&PAGE_SETTINGS, (PageState){0});
        break;
    default:
        break;
    }
}

static void home_input(PageState *state, InputAction action)
{
    switch (action.kind) {
    case INPUT_TURN:
        list_move(&state->list, MODEL, action.direction);
        state->subject = entry_at(state->list.cursor);
        break;
    case INPUT_OK:
        open_entry((HomeEntry)state->subject);
        break;
    case INPUT_ACTIONS:
        /* Desde Inicio, el gesto de acciones lleva a lo que suena. */
        if (status.playback.has_track) {
            now_playing_open();
        }
        break;
    case INPUT_BACK:
        /* Inicio no tiene adonde volver: Power apaga la pantalla; atras con OK, nada. */
        if (!action.soft) {
            shell_screen_off();
        }
        break;
    default:
        break;
    }
}

static void home_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    chrome_header(canvas, tr("Inicio"), false);
    if (empty()) {
        draw_text(canvas, FONT_TITLE, COLOR_TEXT, MARGIN, CONTENT_TOP + 12, tr("No hay música"));
        draw_text(canvas, FONT_SMALL, COLOR_DIM, MARGIN, CONTENT_TOP + 42,
                  tr("Copia música a la tarjeta microSD"));
        draw_text(canvas, FONT_SMALL, COLOR_DIM, MARGIN, CONTENT_TOP + 60,
                  tr("y vuelve a leerla."));
    }
    list_draw(&view->list, canvas);
    chrome_footer(canvas, view->footer, view->position);
}

const PageClass PAGE_HOME = {home_enter, home_prepare, home_input, home_draw};
