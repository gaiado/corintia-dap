#pragma once

#include "gfx/font.h"

/* Generado por tools/build_assets.py. Cada icono es un glifo de FONT_CORINTIA_ICONS_16. */
typedef enum IconId {
    ICON_PERSON,
    ICON_DISC,
    ICON_NOTE,
    ICON_TAG,
    ICON_LINES,
    ICON_FOLDER,
    ICON_CLOCK,
    ICON_SHUFFLE,
    ICON_SEARCH,
    ICON_GEAR,
    ICON_STAR,
    ICON_STAR_FILLED,
    ICON_PLAY,
    ICON_PAUSE,
    ICON_CHECK,
    ICON_VOLUME,
    ICON_USB,
    ICON_WARNING,
    ICON_BLUETOOTH,
    ICON_REPEAT,
    ICON_BACK,
    ICON_FORWARD,
    ICON_BARS,
    ICON_POWER,
    ICON_MOON,
    ICON_TRACK_END,
    ICON_CLOSE,
    ICON_MORE,
    ICON_TRACK_START,
    ICON_SUN,
    ICON_WHEEL,
    ICON_INFO,
    ICON_COUNT
} IconId;

enum {
    ICON_SIZE = 16,
    ICON_FIRST_CODEPOINT = 0xE000
};

extern const Font FONT_CORINTIA_ICONS_16;
