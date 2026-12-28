#include "corintia/media.h"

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

bool media_play(BrowseQuery tracks, int position, bool shuffled)
{
    PlayerListStart start = {.source = tracks,
                             .position = (uint32_t)position,
                             .seed = services.now_ms,
                             .in_order = !shuffled && services.player.shuffle == SHUFFLE_OFF,
                             .shuffled = shuffled};
    return player_play_from(&services.player, start);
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
