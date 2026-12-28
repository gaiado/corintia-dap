#pragma once

#include "corintia/page.h"

/* Hoja con lista: un panel anclado abajo, con titulo y hasta SHEET_MAX_ROWS filas. */
enum {
    SHEET_MAX_ROWS = 9
};

void sheet_prepare(PageView *view, ListView *list, ListModel model, const char *title);
void sheet_draw(const PageView *view, Canvas *canvas);
