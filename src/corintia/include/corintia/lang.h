#pragma once

#include <stdbool.h>

/* Idioma de la interfaz. Los textos se escriben en espanol en el codigo y se pasan por
 * tr(): en espanol los devuelve tal cual; en ingles busca su traduccion en la tabla generada
 * por tools/build_strings.py (assets/strings_en.json) y, si falta, deja el espanol. */
const char *tr(const char *spanish);
void lang_use_english(bool english);
bool lang_is_english(void);

typedef struct Translation {
    const char *spanish;
    const char *english;
} Translation;

/* Ordenada por el texto en espanol, byte a byte. */
extern const Translation TRANSLATIONS[];
extern const int TRANSLATION_COUNT;
