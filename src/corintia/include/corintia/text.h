#pragma once

#include <stddef.h>
#include <stdint.h>

#include "gfx/font.h"

enum {
    TEXT_LINE_BYTES = 64 /* lo que cabe en un renglon de `text_wrap` */
};

/* Utilidades de texto para filas y pies. */
void text_copy(char *target, size_t capacity, const char *source);
/* "12 pistas" o "1 pista": elige singular o plural segun `count`. */
void text_count(char *target, size_t capacity, uint32_t count, const char *one, const char *many);
/* Compara byte a byte, como strcmp y strncmp: el firmware no lleva biblioteca de C. */
int text_compare(const char *left, const char *right);
int text_compare_prefix(const char *left, const char *right, size_t length);
/* Parte `text` en `count` renglones que quepan en `width`, cortando si puede tras un espacio
 * o una barra. Lo que no quepa en el ultimo se queda en el: `draw_text_fit` lo acorta. */
void text_wrap(const Font *font, const char *text, int width, char lines[][TEXT_LINE_BYTES],
               int count);
