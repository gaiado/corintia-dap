#include "corintia/store.h"
#include "engine/card_files.h"

#include "corintia/services.h"
#include "hal/storage.h"

enum {
    MAGIC_AT = 0,
    FINGERPRINT_AT = 4,
    WELCOMED_AT = 8,
    PIN_COUNT_AT = 9,
    RECENT_COUNT_AT = 10,
    TRACK_COUNT_AT = 11,
    OPTIONS_AT = 12, /* un bit por opcion que no esta como viene de fabrica; sigue en 14 */
    CHOICES_AT = 13, /* dos bits por eleccion */
    MORE_OPTIONS_AT = 14,
    MORE_CHOICES_AT = 15, /* las elecciones que no caben en el primer byte */
    BITS_PER_BYTE = 8,
    PINS_AT = 16,
    PIN_BYTES = 6,
    RECENTS_AT = PINS_AT + STORE_PIN_CAPACITY * PIN_BYTES,
    TRACKS_AT = RECENTS_AT + STORE_RECENT_CAPACITY * 2,
    FILE_BYTES = TRACKS_AT + STORE_TRACK_CAPACITY * 2
};

/* En el aparato solo se puede escribir en archivos que ya existen en la tarjeta: el motor
 * los crea al arrancar a partir de esta lista, con sitio de sobra. */
static const char PATH[] = "/.echo/corintia.bin";
const CardFile INTERFACE_CARD_FILES[] = {{PATH, CARD_FILE_SMALL_BYTES}};
const uint32_t INTERFACE_CARD_FILE_COUNT = 1;
static const uint8_t MAGIC[4] = {'C', 'R', 'N', '4'};
/* El archivo anterior: igual en todo menos en como venian de fabrica los controles. */
static const uint8_t OLDER_MAGIC[4] = {'C', 'R', 'N', '3'};

Store store;

/* Como viene cada opcion de fabrica. */
_Static_assert(STORE_OPTION_COUNT <= 16, "las opciones caben en dos bytes");

static const bool DEFAULTS[STORE_OPTION_COUNT] = {
    [STORE_WRAP_LISTS] = true,           [STORE_LIST_COVERS] = true,
    [STORE_REST_SCREEN] = false,         [STORE_FAST_INDEX] = false,
    [STORE_OK_PAUSES_ASLEEP] = false,    [STORE_EASY_FAST_SPIN] = false,
    [STORE_WHEEL_LOCKED_ASLEEP] = false, [STORE_BAR_PERCENT] = false,
    [STORE_BAR_CLOCK] = false,           [STORE_BAR_PLAYBACK] = true,
};

enum {
    CHOICE_BITS = 2,
    CHOICE_MASK = (1 << CHOICE_BITS) - 1,
    CHOICES_PER_BYTE = BITS_PER_BYTE / CHOICE_BITS
};

/* Cuantos valores admite cada eleccion; lo que no quepa se toma como de fabrica. */
static const uint8_t CHOICE_VALUES[STORE_CHOICE_COUNT] = {
    [STORE_BACK_GESTURE] = 2, [STORE_ACTIONS_GESTURE] = 2, [STORE_HOLD_TIME] = 3,
    [STORE_ACTIONS_WAIT] = 3, [STORE_PLAYING_WHEEL] = 4,
};

/* Como viene cada eleccion de fabrica: atras manteniendo OK, que vuelve en cuanto se cumple
 * el tiempo, y las acciones en Power. Se guarda cuanto se aparta de esto, de modo que un
 * archivo a cero es el aparato de fabrica. */
static const uint8_t CHOICE_DEFAULTS[STORE_CHOICE_COUNT] = {
    [STORE_ACTIONS_GESTURE] = 1, /* CONTROL_POWER */
    [STORE_HOLD_TIME] = 2,       /* Corto */
};

_Static_assert(STORE_CHOICE_COUNT <= 2 * CHOICES_PER_BYTE, "las elecciones caben en dos bytes");

/* Las cuatro primeras elecciones van en un byte y las siguientes en otro. */
static int choice_byte(int choice)
{
    return choice < CHOICES_PER_BYTE ? CHOICES_AT : MORE_CHOICES_AT;
}

static int choice_shift(int choice)
{
    return choice % CHOICES_PER_BYTE * CHOICE_BITS;
}

/* Las ocho primeras opciones van en un byte y las siguientes en otro. */
static int option_byte(int option)
{
    return option < BITS_PER_BYTE ? OPTIONS_AT : MORE_OPTIONS_AT;
}

static void put16(uint8_t *bytes, uint16_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
}

static uint16_t get16(const uint8_t *bytes)
{
    return (uint16_t)(bytes[0] | bytes[1] << 8);
}

static void put32(uint8_t *bytes, uint32_t value)
{
    put16(bytes, (uint16_t)value);
    put16(bytes + 2, (uint16_t)(value >> 16));
}

static uint32_t get32(const uint8_t *bytes)
{
    return get16(bytes) | (uint32_t)get16(bytes + 2) << 16;
}

static void save(void)
{
    uint8_t bytes[FILE_BYTES] = {0};
    __builtin_memcpy(bytes + MAGIC_AT, MAGIC, sizeof MAGIC);
    put32(bytes + FINGERPRINT_AT, library_fingerprint(library()));
    bytes[WELCOMED_AT] = store.welcomed;
    for (int option = 0; option < STORE_OPTION_COUNT; option++) {
        bytes[option_byte(option)] |=
            (uint8_t)((store.options[option] != DEFAULTS[option]) << option % BITS_PER_BYTE);
    }
    for (int choice = 0; choice < STORE_CHOICE_COUNT; choice++) {
        uint8_t apart =
            (uint8_t)((store.choices[choice] + CHOICE_VALUES[choice] - CHOICE_DEFAULTS[choice]) %
                      CHOICE_VALUES[choice]);
        bytes[choice_byte(choice)] |= (uint8_t)(apart << choice_shift(choice));
    }
    bytes[PIN_COUNT_AT] = store.pin_count;
    bytes[RECENT_COUNT_AT] = store.recent_count;
    bytes[TRACK_COUNT_AT] = store.track_count;
    for (int index = 0; index < store.pin_count; index++) {
        uint8_t *pin = bytes + PINS_AT + index * PIN_BYTES;
        pin[0] = (uint8_t)store.pins[index].kind;
        pin[1] = (uint8_t)store.pins[index].group;
        put16(pin + 2, store.pins[index].subject);
        put16(pin + 4, store.pins[index].artist);
    }
    for (int index = 0; index < store.recent_count; index++) {
        put16(bytes + RECENTS_AT + index * 2, store.recents[index]);
    }
    for (int index = 0; index < store.track_count; index++) {
        put16(bytes + TRACKS_AT + index * 2, store.tracks[index]);
    }
    (void)hal_file_write_at(PATH, 0, bytes, sizeof bytes);
}

void store_load(void)
{
    uint8_t bytes[FILE_BYTES];
    HalFile file;
    store = (Store){0};
    for (int option = 0; option < STORE_OPTION_COUNT; option++) {
        store.options[option] = DEFAULTS[option];
    }
    for (int choice = 0; choice < STORE_CHOICE_COUNT; choice++) {
        store.choices[choice] = CHOICE_DEFAULTS[choice];
    }
    if (!hal_file_open(&file, PATH)) {
        return;
    }
    bool read = file.size >= FILE_BYTES && hal_file_read(file, 0, bytes, FILE_BYTES);
    hal_file_close(&file);
    /* Quien ya tenia el aparato configurado lo conserva tal cual: su archivo se lee con
     * los valores de fabrica de entonces y se vuelve a guardar con los de ahora. */
    bool older = read && __builtin_memcmp(bytes + MAGIC_AT, OLDER_MAGIC, sizeof OLDER_MAGIC) == 0;
    if (!read || (!older && __builtin_memcmp(bytes + MAGIC_AT, MAGIC, sizeof MAGIC) != 0)) {
        return;
    }
    store.welcomed = bytes[WELCOMED_AT] != 0;
    for (int option = 0; option < STORE_OPTION_COUNT; option++) {
        bool factory = older && option == STORE_FAST_INDEX ? true : DEFAULTS[option];
        store.options[option] =
            factory != ((bytes[option_byte(option)] >> option % BITS_PER_BYTE & 1) != 0);
    }
    for (int choice = 0; choice < STORE_CHOICE_COUNT; choice++) {
        uint8_t value = bytes[choice_byte(choice)] >> choice_shift(choice) & CHOICE_MASK;
        uint8_t factory = older ? 0 : CHOICE_DEFAULTS[choice];
        store.choices[choice] = value < CHOICE_VALUES[choice]
                                    ? (uint8_t)((value + factory) % CHOICE_VALUES[choice])
                                    : CHOICE_DEFAULTS[choice];
    }
    /* Atras y acciones nunca los dos en Power, aunque el archivo lo diga. */
    if (store.choices[STORE_BACK_GESTURE] != 0 && store.choices[STORE_ACTIONS_GESTURE] != 0) {
        store.choices[STORE_ACTIONS_GESTURE] = 0;
    }
    if (get32(bytes + FINGERPRINT_AT) != library_fingerprint(library()) ||
        bytes[PIN_COUNT_AT] > STORE_PIN_CAPACITY ||
        bytes[RECENT_COUNT_AT] > STORE_RECENT_CAPACITY ||
        bytes[TRACK_COUNT_AT] > STORE_TRACK_CAPACITY) {
        return;
    }
    store.pin_count = bytes[PIN_COUNT_AT];
    store.recent_count = bytes[RECENT_COUNT_AT];
    store.track_count = bytes[TRACK_COUNT_AT];
    for (int index = 0; index < store.track_count; index++) {
        store.tracks[index] = get16(bytes + TRACKS_AT + index * 2);
    }
    for (int index = 0; index < store.pin_count; index++) {
        const uint8_t *pin = bytes + PINS_AT + index * PIN_BYTES;
        store.pins[index] = (BrowseQuery){.kind = (BrowseKind)pin[0],
                                          .group = (LibrarySection)pin[1],
                                          .subject = get16(pin + 2),
                                          .artist = get16(pin + 4)};
    }
    for (int index = 0; index < store.recent_count; index++) {
        store.recents[index] = get16(bytes + RECENTS_AT + index * 2);
    }
}

void store_reset_preferences(void)
{
    for (int option = 0; option < STORE_OPTION_COUNT; option++) {
        store.options[option] = DEFAULTS[option];
    }
    for (int choice = 0; choice < STORE_CHOICE_COUNT; choice++) {
        store.choices[choice] = CHOICE_DEFAULTS[choice];
    }
    save();
}

void store_set_welcomed(void)
{
    store.welcomed = true;
    save();
}

void store_set_choice(StoreChoice choice, uint8_t value)
{
    store.choices[choice] = value < CHOICE_VALUES[choice] ? value : CHOICE_DEFAULTS[choice];
    save();
}

void store_toggle_option(StoreOption option)
{
    store.options[option] = !store.options[option];
    save();
}

static bool same(BrowseQuery left, BrowseQuery right)
{
    return left.kind == right.kind && left.group == right.group && left.subject == right.subject &&
           left.artist == right.artist;
}

static int pin_index(BrowseQuery list)
{
    for (int index = 0; index < store.pin_count; index++) {
        if (same(store.pins[index], list)) {
            return index;
        }
    }
    return -1;
}

bool store_pinned(BrowseQuery list)
{
    return pin_index(list) >= 0;
}

bool store_toggle_pin(BrowseQuery list)
{
    int index = pin_index(list);
    if (index < 0) {
        if (store.pin_count == STORE_PIN_CAPACITY) {
            return false;
        }
        store.pins[store.pin_count++] = list;
    } else {
        for (; index + 1 < store.pin_count; index++) {
            store.pins[index] = store.pins[index + 1];
        }
        store.pin_count--;
    }
    save();
    return true;
}

void store_note_album(uint16_t album)
{
    if (store.recent_count > 0 && store.recents[0] == album) {
        return;
    }
    int found = store.recent_count;
    for (int index = 0; index < store.recent_count; index++) {
        if (store.recents[index] == album) {
            found = index;
        }
    }
    if (found == store.recent_count && store.recent_count < STORE_RECENT_CAPACITY) {
        store.recent_count++;
    }
    int last = found < store.recent_count ? found : store.recent_count - 1;
    for (int index = last; index > 0; index--) {
        store.recents[index] = store.recents[index - 1];
    }
    store.recents[0] = album;
    save();
}

static int favorite_at(uint16_t track)
{
    for (int index = 0; index < store.track_count; index++) {
        if (store.tracks[index] == track) {
            return index;
        }
    }
    return -1;
}

bool store_track_favorite(uint16_t track)
{
    return favorite_at(track) >= 0;
}

bool store_toggle_track(uint16_t track)
{
    int at = favorite_at(track);
    if (at >= 0) {
        for (int index = at; index + 1 < store.track_count; index++) {
            store.tracks[index] = store.tracks[index + 1];
        }
        store.track_count--;
    } else if (store.track_count < STORE_TRACK_CAPACITY) {
        store.tracks[store.track_count++] = track;
    } else {
        return false;
    }
    save();
    return true;
}
