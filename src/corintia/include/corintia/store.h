#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "library/library_browse.h"

/* Lo que Corintia recuerda por su cuenta, en un archivo propio de la tarjeta: si ya se dio
 * la bienvenida, lo anclado a Inicio, los ultimos albumes escuchados y las pistas
 * favoritas. Todos menos la bienvenida apuntan a posiciones de la biblioteca, asi que se olvidan
 * cuando esta cambia. */
enum {
    STORE_PIN_CAPACITY = 3,
    STORE_RECENT_CAPACITY = 20,
    STORE_TRACK_CAPACITY = 64
};

/* Preferencias de la interfaz que el motor no guarda. */
typedef enum StoreOption {
    STORE_WRAP_LISTS,          /* el cursor da la vuelta en los extremos */
    STORE_LIST_COVERS,         /* caratulas en las filas de las listas */
    STORE_REST_SCREEN,         /* al encender la pantalla, la hora y lo que suena */
    STORE_FAST_INDEX,          /* girar rapido abre el indice de letras */
    STORE_OK_PAUSES_ASLEEP,    /* con la pantalla apagada, OK pausa sin encenderla */
    STORE_EASY_FAST_SPIN,      /* el giro rapido salta con menos pasos de rueda */
    STORE_WHEEL_LOCKED_ASLEEP, /* con la pantalla apagada, la rueda no hace nada */
    STORE_ONE_HAND,            /* mantener OK es atras; seguir manteniendolo, acciones */
    STORE_QUICK_ACTIONS,       /* las acciones salen manteniendo OK menos tiempo */
    STORE_OPTION_COUNT
} StoreOption;

typedef struct Store {
    bool welcomed;
    bool options[STORE_OPTION_COUNT];
    uint8_t pin_count;
    uint8_t recent_count;
    BrowseQuery pins[STORE_PIN_CAPACITY];
    uint16_t recents[STORE_RECENT_CAPACITY];
    uint8_t track_count;
    uint16_t tracks[STORE_TRACK_CAPACITY];
} Store;

extern Store store;

void store_load(void);
void store_set_welcomed(void);
void store_toggle_option(StoreOption option);
bool store_pinned(BrowseQuery list);
/* Ancla o desancla; false si ya no cabe ninguno mas. */
bool store_toggle_pin(BrowseQuery list);
/* Pone el album el primero de los recientes. */
void store_note_album(uint16_t album);
bool store_track_favorite(uint16_t track);
/* Marca o desmarca la pista como favorita; false si ya no cabe ninguna mas. */
bool store_toggle_track(uint16_t track);
