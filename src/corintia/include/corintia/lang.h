#pragma once

#include <stdint.h>

/* Idioma de la interfaz. Los textos se escriben en espanol en el codigo y se pasan por
 * tr(): en espanol los devuelve tal cual; en otro idioma busca su traduccion en el paquete
 * que el aparato tiene cargado y, si falta, deja el espanol.
 *
 * Cada idioma es un paquete de la imagen (assets/lang, de tools/build_strings.py): el del
 * motor, con los textos que el motor ensena por su cuenta, seguido del bloque de Corintia.
 * Lo que tr() devuelve vale hasta que se cambia de idioma: no se guarda de un idioma a otro. */
const char *tr(const char *spanish);

/* Cuantos idiomas se ofrecen, y el nombre de cada uno en su propio idioma. */
int lang_count(void);
const char *lang_name(int index);
/* El que esta en uso, como puesto en esa lista. */
int lang_index(void);
/* Lo deja elegido en los ajustes y lo carga. */
void lang_choose(int index);
/* Carga el idioma de los ajustes. */
void lang_load(void);

/* Los textos de la interfaz, ordenados byte a byte: el puesto de cada uno es el de su
 * traduccion en el paquete. */
extern const char *const LANG_KEYS[];
extern const int LANG_KEY_COUNT;
