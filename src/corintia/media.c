#include "corintia/media.h"
#include "corintia/lang.h"
#include "corintia/text.h"
#include "hal/system.h"

#include "corintia/services.h"

enum {
    SEARCH_LIMIT = 4000
};

bool media_track(uint16_t track, TrackText *text)
{
    LibraryTrack record;
    LibraryAlbum album;
    LibraryGroup artist;
    *text = (TrackText){0};
    if (!library_read_track(library(), track, &record)) {
        return false;
    }
    text->album_index = record.album;
    text->artist_index = record.artist;
    text->duration_ms = record.duration_ms;
    (void)library_read_string(library(), record.title, text->title, sizeof text->title);
    if (library_read_album(library(), record.album, &album)) {
        (void)library_read_string(library(), album.title, text->album, sizeof text->album);
    }
    if (library_read_group(library(), LIBRARY_ARTISTS, record.artist, &artist)) {
        (void)library_read_string(library(), artist.name, text->artist, sizeof text->artist);
    }
    /* Sin etiquetas el motor ya pone el nombre del archivo como titulo; lo demas se dice. */
    if (text->artist[0] == '\0') {
        text_copy(text->artist, sizeof text->artist, tr("Artista desconocido"));
    }
    if (text->album[0] == '\0') {
        text_copy(text->album, sizeof text->album, tr("Álbum desconocido"));
    }
    return true;
}

bool media_tracks_of(BrowseQuery parent, BrowseItem item, BrowseQuery *tracks)
{
    BrowseQuery child;
    if (item.kind == BROWSE_ITEM_TRACK || !browse_child(parent, item, &child)) {
        return false;
    }
    switch (child.kind) {
    case BROWSE_GROUP_ALBUMS:
        *tracks = browse_group_tracks(child);
        return true;
    case BROWSE_FOLDER:
        *tracks = browse_folder_tracks(child);
        return true;
    default:
        *tracks = child;
        return true;
    }
}

/* La cola que habia antes de reemplazarla, para poder deshacer. */
static struct {
    bool kept;
    bool offered;
    BrowseQuery source;
    int position;
    uint32_t position_ms;
} previous;

static void keep_queue(void)
{
    previous.kept = false;
    if (!status.playback.has_track) {
        return;
    }
    previous.source = services.player.queue.plan.source;
    previous.position = media_playing_position(previous.source);
    previous.position_ms = status.playback.position_ms;
    previous.kept = previous.position >= 0;
}

bool media_undo_offered(void)
{
    bool offered = previous.offered;
    previous.offered = false;
    return offered;
}

bool media_undo(void)
{
    if (!previous.kept) {
        return false;
    }
    previous.kept = false;
    PlayerListStart start = {.source = previous.source,
                             .position = (uint32_t)previous.position,
                             .seed = services.now_ms,
                             .in_order = services.player.shuffle == SHUFFLE_OFF};
    if (!player_play_from(&services.player, start)) {
        return false;
    }
    player_seek(&services.player, previous.position_ms);
    return true;
}

bool media_previous_queue(BrowseQuery *source, int *position)
{
    *source = previous.source;
    *position = previous.position;
    return previous.kept;
}

static bool same_list(BrowseQuery left, BrowseQuery right)
{
    return left.kind == right.kind && left.group == right.group && left.subject == right.subject &&
           left.artist == right.artist;
}

bool media_play(BrowseQuery tracks, int position, bool shuffled)
{
    /* Elegir otra pista de la misma lista no cambia la cola: no hay nada que deshacer. */
    if (status.playback.has_track && same_list(tracks, services.player.queue.plan.source)) {
        previous.kept = false;
    } else {
        keep_queue();
    }
    PlayerListStart start = {.source = tracks,
                             .position = (uint32_t)position,
                             .seed = services.now_ms,
                             .in_order = !shuffled && services.player.shuffle == SHUFFLE_OFF,
                             .shuffled = shuffled};
    if (!player_play_from(&services.player, start)) {
        previous.kept = false;
        return false;
    }
    previous.offered = previous.kept;
    return true;
}

int media_playing_position(BrowseQuery tracks)
{
    if (!status.playback.has_track) {
        return -1;
    }
    uint32_t count = browse_count(library(), tracks);
    BrowseItem item;
    uint32_t guess = status.playback.place.number > 0 ? status.playback.place.number - 1u : 0;
    if (guess < count && browse_item(library(), tracks, guess, &item) &&
        item.kind == BROWSE_ITEM_TRACK && item.index == status.playback.track) {
        return (int)guess;
    }
    for (uint32_t position = 0; position < count && position < SEARCH_LIMIT; position++) {
        hal_system_keep_alive();
        if (browse_item(library(), tracks, position, &item) && item.kind == BROWSE_ITEM_TRACK &&
            item.index == status.playback.track) {
            return (int)position;
        }
    }
    return -1;
}

bool media_play_row(BrowseQuery list, int position)
{
    BrowseQuery tracks = list;
    if (list.kind == BROWSE_FOLDER) {
        /* En una carpeta van primero las subcarpetas; la cola solo lleva las pistas. */
        BrowseItem item;
        int folders = 0;
        while (folders < position && browse_item(library(), list, (uint32_t)folders, &item) &&
               item.kind != BROWSE_ITEM_TRACK) {
            folders++;
        }
        tracks = browse_folder_tracks(list);
        position -= folders;
    }
    return media_play(tracks, position, false);
}

BrowseQuery media_album_tracks(uint16_t album)
{
    /* Se pide al motor y no se escribe a mano: una consulta con los campos a cero
     * significa «solo lo del artista 0», no «de cualquiera». */
    BrowseQuery tracks = {0};
    BrowseItem item = {BROWSE_ITEM_ALBUM, LIBRARY_ALBUMS, album};
    (void)browse_child(browse_root_query(BROWSE_ALBUMS), item, &tracks);
    return tracks;
}

bool media_play_in_album(uint16_t track)
{
    TrackText text;
    BrowseQuery tracks;
    if (!media_track(track, &text)) {
        return false;
    }
    tracks = media_album_tracks(text.album_index);
    uint32_t count = browse_count(library(), tracks);
    for (uint32_t position = 0; position < count; position++) {
        BrowseItem item;
        /* Un album con miles de pistas tarda: que no parezca un atasco. */
        hal_system_keep_alive();
        if (browse_item(library(), tracks, position, &item) && item.kind == BROWSE_ITEM_TRACK &&
            item.index == track) {
            return media_play(tracks, (int)position, false);
        }
    }
    return false;
}

/* El motor solo reproduce listas de su biblioteca; un conjunto suelto se arma con su cola
 * "a continuacion". Las pistas se apuntan en ella directamente y solo la ultima pasa por el
 * reproductor, que es quien la guarda: asi la tarjeta se escribe una vez y no una por pista. */
bool media_play_set(const uint16_t *tracks, int count, int start)
{
    if (start < 0 || start >= count || !media_play_in_album(tracks[start])) {
        return false;
    }
    int last = count - 1;
    for (int index = start + 1; index < last; index++) {
        (void)up_next_add(&services.player.up_next, tracks[index]);
    }
    if (last > start) {
        (void)player_add_to_up_next(&services.player, tracks[last]);
    }
    return true;
}

#ifdef ECHO_SORT_FOLD_LOADER
#include "corintia/faces.h"

/* Solo en el aparato: en el simulador la tabla va dentro del programa. */
const FoldTable *corintia_fold_table(void)
{
    const CorintiaFaces *faces = hal_system_load_faces();
    return faces != NULL && faces->magic == CORINTIA_FACES_MAGIC ? &faces->fold : NULL;
}
#endif
