#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "library/library_browse.h"

/* Lecturas de la biblioteca que usan varias paginas. */
enum {
    MEDIA_TEXT_BYTES = 80
};

typedef struct TrackText {
    char title[MEDIA_TEXT_BYTES];
    char artist[MEDIA_TEXT_BYTES];
    char album[MEDIA_TEXT_BYTES];
    uint16_t album_index;
    uint16_t artist_index;
    uint32_t duration_ms;
} TrackText;

bool media_track(uint16_t track, TrackText *text);
/* La lista de pistas que contiene `item` (album, artista, genero, lista o carpeta). */
bool media_tracks_of(BrowseQuery parent, BrowseItem item, BrowseQuery *tracks);
/* Empieza a reproducir la lista `tracks` desde `position`. */
bool media_play(BrowseQuery tracks, int position, bool shuffled);
/* Reproduce la pista de la fila `position` de `list` y lo que sigue en esa lista. */
bool media_play_row(BrowseQuery list, int position);
/* Reproduce `track` dentro de su album: la cola es el album, empezando por ella. */
/* La lista de pistas del album, entero: sin limitarla a un artista. */
BrowseQuery media_album_tracks(uint16_t album);
bool media_play_in_album(uint16_t track);
/* Reproduce un conjunto suelto de pistas desde `start`: suena la primera dentro de su
 * album y las demas van, en orden, a la cola del motor. Al acabarlas sigue ese album. */
bool media_play_set(const uint16_t *tracks, int count, int start);
/* Reproducir reemplaza la cola. media_undo_offered dice, una sola vez, si acaba de pasar;
 * media_undo devuelve la cola anterior con su pista y su punto. */
bool media_undo_offered(void);
bool media_undo(void);
/* La cola anterior, si se guarda una: su lista y la fila por la que iba. No sobrevive al
 * apagado. */
bool media_previous_queue(BrowseQuery *source, int *position);
/* Posicion de la pista que suena dentro de `tracks`, o -1. */
int media_playing_position(BrowseQuery tracks);
