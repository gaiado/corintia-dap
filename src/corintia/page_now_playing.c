#include <stddef.h>

#include "core/format.h"
#include "core/string_builder.h"
#include "corintia/chrome.h"
#include "corintia/draw.h"
#include "corintia/lang.h"
#include "corintia/media.h"
#include "corintia/notice.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/text.h"
#include "corintia/theme.h"
#include "gfx/text.h"

/* Reproduciendo: caratula grande, que suena y cuanto falta.
 * OK pausa o sigue; girar la rueda abre la lista de lo que suena; Power vuelve. */
enum {
    COVER_LEFT = (SCREEN_WIDTH - COVER_LARGE) / 2,
    COVER_TOP = HEADER_HEIGHT + 8,
    TITLE_TOP = COVER_TOP + COVER_LARGE + 8,
    FORMAT_GAP = 8, /* entre el album y el formato */
    ARTIST_TOP = TITLE_TOP + 24,
    ALBUM_TOP = ARTIST_TOP + 19,
    PROGRESS_TOP = 288,
    TIMES_TOP = 297,
    TIME_BYTES = 12,
    PAUSE_BADGE = 44
};

static struct {
    TrackText track;
    bool has_track;
    bool paused;
    bool has_cover;
    Image cover;
    uint32_t position_ms;
    uint32_t duration_ms;
    char elapsed[TIME_BYTES];
    char remaining[TIME_BYTES];
    char place[PAGE_POSITION_BYTES];
    char format[PAGE_FOOTER_BYTES];
} playing;

void now_playing_open(void)
{
    if (media_undo_offered()) {
        notice_undo();
    }
    if (nav_shows(&PAGE_NOW_PLAYING)) {
        nav_close_sheet();
        return;
    }
    nav_push(&PAGE_NOW_PLAYING, (PageState){0});
}

static const char *codec_name(HalAudioCodec codec)
{
    static const char *const NAMES[] = {"",    "FLAC", "MP3", "WAV",   "ALAC",
                                        "AAC", "OPUS", "QOA", "VORBIS"};
    return (size_t)codec < sizeof NAMES / sizeof NAMES[0] ? NAMES[codec] : "";
}

static void now_playing_prepare(PageState *state, PageView *view)
{
    (void)state;
    (void)view;
    PlayerStatus now = status.playback;
    playing.has_track = now.has_track && media_track(now.track, &playing.track);
    playing.paused = now.state != PLAYER_PLAYING;
    playing.has_cover = false;
    if (!playing.has_track) {
        return;
    }
    (void)cover_cache_load_full(&services.covers, playing.track.album_index);
    playing.has_cover = cover_cache_full(&services.covers, playing.track.album_index,
                                         &playing.cover) == COVER_LOADED;
    playing.duration_ms = now.duration_ms != 0 ? now.duration_ms : playing.track.duration_ms;
    playing.position_ms =
        now.position_ms < playing.duration_ms ? now.position_ms : playing.duration_ms;
    format_duration(playing.position_ms, playing.elapsed, sizeof playing.elapsed);
    StringBuilder remaining = string_builder_make(playing.remaining, sizeof playing.remaining);
    char left[TIME_BYTES];
    format_duration(playing.duration_ms - playing.position_ms, left, sizeof left);
    string_builder_append(&remaining, "-");
    string_builder_append(&remaining, left);
    chrome_position(playing.place, sizeof playing.place, now.place.number, now.place.total);
    StringBuilder format = string_builder_make(playing.format, sizeof playing.format);
    string_builder_append(&format, codec_name(now.format.codec));
    if (now.format.sample_rate != 0) {
        char rate[TIME_BYTES];
        format_sample_rate(now.format.sample_rate, rate, sizeof rate);
        string_builder_append(&format, " · ");
        string_builder_append(&format, rate);
    }
}

static void open_queue(void)
{
    BrowseQuery source = services.player.queue.plan.source;
    int position = media_playing_position(source);
    browse_open(source, position < 0 ? 0 : position);
}

static void now_playing_input(PageState *state, InputAction action)
{
    (void)state;
    switch (action.kind) {
    case INPUT_TURN:
        if (playing.has_track) {
            open_queue();
        }
        break;
    case INPUT_OK:
        player_toggle_pause(&services.player);
        break;
    case INPUT_ACTIONS:
        if (playing.has_track) {
            nav_open_sheet(&SHEET_PLAYING, (PageState){0});
        }
        break;
    case INPUT_BACK:
        (void)nav_back();
        break;
    default:
        break;
    }
}

static void draw_cover(Canvas *canvas)
{
    Rect area = {COVER_LEFT, COVER_TOP, COVER_LARGE, COVER_LARGE};
    if (playing.has_cover) {
        draw_image_smooth(canvas, playing.cover, area);
    } else {
        draw_cover_placeholder(canvas, area);
    }
    if (playing.paused) {
        Rect badge = {COVER_LEFT + (COVER_LARGE - PAUSE_BADGE) / 2,
                      COVER_TOP + (COVER_LARGE - PAUSE_BADGE) / 2, PAUSE_BADGE, PAUSE_BADGE};
        canvas_blend_rect(canvas, badge, COLOR_BLACK, ALPHA_SCRIM + 2);
        draw_icon(canvas, ICON_PAUSE, badge.x + (PAUSE_BADGE - ICON_SIZE) / 2,
                  badge.y + (PAUSE_BADGE - ICON_SIZE) / 2, COLOR_WHITE);
    }
}

static void now_playing_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    (void)view;
    chrome_header(canvas, tr("Reproduciendo"), true);
    if (!playing.has_track) {
        draw_empty(canvas, tr("No hay nada sonando"));
        return;
    }
    int width = SCREEN_WIDTH - 2 * MARGIN;
    draw_cover(canvas);
    draw_text_fit(canvas, FONT_TITLE, COLOR_TEXT, MARGIN, TITLE_TOP, width, playing.track.title);
    draw_text_fit(canvas, FONT_BODY, COLOR_TEXT, MARGIN, ARTIST_TOP, width, playing.track.artist);
    /* El album se queda con lo que deje libre el formato, que cambia de ancho con el codec
     * y la frecuencia. */
    draw_text_fit(canvas, FONT_SMALL, COLOR_DIM, MARGIN, ALBUM_TOP,
                  width - text_width(FONT_SMALL, playing.format) - FORMAT_GAP, playing.track.album);
    draw_text_right(canvas, FONT_SMALL, COLOR_DIM, SCREEN_WIDTH - MARGIN, ALBUM_TOP,
                    playing.format);
    draw_progress(canvas, (Rect){MARGIN, PROGRESS_TOP, width, PROGRESS_HEIGHT}, playing.position_ms,
                  playing.duration_ms, playing.paused ? COLOR_DIM : COLOR_ACCENT);
    draw_text(canvas, FONT_SMALL, COLOR_TEXT, MARGIN, TIMES_TOP, playing.elapsed);
    draw_text_centred(canvas, FONT_SMALL, COLOR_DIM, SCREEN_WIDTH / 2, TIMES_TOP, playing.place);
    draw_text_right(canvas, FONT_SMALL, COLOR_DIM, SCREEN_WIDTH - MARGIN, TIMES_TOP,
                    playing.remaining);
}

const PageClass PAGE_NOW_PLAYING = {NULL, now_playing_prepare, now_playing_input, now_playing_draw};
