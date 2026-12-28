#include <stddef.h>

#include "corintia/chrome.h"
#include "corintia/media.h"
#include "corintia/notice.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/shell.h"
#include "corintia/text.h"
#include "corintia/theme.h"

/* Inicio: la entrada a todo. Si hay musica en curso, la primera fila es lo que suena. */
typedef enum HomeEntry {
    HOME_NOW_PLAYING,
    HOME_SEARCH,
    HOME_ARTISTS,
    HOME_ALBUMS,
    HOME_TRACKS,
    HOME_GENRES,
    HOME_PLAYLISTS,
    HOME_FAVORITES,
    HOME_FILES,
    HOME_SHUFFLE_ALL,
    HOME_SETTINGS,
    HOME_ENTRY_COUNT
} HomeEntry;

typedef struct HomeRow {
    const char *label;
    IconId icon;
    BrowseKind browse;
    LibrarySection section;
} HomeRow;

static const HomeRow ROWS[HOME_ENTRY_COUNT] = {
    [HOME_NOW_PLAYING] = {"Reproduciendo", ICON_PLAY, 0, 0},
    [HOME_SEARCH] = {"Buscar…", ICON_SEARCH, 0, 0},
    [HOME_ARTISTS] = {"Artistas", ICON_PERSON, BROWSE_ARTISTS, LIBRARY_ARTISTS},
    [HOME_ALBUMS] = {"Álbumes", ICON_DISC, BROWSE_ALBUMS, LIBRARY_ALBUMS},
    [HOME_TRACKS] = {"Pistas", ICON_NOTE, BROWSE_ALL_SONGS, LIBRARY_TRACKS},
    [HOME_GENRES] = {"Géneros", ICON_TAG, BROWSE_GENRES, LIBRARY_GENRES},
    [HOME_PLAYLISTS] = {"Listas", ICON_LINES, BROWSE_PLAYLISTS, LIBRARY_PLAYLISTS},
    [HOME_FAVORITES] = {"Favoritas", ICON_STAR, 0, 0},
    [HOME_FILES] = {"Archivos", ICON_FOLDER, BROWSE_FOLDER, LIBRARY_FOLDERS},
    [HOME_SHUFFLE_ALL] = {"Aleatorio", ICON_SHUFFLE, 0, 0},
    [HOME_SETTINGS] = {"Configurar", ICON_GEAR, 0, 0},
};

static int first_entry(void)
{
    return status.playback.has_track ? HOME_NOW_PLAYING : HOME_SEARCH;
}

static int home_count(const void *context)
{
    (void)context;
    return HOME_ENTRY_COUNT - first_entry();
}

static bool browses(HomeEntry entry)
{
    return (entry >= HOME_ARTISTS && entry <= HOME_PLAYLISTS) || entry == HOME_FILES;
}

static void home_row(const void *context, int index, Row *row)
{
    (void)context;
    HomeEntry entry = (HomeEntry)(index + first_entry());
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
    row->icon = ROWS[entry].icon;
    row->divider = entry == HOME_SHUFFLE_ALL;
    text_copy(row->label, sizeof row->label, ROWS[entry].label);
    if (browses(entry) && entry != HOME_FILES) {
        text_count(row->value, sizeof row->value, library_total(ROWS[entry].section), "", "");
    }
}

static const ListModel MODEL = {home_count, home_row, NULL};

static void home_enter(PageState *state)
{
    list_reset(&state->list, MODEL);
}

static void home_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    list_prepare(&view->list, &state->list, MODEL, area);
    if (library_total(LIBRARY_TRACKS) == 0) {
        text_copy(view->footer, sizeof view->footer, "No hay música en la tarjeta");
    } else {
        text_count(view->footer, sizeof view->footer, library_total(LIBRARY_TRACKS), "pista",
                   "pistas");
    }
    chrome_position(view->position, sizeof view->position, state->list.cursor + 1,
                    home_count(NULL));
}

static void open_entry(HomeEntry entry)
{
    if (browses(entry)) {
        browse_open(browse_root_query(ROWS[entry].browse), 0);
        return;
    }
    switch (entry) {
    case HOME_NOW_PLAYING:
        now_playing_open();
        break;
    case HOME_SHUFFLE_ALL:
        if (library_total(LIBRARY_TRACKS) == 0 ||
            !media_play(browse_root_query(BROWSE_ALL_SONGS),
                        (int)(services.now_ms % library_total(LIBRARY_TRACKS)), true)) {
            notice_show("No hay música en la tarjeta");
            break;
        }
        now_playing_open();
        break;
    case HOME_FAVORITES:
        nav_push(&PAGE_FAVORITES, (PageState){0});
        break;
    case HOME_SEARCH:
        nav_push(&PAGE_SEARCH, (PageState){0});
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
        break;
    case INPUT_OK:
        open_entry((HomeEntry)(state->list.cursor + first_entry()));
        break;
    case INPUT_BACK:
        shell_screen_off();
        break;
    default:
        break;
    }
}

static void home_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    chrome_header(canvas, NULL, false);
    list_draw(&view->list, canvas);
    chrome_footer(canvas, view->footer, view->position);
}

const PageClass PAGE_HOME = {home_enter, home_prepare, home_input, home_draw};
