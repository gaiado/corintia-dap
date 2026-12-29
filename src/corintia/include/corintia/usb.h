#pragma once

#include "app/app.h"
#include "core/strings.h"
#include "corintia/input.h"
#include "gfx/canvas.h"

/* Lo que el reproductor pregunta y hace al enchufarlo a un ordenador. La conexion USB la
 * lleva el motor; aqui solo esta la pantalla para elegir (cargar, archivos, tarjeta de
 * sonido) y que hace cada control mientras funciona como tarjeta de sonido. */
void usb_choice_open(const char *title, const StringId *options, int count, int current);
void usb_choice_input(InputAction action);
/* El numero de la opcion elegida, o -1 mientras no se ha elegido. */
int usb_choice_result(void);
/* Una vez por fotograma, antes de dibujar. */
void usb_choice_prepare(void);
void usb_choice_draw(Canvas *canvas);

/* Como tarjeta de sonido: rueda y Vol cambian el volumen del ordenador, OK pausa, mantener
 * Vol cambia de pista, Power sale y mantener Power apaga o enciende la pantalla. */
AppDacKey usb_dac_key(InputAction action);

/* El estado que el motor cuenta fuera del bucle de la aplicacion, a pantalla completa. */
void usb_status_show(const char *title, const char *message);
void usb_status_draw(Canvas *canvas);
