#pragma once

#include "corintia/input.h"
#include "corintia/list.h"
#include "gfx/canvas.h"
#include "library/library_browse.h"

/* Paginas y navegacion.
 *
 * Una pagina es una PageClass (su comportamiento) mas un PageState (lo poco que recuerda:
 * que lista muestra y donde esta el cursor). La navegacion guarda una pila de estados, de
 * modo que volver atras devuelve cada lista a su sitio. Una hoja es una pagina que se
 * dibuja encima de la de arriba y se cierra con Power.
 *
 * Cada fotograma: prepare lee del motor lo que haga falta y lo deja en un PageView; draw
 * pinta solo desde el PageView, porque se llama una vez por cada tira de la pantalla. */
enum {
    PAGE_TITLE_BYTES = 64,
    PAGE_FOOTER_BYTES = 64,
    PAGE_POSITION_BYTES = 16,
    NAV_DEPTH = 10
};

enum {
    ALBUM_SET_FAVORITES,
    ALBUM_SET_RECENTS
};

typedef struct PageState {
    BrowseQuery query;
    ListView list;
    int subject; /* dato propio de cada pagina */
} PageState;

typedef struct PageView {
    ListFrame list;
    char title[PAGE_TITLE_BYTES];
    char footer[PAGE_FOOTER_BYTES];
    char position[PAGE_POSITION_BYTES];
} PageView;

typedef struct PageClass {
    void (*enter)(PageState *state);
    void (*prepare)(PageState *state, PageView *view);
    void (*input)(PageState *state, InputAction event);
    void (*draw)(const PageState *state, const PageView *view, Canvas *canvas);
} PageClass;

void nav_start(const PageClass *home);
void nav_push(const PageClass *page, PageState state);
/* Vuelve una pagina atras. Devuelve false si ya estaba en Inicio. */
bool nav_back(void);
/* Vuelve hasta `page` si esta en el camino; false, y no cambia nada, si no esta. */
bool nav_back_to(const PageClass *page);
void nav_home(void);
void nav_open_sheet(const PageClass *sheet, PageState state);
void nav_close_sheet(void);
bool nav_sheet_open(void);
/* Estado de la pagina que hay debajo de la hoja abierta. */
PageState *nav_page_state(void);
int nav_depth(void);
/* true si `page` es la pagina que se ve (debajo de la hoja, si hay una). */
bool nav_shows(const PageClass *page);

void nav_input(InputAction event);
void nav_prepare(void);
void nav_draw(Canvas *canvas);

/* Paginas. */
extern const PageClass PAGE_HOME;
extern const PageClass PAGE_BROWSE;
extern const PageClass PAGE_ALBUM_SET; /* subject: ALBUM_SET_FAVORITES o ALBUM_SET_RECENTS */
extern const PageClass PAGE_BLUETOOTH;
extern const PageClass PAGE_CLOCK;
extern const PageClass PAGE_REST;
extern const PageClass PAGE_FAVORITE_TRACKS;
extern const PageClass PAGE_MOST_PLAYED;
extern const PageClass PAGE_EQUALIZER;
extern const PageClass PAGE_ABOUT;
extern const PageClass PAGE_FILTER;
/* Nombre corto del filtro del DAC, para mostrarlo como valor. */
const char *filter_brief(uint8_t filter);
extern const PageClass PAGE_WELCOME;
extern const PageClass PAGE_NOW_PLAYING;
extern const PageClass PAGE_SEARCH;
extern const PageClass PAGE_SETTINGS;
extern const PageClass PAGE_TRACK_INFO; /* subject: numero de pista */
extern const PageClass PAGE_SIGNAL;
/* Nombre y valor de la fila `index` de los ajustes de sonido que ensena PAGE_SIGNAL, con las
 * palabras de Configurar. Devuelve el nombre; el valor queda en `text`. */
const char *settings_signal_row(int index, char *text, size_t capacity);
/* Hojas. */
extern const PageClass SHEET_LETTERS;
extern const PageClass SHEET_ACTIONS;
extern const PageClass SHEET_PLAYING;
extern const PageClass SHEET_POWER;
extern const PageClass SHEET_RESET;
extern const PageClass SHEET_SEEK;

/* Abre la lista `query` con el cursor en `position`. */
void browse_open(BrowseQuery query, int position);
/* La fila por la que se iba en una lista de Inicio; 0 si no se ha estado o cambio la musica. */
int browse_remembered(BrowseKind kind);
/* Rellena la fila de un elemento de la biblioteca, igual en todas las paginas. */
void browse_fill_row(BrowseQuery query, BrowseItem item, Row *row);
/* true si la lista esta ordenada por nombre y admite el indice de letras. */
bool browse_has_letters(BrowseKind kind);
/* Fila donde empieza la letra siguiente (direction 1) o la actual o anterior (-1) a la de
 * `row`; `letter` recibe esa letra para enseñarla. */
int letters_neighbour(BrowseQuery query, int row, int direction, char *letter);
/* Estado del Bluetooth en pocas palabras: No, Sin conectar o el nombre de lo conectado. */
const char *bluetooth_summary(void);
/* PAGE_WELCOME con estos `subject` solo repasa los gestos, o solo elige el idioma, y vuelve. */
enum {
    WELCOME_REVIEW = 2,
    WELCOME_LANGUAGE = 3
};
/* Nombre del ajuste del ecualizador en uso. */
const char *equalizer_preset_name(void);
/* Pasa al ajuste siguiente de la lista del ecualizador, dando la vuelta. */
void equalizer_next_preset(void);
/* Abre Reproduciendo, sin apilarla dos veces. */
void now_playing_open(void);
/* Si se quiere ver la letra en vez de la caratula cuando la pista la trae. */
bool now_playing_lyrics_wanted(void);
/* Que boton de la barra de Reproduciendo esta resaltado. Lo devuelve a su reposo cuando
 * lleva un rato sin tocarse, asi que hay que preguntarlo en cada fotograma. */
uint32_t now_playing_focus(void);
