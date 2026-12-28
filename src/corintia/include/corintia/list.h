#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "corintia/icons.h"
#include "gfx/canvas.h"

/* Lista vertical: el componente de casi todas las paginas.
 *
 * Una pagina guarda un ListView (donde esta el cursor) y describe sus filas con un
 * ListModel. Antes de dibujar, list_prepare copia las filas visibles a un ListFrame, y
 * list_draw pinta solo desde el: el dibujo se repite por cada tira de la pantalla y no
 * debe volver a leer la biblioteca. */
enum {
    ROW_LABEL_BYTES = 80,
    ROW_DETAIL_BYTES = 80,
    ROW_VALUE_BYTES = 20,
    LIST_VISIBLE_ROWS = 12,
    NO_ALBUM = 0xFFFF
};

typedef enum RowKind {
    ROW_SIMPLE,  /* una linea: icono, texto y valor */
    ROW_DOUBLE,  /* dos lineas, con caratula opcional */
    ROW_SECTION, /* titulo de seccion; el cursor la salta */
    ROW_TOGGLE,  /* una linea con interruptor */
    ROW_SLIDER   /* dos lineas: texto, valor y una barra; tirador solo mientras se cambia */
} RowKind;

typedef struct Row {
    RowKind kind;
    bool has_icon;
    IconId icon;
    uint16_t cover_album; /* NO_ALBUM si la fila no lleva caratula */
    bool playing;         /* la pista que suena: marca y seminegrita */
    bool dimmed;
    bool divider;  /* linea de separacion encima */
    bool on;       /* estado de ROW_TOGGLE; en ROW_SLIDER, que se esta cambiando */
    uint8_t level; /* ROW_SLIDER: valor entre 0 y `levels` */
    uint8_t levels;
    char label[ROW_LABEL_BYTES];
    char detail[ROW_DETAIL_BYTES];
    char value[ROW_VALUE_BYTES];
} Row;

typedef struct ListModel {
    int (*count)(const void *context);
    void (*row)(const void *context, int index, Row *row);
    const void *context;
} ListModel;

typedef struct ListView {
    int top;
    int cursor;
} ListView;

typedef struct ListFrame {
    Rect area;
    int count;
    int cursor;
    int first;
    int shown;
    Row rows[LIST_VISIBLE_ROWS];
    int tops[LIST_VISIBLE_ROWS];
} ListFrame;

void list_reset(ListView *view, ListModel model);
/* Mueve el cursor `steps` filas; da la vuelta en los extremos. */
void list_move(ListView *view, ListModel model, int steps);
/* Lleva el cursor a `index` y lo deja arriba. */
enum {
    LIST_STRIDE_ROWS = 5, /* filas por clic girando rapido: mas o menos una pantalla */
    LIST_STRIDE_FROM = 12 /* en listas mas cortas el giro rapido va fila a fila */
};

/* Un paso de rueda; girando rapido en una lista larga, una pantalla, sin dar la vuelta. */
void list_turn(ListView *view, ListModel model, int direction, bool fast);
void list_jump(ListView *view, ListModel model, int index);
void list_prepare(ListFrame *frame, ListView *view, ListModel model, Rect area);
void list_draw(const ListFrame *frame, Canvas *canvas);
/* Fila en blanco con los valores por omision. */
Row row_blank(RowKind kind);

/* Preferencias de todas las listas: si el cursor da la vuelta al llegar a un extremo y si
 * las filas dobles muestran caratula. */
void list_configure(bool wrap, bool covers);
