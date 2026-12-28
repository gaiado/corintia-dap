#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "core/key_tracker.h"
#include "core/wheel_speed.h"
#include "hal/input.h"

/* Convierte las teclas del aparato en los gestos de Corintia.
 * Adaptado de src/neodial/input.c de NeoDial (GPL-3.0-or-later). */
enum {
    INPUT_OK_HOLD_MS = 400, /* mantener OK: atras (una mano) o acciones (clasico) */
    /* Seguir manteniendo OK: acciones (una mano). Lejos del primer escalon a proposito:
     * entre los dos queda mas de un segundo para soltar y volver atras sin apuntar. */
    INPUT_OK_LONG_MS = 1800,
    INPUT_OK_QUICK_LONG_MS = 1100, /* lo mismo con la opcion de acciones mas rapidas */
    INPUT_POWER_HOLD_MS = 1000,
    INPUT_VOLUME_HOLD_MS = 700,
    /* Giro rapido: tantos pasos seguidos dentro de la ventana. De fabrica hace falta
     * sostener la velocidad un tercio de vuelta; un aceleron corto no cuenta. */
    INPUT_FAST_CLICKS = 8,
    INPUT_FAST_WINDOW_MS = 450,
    INPUT_EASY_FAST_CLICKS = 5, /* con la opcion de giro rapido facil */
    INPUT_EASY_FAST_WINDOW_MS = 350,
    INPUT_PENDING = 4
};

typedef enum InputKind {
    INPUT_TURN,       /* rueda: direction -1 o 1; fast si se gira rapido */
    INPUT_OK,         /* abrir o reproducir */
    INPUT_ACTIONS,    /* mantener OK (clasico) o seguir manteniendolo (una mano) */
    INPUT_HOLDING,    /* una mano: OK lleva mantenido lo justo; soltar ahora es atras */
    INPUT_BACK,       /* toque de Power, o soltar OK tras mantenerlo (soft) */
    INPUT_POWER_MENU, /* mantener Power */
    INPUT_VOLUME,     /* toque de Vol+ o Vol-: direction 1 o -1 */
    INPUT_VOLUME_HOLD /* mantener Vol+ o Vol- */
} InputKind;

typedef struct InputAction {
    InputKind kind;
    int direction;
    bool fast;
    bool soft; /* atras pedido con OK: no apaga la pantalla en Inicio */
    uint32_t time_ms;
} InputAction;

typedef struct Input {
    KeyTracker keys;
    WheelSpeed wheel;
    bool side_down;
    bool side_held;
    int side_direction;
    uint32_t side_down_ms;
    bool one_hand;
    bool ok_down;
    uint16_t ok_long_ms;
    uint8_t ok_stage; /* escalones ya anunciados mientras OK sigue pulsado */
    uint32_t ok_down_ms;
    InputAction pending[INPUT_PENDING];
    int pending_count;
} Input;

void input_init(Input *input);
/* Si el giro rapido salta con menos pasos seguidos. */
void input_set_easy_fast(Input *input, bool easy);
/* Una mano: mantener OK es atras y seguir manteniendolo, acciones. Si no, mantener OK es
 * acciones y atras solo esta en Power. */
void input_set_one_hand(Input *input, bool one_hand);
/* Si las acciones salen manteniendo OK menos tiempo (y queda menos margen para atras). */
void input_set_quick_actions(Input *input, bool quick);
void input_key(Input *input, HalKeyTransition transition);
void input_update(Input *input, uint32_t now_ms);
bool input_next(Input *input, InputAction *action);
