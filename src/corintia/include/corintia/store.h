#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "library/library_browse.h"

/* Lo que Corintia recuerda por su cuenta, en un archivo propio de la tarjeta: si ya se dio
 * la bienvenida, lo anclado a Inicio y los ultimos albumes escuchados. Anclados y
 * recientes apuntan a posiciones de la biblioteca, asi que se olvidan cuando esta cambia. */
enum {
    STORE_PIN_CAPACITY = 3,
    STORE_RECENT_CAPACITY = 20
};

typedef struct Store {
    bool welcomed;
    uint8_t pin_count;
    uint8_t recent_count;
    BrowseQuery pins[STORE_PIN_CAPACITY];
    uint16_t recents[STORE_RECENT_CAPACITY];
} Store;

extern Store store;

void store_load(void);
void store_set_welcomed(void);
bool store_pinned(BrowseQuery list);
/* Ancla o desancla; false si ya no cabe ninguno mas. */
bool store_toggle_pin(BrowseQuery list);
/* Pone el album el primero de los recientes. */
void store_note_album(uint16_t album);
