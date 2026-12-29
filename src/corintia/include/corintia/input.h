#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "core/key_tracker.h"
#include "core/wheel_speed.h"
#include "hal/input.h"

/* Convierte las teclas del aparato en los gestos de Corintia.
 * Adaptado de src/neodial/input.c de NeoDial (GPL-3.0-or-later). */
enum {
    INPUT_POWER_HOLD_MS = 1000,
    INPUT_VOLUME_HOLD_MS = 700,
    /* Cuando mantener Vol no cambia de pista: lo que tarda en repetirse y cada cuanto. */
    INPUT_VOLUME_REPEAT_WAIT_MS = 400,
    INPUT_VOLUME_REPEAT_MS = 90,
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
    INPUT_ACTIONS,    /* mantener OK, seguir manteniendolo o toque de Power, segun se elija */
    INPUT_HOLDING,    /* OK lleva mantenido lo justo: soltar ahora es atras; seguir, acciones */
    INPUT_BACK,       /* toque de Power, o soltar OK tras mantenerlo (soft) */
    INPUT_POWER_MENU, /* mantener Power */
    INPUT_VOLUME,     /* toque de Vol+ o Vol-: direction 1 o -1 */
    INPUT_VOLUME_HOLD, /* mantener Vol+ o Vol- */
    INPUT_SCREEN_OFF   /* toque de Power cuando no es ni atras ni las acciones */
} InputKind;

typedef struct InputAction {
    InputKind kind;
    int direction;
    bool fast;
    bool soft; /* atras pedido con OK: no apaga la pantalla en Inicio */
    uint32_t time_ms;
} InputAction;

/* Lo que hace OK al mantenerlo y Power al tocarlo; lo elige el usuario (controls.h).
 * Con atras y acciones los dos en OK hay dos escalones: pasado hold_ms, soltar es atras;
 * pasado wait_ms sin soltar, salen las acciones. Con uno solo en OK, sale al llegar a
 * hold_ms sin esperar a soltar, y el otro va en el toque de Power. */
typedef struct InputGestures {
    bool back_on_hold;
    bool actions_on_hold;
    uint16_t hold_ms;
    uint16_t wait_ms;
    uint8_t power_tap; /* el InputKind del toque de Power */
    /* Mantener Vol: true cambia de pista; false repite el paso de volumen, que entonces
     * se da al pulsar y no al soltar. */
    bool volume_skips;
} InputGestures;

typedef struct Input {
    KeyTracker keys;
    WheelSpeed wheel;
    bool side_down;
    bool side_held;
    int side_direction;
    uint32_t side_down_ms; /* cuando se pulso o, si repite, cuando toca el paso siguiente */
    InputGestures gestures;
    bool ok_down;
    uint8_t ok_stage; /* escalones ya anunciados mientras OK sigue pulsado */
    uint32_t ok_down_ms;
    InputAction pending[INPUT_PENDING];
    int pending_count;
} Input;

void input_init(Input *input);
/* Si el giro rapido salta con menos pasos seguidos. */
void input_set_easy_fast(Input *input, bool easy);
void input_set_gestures(Input *input, InputGestures gestures);
void input_key(Input *input, HalKeyTransition transition);
void input_update(Input *input, uint32_t now_ms);
bool input_next(Input *input, InputAction *action);
