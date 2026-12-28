#include <stddef.h>

#include "core/string_builder.h"
#include "corintia/chrome.h"
#include "corintia/draw.h"
#include "corintia/lang.h"
#include "corintia/media.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/store.h"
#include "corintia/text.h"
#include "corintia/theme.h"

/* Un conjunto de albumes que no sale de la biblioteca tal cual: los favoritos (marcados
 * desde la hoja de acciones) o los recientes (los ultimos escuchados). `subject` dice cual. */
static struct {
    uint16_t albums[FAVORITES_CAPACITY];
    int count;
    uint32_t revision;
    bool collected;
} favorites;

static void collect(const PageState *state)
{
    if (state->subject == ALBUM_SET_RECENTS) {
        favorites.count = store.recent_count;
        for (int index = 0; index < store.recent_count; index++) {
            favorites.albums[index] = store.recents[index];
        }
        return;
    }
    if (favorites.collected && favorites.revision == services.favorites.revision) {
        return;
    }
    favorites.count = favorites_collect_albums(&services.favorites.favorites, library(),
                                               favorites.albums, FAVORITES_CAPACITY);
    favorites.revision = services.favorites.revision;
    favorites.collected = true;
}

/* Antes de los albumes van filas propias: en Favoritas, la que lleva a las pistas
 * favoritas; en Recientes, la cola anterior mientras se guarde una y las mas escuchadas. */
typedef enum Lead {
    LEAD_FAVORITE_TRACKS,
    LEAD_PREVIOUS_QUEUE,
    LEAD_MOST_PLAYED
} Lead;

static bool has_previous_queue(void)
{
    BrowseQuery source;
    int position;
    return media_previous_queue(&source, &position);
}

static int lead_rows(const PageState *state)
{
    return state->subject == ALBUM_SET_FAVORITES ? 1 : has_previous_queue() ? 2 : 1;
}

static Lead lead_at(const PageState *state, int index)
{
    if (state->subject == ALBUM_SET_FAVORITES) {
        return LEAD_FAVORITE_TRACKS;
    }
    return index == 0 && has_previous_queue() ? LEAD_PREVIOUS_QUEUE : LEAD_MOST_PLAYED;
}

static void lead_row(const PageState *state, int index, Row *row)
{
    *row = row_blank(ROW_SIMPLE);
    row->has_icon = true;
    switch (lead_at(state, index)) {
    case LEAD_FAVORITE_TRACKS: {
        text_copy(row->label, sizeof row->label, tr("Pistas favoritas"));
        StringBuilder value = string_builder_make(row->value, sizeof row->value);
        string_builder_append_unsigned(&value, store.track_count);
        row->icon = ICON_NOTE;
        break;
    }
    case LEAD_PREVIOUS_QUEUE:
        text_copy(row->label, sizeof row->label, tr("Cola anterior"));
        row->icon = ICON_CLOCK;
        break;
    case LEAD_MOST_PLAYED:
        text_copy(row->label, sizeof row->label, tr("Más escuchadas"));
        row->icon = ICON_REPEAT;
        break;
    }
}

static void open_lead(const PageState *state, int index)
{
    BrowseQuery source;
    int position;
    switch (lead_at(state, index)) {
    case LEAD_FAVORITE_TRACKS:
        nav_push(&PAGE_FAVORITE_TRACKS, (PageState){0});
        break;
    case LEAD_PREVIOUS_QUEUE:
        if (media_previous_queue(&source, &position)) {
            browse_open(source, position);
        }
        break;
    case LEAD_MOST_PLAYED:
        nav_push(&PAGE_MOST_PLAYED, (PageState){0});
        break;
    }
}

static BrowseItem album_at(const PageState *state, int index)
{
    return (BrowseItem){BROWSE_ITEM_ALBUM, LIBRARY_ALBUMS,
                        favorites.albums[index - lead_rows(state)]};
}

static int favorites_count(const void *context)
{
    return favorites.count + lead_rows(context);
}

static void favorites_row(const void *context, int index, Row *row)
{
    const PageState *state = context;
    if (index < lead_rows(state)) {
        lead_row(state, index, row);
        return;
    }
    browse_fill_row(browse_root_query(BROWSE_ALBUMS), album_at(state, index), row);
    row->divider = index == lead_rows(state) && index > 0;
}

static ListModel model_of(const PageState *state)
{
    return (ListModel){favorites_count, favorites_row, state};
}

static void favorites_enter(PageState *state)
{
    favorites.collected = false;
    collect(state);
    list_reset(&state->list, model_of(state));
}

static void favorites_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    collect(state);
    list_prepare(&view->list, &state->list, model_of(state), area);
    text_count(view->footer, sizeof view->footer, (uint32_t)favorites.count, tr("álbum"),
               tr("álbumes"));
    chrome_position(view->position, sizeof view->position, state->list.cursor + 1,
                    favorites.count + lead_rows(state));
}

static void favorites_input(PageState *state, InputAction action)
{
    BrowseQuery albums = browse_root_query(BROWSE_ALBUMS);
    BrowseQuery tracks;
    switch (action.kind) {
    case INPUT_TURN:
        list_turn(&state->list, model_of(state), action.direction, action.fast);
        break;
    case INPUT_OK:
        if (state->list.cursor < lead_rows(state)) {
            open_lead(state, state->list.cursor);
        } else if (favorites.count > 0 &&
                   browse_child(albums, album_at(state, state->list.cursor), &tracks)) {
            browse_open(tracks, 0);
        }
        break;
    case INPUT_BACK:
        (void)nav_back();
        break;
    default:
        break;
    }
}

static void favorites_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    bool recents = state->subject == ALBUM_SET_RECENTS;
    chrome_header(canvas, recents ? tr("Recientes") : tr("Favoritas"), true);
    if (view->list.count == 0) {
        draw_empty(canvas, tr("Aún no has escuchado nada"));
    }
    list_draw(&view->list, canvas);
    chrome_footer(canvas, view->footer, view->position);
}

const PageClass PAGE_ALBUM_SET = {favorites_enter, favorites_prepare, favorites_input,
                                  favorites_draw};
