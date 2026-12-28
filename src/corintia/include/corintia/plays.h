#pragma once

#include <stdint.h>

/* Cuantas veces se ha escuchado cada pista, para «Mas escuchadas». Se guarda en la tarjeta
 * por nombre de archivo, asi que sobrevive a volver a leer la musica. */
enum {
    PLAYS_TOP_CAPACITY = 50
};

extern const char PLAYS_PATH[];
enum {
    PLAYS_FILE_SIZE = 512 + 512 * 64 /* la marca y 512 ventanas de 8 casillas de 8 bytes */
};

/* Una escucha mas de esta pista. */
void plays_note(uint16_t track);
/* Las mas escuchadas, de mas a menos, con sus veces. Devuelve cuantas hay. */
int plays_top(uint16_t *tracks, uint16_t *plays, int capacity);
