#include <stddef.h>

#include "core/format.h"
#include "core/string_builder.h"
#include "corintia/chrome.h"
#include "corintia/controls.h"
#include "corintia/draw.h"
#include "corintia/lang.h"
#include "corintia/media.h"
#include "corintia/notice.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/text.h"
#include "corintia/theme.h"
#include "gfx/text.h"

/* Reproduciendo: caratula grande, que suena, cuanto falta y, abajo, una barra con lo que
 * mas se hace desde aqui. La rueda mueve el resaltado por la barra y OK hace lo resaltado;
 * en reposo es pausar, asi que OK pausa a ciegas como siempre. Las posiciones no cambian
 * nunca: se aprenden de memoria (un paso a la derecha, la pista siguiente). El nombre de lo
 * resaltado y como esta se leen en un renglon propio, que en reposo dice el formato.
 * Lo que hace la rueda se elige en Configurar > Controles. */
enum {
    COVER_SIDE = COVER_FULL_SIZE, /* se pinta al tamano con que el motor la guarda */
    COVER_LEFT = (SCREEN_WIDTH - COVER_SIDE) / 2,
    COVER_TOP = HEADER_HEIGHT + 4,
    TITLE_TOP = COVER_TOP + COVER_SIDE + 6,
    ARTIST_TOP = TITLE_TOP + 23,
    ALBUM_TOP = ARTIST_TOP + 18,
    CHIPS_TOP = ALBUM_TOP + 18,
    CHIP_HEIGHT = 17,
    CHIP_PAD = 5,
    CHIP_GAP = 4,
    TIMES_TOP = CHIPS_TOP + CHIP_HEIGHT + 5,
    TIMES_HEIGHT = 14,
    TIMES_GAP = 7,
    BAR_HEIGHT = 36,
    BAR_TOP = SCREEN_HEIGHT - BAR_HEIGHT,
    BAR_MARK_WIDTH = 10,
    BAR_MARK_HEIGHT = 2,
    FOCUS_REST_MS = 4000, /* sin tocar la rueda, el resaltado vuelve a pausar */
    SEEK_STEP_MS = 5000,
    SEEK_FAST_STEP_MS = 15000,
    LABEL_BYTES = 48,
    TIME_BYTES = 12,
    PAUSE_BADGE = 44
};

typedef enum BarAction {
    BAR_QUEUE,
    BAR_SHUFFLE,
    BAR_PREVIOUS,
    BAR_PAUSE, /* el reposo, en el centro: saltar de pista queda a un paso */
    BAR_NEXT,
    BAR_REPEAT,
    BAR_MORE,
    BAR_COUNT
} BarAction;

static BarAction focus;
static uint32_t focus_ms;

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
    /* Si ya esta mas abajo en el camino (Reproduciendo, cola, otra pista), se vuelve a
     * ella en vez de abrir otra encima: atras no debe pasar dos veces por lo mismo. */
    if (nav_back_to(&PAGE_NOW_PLAYING)) {
        focus = BAR_PAUSE;
        return;
    }
    focus = BAR_PAUSE;
    nav_push(&PAGE_NOW_PLAYING, (PageState){0});
}

uint32_t now_playing_focus(void)
{
    if (focus != BAR_PAUSE && services.now_ms - focus_ms >= FOCUS_REST_MS) {
        focus = BAR_PAUSE;
    }
    return (uint32_t)focus;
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

static void activate(BarAction action)
{
    focus_ms = services.now_ms;
    switch (action) {
    case BAR_QUEUE:
        open_queue();
        break;
    case BAR_SHUFFLE:
        player_set_shuffle(&services.player,
                           status.playback.shuffle == SHUFFLE_OFF ? SHUFFLE_SONGS : SHUFFLE_OFF,
                           services.now_ms);
        break;
    case BAR_REPEAT:
        player_set_repeat(&services.player,
                          (RepeatMode)((status.playback.repeat + 1) % REPEAT_MODE_COUNT));
        break;
    case BAR_PREVIOUS:
        player_skip(&services.player, -1);
        break;
    case BAR_NEXT:
        player_skip(&services.player, 1);
        break;
    case BAR_MORE:
        nav_open_sheet(&SHEET_PLAYING, (PageState){0});
        break;
    default:
        player_toggle_pause(&services.player);
        break;
    }
}

static void turn(InputAction action)
{
    switch (controls_playing_wheel()) {
    case CONTROL_WHEEL_SEEK:
        player_jump(&services.player,
                    action.direction * (action.fast ? SEEK_FAST_STEP_MS : SEEK_STEP_MS));
        break;
    case CONTROL_WHEEL_SKIP:
        player_skip(&services.player, action.direction);
        break;
    case CONTROL_WHEEL_QUEUE:
        open_queue();
        break;
    default: {
        int next = (int)now_playing_focus() + action.direction;
        focus = (BarAction)(next < 0 ? 0 : next >= BAR_COUNT ? BAR_COUNT - 1 : next);
        focus_ms = services.now_ms;
        break;
    }
    }
}

static void now_playing_input(PageState *state, InputAction action)
{
    (void)state;
    bool bar = controls_playing_wheel() == CONTROL_WHEEL_ACTIONS;
    switch (action.kind) {
    case INPUT_TURN:
        if (playing.has_track) {
            turn(action);
        }
        break;
    case INPUT_OK:
        activate(bar && playing.has_track ? (BarAction)now_playing_focus() : BAR_PAUSE);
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

/* El nombre de lo resaltado y, si lo tiene, como esta ahora. */
static void focus_label(char *text, size_t capacity)
{
    const char *name = "";
    const char *value = "";
    RepeatMode repeat = status.playback.repeat;
    switch (focus) {
    case BAR_QUEUE:
        name = tr("Cola");
        value = playing.place;
        break;
    case BAR_SHUFFLE:
        name = tr("Aleatorio");
        value = status.playback.shuffle != SHUFFLE_OFF ? tr("activado") : tr("desactivado");
        break;
    case BAR_REPEAT:
        name = tr("Repetir");
        value = repeat == REPEAT_ALL   ? tr("Todo")
                : repeat == REPEAT_ONE ? tr("Una pista")
                                       : tr("No");
        break;
    case BAR_PREVIOUS:
        name = tr("Anterior");
        break;
    case BAR_NEXT:
        name = tr("Siguiente");
        break;
    default:
        name = tr("Más acciones");
        break;
    }
    StringBuilder builder = string_builder_make(text, capacity);
    string_builder_append(&builder, name);
    if (value[0] != '\0') {
        string_builder_append(&builder, " · ");
        string_builder_append(&builder, value);
    }
}

static void draw_bar(Canvas *canvas)
{
    const struct {
        IconId icon;
        bool active; /* un conmutador encendido: se marca con color y con una raya */
    } buttons[BAR_COUNT] = {
        [BAR_QUEUE] = {ICON_LINES, false},
        [BAR_SHUFFLE] = {ICON_SHUFFLE, status.playback.shuffle != SHUFFLE_OFF},
        [BAR_PREVIOUS] = {ICON_TRACK_START, false},
        [BAR_PAUSE] = {playing.paused ? ICON_PLAY : ICON_PAUSE, false},
        [BAR_NEXT] = {ICON_TRACK_END, false},
        [BAR_REPEAT] = {ICON_REPEAT, status.playback.repeat != REPEAT_OFF},
        [BAR_MORE] = {ICON_MORE, false},
    };
    /* Siete botones no reparten 240 px exactos: lo que sobra se deja a los lados. */
    int cell = SCREEN_WIDTH / BAR_COUNT;
    int origin = (SCREEN_WIDTH - cell * BAR_COUNT) / 2;
    canvas_fill_rect(canvas, (Rect){0, BAR_TOP, SCREEN_WIDTH, BAR_HEIGHT}, COLOR_HEADER);
    draw_divider(canvas, 0, BAR_TOP, SCREEN_WIDTH);
    for (int index = 0; index < BAR_COUNT; index++) {
        int left = origin + index * cell;
        bool focused = index == (int)focus;
        if (focused) {
            draw_selection(canvas, (Rect){left + 2, BAR_TOP + 4, cell - 4, BAR_HEIGHT - 7});
        }
        Color tint = buttons[index].active ? COLOR_ACCENT : focused ? COLOR_TEXT : COLOR_DIM;
        draw_icon(canvas, buttons[index].icon, left + (cell - ICON_SIZE) / 2,
                  BAR_TOP + (BAR_HEIGHT - ICON_SIZE) / 2, tint);
        if (buttons[index].active) {
            canvas_fill_rect(canvas,
                             (Rect){left + (cell - BAR_MARK_WIDTH) / 2, BAR_TOP + BAR_HEIGHT - 8,
                                    BAR_MARK_WIDTH, BAR_MARK_HEIGHT},
                             COLOR_ACCENT);
        }
    }
}

/* Sin barra, el pie dice que hace la rueda, que aqui no es lo de siempre. */
static const char *wheel_hint(void)
{
    switch (controls_playing_wheel()) {
    case CONTROL_WHEEL_SEEK:
        return tr("Rueda: avanzar");
    case CONTROL_WHEEL_SKIP:
        return tr("Rueda: otra pista");
    default:
        return tr("Rueda: abrir la cola");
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
    bool bar = controls_playing_wheel() == CONTROL_WHEEL_ACTIONS;
    int width = SCREEN_WIDTH - 2 * MARGIN;
    draw_cover(canvas);
    draw_text_fit(canvas, FONT_TITLE, COLOR_TEXT, MARGIN, TITLE_TOP, width, playing.track.title);
    draw_text_fit(canvas, FONT_BODY, COLOR_TEXT, MARGIN, ARTIST_TOP, width, playing.track.artist);
    draw_text_fit(canvas, FONT_SMALL, COLOR_DIM, MARGIN, ALBUM_TOP, width, playing.track.album);
    if (bar && focus != BAR_PAUSE) {
        char label[LABEL_BYTES];
        focus_label(label, sizeof label);
        draw_text_centred(canvas, FONT_BODY, COLOR_TEXT, SCREEN_WIDTH / 2,
                          draw_centred_top(FONT_BODY, CHIPS_TOP, CHIP_HEIGHT), label);
    } else {
        int chip = MARGIN + draw_chip(canvas, MARGIN, playing.codec, false);
        (void)draw_chip(canvas, chip, playing.rate, false);
        (void)draw_chip(canvas, SCREEN_WIDTH - MARGIN, playing.place, true);
    }
    /* Los tiempos a los lados de la barra de avance, en un solo renglon. */
    int times = draw_centred_top(FONT_SMALL, TIMES_TOP, TIMES_HEIGHT);
    int left = MARGIN + text_width(FONT_SMALL, playing.elapsed) + TIMES_GAP;
    int right = SCREEN_WIDTH - MARGIN - text_width(FONT_SMALL, playing.remaining) - TIMES_GAP;
    draw_text(canvas, FONT_SMALL, COLOR_TEXT, MARGIN, times, playing.elapsed);
    draw_text_right(canvas, FONT_SMALL, COLOR_DIM, SCREEN_WIDTH - MARGIN, times, playing.remaining);
    draw_progress_knob(canvas,
                       (Rect){left, TIMES_TOP + (TIMES_HEIGHT - PROGRESS_HEIGHT) / 2, right - left,
                              PROGRESS_HEIGHT},
                       playing.position_ms, playing.duration_ms,
                       playing.paused ? COLOR_DIM : COLOR_ACCENT);
    if (bar) {
        draw_bar(canvas);
    } else {
        chrome_footer(canvas, wheel_hint(), NULL);
    }
}

const PageClass PAGE_NOW_PLAYING = {NULL, now_playing_prepare, now_playing_input, now_playing_draw};
