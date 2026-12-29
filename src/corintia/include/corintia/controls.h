#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "corintia/input.h"

/* Que gesto vuelve atras y cual abre las acciones, y cuanto hay que mantener OK.
 *
 * Lo que nunca cambia es lo que hace falta para llegar hasta aqui y deshacer una mala
 * eleccion: la rueda mueve, un toque de OK abre y mantener Power da el menu de energia.
 * Atras y acciones se reparten entre «mantener OK» y «toque de Power», y nunca se quedan
 * los dos en Power: asi no hay combinacion que deje el aparato sin atras. Las acciones
 * ademas se pueden quitar, pero solo con atras en OK.
 *
 * El toque de Power que no se lleva ni atras ni las acciones apaga la pantalla. */
typedef enum ControlGesture {
    CONTROL_HOLD_OK, /* de fabrica para los dos: soltar es atras y seguir, las acciones */
    CONTROL_POWER,
    CONTROL_NONE, /* solo las acciones: no hay menu de acciones en las listas */
    CONTROL_GESTURE_COUNT
} ControlGesture;

enum {
    CONTROL_TIME_COUNT = 3
};

/* Lo que hace la rueda en Reproduciendo. OK pausa en todos menos en el primero, donde
 * hace lo que este resaltado en la barra (que en reposo es pausar). */
typedef enum ControlWheel {
    CONTROL_WHEEL_ACTIONS, /* de fabrica: recorre la barra de acciones */
    CONTROL_WHEEL_SEEK,    /* avanza o retrocede dentro de la pista */
    CONTROL_WHEEL_SKIP,    /* pista siguiente o anterior */
    CONTROL_WHEEL_QUEUE,   /* abre la lista de lo que suena */
    CONTROL_WHEEL_COUNT
} ControlWheel;

ControlGesture controls_back(void);
ControlGesture controls_actions(void);
/* true si los dos van en OK: atras al soltar y acciones al seguir manteniendo. */
bool controls_ladder(void);
/* Pasan el gesto al otro valor. Si los dos fueran a quedar en Power, el otro vuelve a OK
 * y devuelven true para que se avise. */
bool controls_switch_back(void);
bool controls_switch_actions(void);
void controls_next_hold_time(void);
void controls_next_actions_wait(void);
ControlWheel controls_playing_wheel(void);
void controls_next_playing_wheel(void);
const char *controls_playing_wheel_name(void);
const char *controls_gesture_name(ControlGesture gesture);
const char *controls_hold_time_name(void);
const char *controls_actions_wait_name(void);
/* «Manten OK: <que>» o «Power: <que>», segun donde esten las acciones. Sin acciones es
 * Power: quitar una favorita u olvidar un dispositivo no tienen otro sitio. */
void controls_actions_hint(char *text, size_t capacity, const char *what);
/* Lleva lo elegido a la entrada. */
void controls_apply(Input *input);

/* El volumen mas alto que se deja poner, en la escala del reproductor. */
uint8_t controls_volume_limit(void);
/* Pasa al limite siguiente y, si sonaba por encima, baja el volumen hasta el. */
void controls_next_volume_limit(void);
