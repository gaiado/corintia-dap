#include "corintia/chrome.h"

#include <stddef.h>

#include "core/string_builder.h"
#include "corintia/draw.h"
#include "corintia/services.h"
#include "corintia/store.h"
#include "corintia/theme.h"
#include "gfx/text.h"

enum {
    BATTERY_LEFT = SCREEN_WIDTH - MARGIN - 20,
    BATTERY_TOP = 10,
    STATUS_ICON_TOP = (HEADER_HEIGHT - ICON_SIZE) / 2,
    STATUS_GAP = 4, /* entre una cosa y la siguiente a la derecha de la barra */
    PERCENT_BYTES = 6,
    BACK_WIDTH = 14
};

/* Dibuja lo que va a la derecha de la barra, de derecha a izquierda: bateria, su
 * porcentaje, los iconos de estado y la hora. Que se ve lo decide Configurar > Barra
 * superior. Devuelve donde acaba el sitio para el titulo. */
static int status_area(Canvas *canvas, bool with_clock)
{
    int text_top = draw_centred_top(FONT_SMALL, 0, HEADER_HEIGHT);
    int x = BATTERY_LEFT - STATUS_GAP;
    if (status.battery_known) {
        draw_battery(canvas, BATTERY_LEFT, BATTERY_TOP, status.battery_percent, status.charging);
        if (store.options[STORE_BAR_PERCENT]) {
            char percent[PERCENT_BYTES];
            StringBuilder builder = string_builder_make(percent, sizeof percent);
            string_builder_append_unsigned(&builder, status.battery_percent);
            string_builder_append_char(&builder, '%');
            draw_text_right(canvas, FONT_SMALL, COLOR_DIM, x, text_top, percent);
            x -= text_width(FONT_SMALL, percent) + STATUS_GAP;
        }
    }
    bool playback = store.options[STORE_BAR_PLAYBACK];
    const struct {
        bool shown;
        IconId icon;
        Color color;
    } icons[] = {
        {playback && status.playback.has_track,
         status.playback.state == PLAYER_PLAYING ? ICON_PLAY : ICON_PAUSE,
         status.playback.state == PLAYER_PLAYING ? COLOR_ACCENT : COLOR_DIM},
        {playback && status.playback.repeat != REPEAT_OFF, ICON_REPEAT, COLOR_ACCENT},
        {playback && status.playback.shuffle != SHUFFLE_OFF, ICON_SHUFFLE, COLOR_ACCENT},
        {status.bluetooth, ICON_BLUETOOTH, COLOR_ACCENT},
    };
    for (size_t index = 0; index < sizeof icons / sizeof icons[0]; index++) {
        if (icons[index].shown) {
            bool one = icons[index].icon == ICON_REPEAT && status.playback.repeat == REPEAT_ONE;
            x -= ICON_SIZE + (one ? REPEAT_ONE_EXTRA : 0);
            if (icons[index].icon == ICON_REPEAT) {
                draw_repeat_icon(canvas, x, STATUS_ICON_TOP, icons[index].color, one);
            } else {
                draw_icon(canvas, icons[index].icon, x, STATUS_ICON_TOP, icons[index].color);
            }
            x -= STATUS_GAP;
        }
    }
    if (with_clock && store.options[STORE_BAR_CLOCK]) {
        /* Sin hora puesta se dice con rayas: si no, activar la opcion pareceria no hacer nada. */
        const char *clock = status.clock[0] != '\0' ? status.clock : "--:--";
        draw_text_right(canvas, FONT_SMALL, COLOR_DIM, x, text_top, clock);
        x -= text_width(FONT_SMALL, clock) + STATUS_GAP;
    }
    return x;
}

void chrome_status(Canvas *canvas)
{
    (void)status_area(canvas, false);
}

void chrome_header(Canvas *canvas, const char *title, bool back)
{
    canvas_fill_rect(canvas, (Rect){0, 0, SCREEN_WIDTH, HEADER_HEIGHT}, COLOR_HEADER);
    draw_divider(canvas, 0, HEADER_HEIGHT - 1, SCREEN_WIDTH);
    /* Sin titulo (Inicio) la hora ya ocupa su sitio: no se repite a la derecha. */
    int right = status_area(canvas, title != NULL) - ICON_GAP;
    int left = MARGIN;
    if (back) {
        draw_icon(canvas, ICON_BACK, MARGIN - 4, STATUS_ICON_TOP, COLOR_TEXT);
        left += BACK_WIDTH;
    }
    draw_text_fit(canvas, FONT_STRONG, COLOR_TEXT, left,
                  draw_centred_top(FONT_STRONG, 0, HEADER_HEIGHT), right - left,
                  title != NULL ? title : status.clock);
}

void chrome_footer(Canvas *canvas, const char *left, const char *right)
{
    canvas_fill_rect(canvas, (Rect){0, FOOTER_TOP, SCREEN_WIDTH, FOOTER_HEIGHT}, COLOR_PANEL);
    draw_divider(canvas, 0, FOOTER_TOP, SCREEN_WIDTH);
    int top = draw_centred_top(FONT_SMALL, FOOTER_TOP, FOOTER_HEIGHT);
    int room = SCREEN_WIDTH - 2 * MARGIN;
    if (right != NULL && right[0] != '\0') {
        draw_text_right(canvas, FONT_SMALL, COLOR_DIM, SCREEN_WIDTH - MARGIN, top, right);
        room -= text_width(FONT_SMALL, right) + ICON_GAP;
    }
    if (left != NULL) {
        draw_text_fit(canvas, FONT_SMALL, COLOR_DIM, MARGIN, top, room, left);
    }
}

void chrome_position(char *text, size_t capacity, int position, int total)
{
    StringBuilder builder = string_builder_make(text, capacity);
    if (total > 0) {
        string_builder_append_unsigned(&builder, (uint32_t)position);
        string_builder_append(&builder, " / ");
        string_builder_append_unsigned(&builder, (uint32_t)total);
    }
}
