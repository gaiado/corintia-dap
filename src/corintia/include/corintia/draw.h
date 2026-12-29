#pragma once

#include "corintia/icons.h"
#include "gfx/canvas.h"
#include "gfx/font.h"
#include "gfx/image.h"

/* Primitivas de dibujo. En todas, `top` es el borde superior de la linea de texto. */
enum {
    REPEAT_ONE_EXTRA = 5 /* lo que el 1 de «repetir una pista» sobresale del icono */
};

/* El icono de repetir; con `one`, lleva un 1 arriba a la derecha: repetir una pista. */
void draw_repeat_icon(Canvas *canvas, int x, int y, Color color, bool one);
void draw_text(Canvas *canvas, const Font *font, Color color, int x, int top, const char *text);
void draw_text_right(Canvas *canvas, const Font *font, Color color, int right, int top,
                     const char *text);
void draw_text_centred(Canvas *canvas, const Font *font, Color color, int centre, int top,
                       const char *text);
/* Dibuja el texto en `width` pixeles como maximo; si no cabe, lo corta con puntos suspensivos. */
void draw_text_fit(Canvas *canvas, const Font *font, Color color, int x, int top, int width,
                   const char *text);
/* Borde superior que centra una linea de `font` en una franja de `height` pixeles. */
int draw_centred_top(const Font *font, int top, int height);

void draw_icon(Canvas *canvas, IconId icon, int x, int y, Color color);
void draw_selection(Canvas *canvas, Rect area);
void draw_scrim(Canvas *canvas, Rect area);
void draw_divider(Canvas *canvas, int x, int y, int width);
/* Barra de progreso: `part` de `whole`. */
void draw_progress(Canvas *canvas, Rect area, uint32_t part, uint32_t whole, Color color);
/* Barra de avance con tirador redondo en el punto donde va. */
void draw_progress_knob(Canvas *canvas, Rect area, uint32_t part, uint32_t whole, Color color);
void draw_battery(Canvas *canvas, int x, int y, int percent, bool charging);
void draw_image(Canvas *canvas, Image image, Rect area);
/* Como draw_image, pero mezclando los pixeles vecinos: para ampliar una caratula sin que
 * se vean los cuadros. */
void draw_image_smooth(Canvas *canvas, Image image, Rect area);
void draw_cover_placeholder(Canvas *canvas, Rect area);
/* Mensaje centrado en la zona de contenido, para listas vacias. */
void draw_empty(Canvas *canvas, const char *message);
