#pragma once

#include <stddef.h>

#include "gfx/canvas.h"

/* Cabecera y pie, iguales en todas las paginas. */

/* Cabecera: flecha de atras si `back`, titulo (o la hora si `title` es NULL), los iconos de
 * lo que esta activo y la bateria. */
void chrome_header(Canvas *canvas, const char *title, bool back);
/* Solo la bateria y los iconos de estado, en su sitio de la cabecera pero sin barra. */
void chrome_status(Canvas *canvas);
/* Pie: detalles a la izquierda, posicion a la derecha. Cualquiera puede ser NULL. */
void chrome_footer(Canvas *canvas, const char *left, const char *right);
/* Escribe "posicion / total" para el pie. */
void chrome_position(char *text, size_t capacity, int position, int total);
