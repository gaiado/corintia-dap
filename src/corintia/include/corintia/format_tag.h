#pragma once

#include <stdbool.h>

#include "gfx/canvas.h"
#include "hal/audio.h"

/* La etiqueta del formato de sonido: una sola pieza en segmentos, como la placa de un
 * equipo. El primero, relleno, dice el formato; los otros, los bits (o la tasa de bits, si
 * el formato pierde) y la frecuencia. El color dice la calidad: dorado alta resolucion,
 * verde sin perdida, gris con perdida. */
enum {
    FORMAT_TAG_HEIGHT = 17
};

/* Pinta la etiqueta con su borde izquierdo en `x`, o el derecho si `right`. No pinta nada
 * si el formato no se conoce. */
void format_tag_draw(Canvas *canvas, int x, int top, HalAudioFormat format, bool right);
