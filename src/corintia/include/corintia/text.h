#pragma once

#include <stddef.h>
#include <stdint.h>

/* Utilidades de texto para filas y pies. */
void text_copy(char *target, size_t capacity, const char *source);
/* "12 pistas" o "1 pista": elige singular o plural segun `count`. */
void text_count(char *target, size_t capacity, uint32_t count, const char *one, const char *many);
/* Compara byte a byte, como strcmp y strncmp: el firmware no lleva biblioteca de C. */
int text_compare(const char *left, const char *right);
int text_compare_prefix(const char *left, const char *right, size_t length);
