#include "corintia/draw.h"

#include <stddef.h>

#include "core/utf8.h"
#include "corintia/theme.h"
#include "gfx/text.h"

enum {
    FIT_CAPACITY = 96,
    BATTERY_WIDTH = 18,
    BATTERY_HEIGHT = 10,
    LOW_BATTERY_PERCENT = 15
};

static const char ELLIPSIS[] = "\xE2\x80\xA6";

void draw_text(Canvas *canvas, const Font *font, Color color, int x, int top, const char *text)
{
    text_draw(canvas, (TextStyle){font, color}, (Point){x, top + font->ascent}, text);
}

void draw_text_right(Canvas *canvas, const Font *font, Color color, int right, int top,
                     const char *text)
{
    draw_text(canvas, font, color, right - text_width(font, text), top, text);
}

void draw_text_centred(Canvas *canvas, const Font *font, Color color, int centre, int top,
                       const char *text)
{
    draw_text(canvas, font, color, centre - text_width(font, text) / 2, top, text);
}

void draw_text_fit(Canvas *canvas, const Font *font, Color color, int x, int top, int width,
                   const char *text)
{
    if (text_width(font, text) <= width) {
        draw_text(canvas, font, color, x, top, text);
        return;
    }
    int room = width - text_width(font, ELLIPSIS);
    int used = 0;
    const char *cursor = text;
    const char *end = text;
    while (*cursor != '\0') {
        const char *start = cursor;
        const Glyph *glyph = font_find_glyph(font, utf8_next(&cursor));
        int advance = glyph != NULL ? glyph->advance : 0;
        if (used + advance > room) {
            break;
        }
        used += advance;
        end = cursor;
        (void)start;
    }
    while (end > text && end[-1] == ' ') {
        end--;
    }
    Point pen = {x, top + font->ascent};
    pen.x = text_draw_span(canvas, (TextStyle){font, color}, pen,
                           (TextSpan){text, (size_t)(end - text)});
    text_draw(canvas, (TextStyle){font, color}, pen, ELLIPSIS);
}

int draw_centred_top(const Font *font, int top, int height)
{
    return top + (height - font_line_height(font)) / 2;
}

void draw_icon(Canvas *canvas, IconId icon, int x, int y, Color color)
{
    uint32_t codepoint = ICON_FIRST_CODEPOINT + (uint32_t)icon;
    char utf8[4] = {(char)(0xE0 | (codepoint >> 12)), (char)(0x80 | ((codepoint >> 6) & 0x3F)),
                    (char)(0x80 | (codepoint & 0x3F)), '\0'};
    draw_text(canvas, &FONT_CORINTIA_ICONS_16, color, x, y, utf8);
}

void draw_repeat_icon(Canvas *canvas, int x, int y, Color color, bool one)
{
    enum {
        ONE_LEFT = ICON_SIZE - 1,
        ONE_RISE = 4
    };
    draw_icon(canvas, ICON_REPEAT, x, y, color);
    if (one) {
        draw_text(canvas, FONT_SMALL, color, x + ONE_LEFT, y - ONE_RISE, "1");
    }
}

/* Cuanto se mete cada fila de una esquina redondeada, de fuera hacia dentro. */
static int corner_inset(int row, int height)
{
    static const int INSETS[SELECTION_RADIUS] = {3, 2, 1, 1};
    int from_edge = row < height - 1 - row ? row : height - 1 - row;
    return from_edge < SELECTION_RADIUS ? INSETS[from_edge] : 0;
}

void draw_selection(Canvas *canvas, Rect area)
{
    for (int row = 0; row < area.height; row++) {
        int inset = corner_inset(row, area.height);
        int y = area.y + row;
        int left = area.x + inset;
        int width = area.width - 2 * inset;
        canvas_blend_rect(canvas, (Rect){left, y, width, 1}, COLOR_ACCENT, ALPHA_SELECTION);
        if (row == 0 || row == area.height - 1) {
            canvas_fill_rect(canvas, (Rect){left, y, width, 1}, COLOR_ACCENT);
            continue;
        }
        int neighbour = corner_inset(row < area.height / 2 ? row - 1 : row + 1, area.height);
        int edge = neighbour > inset ? neighbour - inset : 1;
        canvas_fill_rect(canvas, (Rect){left, y, edge, 1}, COLOR_ACCENT);
        canvas_fill_rect(canvas, (Rect){left + width - edge, y, edge, 1}, COLOR_ACCENT);
    }
}

void draw_scrim(Canvas *canvas, Rect area)
{
    canvas_blend_rect(canvas, area, COLOR_BLACK, ALPHA_SCRIM);
}

void draw_divider(Canvas *canvas, int x, int y, int width)
{
    canvas_fill_rect(canvas, (Rect){x, y, width, 1}, COLOR_LINE);
}

void draw_progress(Canvas *canvas, Rect area, uint32_t part, uint32_t whole, Color color)
{
    canvas_fill_rect(canvas, area, COLOR_LINE);
    if (whole == 0) {
        return;
    }
    if (part > whole) {
        part = whole;
    }
    int filled = (int)((uint64_t)part * (uint32_t)area.width / whole);
    canvas_fill_rect(canvas, (Rect){area.x, area.y, filled, area.height}, color);
}

void draw_progress_knob(Canvas *canvas, Rect area, uint32_t part, uint32_t whole, Color color)
{
    enum {
        KNOB = 9,       /* diametro del tirador */
        KNOB_CORNER = 2 /* filas que se estrechan arriba y abajo para redondearlo */
    };
    draw_progress(canvas, area, part, whole, color);
    if (whole == 0) {
        return;
    }
    if (part > whole) {
        part = whole;
    }
    int left = area.x + (int)((uint64_t)part * (uint32_t)(area.width - KNOB) / whole);
    int top = area.y + area.height / 2 - KNOB / 2;
    for (int row = 0; row < KNOB; row++) {
        int edge = row < KNOB_CORNER           ? KNOB_CORNER - row
                   : row >= KNOB - KNOB_CORNER ? row - (KNOB - KNOB_CORNER - 1)
                                               : 0;
        canvas_fill_rect(canvas, (Rect){left + edge, top + row, KNOB - 2 * edge, 1}, COLOR_TEXT);
    }
}

void draw_battery(Canvas *canvas, int x, int y, int percent, bool charging)
{
    Color body = COLOR_DIM;
    Color level = charging                         ? COLOR_ACCENT
                  : percent <= LOW_BATTERY_PERCENT ? COLOR_ERROR
                                                   : COLOR_DIM;
    canvas_fill_rect(canvas, (Rect){x, y, BATTERY_WIDTH, 1}, body);
    canvas_fill_rect(canvas, (Rect){x, y + BATTERY_HEIGHT - 1, BATTERY_WIDTH, 1}, body);
    canvas_fill_rect(canvas, (Rect){x, y, 1, BATTERY_HEIGHT}, body);
    canvas_fill_rect(canvas, (Rect){x + BATTERY_WIDTH - 1, y, 1, BATTERY_HEIGHT}, body);
    canvas_fill_rect(canvas, (Rect){x + BATTERY_WIDTH, y + 3, 2, BATTERY_HEIGHT - 6}, body);
    int room = BATTERY_WIDTH - 4;
    int filled = percent >= 100 ? room : percent <= 0 ? 0 : (percent * room + 99) / 100;
    canvas_fill_rect(canvas, (Rect){x + 2, y + 2, filled, BATTERY_HEIGHT - 4}, level);
}

void draw_image(Canvas *canvas, Image image, Rect area)
{
    image_draw_quad(canvas, image,
                    (Quad){area.x, area.width, area.y, area.height, area.y, area.height});
}

void draw_cover_placeholder(Canvas *canvas, Rect area)
{
    canvas_fill_rect(canvas, area, COLOR_PANEL);
    canvas_fill_rect(canvas, (Rect){area.x, area.y, area.width, 1}, COLOR_LINE);
    canvas_fill_rect(canvas, (Rect){area.x, area.y + area.height - 1, area.width, 1}, COLOR_LINE);
    canvas_fill_rect(canvas, (Rect){area.x, area.y, 1, area.height}, COLOR_LINE);
    canvas_fill_rect(canvas, (Rect){area.x + area.width - 1, area.y, 1, area.height}, COLOR_LINE);
    if (area.width >= ICON_SIZE + 8) {
        draw_icon(canvas, ICON_NOTE, area.x + (area.width - ICON_SIZE) / 2,
                  area.y + (area.height - ICON_SIZE) / 2, COLOR_OFF);
    }
}

void draw_empty(Canvas *canvas, const char *message)
{
    draw_text_centred(canvas, FONT_BODY, COLOR_DIM, SCREEN_WIDTH / 2,
                      CONTENT_TOP + CONTENT_HEIGHT / 2 - font_line_height(FONT_BODY) / 2, message);
}

/* Un color RGB565 con sus tres canales separados por huecos, para mezclar los tres de una
 * vez con pesos de 0 a 32. */
enum {
    SPREAD_MASK = 0x07E0F81F,
    WEIGHT_BITS = 5,
    WEIGHT_ONE = 1 << WEIGHT_BITS,
    PLACE_BITS = 8 /* decimales de la posicion en la imagen de origen */
};

static uint32_t spread(Color color)
{
    return ((uint32_t)color | (uint32_t)color << 16) & SPREAD_MASK;
}

static uint32_t mix(uint32_t from, uint32_t to, uint32_t weight)
{
    return ((from * (WEIGHT_ONE - weight) + to * weight) >> WEIGHT_BITS) & SPREAD_MASK;
}

void draw_image_smooth(Canvas *canvas, Image image, Rect area)
{
    Rect visible = rect_intersection(canvas->clip, area);
    if (rect_is_empty(visible) || image.width < 2 || image.height < 2 || area.width < 2 ||
        area.height < 2) {
        return;
    }
    uint32_t step_x = (uint32_t)((image.width - 1) << PLACE_BITS) / (uint32_t)(area.width - 1);
    uint32_t step_y = (uint32_t)((image.height - 1) << PLACE_BITS) / (uint32_t)(area.height - 1);
    for (int y = visible.y; y < visible.y + visible.height; y++) {
        uint32_t place_y = (uint32_t)(y - area.y) * step_y;
        uint32_t row = place_y >> PLACE_BITS;
        uint32_t weight_y = (place_y & ((1u << PLACE_BITS) - 1)) >> (PLACE_BITS - WEIGHT_BITS);
        const Color *upper = image.pixels + row * (uint32_t)image.width;
        const Color *lower = row + 1 < (uint32_t)image.height ? upper + image.width : upper;
        Color *out = canvas->pixels + (y - canvas->bounds.y) * canvas->bounds.width +
                     (visible.x - canvas->bounds.x);
        for (int x = visible.x; x < visible.x + visible.width; x++) {
            uint32_t place_x = (uint32_t)(x - area.x) * step_x;
            uint32_t column = place_x >> PLACE_BITS;
            uint32_t next = column + 1 < (uint32_t)image.width ? column + 1 : column;
            uint32_t weight_x = (place_x & ((1u << PLACE_BITS) - 1)) >> (PLACE_BITS - WEIGHT_BITS);
            uint32_t top = mix(spread(upper[column]), spread(upper[next]), weight_x);
            uint32_t bottom = mix(spread(lower[column]), spread(lower[next]), weight_x);
            uint32_t colour = mix(top, bottom, weight_y);
            *out++ = (Color)(colour | colour >> 16);
        }
    }
}
