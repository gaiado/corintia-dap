#include "corintia/plays.h"

#include <stdbool.h>

#include "corintia/services.h"
#include "corintia/store.h"
#include "hal/audio.h"
#include "hal/storage.h"
#include "hal/system.h"

/* Una tabla de dispersion en el archivo, no en memoria: cada pista cae, por la clave de su
 * nombre, en una ventana de ocho casillas. Apuntar una escucha lee y escribe solo esa
 * ventana; si esta llena, la pista nueva ocupa el sitio de la menos escuchada. */
enum {
    HEADER_BYTES = 512,
    SLOT_BYTES = 8,
    WINDOW_SLOTS = 8,
    WINDOW_BYTES = WINDOW_SLOTS * SLOT_BYTES,
    WINDOW_COUNT = 512,
    BLOCK_BYTES = 512,
    TABLE_BYTES = WINDOW_COUNT * WINDOW_BYTES,
    PLAYS_MOST = 0xFFFF,
    SCAN_BEAT = 64 /* cada cuantas pistas se atiende al sonido al buscarlas en la biblioteca */
};

const char PLAYS_PATH[] = "/.echo/corintia-plays.bin";
_Static_assert(PLAYS_FILE_SIZE == HEADER_BYTES + TABLE_BYTES, "el archivo no cuadra");
static const uint8_t MAGIC[4] = {'C', 'R', 'P', '1'};

typedef struct Slot {
    uint32_t key;
    uint16_t plays;
    uint16_t track; /* donde estaba la ultima vez: ahorra buscarla si la musica no cambio */
} Slot;

static bool table_checked;

static Slot slot_get(const uint8_t *bytes)
{
    return (Slot){.key = (uint32_t)bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16 |
                         (uint32_t)bytes[3] << 24,
                  .plays = (uint16_t)(bytes[4] | bytes[5] << 8),
                  .track = (uint16_t)(bytes[6] | bytes[7] << 8)};
}

static void slot_put(uint8_t *bytes, Slot slot)
{
    for (int byte = 0; byte < 4; byte++) {
        bytes[byte] = (uint8_t)(slot.key >> (8 * byte));
    }
    bytes[4] = (uint8_t)slot.plays;
    bytes[5] = (uint8_t)(slot.plays >> 8);
    bytes[6] = (uint8_t)slot.track;
    bytes[7] = (uint8_t)(slot.track >> 8);
}

/* Reservar el archivo solo pone a cero su principio: la primera vez se limpia entero y se
 * marca. Falso si la tarjeta no lo tiene. */
static bool table_ready(void)
{
    uint8_t block[BLOCK_BYTES];
    HalFile file;
    if (table_checked) {
        return true;
    }
    if (!hal_file_open(&file, PLAYS_PATH)) {
        return false;
    }
    bool sized = file.size >= PLAYS_FILE_SIZE && hal_file_read(file, 0, block, sizeof MAGIC);
    hal_file_close(&file);
    if (!sized) {
        return false;
    }
    if (__builtin_memcmp(block, MAGIC, sizeof MAGIC) != 0) {
        __builtin_memset(block, 0, sizeof block);
        for (uint32_t at = HEADER_BYTES; at < PLAYS_FILE_SIZE; at += BLOCK_BYTES) {
            hal_system_keep_alive();
            hal_audio_service();
            if (!hal_file_write_at(PLAYS_PATH, at, block, sizeof block)) {
                return false;
            }
        }
        __builtin_memcpy(block, MAGIC, sizeof MAGIC);
        if (!hal_file_write_at(PLAYS_PATH, 0, block, sizeof block)) {
            return false;
        }
    }
    table_checked = true;
    return true;
}

void plays_note(uint16_t track)
{
    uint8_t window[WINDOW_BYTES];
    uint32_t key = store_track_key(track);
    HalFile file;
    if (key == 0 || !table_ready() || !hal_file_open(&file, PLAYS_PATH)) {
        return;
    }
    uint32_t window_at = HEADER_BYTES + key % WINDOW_COUNT * WINDOW_BYTES;
    bool read = hal_file_read(file, window_at, window, sizeof window);
    hal_file_close(&file);
    if (!read) {
        return;
    }
    /* La casilla de esta pista; si no tiene, la menos escuchada (una vacia lo es). */
    int chosen = 0;
    Slot slot = slot_get(window);
    for (int index = 1; index < WINDOW_SLOTS && slot.key != key; index++) {
        Slot other = slot_get(window + index * SLOT_BYTES);
        if (other.key == key || other.plays < slot.plays) {
            chosen = index;
            slot = other;
        }
    }
    if (slot.key != key) {
        slot = (Slot){.key = key, .plays = 0};
    }
    slot.plays = slot.plays < PLAYS_MOST ? (uint16_t)(slot.plays + 1) : PLAYS_MOST;
    slot.track = track;
    slot_put(window, slot);
    (void)hal_file_write_at(PLAYS_PATH, window_at + (uint32_t)chosen * SLOT_BYTES, window,
                            SLOT_BYTES);
}

/* Mete la casilla en la lista ordenada de mas a menos escuchada, si le toca sitio. */
static int rank(Slot *top, int count, int capacity, Slot slot)
{
    int place = count;
    while (place > 0 && top[place - 1].plays < slot.plays) {
        place--;
    }
    if (place >= capacity) {
        return count;
    }
    count = count < capacity ? count + 1 : capacity;
    for (int index = count - 1; index > place; index--) {
        top[index] = top[index - 1];
    }
    top[place] = slot;
    return count;
}

/* Si la musica cambio, las pistas ya no estan donde se apunto: se buscan por su clave en
 * una sola pasada por la biblioteca. Devuelve cuantas quedan por encontrar. */
static int find_moved(Slot *top, int count)
{
    int moved = 0;
    for (int index = 0; index < count; index++) {
        if (store_track_key(top[index].track) != top[index].key) {
            top[index].plays = 0; /* hasta que aparezca */
            moved++;
        }
    }
    uint32_t total = library_total(LIBRARY_TRACKS);
    for (uint32_t track = 0; track < total && moved > 0; track++) {
        if (track % SCAN_BEAT == 0) {
            hal_system_keep_alive();
            hal_audio_service();
        }
        uint32_t key = store_track_key((uint16_t)track);
        for (int index = 0; index < count; index++) {
            if (top[index].plays == 0 && top[index].key == key) {
                top[index].track = (uint16_t)track;
                top[index].plays = 1;
                moved--;
            }
        }
    }
    return moved;
}

int plays_top(uint16_t *tracks, uint16_t *plays, int capacity)
{
    Slot top[PLAYS_TOP_CAPACITY];
    uint8_t block[BLOCK_BYTES];
    HalFile file;
    int count = 0;
    if (capacity > PLAYS_TOP_CAPACITY) {
        capacity = PLAYS_TOP_CAPACITY;
    }
    if (!table_ready() || !hal_file_open(&file, PLAYS_PATH)) {
        return 0;
    }
    for (uint32_t at = HEADER_BYTES; at < PLAYS_FILE_SIZE; at += BLOCK_BYTES) {
        hal_audio_service();
        if (!hal_file_read(file, at, block, sizeof block)) {
            break;
        }
        for (int index = 0; index < BLOCK_BYTES / SLOT_BYTES; index++) {
            Slot slot = slot_get(block + index * SLOT_BYTES);
            if (slot.plays > 0) {
                count = rank(top, count, capacity, slot);
            }
        }
    }
    hal_file_close(&file);
    /* Las veces se guardan aparte: buscar las movidas usa `plays` como marca. */
    for (int index = 0; index < count; index++) {
        plays[index] = top[index].plays;
    }
    (void)find_moved(top, count);
    int found = 0;
    for (int index = 0; index < count; index++) {
        if (top[index].plays > 0) {
            tracks[found] = top[index].track;
            plays[found] = plays[index];
            found++;
        }
    }
    return found;
}
