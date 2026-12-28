#include <stddef.h>

#include "corintia/draw.h"
#include "corintia/lang.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/theme.h"
#include "library/sort_key.h"

/* Indice de letras: el atajo para listas largas. Se abre al girar rapido la rueda; la rueda
 * recorre las letras que tienen algo, OK salta a la primera fila de esa letra. */
enum {
    LETTER_COUNT = 27, /* '#' y de la A a la Z */
    COLUMNS = 6,
    CELL = 36,
    GRID_ROWS = (LETTER_COUNT + COLUMNS - 1) / COLUMNS,
    GRID_LEFT = (SCREEN_WIDTH - COLUMNS * CELL) / 2,
    TITLE_HEIGHT = HEADER_HEIGHT,
    PANEL_HEIGHT = TITLE_HEIGHT + GRID_ROWS * CELL + 8,
    PANEL_TOP = SCREEN_HEIGHT - PANEL_HEIGHT,
    GRID_TOP = PANEL_TOP + TITLE_HEIGHT + 2,
    LABEL_BYTES = 80
};

/* starts[n] es la primera fila de la letra n; starts[LETTER_COUNT], donde acaban las letras. */
static struct {
    int starts[LETTER_COUNT + 1];
    int selected;
} letters;

static int letter_of(BrowseQuery query, int position)
{
    BrowseItem item;
    char label[LABEL_BYTES];
    char detail[LABEL_BYTES];
    if (!browse_item(library(), query, (uint32_t)position, &item) ||
        !browse_item_text(library(), query, item,
                          (BrowseText){label, sizeof label, detail, sizeof detail})) {
        return LETTER_COUNT;
    }
    unsigned char initial = (unsigned char)sort_key_initial(label);
    if (initial < 'a') {
        return 0;
    }
    return initial > 'z' ? LETTER_COUNT : 1 + (initial - 'a');
}

/* Primera fila cuya letra es `letter` o posterior: la lista ya viene ordenada. */
static int first_reaching(BrowseQuery query, int count, int letter)
{
    int low = 0;
    int high = count - 1;
    while (low <= high) {
        int middle = low + (high - low) / 2;
        if (letter_of(query, middle) >= letter) {
            high = middle - 1;
        } else {
            low = middle + 1;
        }
    }
    return low;
}

static bool present(int letter)
{
    return letters.starts[letter] < letters.starts[letter + 1];
}

static void letters_enter(PageState *state)
{
    int count = (int)browse_count(library(), state->query);
    for (int letter = 0; letter <= LETTER_COUNT; letter++) {
        letters.starts[letter] = first_reaching(state->query, count, letter);
    }
    letters.selected = 0;
    for (int letter = 0; letter < LETTER_COUNT; letter++) {
        if (present(letter) && letters.starts[letter] <= state->subject) {
            letters.selected = letter;
        }
    }
}

static void letters_prepare(PageState *state, PageView *view)
{
    (void)state;
    (void)view;
}

static void move(int direction)
{
    for (int tries = 0; tries < LETTER_COUNT; tries++) {
        letters.selected = (letters.selected + direction + LETTER_COUNT) % LETTER_COUNT;
        if (present(letters.selected)) {
            return;
        }
    }
}

static void letters_input(PageState *state, InputAction action)
{
    (void)state;
    switch (action.kind) {
    case INPUT_TURN:
        move(action.direction);
        break;
    case INPUT_OK:
        if (present(letters.selected)) {
            PageState *page = nav_page_state();
            page->list.cursor = letters.starts[letters.selected];
            page->list.top = page->list.cursor;
        }
        nav_close_sheet();
        break;
    case INPUT_BACK:
        nav_close_sheet();
        break;
    default:
        break;
    }
}

static void letters_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    (void)view;
    draw_scrim(canvas, (Rect){0, 0, SCREEN_WIDTH, PANEL_TOP});
    canvas_fill_rect(canvas, (Rect){0, PANEL_TOP, SCREEN_WIDTH, PANEL_HEIGHT}, COLOR_PANEL);
    canvas_fill_rect(canvas, (Rect){0, PANEL_TOP, SCREEN_WIDTH, 1}, COLOR_ACCENT);
    draw_text(canvas, FONT_STRONG, COLOR_TEXT, TEXT_INSET,
              draw_centred_top(FONT_STRONG, PANEL_TOP, TITLE_HEIGHT), tr("Ir a la letra"));
    for (int letter = 0; letter < LETTER_COUNT; letter++) {
        int x = GRID_LEFT + letter % COLUMNS * CELL;
        int y = GRID_TOP + letter / COLUMNS * CELL;
        char text[2] = {letter == 0 ? '#' : (char)('A' + letter - 1), '\0'};
        if (letter == letters.selected) {
            draw_selection(canvas, (Rect){x + 2, y + 2, CELL - 4, CELL - 4});
        }
        draw_text_centred(canvas, FONT_TITLE, present(letter) ? COLOR_TEXT : COLOR_OFF,
                          x + CELL / 2, draw_centred_top(FONT_TITLE, y, CELL), text);
    }
}

const PageClass SHEET_LETTERS = {letters_enter, letters_prepare, letters_input, letters_draw};
