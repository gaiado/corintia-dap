#include "corintia/page.h"

#include <stddef.h>

typedef struct Level {
    const PageClass *page;
    PageState state;
} Level;

static struct {
    Level levels[NAV_DEPTH];
    int depth;
    Level sheet;
    PageView page_view;
    PageView sheet_view;
} nav;

static Level *top(void)
{
    return &nav.levels[nav.depth - 1];
}

static void enter(Level *level)
{
    if (level->page->enter != NULL) {
        level->page->enter(&level->state);
    }
}

void nav_start(const PageClass *home)
{
    nav.depth = 1;
    nav.sheet.page = NULL;
    nav.levels[0] = (Level){.page = home};
    enter(&nav.levels[0]);
}

void nav_push(const PageClass *page, PageState state)
{
    nav.sheet.page = NULL;
    if (nav.depth == NAV_DEPTH) {
        /* Pila llena: se olvida el nivel mas antiguo despues de Inicio. */
        for (int index = 1; index < NAV_DEPTH - 1; index++) {
            nav.levels[index] = nav.levels[index + 1];
        }
        nav.depth--;
    }
    nav.levels[nav.depth++] = (Level){page, state};
    enter(top());
}

bool nav_back(void)
{
    if (nav.sheet.page != NULL) {
        nav.sheet.page = NULL;
        return true;
    }
    if (nav.depth <= 1) {
        return false;
    }
    nav.depth--;
    return true;
}

bool nav_back_to(const PageClass *page)
{
    for (int level = nav.depth - 1; level >= 0; level--) {
        if (nav.levels[level].page == page) {
            nav.sheet.page = NULL;
            nav.depth = level + 1;
            return true;
        }
    }
    return false;
}

void nav_home(void)
{
    nav.sheet.page = NULL;
    nav.depth = 1;
}

void nav_open_sheet(const PageClass *sheet, PageState state)
{
    nav.sheet = (Level){sheet, state};
    enter(&nav.sheet);
}

void nav_close_sheet(void)
{
    nav.sheet.page = NULL;
}

bool nav_sheet_open(void)
{
    return nav.sheet.page != NULL;
}

PageState *nav_page_state(void)
{
    return &top()->state;
}

int nav_depth(void)
{
    return nav.depth;
}

bool nav_shows(const PageClass *page)
{
    return top()->page == page;
}

void nav_input(InputAction event)
{
    Level *level = nav.sheet.page != NULL ? &nav.sheet : top();
    level->page->input(&level->state, event);
}

void nav_prepare(void)
{
    top()->page->prepare(&top()->state, &nav.page_view);
    if (nav.sheet.page != NULL) {
        nav.sheet.page->prepare(&nav.sheet.state, &nav.sheet_view);
    }
}

void nav_draw(Canvas *canvas)
{
    top()->page->draw(&top()->state, &nav.page_view, canvas);
    if (nav.sheet.page != NULL) {
        nav.sheet.page->draw(&nav.sheet.state, &nav.sheet_view, canvas);
    }
}
