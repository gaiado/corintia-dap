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
    /* La caratula se pinta al tamano con que el motor la guarda, sin ampliarla: asi se ve
     * nitida. Deja sitio al renglon de etiquetas bajo el album. */
    COVER_SIDE = COVER_FULL_SIZE,
    COVER_LEFT = (SCREEN_WIDTH - COVER_SIDE) / 2,
    COVER_TOP = HEADER_HEIGHT + 8,
    TITLE_TOP = COVER_TOP + COVER_SIDE + 8,
    ARTIST_TOP = TITLE_TOP + 24,
    ALBUM_TOP = ARTIST_TOP + 19,
    CHIPS_TOP = ALBUM_TOP + 20,
    CHIP_HEIGHT = 17,
    CHIP_PAD = 5,
    CHIP_GAP = 4,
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
    char codec[TIME_BYTES];
    char rate[TIME_BYTES];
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
    text_copy(playing.codec, sizeof playing.codec, codec_name(now.format.codec));
    playing.rate[0] = '\0';
    if (now.format.sample_rate != 0) {
        format_sample_rate(now.format.sample_rate, playing.rate, sizeof playing.rate);
    }
}

/* Etiqueta pequena con borde, como las de Breeze. `right` la apoya en su borde derecho.
 * Devuelve cuanto ocupa a lo ancho, cero si no hay texto. */
static int draw_chip(Canvas *canvas, int x, const char *text, bool right)
{
    if (text[0] == '\0') {
        return 0;
    }
    int width = text_width(FONT_SMALL, text) + 2 * CHIP_PAD;
    Rect chip = {right ? x - width : x, CHIPS_TOP, width, CHIP_HEIGHT};
    canvas_fill_rect(canvas, chip, COLOR_LINE);
    canvas_fill_rect(canvas, (Rect){chip.x + 1, chip.y + 1, chip.width - 2, chip.height - 2},
                     COLOR_PANEL);
    draw_text(canvas, FONT_SMALL, COLOR_DIM, chip.x + CHIP_PAD,
              draw_centred_top(FONT_SMALL, CHIPS_TOP, CHIP_HEIGHT), text);
    return width + CHIP_GAP;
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
    Rect area = {COVER_LEFT, COVER_TOP, COVER_SIDE, COVER_SIDE};
    if (playing.has_cover) {
        draw_image(canvas, playing.cover, area);
    } else {
        draw_cover_placeholder(canvas, area);
    }
    if (playing.paused) {
        Rect badge = {COVER_LEFT + (COVER_SIDE - PAUSE_BADGE) / 2,
                      COVER_TOP + (COVER_SIDE - PAUSE_BADGE) / 2, PAUSE_BADGE, PAUSE_BADGE};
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
    draw_text_fit(canvas, FONT_SMALL, COLOR_DIM, MARGIN, ALBUM_TOP, width, playing.track.album);
    int chip = MARGIN + draw_chip(canvas, MARGIN, playing.codec, false);
    (void)draw_chip(canvas, chip, playing.rate, false);
    (void)draw_chip(canvas, SCREEN_WIDTH - MARGIN, playing.place, true);
    draw_progress_knob(canvas, (Rect){MARGIN, PROGRESS_TOP, width, PROGRESS_HEIGHT},
                       playing.position_ms, playing.duration_ms,
                       playing.paused ? COLOR_DIM : COLOR_ACCENT);
    draw_text(canvas, FONT_SMALL, COLOR_TEXT, MARGIN, TIMES_TOP, playing.elapsed);
    draw_text_right(canvas, FONT_SMALL, COLOR_DIM, SCREEN_WIDTH - MARGIN, TIMES_TOP,
                    playing.remaining);
}

const PageClass PAGE_NOW_PLAYING = {NULL, now_playing_prepare, now_playing_input, now_playing_draw};
