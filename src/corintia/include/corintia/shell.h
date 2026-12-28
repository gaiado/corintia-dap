#pragma once

#include <stdbool.h>
#include <stdint.h>

/* Lo que las paginas pueden pedir a la aplicacion. */
void shell_screen_off(void);
void shell_power_off(void);
/* Guarda el estado y reinicia el aparato, tras un instante para que se vea el aviso. */
void shell_restart(void);
void shell_rescan(void);
/* Aplica las preferencias de la interfaz (store.options) despues de cambiarlas. */
void shell_apply_options(void);

/* Apagado programado: por tiempo o al acabar la pista que suena. */
void shell_sleep_timer_next(void);  /* No, 15, 30, 60, 90 minutos y vuelta a No */
uint32_t shell_sleep_minutes(void); /* minutos que faltan, redondeados hacia arriba; 0 = no */
void shell_off_after_track(bool on);
bool shell_off_after_track_on(void);
