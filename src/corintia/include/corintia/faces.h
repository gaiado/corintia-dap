#pragma once

#include <stdint.h>

#include "corintia/lrc.h"
#include "fold_table.h"

enum {
    CORINTIA_FACES_MAGIC = 0x464E5243 /* "CRNF" */
};

/* Lo primero que hay en la ventana de las caras; ver faces.c. */
typedef struct CorintiaFaces {
    uint32_t magic;
    FoldTable fold;
    void (*read_lrc)(Lrc *lrc, HalFile file); /* el lector de letras, lrc_reader.c */
} CorintiaFaces;

/* La tabla de plegado, cargandola si hace falta. NULL si ahora no se puede leer: entonces
 * las letras con acento se comparan tal cual hasta que vuelva a poderse. */
const FoldTable *corintia_fold_table(void);
