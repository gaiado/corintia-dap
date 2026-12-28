#include <stddef.h>

#include "corintia/chrome.h"
#include "corintia/controls.h"
#include "corintia/draw.h"
#include "corintia/lang.h"
#include "corintia/media.h"
#include "corintia/notice.h"
#include "corintia/page.h"
#include "corintia/store.h"
#include "corintia/text.h"
#include "corintia/theme.h"

/* Pistas favoritas: las que se marcan desde la hoja de acciones. OK reproduce la pista y,
 * tras ella, las favoritas que le siguen; mantener OK la quita. */
static int tracks_count(const void *context)
{
    (void)context;
    return store.track_count;
}

static void tracks_row(const void *context, int index, Row *row)
{
    TrackText text;
    (void)context;
    *row = row_blank(ROW_DOUBLE);
    if (media_track(store.tracks[index], &text)) {
        text_copy(row->label, sizeof row->label, text.title);
        text_copy(row->detail, sizeof row->detail, text.artist);
        row->cover_album = text.album_index;
    }
}

static const ListModel MODEL = {tracks_count, tracks_row, NULL};

static void tracks_enter(PageState *state)
{
    list_reset(&state->list, MODEL);
}

static void tracks_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    list_prepare(&view->list, &state->list, MODEL, area);
    view->footer[0] = '\0';
    if (store.track_count > 0) {
        controls_actions_hint(view->footer, sizeof view->footer, tr(": quitar"));
    }
    chrome_position(view->position, sizeof view->position, state->list.cursor + 1,
                    store.track_count);
}

static void tracks_input(PageState *state, InputAction action)
{
    /* Dos gestos pueden llegar antes de repintar: tras quitar la ultima, el cursor aun
     * apunta a una fila que ya no existe. */
    bool any = state->list.cursor < store.track_count;
    switch (action.kind) {
    case INPUT_TURN:
        list_turn(&state->list, MODEL, action.direction, action.fast);
        break;
    case INPUT_OK:
        if (any && media_play_set(store.tracks, store.track_count, state->list.cursor)) {
            now_playing_open();
        } else if (any) {
            notice_show(tr("No se puede reproducir"));
        }
        break;
    case INPUT_ACTIONS:
        if (any && store_toggle_track(store.tracks[state->list.cursor])) {
            notice_show(tr("Pista quitada de favoritas"));
        }
        break;
    case INPUT_BACK:
        (void)nav_back();
        break;
    default:
        break;
    }
}

static void tracks_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    chrome_header(canvas, tr("Pistas favoritas"), true);
    if (view->list.count == 0) {
        char hint[sizeof view->footer];
        controls_actions_hint(hint, sizeof hint, tr(" en una pista"));
        draw_empty(canvas, hint);
    }
    list_draw(&view->list, canvas);
    chrome_footer(canvas, view->footer, view->position);
}

const PageClass PAGE_FAVORITE_TRACKS = {tracks_enter, tracks_prepare, tracks_input, tracks_draw};
