#include <stddef.h>

#include "corintia/chrome.h"
#include "corintia/lang.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/text.h"
#include "corintia/theme.h"

/* Filtro del DAC: los cinco filtros digitales del CS43198, cada uno con su nombre y lo que
 * se oye. Antes eran un numero del 1 al 5 que no decia nada.
 *
 * El orden es el del ajuste guardado, que es el del registro del chip: caida rapida o lenta
 * de los agudos, con baja latencia (fase minima) o con la fase corregida (lineal), y por
 * ultimo sin sobremuestreo. */
typedef struct Filter {
    const char *name;  /* en la lista */
    const char *brief; /* como valor en Configurar: tiene que caber a la derecha */
    const char *effect;
} Filter;

static const Filter FILTERS[DAC_FILTER_COUNT] = {
    {"Rápido · fase mínima", "Rápido", "Agudos completos. De fábrica"},
    {"Rápido · fase lineal", "Rápido lineal", "Agudos completos, más preciso"},
    {"Lento · fase mínima", "Lento", "Agudos más suaves"},
    {"Lento · fase lineal", "Lento lineal", "Agudos suaves, más preciso"},
    {"NOS · sin sobremuestreo", "NOS", "El más suave, sin filtro digital"},
};

static Settings *settings(void)
{
    return &services.settings.settings;
}

const char *filter_brief(uint8_t filter)
{
    return tr(FILTERS[filter < DAC_FILTER_COUNT ? filter : 0].brief);
}

static int filter_count(const void *context)
{
    (void)context;
    return DAC_FILTER_COUNT;
}

static void filter_row(const void *context, int index, Row *row)
{
    (void)context;
    *row = row_blank(ROW_DOUBLE);
    text_copy(row->label, sizeof row->label, tr(FILTERS[index].name));
    text_copy(row->detail, sizeof row->detail, tr(FILTERS[index].effect));
    if (index == settings()->filter) {
        text_copy(row->value, sizeof row->value, tr("En uso"));
    }
}

static const ListModel MODEL = {filter_count, filter_row, NULL};

static void filter_enter(PageState *state)
{
    list_reset(&state->list, MODEL);
    list_jump(&state->list, MODEL, settings()->filter);
    state->list.top = 0;
}

static void filter_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    list_prepare(&view->list, &state->list, MODEL, area);
    text_copy(view->footer, sizeof view->footer, tr("OK lo aplica; el cambio es sutil"));
    view->position[0] = '\0';
}

static void filter_input(PageState *state, InputAction action)
{
    switch (action.kind) {
    case INPUT_TURN:
        list_turn(&state->list, MODEL, action.direction, false);
        break;
    case INPUT_OK:
        settings()->filter = (uint8_t)state->list.cursor;
        services_apply_settings();
        break;
    case INPUT_BACK:
        (void)nav_back();
        break;
    default:
        break;
    }
}

static void filter_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    chrome_header(canvas, tr("Filtro del DAC"), true);
    list_draw(&view->list, canvas);
    chrome_footer(canvas, view->footer, view->position);
}

const PageClass PAGE_FILTER = {filter_enter, filter_prepare, filter_input, filter_draw};
