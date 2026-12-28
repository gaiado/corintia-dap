#include <stddef.h>

#include "corintia/chrome.h"
#include "corintia/draw.h"
#include "corintia/lang.h"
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

static BrowseItem item_at(int index)
{
    return (BrowseItem){BROWSE_ITEM_ALBUM, LIBRARY_ALBUMS, favorites.albums[index]};
}

static int favorites_count(const void *context)
{
    (void)context;
    return favorites.count;
}

static void favorites_row(const void *context, int index, Row *row)
{
    (void)context;
    browse_fill_row(browse_root_query(BROWSE_ALBUMS), item_at(index), row);
}

static const ListModel MODEL = {favorites_count, favorites_row, NULL};

static void favorites_enter(PageState *state)
{
    favorites.collected = false;
    collect(state);
    list_reset(&state->list, MODEL);
}

static void favorites_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    collect(state);
    list_prepare(&view->list, &state->list, MODEL, area);
    text_count(view->footer, sizeof view->footer, (uint32_t)favorites.count, tr("álbum"),
               tr("álbumes"));
    chrome_position(view->position, sizeof view->position, state->list.cursor + 1, favorites.count);
}

static void favorites_input(PageState *state, InputAction action)
{
    BrowseQuery albums = browse_root_query(BROWSE_ALBUMS);
    BrowseQuery tracks;
    switch (action.kind) {
    case INPUT_TURN:
        list_move(&state->list, MODEL, action.direction);
        break;
    case INPUT_OK:
        if (favorites.count > 0 && browse_child(albums, item_at(state->list.cursor), &tracks)) {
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
        draw_empty(canvas, recents ? tr("Aún no has escuchado nada") : tr("Mantén OK en un álbum"));
    }
    list_draw(&view->list, canvas);
    chrome_footer(canvas, view->footer, view->position);
}

const PageClass PAGE_ALBUM_SET = {favorites_enter, favorites_prepare, favorites_input,
                                  favorites_draw};
