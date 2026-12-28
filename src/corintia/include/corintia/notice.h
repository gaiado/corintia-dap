#pragma once

#include <stdbool.h>

#include "gfx/canvas.h"

/* Avisos breves. Ocupan la zona del pie y nunca tapan el contenido. */
void notice_show(const char *text);
void notice_volume(void);
/* Quita el aviso que haya. */
void notice_clear(void);
/* Aviso de cola reemplazada; mientras se ve, mantener OK deshace. */
void notice_undo(void);
bool notice_offers_undo(void);
/* true mientras haya un aviso a la vista. */
bool notice_active(void);
void notice_draw(Canvas *canvas);
