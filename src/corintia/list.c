#include "corintia/list.h"

#include <stddef.h>

#include "corintia/draw.h"
#include "corintia/services.h"
#include "corintia/theme.h"
#include "gfx/text.h"

enum {
    COVER_INSET = (ROW_DOUBLE_HEIGHT - COVER_ROW) / 2,
    TOGGLE_WIDTH = 28,
    TOGGLE_HEIGHT = 14,
    TOGGLE_KNOB = 10,
    SCROLLBAR_MIN = 12,
    SLIDER_TRACK = 4,
    SLIDER_KNOB_WIDTH = 6,
    SLIDER_KNOB_HEIGHT = 12,
    SLIDER_TOP = 34
};

/* Negadas para que valgan cero al arrancar: en el aparato no caben variables con valor
 * inicial. */
static bool stops_at_ends;
static bool hides_covers;

void list_configure(bool wrap, bool covers)
{
    stops_at_ends = !wrap;
    hides_covers = !covers;
}

Row row_blank(RowKind kind)
{
    Row row = {.kind = kind, .cover_album = NO_ALBUM};
    return row;
}

static int height_of(RowKind kind)
{
    return kind == ROW_DOUBLE || kind == ROW_SLIDER ? ROW_DOUBLE_HEIGHT : ROW_HEIGHT;
}

static RowKind kind_at(ListModel model, int index)
{
    Row row = row_blank(ROW_SIMPLE);
    model.row(model.context, index, &row);
    return row.kind;
}

/* Las filas que se piden al preparar un repintado, para pedir cada una una sola vez: colocar
 * la lista necesita la altura de las filas de alrededor del cursor y luego hay que pintarlas,
 * y cada fila son varias lecturas de la tarjeta. Solo vale dentro de `list_prepare`. */
enum {
    FRAME_ROWS = 16 /* potencia de dos, y mas que las filas que caben en pantalla */
};
static Row frame_rows[FRAME_ROWS];
static int frame_indexes[FRAME_ROWS]; /* fila guardada mas uno; cero es hueco libre */

static void frame_rows_forget(void)
{
    __builtin_memset(frame_indexes, 0, sizeof frame_indexes);
}

static const Row *frame_row(ListModel model, int index)
{
    int slot = index & (FRAME_ROWS - 1);
    if (frame_indexes[slot] != index + 1) {
        frame_rows[slot] = row_blank(ROW_SIMPLE);
        model.row(model.context, index, &frame_rows[slot]);
        frame_indexes[slot] = index + 1;
    }
    return &frame_rows[slot];
}

static RowKind frame_kind(ListModel model, int index)
{
    return frame_row(model, index)->kind;
}

static int first_selectable(ListModel model, int from, int direction)
{
    int count = model.count(model.context);
    for (int tries = 0; tries < count; tries++) {
        int index = ((from + tries * direction) % count + count) % count;
        if (kind_at(model, index) != ROW_SECTION) {
            return index;
        }
    }
    return 0;
}

void list_reset(ListView *view, ListModel model)
{
    *view = (ListView){0};
    if (model.count(model.context) > 0) {
        view->cursor = first_selectable(model, 0, 1);
    }
}

void list_move(ListView *view, ListModel model, int steps)
{
    int count = model.count(model.context);
    if (count == 0 || steps == 0) {
        return;
    }
    int direction = steps > 0 ? 1 : -1;
    int target = view->cursor;
    for (int step = 0; step != steps; step += direction) {
        int next = first_selectable(model, target + direction, direction);
        /* Sin vuelta, un paso que cruzaria el extremo se queda donde esta. */
        if (stops_at_ends && (next - target) * direction < 0) {
            break;
        }
        target = next;
    }
    view->cursor = target;
}

/* El giro: un paso por clic y, girando rapido en una lista larga, una pantalla por clic. A
 * zancadas no da la vuelta: llegar al final de golpe y aparecer en la otra punta desorienta. */
void list_turn(ListView *view, ListModel model, int direction, bool fast)
{
    int count = model.count(model.context);
    if (!fast || count <= LIST_STRIDE_FROM) {
        list_move(view, model, direction);
        return;
    }
    for (int row = 0; row < LIST_STRIDE_ROWS; row++) {
        int next = first_selectable(model, view->cursor + direction, direction);
        if ((next - view->cursor) * direction <= 0) {
            break;
        }
        view->cursor = next;
    }
}

void list_jump(ListView *view, ListModel model, int index)
{
    int count = model.count(model.context);
    if (count == 0) {
        return;
    }
    index = index < 0 ? 0 : index >= count ? count - 1 : index;
    view->cursor = first_selectable(model, index, 1);
    view->top = index;
}

/* Ajusta `top` para que el cursor quede dentro de `height` y no sobre hueco al final. */
static void keep_cursor_visible(ListView *view, ListModel model, int count, int height)
{
    if (count == 0) {
        *view = (ListView){0};
        return;
    }
    if (view->cursor >= count) {
        view->cursor = count - 1;
    }
    if (view->top > view->cursor) {
        view->top = view->cursor;
    }
    if (view->top > 0 && frame_kind(model, view->top - 1) == ROW_SECTION &&
        view->top == view->cursor) {
        view->top--;
    }
    /* La fila mas alta desde la que el cursor aun cabe: se cuenta hacia atras desde el, que
     * son unas pocas filas. Contar desde `top` hacia delante costaba leer media lista por
     * cada fila de distancia: al dar la vuelta desde la primera fila de una lista larga el
     * aparato pasaba mas de diez segundos leyendo la tarjeta y se daba por atascado. */
    int lowest = view->cursor;
    int reach = height_of(frame_kind(model, lowest));
    while (lowest > 0) {
        reach += height_of(frame_kind(model, lowest - 1));
        if (reach > height) {
            break;
        }
        lowest--;
    }
    if (view->top < lowest) {
        view->top = lowest;
    }
    while (view->top > 0) {
        int used = 0;
        for (int index = view->top - 1; index < count && used <= height; index++) {
            used += height_of(frame_kind(model, index));
        }
        if (used > height) {
            break;
        }
        view->top--;
    }
}

void list_prepare(ListFrame *frame, ListView *view, ListModel model, Rect area)
{
    int count = model.count(model.context);
    frame_rows_forget();
    keep_cursor_visible(view, model, count, area.height);
    frame->area = area;
    frame->count = count;
    frame->cursor = view->cursor;
    frame->first = view->top;
    frame->shown = 0;
    int y = area.y;
    for (int index = view->top; index < count && frame->shown < LIST_VISIBLE_ROWS; index++) {
        Row *row = &frame->rows[frame->shown];
        *row = *frame_row(model, index);
        if (hides_covers) {
            row->cover_album = NO_ALBUM;
        }
        if (y + height_of(row->kind) > area.y + area.height) {
            break;
        }
        if (row->cover_album != NO_ALBUM) {
            (void)cover_cache_load_half(&services.covers, index % COVER_CACHE_SLOTS,
                                        row->cover_album);
        }
        frame->tops[frame->shown++] = y;
        y += height_of(row->kind);
    }
    frame_rows_forget();
}

static void draw_toggle(Canvas *canvas, int right, int top, bool on)
{
    Rect track = {right - TOGGLE_WIDTH, top + (ROW_HEIGHT - TOGGLE_HEIGHT) / 2, TOGGLE_WIDTH,
                  TOGGLE_HEIGHT};
    canvas_fill_rect(canvas, track, on ? COLOR_ACCENT : COLOR_OFF);
    int knob = on ? track.x + TOGGLE_WIDTH - TOGGLE_KNOB - 2 : track.x + 2;
    canvas_fill_rect(canvas, (Rect){knob, track.y + 2, TOGGLE_KNOB, TOGGLE_KNOB}, COLOR_WHITE);
}

static void draw_slider(Canvas *canvas, const Row *row, int left, int right, int top)
{
    int width = right - left;
    int filled = row->levels > 0 ? width * row->level / row->levels : 0;
    int y = top + SLIDER_TOP;
    canvas_fill_rect(canvas, (Rect){left, y, width, SLIDER_TRACK}, COLOR_LINE);
    canvas_fill_rect(canvas, (Rect){left, y, filled, SLIDER_TRACK}, COLOR_ACCENT);
    if (row->on) {
        int knob = left + filled - SLIDER_KNOB_WIDTH / 2;
        knob = knob < left                        ? left
               : knob > right - SLIDER_KNOB_WIDTH ? right - SLIDER_KNOB_WIDTH
                                                  : knob;
        canvas_fill_rect(canvas,
                         (Rect){knob, y - (SLIDER_KNOB_HEIGHT - SLIDER_TRACK) / 2,
                                SLIDER_KNOB_WIDTH, SLIDER_KNOB_HEIGHT},
                         COLOR_TEXT);
    }
}

static void draw_cover(Canvas *canvas, const Row *row, int slot, int x, int top)
{
    Rect area = {x, top + COVER_INSET, COVER_ROW, COVER_ROW};
    Image image;
    if (cover_cache_half(&services.covers, slot, row->cover_album, &image) == COVER_LOADED) {
        draw_image(canvas, image, area);
    } else {
        draw_cover_placeholder(canvas, area);
    }
}

static void draw_row(Canvas *canvas, const ListFrame *frame, int shown)
{
    const Row *row = &frame->rows[shown];
    int index = frame->first + shown;
    int top = frame->tops[shown];
    int left = frame->area.x;
    bool scrolls = frame->count > frame->shown;
    int right = frame->area.x + frame->area.width - (scrolls ? SCROLLBAR_SPACE : SELECTION_INSET);
    int height = height_of(row->kind);
    if (row->divider) {
        draw_divider(canvas, left + MARGIN, top, right - left - MARGIN - SELECTION_INSET);
    }
    if (row->kind == ROW_SECTION) {
        draw_text_fit(canvas, FONT_SMALL, COLOR_DIM, left + MARGIN,
                      draw_centred_top(FONT_SMALL, top, height), right - left - 2 * MARGIN,
                      row->label);
        draw_text_right(canvas, FONT_SMALL, COLOR_DIM, right - SELECTION_INSET,
                        draw_centred_top(FONT_SMALL, top, height), row->value);
        draw_divider(canvas, left + MARGIN, top + height - 1,
                     right - left - MARGIN - SELECTION_INSET);
        return;
    }
    bool selected = index == frame->cursor;
    if (selected) {
        draw_selection(canvas, (Rect){left + SELECTION_INSET, top + 1,
                                      right - left - SELECTION_INSET, height - 2});
    }
    Color ink = row->dimmed ? COLOR_DIM : COLOR_TEXT;
    const Font *font = row->playing ? FONT_STRONG : FONT_BODY;
    int text_left = left + TEXT_INSET;
    int value_right = right - ICON_GAP;
    int value_width = row->value[0] != '\0' ? text_width(FONT_SMALL, row->value) + ICON_GAP : 0;
    if (row->kind == ROW_TOGGLE) {
        draw_toggle(canvas, value_right, top, row->on);
        value_width = TOGGLE_WIDTH + ICON_GAP;
    }
    if (row->kind == ROW_SLIDER) {
        draw_text_fit(canvas, font, ink, text_left, top + 8, value_right - value_width - text_left,
                      row->label);
        draw_text_right(canvas, FONT_SMALL, COLOR_DIM, value_right, top + 10, row->value);
        draw_slider(canvas, row, text_left, value_right, top);
        return;
    }
    if (row->kind == ROW_DOUBLE) {
        if (row->cover_album != NO_ALBUM) {
            draw_cover(canvas, row, index % COVER_CACHE_SLOTS, left + MARGIN, top);
            text_left = left + MARGIN + COVER_ROW + MARGIN;
        }
        int width = value_right - value_width - text_left;
        draw_text_fit(canvas, font, ink, text_left, top + 8, width, row->label);
        draw_text_fit(canvas, FONT_SMALL, COLOR_DIM, text_left, top + 28, value_right - text_left,
                      row->detail);
        draw_text_right(canvas, FONT_SMALL, COLOR_DIM, value_right, top + 10, row->value);
        return;
    }
    if (row->playing || row->has_icon) {
        Color tint = row->playing ? COLOR_ACCENT : selected ? COLOR_TEXT : COLOR_DIM;
        draw_icon(canvas, row->playing ? ICON_PLAY : row->icon, left + MARGIN,
                  top + (height - ICON_SIZE) / 2, tint);
        text_left = left + MARGIN + ICON_SIZE + ICON_GAP;
    }
    draw_text_fit(canvas, font, ink, text_left, draw_centred_top(font, top, height),
                  value_right - value_width - text_left, row->label);
    if (row->kind == ROW_SIMPLE) {
        draw_text_right(canvas, FONT_SMALL, COLOR_DIM, value_right,
                        draw_centred_top(FONT_SMALL, top, height), row->value);
    }
}

static void draw_scrollbar(Canvas *canvas, const ListFrame *frame)
{
    if (frame->count <= frame->shown || frame->count == 0) {
        return;
    }
    int track = frame->area.height - 8;
    int x = frame->area.x + frame->area.width - SCROLLBAR_WIDTH - 3;
    int y = frame->area.y + 4;
    int thumb = track * frame->shown / frame->count;
    thumb = thumb < SCROLLBAR_MIN ? SCROLLBAR_MIN : thumb;
    int travel = track - thumb;
    int steps = frame->count - frame->shown;
    int offset = steps > 0 ? travel * frame->first / steps : 0;
    offset = offset > travel ? travel : offset;
    canvas_fill_rect(canvas, (Rect){x, y, SCROLLBAR_WIDTH, track}, COLOR_LINE);
    canvas_fill_rect(canvas, (Rect){x, y + offset, SCROLLBAR_WIDTH, thumb}, COLOR_DIM);
}

void list_draw(const ListFrame *frame, Canvas *canvas)
{
    Canvas clipped = canvas_clipped(canvas, frame->area);
    if (rect_is_empty(clipped.clip)) {
        return;
    }
    for (int shown = 0; shown < frame->shown; shown++) {
        draw_row(&clipped, frame, shown);
    }
    draw_scrollbar(&clipped, frame);
}
