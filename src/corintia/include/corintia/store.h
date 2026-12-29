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
    STORE_BAR_PERCENT,         /* barra superior: la bateria tambien en numero */
    STORE_BAR_CLOCK,           /* barra superior: la hora, en las paginas con titulo */
    STORE_BAR_PLAYBACK,        /* barra superior: iconos de reproduccion, aleatorio y repetir */
    STORE_LYRICS,              /* Reproduciendo: la letra en vez de la caratula, si la hay */
    STORE_VOLUME_SKIPS,        /* mantener Vol cambia de pista; si no, sigue subiendo o bajando */
    STORE_OPTION_COUNT
} StoreOption;

/* Preferencias con mas de dos valores. Cada una guarda un numero pequeno; cual es el de
 * fabrica lo dice store.c. Lo que significan esta en controls.h. */
typedef enum StoreChoice {
    STORE_BACK_GESTURE,
    STORE_ACTIONS_GESTURE,
    STORE_HOLD_TIME,
    STORE_ACTIONS_WAIT,
    STORE_PLAYING_WHEEL, /* que hace la rueda en Reproduciendo */
    STORE_VOLUME_LIMIT,  /* hasta donde deja subir el volumen */
    STORE_CHOICE_COUNT
} StoreChoice;

typedef struct Store {
    bool welcomed;
    bool options[STORE_OPTION_COUNT];
    uint8_t choices[STORE_CHOICE_COUNT];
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
/* El asistente del primer arranque vuelve a salir. */
void store_forget_welcome(void);
/* Opciones y elecciones como de fabrica. Anclados, recientes y favoritas no se tocan. */
void store_reset_preferences(void);
void store_toggle_option(StoreOption option);
void store_set_choice(StoreChoice choice, uint8_t value);
bool store_pinned(BrowseQuery list);
/* Ancla o desancla; false si ya no cabe ninguno mas. */
bool store_toggle_pin(BrowseQuery list);
/* Pone el album el primero de los recientes. */
void store_note_album(uint16_t album);
/* La clave de una pista: sale del nombre de su archivo, no de su posicion. 0 si no hay. */
uint32_t store_track_key(uint16_t track);
bool store_track_favorite(uint16_t track);
/* Marca o desmarca la pista como favorita; false si ya no cabe ninguna mas. */
bool store_toggle_track(uint16_t track);
