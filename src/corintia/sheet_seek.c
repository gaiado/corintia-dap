#include <stddef.h>

#include "core/format.h"
#include "corintia/draw.h"
#include "corintia/lang.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/theme.h"

/* Ir a una posicion: la rueda mueve el punto (5 s por paso, 30 s girando rapido), OK salta
 * alli y Power lo deja como estaba. `subject` guarda la posicion elegida, en segundos. */
enum {
    STEP_SECONDS = 5,
    FAST_STEP_SECONDS = 30,
    MS_PER_SECOND = 1000,
    PANEL_HEIGHT = 96,
    PANEL_TOP = SCREEN_HEIGHT - PANEL_HEIGHT,
    BAR_TOP = PANEL_TOP + 50,
    HANDLE_WIDTH = 4,
    HANDLE_HEIGHT = 14,
    TIME_BYTES = 12
};

static struct {
    uint32_t duration_ms;
    char chosen[TIME_BYTES];
    char total[TIME_BYTES];
} seek;

static void seek_enter(PageState *state)
{
    state->subject = (int)(status.playback.position_ms / MS_PER_SECOND);
}

static void seek_prepare(PageState *state, PageView *view)
{
    (void)view;
    seek.duration_ms = status.playback.duration_ms;
    format_duration((uint32_t)state->subject * MS_PER_SECOND, seek.chosen, sizeof seek.chosen);
    format_duration(seek.duration_ms, seek.total, sizeof seek.total);
}

static void seek_input(PageState *state, InputAction action)
{
    int last = (int)(status.playback.duration_ms / MS_PER_SECOND);
    switch (action.kind) {
    case INPUT_TURN:
        state->subject += action.direction * (action.fast ? FAST_STEP_SECONDS : STEP_SECONDS);
        state->subject = state->subject < 0 ? 0 : state->subject > last ? last : state->subject;
        break;
    case INPUT_OK:
        player_seek(&services.player, (uint32_t)state->subject * MS_PER_SECOND);
        nav_close_sheet();
        break;
    case INPUT_BACK:
        nav_close_sheet();
        break;
    default:
        break;
    }
}

static void seek_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)view;
    int width = SCREEN_WIDTH - 2 * MARGIN;
    uint32_t chosen_ms = (uint32_t)state->subject * MS_PER_SECOND;
    draw_scrim(canvas, (Rect){0, 0, SCREEN_WIDTH, PANEL_TOP});
    canvas_fill_rect(canvas, (Rect){0, PANEL_TOP, SCREEN_WIDTH, PANEL_HEIGHT}, COLOR_PANEL);
    canvas_fill_rect(canvas, (Rect){0, PANEL_TOP, SCREEN_WIDTH, 1}, COLOR_ACCENT);
    draw_text(canvas, FONT_STRONG, COLOR_TEXT, TEXT_INSET,
              draw_centred_top(FONT_STRONG, PANEL_TOP, HEADER_HEIGHT), tr("Ir a una posición"));
    draw_progress(canvas, (Rect){MARGIN, BAR_TOP, width, PROGRESS_HEIGHT}, chosen_ms,
                  seek.duration_ms, COLOR_ACCENT);
    int handle =
        seek.duration_ms == 0
            ? 0
            : (int)((uint64_t)chosen_ms * (uint32_t)(width - HANDLE_WIDTH) / seek.duration_ms);
    canvas_fill_rect(canvas,
                     (Rect){MARGIN + handle, BAR_TOP + PROGRESS_HEIGHT / 2 - HANDLE_HEIGHT / 2,
                            HANDLE_WIDTH, HANDLE_HEIGHT},
                     COLOR_TEXT);
    draw_text(canvas, FONT_STRONG, COLOR_TEXT, MARGIN, BAR_TOP + 16, seek.chosen);
    draw_text_right(canvas, FONT_SMALL, COLOR_DIM, SCREEN_WIDTH - MARGIN, BAR_TOP + 17, seek.total);
}

const PageClass SHEET_SEEK = {seek_enter, seek_prepare, seek_input, seek_draw};
