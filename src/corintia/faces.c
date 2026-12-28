#include "corintia/faces.h"

#include "core/resident.h"

/* Lo que Corintia guarda en la ventana que el motor reserva para las caras de Reproduciendo
 * de NeoDial, que aqui no se usan: la tabla con la que se quitan acentos y mayusculas para
 * buscar y para el indice de letras, y el lector de letras de canciones (lrc_reader.c).
 * Son 9 KB que asi no ocupan la ventana de codigo.
 *
 * El motor carga esa ventana cuando se le pide y la pierde al leer la tarjeta o al enchufar
 * por USB, asi que el programa nunca apunta a ella: pide la tabla cada vez con
 * corintia_fold_table, que la vuelve a cargar si hace falta. */
extern const FoldRun SORT_FOLD_RUNS[SORT_FOLD_RUN_COUNT] ECHO_NP_FACES_DATA;
extern const FoldText SORT_FOLD_TEXTS[SORT_FOLD_TEXT_COUNT] ECHO_NP_FACES_DATA;
extern const uint8_t SORT_FOLD_BYTES[] ECHO_NP_FACES_DATA;

#include "sort_fold_table.c"

ECHO_NP_FACES_ENTRY const CorintiaFaces NOW_PLAYING_FACES = {
    .magic = CORINTIA_FACES_MAGIC,
    .fold = {SORT_FOLD_RUNS, SORT_FOLD_RUN_COUNT, SORT_FOLD_TEXTS, SORT_FOLD_TEXT_COUNT,
             SORT_FOLD_BYTES},
    .read_lrc = corintia_lrc_read,
};
