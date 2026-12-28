#include <stddef.h>

#include "corintia/build_info.h"
#include "corintia/chrome.h"
#include "corintia/lang.h"
#include "corintia/page.h"
#include "corintia/services.h"
#include "corintia/text.h"
#include "corintia/theme.h"

/* Acerca de: que version es esta, de que codigo sale y sobre que motor corre. Es lo que
 * hay que decir al contar un fallo. La fecha es la del ultimo cambio del codigo, no la de
 * la compilacion: dos imagenes del mismo codigo dicen lo mismo. Un `+` tras la compilacion
 * avisa de que habia cambios sin guardar. */
typedef enum AboutRow {
    ABOUT_VERSION,
    ABOUT_BUILD,
    ABOUT_DATE,
    ABOUT_ENGINE,
    ABOUT_ENGINE_BUILD,
    ABOUT_DEVICE,
    ABOUT_DAC,
    ABOUT_LIBRARY,
    ABOUT_LICENCE,
    ABOUT_ROW_COUNT
} AboutRow;

static const char *const NAMES[ABOUT_ROW_COUNT] = {
    "Corintia", "Compilación", "Fecha",      "Motor",   "Compilación del motor",
    "Aparato",  "DAC",         "Biblioteca", "Licencia"};

static const char *const VALUES[ABOUT_ROW_COUNT] = {[ABOUT_VERSION] = CORINTIA_VERSION,
                                                    [ABOUT_BUILD] = CORINTIA_BUILD,
                                                    [ABOUT_DATE] = CORINTIA_BUILD_DATE,
                                                    [ABOUT_ENGINE] =
                                                        "NeoDial " CORINTIA_ENGINE_VERSION,
                                                    [ABOUT_ENGINE_BUILD] = CORINTIA_ENGINE_BUILD,
                                                    [ABOUT_DEVICE] = "Fosi DAP Neo",
                                                    [ABOUT_DAC] = "CS43198",
                                                    [ABOUT_LICENCE] = "GPL-3.0"};

static int about_count(const void *context)
{
    (void)context;
    return ABOUT_ROW_COUNT;
}

static void about_row(const void *context, int index, Row *row)
{
    (void)context;
    *row = row_blank(ROW_SIMPLE);
    row->divider = index == ABOUT_ENGINE || index == ABOUT_DEVICE;
    /* Los nombres propios (Corintia, DAC) no se traducen: `tr` los devuelve tal cual. */
    text_copy(row->label, sizeof row->label, tr(NAMES[index]));
    if (index == ABOUT_LIBRARY) {
        text_count(row->value, sizeof row->value, library_total(LIBRARY_TRACKS), tr("pista"),
                   tr("pistas"));
    } else {
        text_copy(row->value, sizeof row->value, VALUES[index]);
    }
}

static const ListModel MODEL = {about_count, about_row, NULL};

static void about_enter(PageState *state)
{
    list_reset(&state->list, MODEL);
}

static void about_prepare(PageState *state, PageView *view)
{
    Rect area = {0, CONTENT_TOP, SCREEN_WIDTH, CONTENT_HEIGHT};
    list_prepare(&view->list, &state->list, MODEL, area);
    view->footer[0] = '\0';
    view->position[0] = '\0';
}

static void about_input(PageState *state, InputAction action)
{
    switch (action.kind) {
    case INPUT_TURN:
        list_turn(&state->list, MODEL, action.direction, false);
        break;
    case INPUT_BACK:
        (void)nav_back();
        break;
    default:
        break;
    }
}

static void about_draw(const PageState *state, const PageView *view, Canvas *canvas)
{
    (void)state;
    chrome_header(canvas, tr("Acerca de"), true);
    list_draw(&view->list, canvas);
    chrome_footer(canvas, view->footer, view->position);
}

const PageClass PAGE_ABOUT = {about_enter, about_prepare, about_input, about_draw};
