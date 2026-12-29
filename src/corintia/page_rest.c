#include <stddef.h>

#include "core/string_builder.h"
#include "core/wall_clock.h"
#include "corintia/chrome.h"
#include "corintia/draw.h"
#include "corintia/lang.h"
#include "corintia/media.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/text.h"
#include "corintia/theme.h"

/* Reposo: lo que se ve al encender la pantalla si la opcion esta puesta, a la manera de
 * una pantalla de bloqueo: sin barras, la hora en grande, debajo la fecha con palabras y,
 * si hay musica, una tarjeta con la caratula y lo que suena. La hora no se repite arriba:
 * alli solo quedan la bateria y los iconos de estado. OK o Atras vuelven a donde se estaba. */
enum {
    TIME_TOP = 58,
    DATE_TOP = TIME_TOP + 56,
    CARD_TOP = 176,
    CARD_PAD = 8,
    COVER = 56,
    COVER_SLOT = 0,
    CARD_HEIGHT = COVER + 2 * CARD_PAD,
    TEXT_LEFT = MARGIN + CARD_PAD + COVER + 10,
    TEXT_WIDTH = SCREEN_WIDTH - MARGIN - CARD_PAD - TEXT_LEFT,
    TITLE_TOP = CARD_TOP + CARD_PAD + 8,
    ARTIST_TOP = TITLE_TOP + 22,
    HINT_TOP = SCREEN_HEIGHT - 26,
    DATE_BYTES = 48
};

static const char *const WEEKDAYS[] = {"lunes",  "martes", "miércoles", "jueves",
                                       "viernes", "sábado", "domingo"};
static const char *const MONTHS[] = {"enero",      "febrero", "marzo",     "abril",
                                     "mayo",       "junio",   "julio",     "agosto",
                                     "septiembre", "octubre", "noviembre", "diciembre"};

static struct {
    char date[DATE_BYTES];
    TrackText track;
    bool has_track;
} rest;

/* La fecha con el orden de cada idioma: en el patron, W es el dia de la semana, D el dia
 * del mes y M el mes; lo demas se copia tal cual. El motor cuenta la semana desde el
 * domingo. */
static void date_text(const WallCivil *now)
{
    StringBuilder date = string_builder_make(rest.date, sizeof rest.date);
    for (const char *at = tr("W, D de M"); *at != '\0'; at++) {
        if (*at == 'W') {
            string_builder_append(
                &date, tr(WEEKDAYS[(wall_clock_weekday(wall_clock_seconds_of(now)) + 6u) % 7u]));
        } else if (*at == 'D') {
            string_builder_append_unsigned(&date, now->day);
        } else if (*at == 'M') {
            string_builder_append(&date, tr(MONTHS[(now->month + 11u) % 12u]));
        } else {
            string_builder_append_char(&date, *at);
        }
    }
}

static void rest_prepare(PageState *state, PageView *view)
{
    WallCivil now;
    (void)state;
    (void)view;
    rest.date[0] = '\0';
    if (clock_store_now(&services.clock, services.now_ms, &now)) {
        date_text(&now);
    }
    rest.has_track = status.playback.has_track && media_track(status.playback.track, &rest.track);
    if (rest.has_track) {
        (void)cover_cache_load_half(&services.covers, COVER_SLOT, rest.track.album_index);
    }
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
    chrome_status(canvas);
    draw_text_centred(canvas, FONT_DIGITS, COLOR_TEXT, centre, TIME_TOP, status.clock);
    draw_text_centred(canvas, FONT_BODY, COLOR_DIM, centre, DATE_TOP, rest.date);
    if (rest.has_track) {
        Image image;
        Rect cover = {MARGIN + CARD_PAD, CARD_TOP + CARD_PAD, COVER, COVER};
        canvas_fill_rect(canvas, (Rect){MARGIN, CARD_TOP, SCREEN_WIDTH - 2 * MARGIN, CARD_HEIGHT},
                         COLOR_PANEL);
        if (cover_cache_half(&services.covers, COVER_SLOT, rest.track.album_index, &image) ==
            COVER_LOADED) {
            draw_image(canvas, image, cover);
        } else {
            draw_cover_placeholder(canvas, cover);
        }
        draw_text_fit(canvas, FONT_STRONG, COLOR_TEXT, TEXT_LEFT, TITLE_TOP, TEXT_WIDTH,
                      rest.track.title);
        draw_text_fit(canvas, FONT_SMALL, COLOR_DIM, TEXT_LEFT, ARTIST_TOP, TEXT_WIDTH,
                      rest.track.artist);
    }
    draw_text_centred(canvas, FONT_SMALL, COLOR_DIM, centre, HINT_TOP, tr("OK para seguir"));
}

const PageClass PAGE_REST = {NULL, rest_prepare, rest_input, rest_draw};
