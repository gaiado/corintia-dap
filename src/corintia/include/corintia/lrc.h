#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "hal/storage.h"

/* La letra de la pista que suena: el archivo .lrc que haya junto a ella, con el mismo
 * nombre. Con tiempos («[01:23.45]texto») sigue a la musica; sin ellos avanza repartida
 * por la duracion. */
enum {
    LRC_LINES = 120,
    LRC_TEXT_BYTES = 3072,
    LRC_NONE = -1
};

typedef struct Lrc {
    uint32_t times_ms[LRC_LINES];
    uint16_t texts[LRC_LINES]; /* donde empieza cada renglon en `text` */
    char text[LRC_TEXT_BYTES];
    uint16_t count;
    uint16_t text_used;
    bool timed;
} Lrc;

/* Lee el archivo abierto. Vive fuera de la ventana de codigo (lrc_reader.c). */
void corintia_lrc_read(Lrc *lrc, HalFile file);

/* Deja cargada la letra de esta pista; no hace nada si ya lo esta. */
void lrc_use(uint16_t track);
bool lrc_any(void);
/* El renglon que toca en este momento, o LRC_NONE antes del primero. */
int lrc_current(uint32_t position_ms, uint32_t duration_ms);
/* El renglon `index`; vacio si no existe. */
const char *lrc_line(int index);
