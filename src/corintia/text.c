#include "corintia/text.h"

#include "core/string_builder.h"
#include "gfx/text.h"

void text_copy(char *target, size_t capacity, const char *source)
{
    StringBuilder builder = string_builder_make(target, capacity);
    string_builder_append(&builder, source);
}

void text_count(char *target, size_t capacity, uint32_t count, const char *one, const char *many)
{
    StringBuilder builder = string_builder_make(target, capacity);
    string_builder_append_unsigned(&builder, count);
    string_builder_append_char(&builder, ' ');
    string_builder_append(&builder, count == 1 ? one : many);
}

int text_compare_prefix(const char *left, const char *right, size_t length)
{
    const unsigned char *a = (const unsigned char *)left;
    const unsigned char *b = (const unsigned char *)right;
    for (; length > 0; length--, a++, b++) {
        if (*a != *b || *a == '\0') {
            return (int)*a - (int)*b;
        }
    }
    return 0;
}

int text_compare(const char *left, const char *right)
{
    return text_compare_prefix(left, right, (size_t)-1);
}

/* Parte `text` en renglones que quepan en `width`, cortando si puede tras un espacio o una
 * barra. Lo que no quepa en el ultimo renglon se queda fuera: `draw_text_fit` lo acorta. */
void text_wrap(const Font *font, const char *text, int width, char lines[][TEXT_LINE_BYTES],
               int count)
{
    for (int line = 0; line < count; line++) {
        size_t length = 0;
        size_t fits = 0;
        size_t good = 0;
        lines[line][0] = '\0';
        while (text[length] != '\0' && length < TEXT_LINE_BYTES - 1) {
            size_t next = length + 1;
            while (((uint8_t)text[next] & 0xC0u) == 0x80u) {
                next++;
            }
            if (next > TEXT_LINE_BYTES - 1) {
                break;
            }
            __builtin_memcpy(lines[line], text, next);
            lines[line][next] = '\0';
            if (line + 1 < count && text_width(font, lines[line]) > width) {
                break;
            }
            length = next;
            fits = length;
            if (text[length - 1] == ' ' || text[length - 1] == '/') {
                good = length;
            }
        }
        if (text[length] == '\0' || line + 1 == count) {
            __builtin_memcpy(lines[line], text, length);
            lines[line][length] = '\0';
            text += length;
            if (line + 1 == count && *text != '\0') {
                /* Queda texto: el ultimo renglon se lleva el resto que le quepa y
                 * `draw_text_fit` pone los puntos. */
                size_t rest = 0;
                while (text[rest] != '\0' && length + rest < TEXT_LINE_BYTES - 1) {
                    rest++;
                }
                while (rest > 0 && ((uint8_t)text[rest] & 0xC0u) == 0x80u) {
                    rest--;
                }
                __builtin_memcpy(lines[line] + length, text, rest);
                lines[line][length + rest] = '\0';
                text += rest;
            }
            continue;
        }
        size_t cut = good > 0 ? good : fits;
        __builtin_memcpy(lines[line], text, cut);
        lines[line][cut] = '\0';
        text += cut;
    }
}
