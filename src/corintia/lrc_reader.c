#include <stddef.h>

#include "core/resident.h"
#include "corintia/lrc.h"
#include "hal/audio.h"

/* El lector de letras. En el aparato va en la ventana de las caras (ver faces.c), que tiene
 * sitio de sobra, y no en la de codigo: por eso cada funcion lleva ECHO_NP_FACES_CODE y solo
 * se llega a el por el puntero de esa ventana. */
enum {
    LINE_BYTES = 256,
    CHUNK_BYTES = 256,
    TAGS_MOST = 8,         /* tiempos en un mismo renglon: un estribillo que se repite */
    READ_MOST = 64 * 1024, /* de un archivo mayor solo se lee el principio */
    MS_PER_SECOND = 1000,
    SECONDS_PER_MINUTE = 60
};

ECHO_NP_FACES_CODE static bool is_digit(char letter)
{
    return letter >= '0' && letter <= '9';
}

ECHO_NP_FACES_CODE static const char *number(const char *at, uint32_t *value)
{
    *value = 0;
    while (is_digit(*at)) {
        *value = *value * 10 + (uint32_t)(*at - '0');
        at++;
    }
    return at;
}

/* Lee «[mm:ss.cc]» (o con milesimas, o sin decimales). Devuelve lo que sigue, o NULL si
 * eso no es un tiempo. */
ECHO_NP_FACES_CODE static const char *time_tag(const char *at, uint32_t *time_ms)
{
    uint32_t minutes;
    uint32_t seconds;
    uint32_t fraction_ms = 0;
    if (!is_digit(at[1])) {
        return NULL;
    }
    at = number(at + 1, &minutes);
    if (*at != ':' || !is_digit(at[1])) {
        return NULL;
    }
    at = number(at + 1, &seconds);
    if (*at == '.' || *at == ':') {
        uint32_t place = MS_PER_SECOND / 10;
        for (at++; is_digit(*at); at++) {
            fraction_ms += (uint32_t)(*at - '0') * place;
            place /= 10;
        }
    }
    if (*at != ']') {
        return NULL;
    }
    *time_ms = (minutes * SECONDS_PER_MINUTE + seconds) * MS_PER_SECOND + fraction_ms;
    return at + 1;
}

/* «[ar:Artista]», «[offset:0]»…: datos del archivo, no letra. */
ECHO_NP_FACES_CODE static bool is_metadata(const char *at)
{
    if (*at != '[') {
        return false;
    }
    while (*at != '\0' && *at != ']' && *at != ':') {
        at++;
    }
    return *at == ':';
}

/* Guarda el texto de un renglon, sin los tiempos por palabra («<00:12.50>») que traen
 * algunos archivos, y devuelve donde empieza. */
ECHO_NP_FACES_CODE static uint16_t keep_text(Lrc *lrc, const char *at)
{
    uint16_t start = lrc->text_used;
    while (*at != '\0' && lrc->text_used < LRC_TEXT_BYTES - 1) {
        if (*at == '<' && is_digit(at[1])) {
            while (*at != '\0' && *at != '>') {
                at++;
            }
            at += *at == '>';
            continue;
        }
        lrc->text[lrc->text_used++] = *at++;
    }
    lrc->text[lrc->text_used++] = '\0';
    return start;
}

ECHO_NP_FACES_CODE static bool has_room(const Lrc *lrc)
{
    return lrc->count < LRC_LINES && lrc->text_used < LRC_TEXT_BYTES - 1;
}

ECHO_NP_FACES_CODE static void take_line(Lrc *lrc, const char *at)
{
    static const uint8_t BYTE_ORDER_MARK[] = {0xEF, 0xBB, 0xBF};
    uint32_t times[TAGS_MOST];
    int tags = 0;
    if (__builtin_memcmp(at, BYTE_ORDER_MARK, sizeof BYTE_ORDER_MARK) == 0) {
        at += sizeof BYTE_ORDER_MARK;
    }
    while (*at == '[') {
        uint32_t time_ms;
        const char *after = time_tag(at, &time_ms);
        if (after == NULL) {
            break;
        }
        if (tags < TAGS_MOST) {
            times[tags++] = time_ms;
        }
        at = after;
    }
    while (*at == ' ') {
        at++;
    }
    if (tags == 0) {
        /* Sin tiempo solo vale mientras el archivo entero vaya sin tiempos. */
        if (lrc->timed || *at == '\0' || is_metadata(at) || !has_room(lrc)) {
            return;
        }
        lrc->times_ms[lrc->count] = 0;
        lrc->texts[lrc->count++] = keep_text(lrc, at);
        return;
    }
    if (!lrc->timed) {
        lrc->timed = true;
        lrc->count = 0;
        lrc->text_used = 0;
    }
    if (!has_room(lrc)) {
        return;
    }
    uint16_t text = keep_text(lrc, at);
    for (int tag = 0; tag < tags && lrc->count < LRC_LINES; tag++) {
        lrc->times_ms[lrc->count] = times[tag];
        lrc->texts[lrc->count++] = text;
    }
}

/* Los renglones con varios tiempos quedan desordenados: se ponen por orden de tiempo. */
ECHO_NP_FACES_CODE static void sort_by_time(Lrc *lrc)
{
    for (int index = 1; index < lrc->count; index++) {
        uint32_t time_ms = lrc->times_ms[index];
        uint16_t text = lrc->texts[index];
        int place = index;
        for (; place > 0 && lrc->times_ms[place - 1] > time_ms; place--) {
            lrc->times_ms[place] = lrc->times_ms[place - 1];
            lrc->texts[place] = lrc->texts[place - 1];
        }
        lrc->times_ms[place] = time_ms;
        lrc->texts[place] = text;
    }
}

ECHO_NP_FACES_CODE void corintia_lrc_read(Lrc *lrc, HalFile file)
{
    char chunk[CHUNK_BYTES];
    char line[LINE_BYTES + sizeof(uint32_t)] = {0}; /* con sitio para mirar la marca inicial */
    uint32_t length = 0;
    uint32_t end = file.size < READ_MOST ? file.size : READ_MOST;
    lrc->count = 0;
    lrc->text_used = 0;
    lrc->timed = false;
    for (uint32_t offset = 0; offset < end; offset += CHUNK_BYTES) {
        uint32_t wanted = end - offset < CHUNK_BYTES ? end - offset : CHUNK_BYTES;
        if (!hal_file_read(file, offset, chunk, wanted)) {
            break;
        }
        hal_audio_service();
        for (uint32_t index = 0; index < wanted; index++) {
            if (chunk[index] == '\n') {
                line[length] = '\0';
                take_line(lrc, line);
                length = 0;
            } else if (chunk[index] != '\r' && length < LINE_BYTES - 1) {
                line[length++] = chunk[index];
            }
        }
    }
    line[length] = '\0';
    take_line(lrc, line);
    sort_by_time(lrc);
}
