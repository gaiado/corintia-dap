#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "engine/bluetooth_link.h"
#include "engine/clock_store.h"
#include "engine/cover_cache.h"
#include "engine/equalizer_store.h"
#include "engine/favorites_store.h"
#include "engine/library_store.h"
#include "engine/player.h"
#include "engine/settings_store.h"

/* Lo que Corintia usa del motor: ajustes, reloj, biblioteca, reproductor y caratulas.
 * Las paginas no hablan con el motor por otro camino. */
typedef struct Services {
    uint32_t now_ms;
    SettingsStore settings;
    ClockStore clock;
    EqualizerStore equalizer;
    LibraryStore library;
    Player player;
    CoverCache covers;
    FavoritesStore favorites;
    BluetoothLink bluetooth;
} Services;

/* Lo que la cabecera muestra en todas las paginas; se lee una vez por fotograma. */
typedef struct Status {
    PlayerStatus playback;
    bool bluetooth;
    bool battery_known;
    bool charging;
    uint8_t battery_percent;
    char clock[6];
} Status;

extern Services services;
extern Status status;

void services_start(void);
void services_step(void);
void services_stop(void);
void services_refresh_status(void);
/* Aplica y guarda los ajustes despues de cambiarlos. */
void services_apply_settings(void);
/* Vuelve a leer la tarjeta. Cierra la biblioteca; despues hay que llamar a services_start. */
/* Velocidad del procesador. El aparato arranca despacio y el audio la sube al sonar; sin
 * musica hay que pedirla: rapida con la pantalla encendida o al leer la tarjeta, lenta a
 * oscuras. Mientras suena algo manda el audio y no se toca. */
void services_use_clock(bool fast);
void services_rescan(void (*tracks)(uint32_t files, uint32_t tracks),
                     void (*covers)(uint32_t done, uint32_t total));

static inline const Library *library(void)
{
    return &services.library.library;
}

static inline uint32_t library_total(LibrarySection section)
{
    return services.library.available ? library_count(library(), section) : 0;
}
