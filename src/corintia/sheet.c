#include "corintia/sheet.h"

#include "corintia/draw.h"
#include "corintia/text.h"
#include "corintia/theme.h"

enum {
    SHEET_TITLE_HEIGHT = HEADER_HEIGHT,
    SHEET_BOTTOM_SPACE = 4
};

void sheet_prepare(PageView *view, ListView *list, ListModel model, const char *title)
{
    int rows = model.count(model.context);
    rows = rows > SHEET_MAX_ROWS ? SHEET_MAX_ROWS : rows;
    int height = rows * ROW_HEIGHT;
    Rect area = {0, SCREEN_HEIGHT - SHEET_BOTTOM_SPACE - height, SCREEN_WIDTH, height};
    text_copy(view->title, sizeof view->title, title);
    list_prepare(&view->list, list, model, area);
}

void sheet_draw(const PageView *view, Canvas *canvas)
{
    int top = view->list.area.y - SHEET_TITLE_HEIGHT;
    draw_scrim(canvas, (Rect){0, 0, SCREEN_WIDTH, top});
    canvas_fill_rect(canvas, (Rect){0, top, SCREEN_WIDTH, SCREEN_HEIGHT - top}, COLOR_PANEL);
    canvas_fill_rect(canvas, (Rect){0, top, SCREEN_WIDTH, 1}, COLOR_ACCENT);
    draw_text_fit(canvas, FONT_STRONG, COLOR_TEXT, TEXT_INSET,
                  draw_centred_top(FONT_STRONG, top, SHEET_TITLE_HEIGHT),
                  SCREEN_WIDTH - 2 * TEXT_INSET, view->title);
    draw_text_right(canvas, FONT_SMALL, COLOR_DIM, SCREEN_WIDTH - TEXT_INSET,
                    draw_centred_top(FONT_SMALL, top, SHEET_TITLE_HEIGHT), view->position);
    draw_divider(canvas, MARGIN, top + SHEET_TITLE_HEIGHT - 1, SCREEN_WIDTH - 2 * MARGIN);
    list_draw(&view->list, canvas);
}
