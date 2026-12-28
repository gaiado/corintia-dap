#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "core/key_tracker.h"
#include "core/wheel_speed.h"
#include "hal/input.h"

/* Convierte las teclas del aparato en los gestos de Corintia.
 * Adaptado de src/neodial/input.c de NeoDial (GPL-3.0-or-later). */
enum {
    INPUT_OK_HOLD_MS = 450,
    INPUT_POWER_HOLD_MS = 1000,
    INPUT_VOLUME_HOLD_MS = 700,
    INPUT_FAST_CLICKS = 5,      /* pasos seguidos que cuentan como giro rapido */
    INPUT_EASY_FAST_CLICKS = 3, /* lo mismo con la opcion de giro rapido facil */
    INPUT_FAST_WINDOW_MS = 350,
    INPUT_PENDING = 4
};

typedef enum InputKind {
    INPUT_TURN,       /* rueda: direction -1 o 1; fast si se gira rapido */
    INPUT_OK,         /* abrir o reproducir */
    INPUT_ACTIONS,    /* mantener OK */
    INPUT_BACK,       /* toque de Power */
    INPUT_POWER_MENU, /* mantener Power */
    INPUT_VOLUME,     /* toque de Vol+ o Vol-: direction 1 o -1 */
    INPUT_VOLUME_HOLD /* mantener Vol+ o Vol- */
} InputKind;

typedef struct InputAction {
    InputKind kind;
    int direction;
    bool fast;
    uint32_t time_ms;
} InputAction;

typedef struct Input {
    KeyTracker keys;
    WheelSpeed wheel;
    bool side_down;
    bool side_held;
    int side_direction;
    uint32_t side_down_ms;
    InputAction pending[INPUT_PENDING];
    int pending_count;
} Input;

void input_init(Input *input);
/* Cuantos pasos de rueda seguidos hacen falta para que el giro cuente como rapido. */
void input_set_fast_clicks(Input *input, uint8_t clicks);
void input_key(Input *input, HalKeyTransition transition);
void input_update(Input *input, uint32_t now_ms);
bool input_next(Input *input, InputAction *action);
