#include "corintia/lrc.h"

#include "corintia/services.h"
#include "engine/player.h"
#include "hal/system.h"

#ifdef CORINTIA_LRC_IN_FACES
#include "corintia/faces.h"
#endif

enum {
    EXTENSION_BYTES = 5 /* «.lrc» y el final */
};

static Lrc lrc;
static uint16_t loaded_track;
static bool loaded;

/* En el aparato el lector esta en la ventana de las caras: se pide cada vez, porque el
 * motor la suelta al leer la tarjeta entera o al enchufar por USB. */
static void read_file(HalFile file)
{
#ifdef CORINTIA_LRC_IN_FACES
    const CorintiaFaces *faces = hal_system_load_faces();
    if (faces != NULL && faces->magic == CORINTIA_FACES_MAGIC) {
        faces->read_lrc(&lrc, file);
    }
#else
    corintia_lrc_read(&lrc, file);
#endif
}

void lrc_use(uint16_t track)
{
    static const char EXTENSIONS[][EXTENSION_BYTES] = {".lrc", ".LRC"};
    char path[PLAYER_PATH_CAPACITY] = "/";
    LibraryTrack record;
    HalFile file;
    if (loaded && loaded_track == track) {
        return;
    }
    loaded = true;
    loaded_track = track;
    lrc.count = 0;
    if (!library_read_track(library(), track, &record) ||
        !library_read_string(library(), record.path, path + 1, sizeof path - 1 - EXTENSION_BYTES)) {
        return;
    }
    /* El nombre de la pista con otra extension: el ultimo punto tras la ultima barra. */
    size_t length = 0;
    size_t dot = 0;
    for (; path[length] != '\0'; length++) {
        dot = path[length] == '.' ? length : path[length] == '/' ? 0 : dot;
    }
    for (size_t index = 0; index < sizeof EXTENSIONS / sizeof EXTENSIONS[0]; index++) {
        __builtin_memcpy(path + (dot > 0 ? dot : length), EXTENSIONS[index], EXTENSION_BYTES);
        if (hal_file_open(&file, path)) {
            read_file(file);
            hal_file_close(&file);
            return;
        }
    }
}

bool lrc_any(void)
{
    return loaded && lrc.count > 0;
}

int lrc_current(uint32_t position_ms, uint32_t duration_ms)
{
    if (lrc.count == 0) {
        return LRC_NONE;
    }
    if (!lrc.timed) {
        return duration_ms == 0 ? 0 : (int)(position_ms / (duration_ms / lrc.count + 1));
    }
    int current = LRC_NONE;
    while (current + 1 < lrc.count && lrc.times_ms[current + 1] <= position_ms) {
        current++;
    }
    return current;
}

const char *lrc_line(int index)
{
    return index >= 0 && index < lrc.count ? lrc.text + lrc.texts[index] : "";
}
