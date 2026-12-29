#include "corintia/store.h"
#include "corintia/plays.h"
#include "engine/card_files.h"

#include "corintia/services.h"
#include "hal/storage.h"
#include "hal/system.h"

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
    /* Una clave por cada anclado, reciente y pista favorita: ver «Claves» mas abajo. */
    KEY_BYTES = 4,
    PIN_KEYS_AT = TRACKS_AT + STORE_TRACK_CAPACITY * 2,
    RECENT_KEYS_AT = PIN_KEYS_AT + STORE_PIN_CAPACITY * KEY_BYTES,
    TRACK_KEYS_AT = RECENT_KEYS_AT + STORE_RECENT_CAPACITY * KEY_BYTES,
    FILE_BYTES = TRACK_KEYS_AT + STORE_TRACK_CAPACITY * KEY_BYTES,
    KEY_TEXT_BYTES = 256
};

/* En el aparato solo se puede escribir en archivos que ya existen en la tarjeta: el motor
 * los crea al arrancar a partir de esta lista, con sitio de sobra. */
static const char PATH[] = "/.echo/corintia.bin";
const CardFile INTERFACE_CARD_FILES[] = {{PATH, CARD_FILE_SMALL_BYTES},
                                         {PLAYS_PATH, PLAYS_FILE_SIZE}};
const uint32_t INTERFACE_CARD_FILE_COUNT = 2;
/* La ultima cifra es la version del archivo. Lo guardado es cuanto se aparta cada opcion de
 * su valor de fabrica, asi que cada vez que cambia un valor de fabrica sube la version, y
 * un archivo anterior se lee con los valores de entonces:
 *   3: otros controles de fabrica, y el indice al girar rapido encendido.
 *   4: la letra de la cancion encendida.
 *   5: la letra apagada. */
static const uint8_t MAGIC[4] = {'C', 'R', 'N', '5'};
enum {
    FIRST_VERSION = '3',
    CONTROLS_VERSION = '4', /* desde esta, los controles de ahora */
    VERSION_AT = 3
};

Store store;

/* Como viene cada opcion de fabrica. */
_Static_assert(STORE_OPTION_COUNT <= 16, "las opciones caben en dos bytes");

static const bool DEFAULTS[STORE_OPTION_COUNT] = {
    [STORE_WRAP_LISTS] = true,
    [STORE_LIST_COVERS] = true,
    [STORE_REST_SCREEN] = false,
    [STORE_FAST_INDEX] = false,
    [STORE_OK_PAUSES_ASLEEP] = false,
    [STORE_EASY_FAST_SPIN] = false,
    [STORE_WHEEL_LOCKED_ASLEEP] = false,
    [STORE_BAR_PERCENT] = false,
    [STORE_BAR_CLOCK] = false,
    [STORE_BAR_PLAYBACK] = true,
    [STORE_LYRICS] = false,
    [STORE_VOLUME_SKIPS] = true,
};

enum {
    CHOICE_BITS = 2,
    CHOICE_MASK = (1 << CHOICE_BITS) - 1,
    CHOICES_PER_BYTE = BITS_PER_BYTE / CHOICE_BITS
};

/* Cuantos valores admite cada eleccion; lo que no quepa se toma como de fabrica. */
static const uint8_t CHOICE_VALUES[STORE_CHOICE_COUNT] = {
    [STORE_BACK_GESTURE] = 2, [STORE_ACTIONS_GESTURE] = 3, [STORE_HOLD_TIME] = 3,
    [STORE_ACTIONS_WAIT] = 3, [STORE_PLAYING_WHEEL] = 4,   [STORE_VOLUME_LIMIT] = 4,
};

/* Como viene cada eleccion de fabrica: atras y acciones manteniendo OK (soltar es atras y
 * seguir, las acciones), y el toque de Power apaga la pantalla. Se guarda cuanto se aparta
 * de esto, de modo que un archivo a cero es el aparato de fabrica. */
static const uint8_t CHOICE_DEFAULTS[STORE_CHOICE_COUNT] = {
    [STORE_HOLD_TIME] = 2, /* Corto */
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

/* ---- Claves ----
 *
 * Anclados, recientes y pistas favoritas se usan por su numero en la biblioteca, que es lo
 * rapido, pero ese numero cambia en cuanto se vuelve a leer la tarjeta con musica distinta.
 * Por eso cada uno se guarda tambien con una clave que sale de su nombre (album y artista,
 * la ruta de la pista, el titulo de la lista). Al cargar, si la biblioteca es otra, se busca
 * cada clave en la nueva y lo que siga existiendo se conserva. Antes se borraba todo. */
static uint32_t pin_keys[STORE_PIN_CAPACITY];
static uint32_t recent_keys[STORE_RECENT_CAPACITY];
static uint32_t track_keys[STORE_TRACK_CAPACITY];
/* La biblioteca no estaba al cargar (sin tarjeta, fallo al abrirla): las listas se quedan
 * en el archivo sin tocar hasta que vuelva. */
static bool lists_parked;
static uint8_t file_bytes[FILE_BYTES];
static char key_text[KEY_TEXT_BYTES];

static const uint32_t HASH_SEED = 0x811C9DC5;

static uint32_t hash_text(uint32_t hash, const char *text)
{
    enum {
        HASH_PRIME = 16777619
    };
    for (; *text != '\0'; text++) {
        hash = (hash ^ (uint8_t)*text) * HASH_PRIME;
    }
    return hash != 0 ? hash : 1; /* cero es «sin clave» */
}

static uint32_t album_key(uint16_t album)
{
    return library_album_key(library(), album);
}

uint32_t store_track_key(uint16_t track)
{
    LibraryTrack record;
    if (!library_read_track(library(), track, &record) ||
        !library_read_string(library(), record.path, key_text, sizeof key_text)) {
        return 0;
    }
    return hash_text(HASH_SEED, key_text);
}

static uint32_t pin_key(BrowseQuery list)
{
    enum {
        KIND_SPREAD = 131
    };
    if (list.kind == BROWSE_ALBUM_TRACKS) {
        return album_key(list.subject);
    }
    if (!browse_title(library(), list, key_text, sizeof key_text)) {
        return 0;
    }
    return hash_text(HASH_SEED ^ ((uint32_t)list.kind * KIND_SPREAD + (uint32_t)list.group),
                     key_text);
}

/* Entre cuantos hay que buscar un anclado; cero si no depende de ningun numero. */
static uint32_t pin_candidates(BrowseQuery list)
{
    switch (list.kind) {
    case BROWSE_ALBUM_TRACKS:
        return library_total(LIBRARY_ALBUMS);
    case BROWSE_GROUP_ALBUMS:
    case BROWSE_GROUP_TRACKS:
        return library_total(list.group);
    case BROWSE_FOLDER:
    case BROWSE_FOLDER_TRACKS:
        return library_total(LIBRARY_FOLDERS);
    case BROWSE_PLAYLIST_TRACKS:
        return library_total(LIBRARY_PLAYLISTS);
    default:
        return 0;
    }
}

/* Busca en la biblioteca de ahora cada fila guardada, por su clave, en una sola pasada.
 * Lo que no aparece se quita. `rows` y `keys` van a la par. */
static void find_again(uint16_t *rows, uint32_t *keys, uint8_t *count, uint32_t total,
                       uint32_t (*key_of)(uint16_t row))
{
    bool found[STORE_TRACK_CAPACITY] = {0};
    int missing = 0;
    for (int index = 0; index < *count; index++) {
        found[index] =
            keys[index] != 0 && rows[index] < total && key_of(rows[index]) == keys[index];
        missing += !found[index] && keys[index] != 0;
    }
    for (uint32_t row = 0; row < total && missing > 0; row++) {
        hal_system_keep_alive();
        uint32_t key = key_of((uint16_t)row);
        for (int index = 0; index < *count && key != 0; index++) {
            if (!found[index] && keys[index] == key) {
                rows[index] = (uint16_t)row;
                found[index] = true;
                missing--;
            }
        }
    }
    uint8_t kept = 0;
    for (int index = 0; index < *count; index++) {
        if (found[index]) {
            rows[kept] = rows[index];
            keys[kept++] = keys[index];
        }
    }
    *count = kept;
}

static void find_pins_again(void)
{
    uint8_t kept = 0;
    for (int index = 0; index < store.pin_count; index++) {
        BrowseQuery pin = store.pins[index];
        uint32_t total = pin_candidates(pin);
        bool found = total == 0;
        /* El filtro por artista es otro numero de la biblioteca vieja: se suelta. */
        pin.artist = LIBRARY_NONE;
        if (!found && pin_keys[index] != 0) {
            found = pin.subject < total && pin_key(pin) == pin_keys[index];
            for (uint32_t subject = 0; subject < total && !found; subject++) {
                hal_system_keep_alive();
                pin.subject = (uint16_t)subject;
                found = pin_key(pin) == pin_keys[index];
            }
        }
        if (found) {
            store.pins[kept] = pin;
            pin_keys[kept++] = pin_keys[index];
        }
    }
    store.pin_count = kept;
}

/* Las claves que falten (un archivo de antes de que las hubiera) se calculan ahora. */
static bool fill_keys(void)
{
    bool filled = false;
    for (int index = 0; index < store.pin_count; index++) {
        if (pin_keys[index] == 0) {
            pin_keys[index] = pin_key(store.pins[index]);
            filled = true;
        }
    }
    for (int index = 0; index < store.recent_count; index++) {
        if (recent_keys[index] == 0) {
            recent_keys[index] = album_key(store.recents[index]);
            filled = true;
        }
    }
    for (int index = 0; index < store.track_count; index++) {
        if (track_keys[index] == 0) {
            track_keys[index] = store_track_key(store.tracks[index]);
            filled = true;
        }
    }
    return filled;
}

static bool read_file(void)
{
    HalFile file;
    if (!hal_file_open(&file, PATH)) {
        return false;
    }
    /* Un archivo de antes de las claves es mas corto: lo que falta se lee como ceros. */
    uint32_t stored = file.size < FILE_BYTES ? file.size : FILE_BYTES;
    __builtin_memset(file_bytes, 0, FILE_BYTES);
    bool read = stored >= PIN_KEYS_AT && hal_file_read(file, 0, file_bytes, stored);
    hal_file_close(&file);
    return read;
}

static void put_lists(uint8_t *bytes)
{
    put32(bytes + FINGERPRINT_AT, library_fingerprint(library()));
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
    for (int index = 0; index < store.pin_count; index++) {
        put32(bytes + PIN_KEYS_AT + index * KEY_BYTES, pin_keys[index]);
    }
    for (int index = 0; index < store.recent_count; index++) {
        put32(bytes + RECENT_KEYS_AT + index * KEY_BYTES, recent_keys[index]);
    }
    for (int index = 0; index < store.track_count; index++) {
        put32(bytes + TRACK_KEYS_AT + index * KEY_BYTES, track_keys[index]);
    }
}

static void save(void)
{
    uint8_t *bytes = file_bytes;
    /* Con las listas aparcadas el archivo se conserva tal cual y solo se cambia la parte
     * de las preferencias. */
    if (!lists_parked || !read_file()) {
        __builtin_memset(bytes, 0, FILE_BYTES);
        lists_parked = false;
    }
    __builtin_memcpy(bytes + MAGIC_AT, MAGIC, sizeof MAGIC);
    bytes[WELCOMED_AT] = store.welcomed;
    bytes[OPTIONS_AT] = bytes[CHOICES_AT] = bytes[MORE_OPTIONS_AT] = bytes[MORE_CHOICES_AT] = 0;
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
    if (!lists_parked) {
        put_lists(bytes);
    }
    (void)hal_file_write_at(PATH, 0, bytes, FILE_BYTES);
}

void store_load(void)
{
    const uint8_t *bytes = file_bytes;
    store = (Store){0};
    lists_parked = false;
    for (int option = 0; option < STORE_OPTION_COUNT; option++) {
        store.options[option] = DEFAULTS[option];
    }
    for (int choice = 0; choice < STORE_CHOICE_COUNT; choice++) {
        store.choices[choice] = CHOICE_DEFAULTS[choice];
    }
    bool read = read_file();
    /* Quien ya tenia el aparato configurado lo conserva tal cual: su archivo se lee con
     * los valores de fabrica de entonces y se vuelve a guardar con los de ahora. */
    uint8_t version = bytes[MAGIC_AT + VERSION_AT];
    if (!read || __builtin_memcmp(bytes + MAGIC_AT, MAGIC, VERSION_AT) != 0 ||
        version < FIRST_VERSION || version > MAGIC[VERSION_AT]) {
        return;
    }
    bool older = version < CONTROLS_VERSION;
    store.welcomed = bytes[WELCOMED_AT] != 0;
    for (int option = 0; option < STORE_OPTION_COUNT; option++) {
        bool factory = older && option == STORE_FAST_INDEX ? true : DEFAULTS[option];
        store.options[option] =
            factory != ((bytes[option_byte(option)] >> option % BITS_PER_BYTE & 1) != 0);
    }
    /* La letra pasa a venir apagada tambien para quien ya tenia el aparato: en su archivo
     * no se distingue haberla dejado como venia de haberla elegido. */
    if (version < MAGIC[VERSION_AT]) {
        store.options[STORE_LYRICS] = false;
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
    if (bytes[PIN_COUNT_AT] > STORE_PIN_CAPACITY ||
        bytes[RECENT_COUNT_AT] > STORE_RECENT_CAPACITY ||
        bytes[TRACK_COUNT_AT] > STORE_TRACK_CAPACITY) {
        return;
    }
    /* Sin biblioteca no hay con que comparar: las listas se quedan en el archivo. */
    if (library_total(LIBRARY_TRACKS) == 0) {
        lists_parked = true;
        return;
    }
    bool same_library = get32(bytes + FINGERPRINT_AT) == library_fingerprint(library());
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
    for (int index = 0; index < store.pin_count; index++) {
        pin_keys[index] = get32(bytes + PIN_KEYS_AT + index * KEY_BYTES);
    }
    for (int index = 0; index < store.recent_count; index++) {
        recent_keys[index] = get32(bytes + RECENT_KEYS_AT + index * KEY_BYTES);
    }
    for (int index = 0; index < store.track_count; index++) {
        track_keys[index] = get32(bytes + TRACK_KEYS_AT + index * KEY_BYTES);
    }
    if (same_library) {
        if (fill_keys()) {
            save();
        }
        return;
    }
    /* La musica cambio: cada cosa se busca por su clave. Lo guardado sin clave (un archivo
     * antiguo) no se puede reconocer y se pierde, como antes. */
    find_pins_again();
    find_again(store.recents, recent_keys, &store.recent_count, library_total(LIBRARY_ALBUMS),
               album_key);
    find_again(store.tracks, track_keys, &store.track_count, library_total(LIBRARY_TRACKS),
               store_track_key);
    save();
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

void store_forget_welcome(void)
{
    store.welcomed = false;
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
        pin_keys[store.pin_count] = pin_key(list);
        store.pins[store.pin_count++] = list;
    } else {
        for (; index + 1 < store.pin_count; index++) {
            store.pins[index] = store.pins[index + 1];
            pin_keys[index] = pin_keys[index + 1];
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
        recent_keys[index] = recent_keys[index - 1];
    }
    store.recents[0] = album;
    recent_keys[0] = album_key(album);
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
            track_keys[index] = track_keys[index + 1];
        }
        store.track_count--;
    } else if (store.track_count < STORE_TRACK_CAPACITY) {
        track_keys[store.track_count] = store_track_key(track);
        store.tracks[store.track_count++] = track;
    } else {
        return false;
    }
    save();
    return true;
}
