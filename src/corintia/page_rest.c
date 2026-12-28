#include <stddef.h>

#include "core/string_builder.h"
#include "corintia/chrome.h"
#include "corintia/draw.h"
#include "corintia/lang.h"
#include "corintia/media.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/text.h"
#include "corintia/theme.h"

/* Reposo: lo que se ve al encender la pantalla si la opcion esta puesta. La hora en
 * grande, la fecha y lo que suena; OK o Power vuelven a donde se estaba. */
enum {
    TIME_TOP = CONTENT_TOP + 44,
    DATE_TOP = TIME_TOP + 56,
    TRACK_TOP = DATE_TOP + 52,
    ARTIST_TOP = TRACK_TOP + 22,
    DATE_BYTES = 16,
    TWO_DIGITS = 10
};

static struct {
    char date[DATE_BYTES];
    TrackText track;
    bool has_track;
} rest;

static void two_digits(StringBuilder *builder, uint32_t value)
{
    if (value < TWO_DIGITS) {
        string_builder_append_char(builder, '0');
    }
    string_builder_append_unsigned(builder, value);
}

static void rest_prepare(PageState *state, PageView *view)
{
    WallCivil now;
    (void)state;
    (void)view;
    rest.date[0] = '\0';
    if (clock_store_now(&services.clock, services.now_ms, &now)) {
        StringBuilder date = string_builder_make(rest.date, sizeof rest.date);
        two_digits(&date, now.day);
        string_builder_append_char(&date, '/');
        two_digits(&date, now.month);
        string_builder_append_char(&date, '/');
        string_builder_append_unsigned(&date, now.year);
    }
    rest.has_track = status.playback.has_track && media_track(status.playback.track, &rest.track);
}

static void rest_input(PageState *state, InputAction action)
{
    (void)state;
    if (action.kind == INPUT_OK || action.kind == INPUT_BACK) {
        (void)nav_back();
    }
}

static void rest_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    (void)view;
    int centre = SCREEN_WIDTH / 2;
    chrome_header(canvas, NULL, false);
    draw_text_centred(canvas, FONT_DIGITS, COLOR_TEXT, centre, TIME_TOP, status.clock);
    draw_text_centred(canvas, FONT_BODY, COLOR_DIM, centre, DATE_TOP, rest.date);
    if (rest.has_track) {
        draw_text_fit(canvas, FONT_STRONG, COLOR_TEXT, MARGIN, TRACK_TOP, SCREEN_WIDTH - 2 * MARGIN,
                      rest.track.title);
        draw_text_fit(canvas, FONT_SMALL, COLOR_DIM, MARGIN, ARTIST_TOP, SCREEN_WIDTH - 2 * MARGIN,
                      rest.track.artist);
    }
    chrome_footer(canvas, tr("OK para seguir"), NULL);
}

const PageClass PAGE_REST = {NULL, rest_prepare, rest_input, rest_draw};
