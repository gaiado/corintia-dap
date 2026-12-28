#include "corintia/notice.h"
#include "corintia/controls.h"
#include "corintia/lang.h"

#include <stddef.h>

#include "core/string_builder.h"
#include "corintia/draw.h"
#include "corintia/services.h"
#include "corintia/theme.h"
#include "settings/settings.h"

enum {
    HINT_BYTES = 32
};

enum {
    NOTICE_BYTES = 64,
    NOTICE_MS = 2000,
    VOLUME_MS = 1500,
    UNDO_MS = 6000,
    VOLUME_VALUE_WIDTH = 24
};

typedef enum NoticeKind {
    NOTICE_NONE,
    NOTICE_TEXT,
    NOTICE_VOLUME,
    NOTICE_UNDO
} NoticeKind;

static struct {
    NoticeKind kind;
    uint32_t until_ms;
    char text[NOTICE_BYTES];
} notice;

void notice_show(const char *text)
{
    StringBuilder builder = string_builder_make(notice.text, sizeof notice.text);
    string_builder_append(&builder, text);
    notice.kind = NOTICE_TEXT;
    notice.until_ms = services.now_ms + NOTICE_MS;
}

void notice_clear(void)
{
    notice.until_ms = services.now_ms;
}

void notice_volume(void)
{
    notice.kind = NOTICE_VOLUME;
    notice.until_ms = services.now_ms + VOLUME_MS;
}

void notice_undo(void)
{
    notice.kind = NOTICE_UNDO;
    notice.until_ms = services.now_ms + UNDO_MS;
}

bool notice_offers_undo(void)
{
    return notice_active() && notice.kind == NOTICE_UNDO;
}

bool notice_active(void)
{
    if (notice.kind != NOTICE_NONE && (int32_t)(notice.until_ms - services.now_ms) <= 0) {
        notice.kind = NOTICE_NONE;
    }
    return notice.kind != NOTICE_NONE;
}

static void draw_volume(Canvas *canvas)
{
    char value[4];
    StringBuilder builder = string_builder_make(value, sizeof value);
    string_builder_append_unsigned(&builder, status.playback.volume);
    int icon_top = FOOTER_TOP + (FOOTER_HEIGHT - ICON_SIZE) / 2;
    draw_icon(canvas, ICON_VOLUME, MARGIN, icon_top, COLOR_TEXT);
    int left = MARGIN + ICON_SIZE + ICON_GAP;
    int right = SCREEN_WIDTH - MARGIN - VOLUME_VALUE_WIDTH - ICON_GAP;
    draw_progress(canvas,
                  (Rect){left, FOOTER_TOP + (FOOTER_HEIGHT - PROGRESS_HEIGHT) / 2, right - left,
                         PROGRESS_HEIGHT},
                  status.playback.volume, SETTINGS_VOLUME_MAX, COLOR_ACCENT);
    draw_text_right(canvas, FONT_STRONG, COLOR_TEXT, SCREEN_WIDTH - MARGIN,
                    draw_centred_top(FONT_STRONG, FOOTER_TOP, FOOTER_HEIGHT), value);
}

void notice_draw(Canvas *canvas)
{
    if (notice.kind == NOTICE_NONE) {
        return;
    }
    canvas_fill_rect(canvas, (Rect){0, FOOTER_TOP, SCREEN_WIDTH, FOOTER_HEIGHT}, COLOR_HEADER);
    canvas_fill_rect(canvas, (Rect){0, FOOTER_TOP, SCREEN_WIDTH, 1}, COLOR_ACCENT);
    if (notice.kind == NOTICE_VOLUME) {
        draw_volume(canvas);
        return;
    }
    if (notice.kind == NOTICE_UNDO) {
        int top = draw_centred_top(FONT_SMALL, FOOTER_TOP, FOOTER_HEIGHT);
        draw_text(canvas, FONT_SMALL, COLOR_TEXT, MARGIN, top, tr("Cola nueva"));
        char hint[HINT_BYTES];
        controls_actions_hint(hint, sizeof hint, tr(": deshacer"));
        draw_text_right(canvas, FONT_SMALL, COLOR_ACCENT, SCREEN_WIDTH - MARGIN, top, hint);
        return;
    }
    draw_text_fit(canvas, FONT_BODY, COLOR_TEXT, MARGIN,
                  draw_centred_top(FONT_BODY, FOOTER_TOP, FOOTER_HEIGHT), SCREEN_WIDTH - 2 * MARGIN,
                  notice.text);
}
