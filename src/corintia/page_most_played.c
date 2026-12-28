#include <stddef.h>

#include "core/string_builder.h"
#include "corintia/chrome.h"
#include "corintia/draw.h"
#include "corintia/lang.h"
#include "corintia/media.h"
#include "corintia/notice.h"
#include "corintia/page.h"
#include "corintia/plays.h"
#include "corintia/text.h"
#include "corintia/theme.h"

/* Mas escuchadas: las pistas que mas veces han sonado, de mas a menos, con sus veces a la
 * derecha. OK reproduce la pista y, tras ella, las que le siguen en la lista. Se calcula al
 * entrar. */
static struct {
    uint16_t tracks[PLAYS_TOP_CAPACITY];
    uint16_t plays[PLAYS_TOP_CAPACITY];
    int count;
} most;

static int most_count(const void *context)
{
    (void)context;
    return most.count;
}

static void most_row(const void *context, int index, Row *row)
{
    TrackText text;
    (void)context;
    *row = row_blank(ROW_DOUBLE);
    if (media_track(most.tracks[index], &text)) {
        text_copy(row->label, sizeof row->label, text.title);
        text_copy(row->detail, sizeof row->detail, text.artist);
        row->cover_album = text.album_index;
    }
    StringBuilder value = string_builder_make(row->value, sizeof row->value);
    string_builder_append_unsigned(&value, most.plays[index]);
    string_builder_append(&value, " ×");
}

static const ListModel MODEL = {most_count, most_row, NULL};

static void most_enter(PageState *state)
{
    most.count = plays_top(most.tracks, most.plays, PLAYS_TOP_CAPACITY);
    list_reset(&state->list, MODEL);
}

static void most_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    list_prepare(&view->list, &state->list, MODEL, area);
    text_count(view->footer, sizeof view->footer, (uint32_t)most.count, tr("pista"), tr("pistas"));
    chrome_position(view->position, sizeof view->position, state->list.cursor + 1, most.count);
}

static void most_input(PageState *state, InputAction action)
{
    switch (action.kind) {
    case INPUT_TURN:
        list_turn(&state->list, MODEL, action.direction, action.fast);
        break;
    case INPUT_OK:
        if (most.count == 0) {
            break;
        }
        if (media_play_set(most.tracks, most.count, state->list.cursor)) {
            now_playing_open();
        } else {
            notice_show(tr("No se puede reproducir"));
        }
        break;
    case INPUT_BACK:
        (void)nav_back();
        break;
    default:
        break;
    }
}

static void most_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    chrome_header(canvas, tr("Más escuchadas"), true);
    if (view->list.count == 0) {
        draw_empty(canvas, tr("Aún no has escuchado nada"));
    }
    list_draw(&view->list, canvas);
    chrome_footer(canvas, view->footer, view->position);
}

const PageClass PAGE_MOST_PLAYED = {most_enter, most_prepare, most_input, most_draw};
