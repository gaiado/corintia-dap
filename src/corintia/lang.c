#include "corintia/lang.h"

#include <stddef.h>

#include "core/i18n.h"
#include "corintia/notice.h"
#include "corintia/services.h"
#include "corintia/text.h"
#include "hal/language.h"
#include "settings/settings.h"

enum {
    BITS_PER_BYTE = 8,
    PACK_SIZE_AT = 8, /* en la cabecera del motor: cuanto ocupa su parte */
    BLOCK_ALIGN = 4,
    BLOCK_COUNT_AT = 4,
    BLOCK_SIZE_AT = 6,
    BLOCK_HEADER = 8,
    OFFSET_BYTES = 2
};

typedef struct Offered {
    uint8_t language;
    const char *name;
} Offered;

/* El primero es el que se usa cuando los ajustes traen uno que no se ofrece. */
static const Offered OFFERED[] = {
    {LANGUAGE_ENGLISH, "English"},      {LANGUAGE_SPANISH, "Español"},
    {LANGUAGE_PORTUGUESE, "Português"}, {LANGUAGE_FRENCH, "Français"},
    {LANGUAGE_GERMAN, "Deutsch"},       {LANGUAGE_ITALIAN, "Italiano"},
    {LANGUAGE_CHINESE, "简体中文"},
};

enum {
    OFFERED_COUNT = sizeof(OFFERED) / sizeof(OFFERED[0])
};

/* El bloque de Corintia del paquete cargado; NULL si no lo trae (el espanol). */
static const uint8_t *block;

static uint32_t read_u16(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | (uint32_t)bytes[1] << BITS_PER_BYTE;
}

static void attach(const uint8_t *pack, uint32_t size)
{
    static const char MAGIC[] = "CRNT";
    block = NULL;
    uint32_t at = read_u16(pack + PACK_SIZE_AT) | read_u16(pack + PACK_SIZE_AT + 2)
                                                      << (2 * BITS_PER_BYTE);
    at = (at + BLOCK_ALIGN - 1) / BLOCK_ALIGN * BLOCK_ALIGN;
    if (at + BLOCK_HEADER > size) {
        return;
    }
    const uint8_t *found = pack + at;
    if (__builtin_memcmp(found, MAGIC, sizeof MAGIC - 1) != 0 ||
        read_u16(found + BLOCK_COUNT_AT) != (uint32_t)LANG_KEY_COUNT ||
        at + read_u16(found + BLOCK_SIZE_AT) > size) {
        return;
    }
    block = found;
}

int lang_count(void)
{
    return OFFERED_COUNT;
}

const char *lang_name(int index)
{
    return OFFERED[index].name;
}

int lang_index(void)
{
    for (int index = 0; index < OFFERED_COUNT; index++) {
        if (OFFERED[index].language == services.settings.settings.language) {
            return index;
        }
    }
    return 0;
}

void lang_load(void)
{
    const uint8_t *pack;
    uint32_t size;
    /* Lo que hubiera en pantalla de otro idioma apunta al paquete que se va a pisar. */
    notice_clear();
    block = NULL;
    if (!hal_language_pack(OFFERED[lang_index()].language, &pack, &size) ||
        !i18n_attach(pack, size)) {
        i18n_detach();
        return;
    }
    attach(pack, size);
}

void lang_choose(int index)
{
    services.settings.settings.language = OFFERED[index].language;
    lang_load();
}

const char *tr(const char *spanish)
{
    if (block == NULL) {
        return spanish;
    }
    int low = 0;
    int high = LANG_KEY_COUNT - 1;
    while (low <= high) {
        int middle = low + (high - low) / 2;
        int order = text_compare(spanish, LANG_KEYS[middle]);
        if (order == 0) {
            const uint8_t *offsets = block + BLOCK_HEADER;
            return (const char *)offsets + (uint32_t)LANG_KEY_COUNT * OFFSET_BYTES +
                   read_u16(offsets + (uint32_t)middle * OFFSET_BYTES);
        }
        if (order < 0) {
            high = middle - 1;
        } else {
            low = middle + 1;
        }
    }
    return spanish;
}
