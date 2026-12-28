#include <stddef.h>

#include "corintia/draw.h"
#include "corintia/lang.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/theme.h"
#include "library/sort_key.h"

/* Indice de letras: el atajo para listas largas. Se abre al girar rapido la rueda; la rueda
 * recorre las letras que tienen algo y OK salta a la primera fila de esa letra. Si la letra
 * tiene muchas filas, OK abre un segundo paso con la segunda letra (La, Le, Li...), para no
 * quedarse a cientos de filas de lo que se busca. */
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
    LABEL_BYTES = 80,
    KEY_BYTES = 8,
    CROWDED = 40, /* filas a partir de las cuales una letra pide segundo paso */
    NO_PREFIX = -1
};

/* starts[n] es la primera fila de la casilla n; starts[LETTER_COUNT], donde acaban todas.
 * En el primer paso las casillas son la primera letra; en el segundo (`prefix` es la letra
 * elegida) son la segunda letra dentro de esa. */
static struct {
    int starts[LETTER_COUNT + 1];
    int selected;
    int prefix;
    int first_starts[LETTER_COUNT + 1]; /* para volver del segundo paso */
} letters;

static int cell_of(unsigned char folded)
{
    if (folded < 'a') {
        return 0;
    }
    return folded > 'z' ? LETTER_COUNT : 1 + (folded - 'a');
}

/* Casilla de la fila `position`: por su primera letra (place 0) o por la segunda (place 1). */
static int cell_at(BrowseQuery query, int position, int place)
{
    BrowseItem item;
    char label[LABEL_BYTES];
    char detail[LABEL_BYTES];
    char key[KEY_BYTES] = {0};
    if (!browse_item(library(), query, (uint32_t)position, &item) ||
        !browse_item_text(library(), query, item,
                          (BrowseText){label, sizeof label, detail, sizeof detail})) {
        return LETTER_COUNT;
    }
    if (place == 0) {
        return cell_of((unsigned char)sort_key_initial(label));
    }
    (void)sort_key_make(label, key, sizeof key);
    return cell_of((unsigned char)key[place]);
}

/* Primera fila de [low, end) cuya casilla es `cell` o posterior: la lista viene ordenada. */
static int first_reaching(BrowseQuery query, int low, int end, int cell, int place)
{
    int high = end - 1;
    while (low <= high) {
        int middle = low + (high - low) / 2;
        if (cell_at(query, middle, place) >= cell) {
            high = middle - 1;
        } else {
            low = middle + 1;
        }
    }
    return low;
}

static char cell_letter(int cell)
{
    return cell == 0 ? '#' : cell >= LETTER_COUNT ? '~' : (char)('A' + cell - 1);
}

int letters_neighbour(BrowseQuery query, int row, int direction, char *letter)
{
    int count = (int)browse_count(library(), query);
    int target = row;
    if (count == 0) {
        *letter = '\0';
        return row;
    }
    if (direction > 0) {
        target = first_reaching(query, row, count, cell_at(query, row, 0) + 1, 0);
        target = target < count ? target : count - 1;
    } else {
        target = first_reaching(query, 0, row + 1, cell_at(query, row, 0), 0);
        if (target == row && row > 0) {
            target = first_reaching(query, 0, row, cell_at(query, row - 1, 0), 0);
        }
    }
    *letter = cell_letter(cell_at(query, target, 0));
    return target;
}

static bool present(int cell)
{
    return letters.starts[cell] < letters.starts[cell + 1];
}

static void fill(BrowseQuery query, int low, int end, int place)
{
    for (int cell = 0; cell < LETTER_COUNT; cell++) {
        letters.starts[cell] = first_reaching(query, low, end, cell, place);
    }
    letters.starts[LETTER_COUNT] = end;
}

static void select_cell_of(int row)
{
    letters.selected = 0;
    for (int cell = 0; cell < LETTER_COUNT; cell++) {
        if (present(cell) && letters.starts[cell] <= row) {
            letters.selected = cell;
        }
    }
}

static void letters_enter(PageState *state)
{
    int count = (int)browse_count(library(), state->query);
    letters.prefix = NO_PREFIX;
    fill(state->query, 0, count, 0);
    letters.starts[LETTER_COUNT] = first_reaching(state->query, 0, count, LETTER_COUNT, 0);
    select_cell_of(state->subject);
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

static void open_second_step(const PageState *state)
{
    int low = letters.starts[letters.selected];
    int end = letters.starts[letters.selected + 1];
    for (int cell = 0; cell <= LETTER_COUNT; cell++) {
        letters.first_starts[cell] = letters.starts[cell];
    }
    letters.prefix = letters.selected;
    fill(state->query, low, end, 1);
    select_cell_of(low);
}

static void close_second_step(void)
{
    for (int cell = 0; cell <= LETTER_COUNT; cell++) {
        letters.starts[cell] = letters.first_starts[cell];
    }
    letters.selected = letters.prefix;
    letters.prefix = NO_PREFIX;
}

static void jump(void)
{
    PageState *page = nav_page_state();
    page->list.cursor = letters.starts[letters.selected];
    page->list.top = page->list.cursor;
    nav_close_sheet();
}

static void letters_input(PageState *state, InputAction action)
{
    bool crowded =
        letters.starts[letters.selected + 1] - letters.starts[letters.selected] > CROWDED;
    switch (action.kind) {
    case INPUT_TURN:
        move(action.direction);
        break;
    case INPUT_OK:
        if (!present(letters.selected)) {
            nav_close_sheet();
        } else if (letters.prefix == NO_PREFIX && crowded) {
            open_second_step(state);
        } else {
            jump();
        }
        break;
    case INPUT_BACK:
        if (letters.prefix == NO_PREFIX) {
            nav_close_sheet();
        } else {
            close_second_step();
        }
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
              draw_centred_top(FONT_STRONG, PANEL_TOP, TITLE_HEIGHT),
              letters.prefix == NO_PREFIX ? tr("Ir a la letra") : tr("Segunda letra"));
    for (int letter = 0; letter < LETTER_COUNT; letter++) {
        int x = GRID_LEFT + letter % COLUMNS * CELL;
        int y = GRID_TOP + letter / COLUMNS * CELL;
        /* En el segundo paso cada casilla dice las dos letras: La, Le, Li... */
        char text[3] = {cell_letter(letter), '\0', '\0'};
        if (letters.prefix != NO_PREFIX) {
            text[0] = cell_letter(letters.prefix);
            text[1] = letter == 0 ? '#' : (char)('a' + letter - 1);
        }
        if (letter == letters.selected) {
            draw_selection(canvas, (Rect){x + 2, y + 2, CELL - 4, CELL - 4});
        }
        const Font *font = letters.prefix == NO_PREFIX ? FONT_TITLE : FONT_STRONG;
        draw_text_centred(canvas, font, present(letter) ? COLOR_TEXT : COLOR_OFF, x + CELL / 2,
                          draw_centred_top(font, y, CELL), text);
    }
}

const PageClass SHEET_LETTERS = {letters_enter, letters_prepare, letters_input, letters_draw};
