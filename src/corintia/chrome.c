#include "corintia/chrome.h"

#include <stddef.h>

#include "core/string_builder.h"
#include "corintia/draw.h"
#include "corintia/services.h"
#include "corintia/theme.h"
#include "gfx/text.h"

enum {
    BATTERY_LEFT = SCREEN_WIDTH - MARGIN - 20,
    BATTERY_TOP = 10,
    STATUS_ICON_TOP = (HEADER_HEIGHT - ICON_SIZE) / 2,
    STATUS_ICON_STEP = ICON_SIZE + 3,
    BACK_WIDTH = 14
};

static int status_icons(Canvas *canvas)
{
    int x = BATTERY_LEFT - STATUS_ICON_STEP - 3;
    if (status.playback.has_track) {
        bool playing = status.playback.state == PLAYER_PLAYING;
        draw_icon(canvas, playing ? ICON_PLAY : ICON_PAUSE, x, STATUS_ICON_TOP,
                  playing ? COLOR_ACCENT : COLOR_DIM);
        x -= STATUS_ICON_STEP;
    }
    if (status.playback.repeat != REPEAT_OFF) {
        draw_icon(canvas, ICON_REPEAT, x, STATUS_ICON_TOP, COLOR_ACCENT);
        x -= STATUS_ICON_STEP;
    }
    if (status.playback.shuffle != SHUFFLE_OFF) {
        draw_icon(canvas, ICON_SHUFFLE, x, STATUS_ICON_TOP, COLOR_ACCENT);
        x -= STATUS_ICON_STEP;
    }
    if (status.bluetooth) {
        draw_icon(canvas, ICON_BLUETOOTH, x, STATUS_ICON_TOP, COLOR_ACCENT);
        x -= STATUS_ICON_STEP;
    }
    return x + STATUS_ICON_STEP;
}

void chrome_header(Canvas *canvas, const char *title, bool back)
{
    canvas_fill_rect(canvas, (Rect){0, 0, SCREEN_WIDTH, HEADER_HEIGHT}, COLOR_HEADER);
    draw_divider(canvas, 0, HEADER_HEIGHT - 1, SCREEN_WIDTH);
    if (status.battery_known) {
        draw_battery(canvas, BATTERY_LEFT, BATTERY_TOP, status.battery_percent, status.charging);
    }
    int right = status_icons(canvas) - ICON_GAP;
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
