#include <stddef.h>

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
#include "library/sort_key.h"

/* Buscar: por como empieza el nombre, en artistas, albumes y pistas.
 *
 * Las tres listas ya vienen ordenadas, asi que lo que empieza por el texto escrito es un
 * tramo seguido de cada una y se encuentra por biseccion, sin recorrerlas. Del mismo tramo
 * salen las letras que pueden seguir: el teclado solo ofrece esas, y nunca lleva a cero
 * resultados. La rueda recorre las teclas; la ultima pasa a la lista de resultados. */
enum {
    QUERY_BYTES = 16,
    KEY_CAPACITY = 40,
    KEY_BACKSPACE = 1, /* codigos de tecla que no son letras */
    KEY_RESULTS = 2,
    FIELD_TOP = HEADER_HEIGHT,
    FIELD_HEIGHT = ROW_HEIGHT,
    KEYS_TOP = FIELD_TOP + FIELD_HEIGHT,
    KEYS_HEIGHT = 30,
    KEY_WIDTH = 28,
    KEYS_SHOWN = SCREEN_WIDTH / KEY_WIDTH,
    RESULTS_TOP = KEYS_TOP + KEYS_HEIGHT,
    RESULTS_HEIGHT = FOOTER_TOP - RESULTS_TOP,
    SOURCE_COUNT = 3,
    LABEL_BYTES = 96,
    SORT_BYTES = 128 /* de sobra para una etiqueta; SORT_KEY_CAPACITY no cabe en la pila */
};

typedef struct Range {
    int first;
    int end;
} Range;

typedef struct Source {
    BrowseKind kind;
    const char *title;
} Source;

static const Source SOURCES[SOURCE_COUNT] = {
    {BROWSE_ARTISTS, "Artistas"}, {BROWSE_ALBUMS, "Álbumes"}, {BROWSE_ALL_SONGS, "Pistas"}};

static struct {
    char query[QUERY_BYTES];
    size_t length;
    Range ranges[SOURCE_COUNT];
    char keys[KEY_CAPACITY];
    int key_count;
    int key;
    bool in_results;
} search;

static BrowseQuery list_of(int source)
{
    return browse_root_query(SOURCES[source].kind);
}

/* Clave de orden de la fila `position`; false si no se puede leer. */
static bool key_at(int source, int position, char *key)
{
    BrowseItem item;
    char label[LABEL_BYTES];
    char detail[LABEL_BYTES];
    BrowseQuery list = list_of(source);
    if (!browse_item(library(), list, (uint32_t)position, &item) ||
        !browse_item_text(library(), list, item,
                          (BrowseText){label, sizeof label, detail, sizeof detail})) {
        return false;
    }
    sort_key_make(label, key, SORT_BYTES);
    return true;
}

/* Negativo, cero o positivo: la fila va antes del prefijo, empieza por el o va despues. */
static int against(int source, int position, const char *prefix, size_t length)
{
    char key[SORT_BYTES];
    if (!key_at(source, position, key)) {
        return 1;
    }
    return text_compare_prefix(key, prefix, length);
}

/* Primera fila de [low, high) que no va antes del prefijo (o, con `past`, que va despues). */
static int boundary(int source, int low, int high, const char *prefix, size_t length, bool past)
{
    while (low < high) {
        int middle = low + (high - low) / 2;
        int order = against(source, middle, prefix, length);
        if (order < 0 || (past && order == 0)) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low;
}

static bool typeable(char character)
{
    return (character >= 'a' && character <= 'z') || (character >= '0' && character <= '9') ||
           character == ' ';
}

static void add_key(char key)
{
    for (int index = 0; index < search.key_count; index++) {
        if (search.keys[index] == key) {
            return;
        }
    }
    if (search.key_count < KEY_CAPACITY) {
        search.keys[search.key_count++] = key;
    }
}

/* Anota las letras con las que siguen los nombres del tramo, saltando de grupo en grupo. */
static void collect_next_letters(int source)
{
    char prefix[QUERY_BYTES + 1];
    char key[SORT_BYTES];
    Range range = search.ranges[source];
    __builtin_memcpy(prefix, search.query, search.length);
    prefix[search.length + 1] = '\0';
    for (int position = range.first; position < range.end;) {
        if (!key_at(source, position, key) || key[search.length] == '\0') {
            position++;
            continue;
        }
        prefix[search.length] = key[search.length];
        if (typeable(prefix[search.length])) {
            add_key(prefix[search.length]);
        }
        position = boundary(source, position + 1, range.end, prefix, search.length + 1, true);
    }
}

static void sort_keys(int from)
{
    for (int index = from + 1; index < search.key_count; index++) {
        char key = search.keys[index];
        int slot = index;
        for (; slot > from && search.keys[slot - 1] > key; slot--) {
            search.keys[slot] = search.keys[slot - 1];
        }
        search.keys[slot] = key;
    }
}

static int result_count(void)
{
    int total = 0;
    for (int source = 0; source < SOURCE_COUNT; source++) {
        total += search.ranges[source].end - search.ranges[source].first;
    }
    return total;
}

/* Recalcula tramos y teclado para el texto escrito. */
static void refresh(char keep)
{
    search.key_count = 0;
    if (search.length > 0) {
        add_key(KEY_BACKSPACE);
    }
    for (int source = 0; source < SOURCE_COUNT; source++) {
        int count = (int)browse_count(library(), list_of(source));
        Range *range = &search.ranges[source];
        range->first = boundary(source, 0, count, search.query, search.length, false);
        range->end = boundary(source, range->first, count, search.query, search.length, true);
    }
    int letters = search.key_count;
    if (search.length + 1 < QUERY_BYTES) {
        for (int source = 0; source < SOURCE_COUNT; source++) {
            collect_next_letters(source);
        }
    }
    sort_keys(letters);
    if (search.length > 0 && result_count() > 0) {
        add_key(KEY_RESULTS);
    }
    search.key = search.key_count > letters ? letters : 0;
    for (int index = 0; index < search.key_count; index++) {
        if (search.keys[index] == keep) {
            search.key = index;
        }
    }
}

/* ---- Lista de resultados: por cada lista con resultados, un titulo y sus filas ---- */

static bool shows_results(void)
{
    return search.length > 0;
}

static int results_rows(const void *context)
{
    (void)context;
    int rows = 0;
    for (int source = 0; shows_results() && source < SOURCE_COUNT; source++) {
        int found = search.ranges[source].end - search.ranges[source].first;
        rows += found > 0 ? found + 1 : 0;
    }
    return rows;
}

/* Traduce una fila a su lista y su posicion en ella; -1 si es el titulo. */
static int locate(int index, int *source)
{
    for (*source = 0; *source < SOURCE_COUNT; (*source)++) {
        int found = search.ranges[*source].end - search.ranges[*source].first;
        if (found == 0) {
            continue;
        }
        if (index == 0) {
            return -1;
        }
        if (index <= found) {
            return search.ranges[*source].first + index - 1;
        }
        index -= found + 1;
    }
    *source = 0;
    return -1;
}

static void results_row(const void *context, int index, Row *row)
{
    (void)context;
    int source;
    int position = locate(index, &source);
    BrowseItem item;
    BrowseQuery list = list_of(source);
    if (position < 0) {
        *row = row_blank(ROW_SECTION);
        text_copy(row->label, sizeof row->label, tr(SOURCES[source].title));
        text_count(row->value, sizeof row->value,
                   (uint32_t)(search.ranges[source].end - search.ranges[source].first), "", "");
        return;
    }
    *row = row_blank(ROW_SIMPLE);
    if (!browse_item(library(), list, (uint32_t)position, &item) ||
        !browse_item_text(
            library(), list, item,
            (BrowseText){row->label, sizeof row->label, row->detail, sizeof row->detail})) {
        return;
    }
    row->detail[0] = '\0';
    if (item.kind == BROWSE_ITEM_TRACK) {
        TrackText track;
        row->playing = status.playback.has_track && status.playback.track == item.index;
        if (media_track(item.index, &track)) {
            text_copy(row->value, sizeof row->value, track.artist);
        }
    }
}

static const ListModel RESULTS = {results_rows, results_row, NULL};

static void search_enter(PageState *state)
{
    search.length = 0;
    search.query[0] = '\0';
    search.in_results = false;
    refresh('\0');
    list_reset(&state->list, RESULTS);
}

static void search_prepare(PageState *state, PageView *view)
{
    Rect area = {0, RESULTS_TOP, SCREEN_WIDTH, RESULTS_HEIGHT};
    list_prepare(&view->list, &state->list, RESULTS, area);
    if (!shows_results()) {
        text_copy(view->footer, sizeof view->footer, tr("Gira para elegir letra, OK la escribe"));
    } else {
        text_count(view->footer, sizeof view->footer, (uint32_t)result_count(), tr("resultado"),
                   tr("resultados"));
    }
}

static void press_key(PageState *state)
{
    char key = search.keys[search.key];
    if (key == KEY_RESULTS) {
        search.in_results = true;
        list_reset(&state->list, RESULTS);
        return;
    }
    if (key == KEY_BACKSPACE) {
        search.query[--search.length] = '\0';
        refresh(KEY_BACKSPACE);
    } else {
        search.query[search.length++] = key;
        search.query[search.length] = '\0';
        refresh('\0');
    }
    list_reset(&state->list, RESULTS);
}

static void open_result(const PageState *state)
{
    int source;
    int position = locate(state->list.cursor, &source);
    BrowseItem item;
    BrowseQuery child;
    BrowseQuery list = list_of(source);
    if (position < 0 || !browse_item(library(), list, (uint32_t)position, &item)) {
        return;
    }
    if (item.kind != BROWSE_ITEM_TRACK) {
        if (browse_child(list, item, &child)) {
            browse_open(child, 0);
        }
        return;
    }
    if (!media_play_row(list, position)) {
        notice_show(tr("No se puede reproducir"));
        return;
    }
    now_playing_open();
}

static void search_input(PageState *state, InputAction action)
{
    switch (action.kind) {
    case INPUT_TURN:
        if (search.in_results) {
            list_turn(&state->list, RESULTS, action.direction, action.fast);
        } else if (search.key_count > 0) {
            search.key = (search.key + action.direction + search.key_count) % search.key_count;
        }
        break;
    case INPUT_OK:
        if (search.in_results) {
            open_result(state);
        } else if (search.key_count > 0) {
            press_key(state);
        }
        break;
    case INPUT_BACK:
        if (search.in_results) {
            search.in_results = false;
        } else {
            (void)nav_back();
        }
        break;
    default:
        break;
    }
}

static void draw_key(Canvas *canvas, int index, int x)
{
    char key = search.keys[index];
    bool selected = index == search.key && !search.in_results;
    Color ink = search.in_results ? COLOR_OFF : COLOR_TEXT;
    if (selected) {
        draw_selection(canvas, (Rect){x + 1, KEYS_TOP + 2, KEY_WIDTH - 2, KEYS_HEIGHT - 4});
    }
    if (key == KEY_BACKSPACE || key == KEY_RESULTS) {
        draw_icon(canvas, key == KEY_BACKSPACE ? ICON_BACK : ICON_LINES,
                  x + (KEY_WIDTH - ICON_SIZE) / 2, KEYS_TOP + (KEYS_HEIGHT - ICON_SIZE) / 2,
                  search.in_results ? COLOR_OFF : COLOR_DIM);
        return;
    }
    char text[2] = {key == ' ' ? '_' : key, '\0'};
    draw_text_centred(canvas, selected ? FONT_STRONG : FONT_BODY, ink, x + KEY_WIDTH / 2,
                      draw_centred_top(FONT_BODY, KEYS_TOP, KEYS_HEIGHT), text);
}

static void search_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    chrome_header(canvas, tr("Buscar"), true);
    int text_top = draw_centred_top(FONT_BODY, FIELD_TOP, FIELD_HEIGHT);
    int text_left = MARGIN + ICON_SIZE + ICON_GAP;
    draw_icon(canvas, ICON_SEARCH, MARGIN, FIELD_TOP + (FIELD_HEIGHT - ICON_SIZE) / 2, COLOR_DIM);
    draw_text(canvas, FONT_BODY, COLOR_TEXT, text_left, text_top, search.query);
    canvas_fill_rect(canvas,
                     (Rect){text_left + text_width(FONT_BODY, search.query) + 1, FIELD_TOP + 6, 2,
                            FIELD_HEIGHT - 12},
                     search.in_results ? COLOR_OFF : COLOR_ACCENT);
    canvas_fill_rect(canvas, (Rect){0, KEYS_TOP, SCREEN_WIDTH, KEYS_HEIGHT}, COLOR_PANEL);
    /* El teclado es una tira; se desplaza para que la tecla elegida quede a la vista. */
    int first = search.key - KEYS_SHOWN / 2;
    int last_first = search.key_count - KEYS_SHOWN;
    first = first > last_first ? last_first : first;
    first = first < 0 ? 0 : first;
    int left = (SCREEN_WIDTH - KEYS_SHOWN * KEY_WIDTH) / 2;
    for (int slot = 0; slot < KEYS_SHOWN && first + slot < search.key_count; slot++) {
        draw_key(canvas, first + slot, left + slot * KEY_WIDTH);
    }
    draw_divider(canvas, 0, RESULTS_TOP - 1, SCREEN_WIDTH);
    if (!shows_results()) {
        draw_text_centred(canvas, FONT_BODY, COLOR_DIM, SCREEN_WIDTH / 2,
                          RESULTS_TOP + RESULTS_HEIGHT / 2 - 10, tr("Escribe cómo empieza"));
    }
    ListFrame results = view->list;
    if (!search.in_results) {
        results.cursor = -1;
    }
    list_draw(&results, canvas);
    chrome_footer(canvas, view->footer, NULL);
}

const PageClass PAGE_SEARCH = {search_enter, search_prepare, search_input, search_draw};
