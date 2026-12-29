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
    bool usb_power;
    uint8_t battery_percent;
    uint16_t battery_millivolts;
    uint16_t dark_mhz; /* velocidad del procesador con la pantalla apagada; 0 = aun no */
    char clock[6];
} Status;

extern Services services;
extern Status status;

/* Los tramos del arranque, en orden; lo que la pantalla de arranque dice que esta pasando. */
typedef enum StartStep {
    START_CARD,     /* preparar los archivos de la tarjeta y leer los ajustes */
    START_LIBRARY,  /* abrir la biblioteca */
    START_PLAYBACK, /* recuperar lo ultimo que sonaba */
    START_STEP_COUNT
} StartStep;

/* Arranca los servicios. Llama a `show` justo antes de cada tramo, para que se vea. */
void services_start(void (*show)(StartStep step));
void services_step(void);
void services_stop(void);
void services_refresh_status(void);
/* Aplica y guarda los ajustes despues de cambiarlos. */
void services_apply_settings(void);
/* Los ajustes del motor como de fabrica, menos lo que no es una preferencia que se pueda
 * haber torcido: el idioma, el volumen y el modo de reproducir. */
void services_reset_settings(void);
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
