#include "corintia/format_tag.h"

#include <stddef.h>

#include "core/format.h"
#include "core/string_builder.h"
#include "corintia/draw.h"
#include "corintia/theme.h"
#include "gfx/text.h"

typedef enum Quality {
    QUALITY_LOSSY,
    QUALITY_LOSSLESS,
    QUALITY_HIRES
} Quality;

enum {
    CD_BITS = 16,
    CD_RATE_LIMIT = 48000, /* hasta aqui es calidad de CD; por encima, alta resolucion */
    PART_BYTES = 12,
    PART_COUNT = 3,
    PAD = 5
};

/* Tinta sobre el relleno dorado o verde: oscura en los dos esquemas. */
#define COLOR_ON_QUALITY COLOR_RGB(0x10, 0x14, 0x18)

/* Sin perdida: lo que sale es lo que se grabo. */
static bool lossless(HalAudioCodec codec)
{
    return codec == HAL_AUDIO_CODEC_FLAC || codec == HAL_AUDIO_CODEC_WAV ||
           codec == HAL_AUDIO_CODEC_ALAC;
}

static Quality quality_of(HalAudioFormat format)
{
    if (!lossless(format.codec)) {
        return QUALITY_LOSSY;
    }
    return format.bits_per_sample > CD_BITS || format.sample_rate > CD_RATE_LIMIT
               ? QUALITY_HIRES
               : QUALITY_LOSSLESS;
}

static const char *codec_name(HalAudioCodec codec)
{
    static const char *const NAMES[] = {"",    "FLAC", "MP3", "WAV",   "ALAC",
                                        "AAC", "OPUS", "QOA", "VORBIS"};
    return (size_t)codec < sizeof NAMES / sizeof NAMES[0] ? NAMES[codec] : "";
}

/* El dato del medio: los bits si el formato los conserva; si no, la tasa de bits, que es
 * lo que dice cuanto se ha recortado. */
static void format_depth(HalAudioFormat format, char *text, size_t capacity)
{
    StringBuilder builder = string_builder_make(text, capacity);
    text[0] = '\0';
    if (lossless(format.codec) && format.bits_per_sample != 0) {
        string_builder_append_unsigned(&builder, format.bits_per_sample);
        string_builder_append(&builder, " bit");
    } else if (!lossless(format.codec) && format.bitrate_kbps != 0) {
        string_builder_append_unsigned(&builder, format.bitrate_kbps);
        string_builder_append(&builder, " kbps");
    }
}

void format_tag_draw(Canvas *canvas, int x, int top, HalAudioFormat format, bool right)
{
    char depth[PART_BYTES];
    char rate[PART_BYTES] = "";
    const char *const parts[PART_COUNT] = {codec_name(format.codec), depth, rate};
    Quality quality = quality_of(format);
    Color fill = quality == QUALITY_HIRES      ? COLOR_HIRES
                 : quality == QUALITY_LOSSLESS ? COLOR_LOSSLESS
                                               : COLOR_LINE;
    Color ink = quality == QUALITY_HIRES      ? COLOR_HIRES_INK
                : quality == QUALITY_LOSSLESS ? COLOR_LOSSLESS_INK
                                              : COLOR_DIM;
    Color on_fill = quality == QUALITY_LOSSY ? COLOR_TEXT : COLOR_ON_QUALITY;
    int text_top = draw_centred_top(FONT_SMALL, top, FORMAT_TAG_HEIGHT);
    if (parts[0][0] == '\0') {
        return;
    }
    format_depth(format, depth, sizeof depth);
    if (format.sample_rate != 0) {
        format_sample_rate(format.sample_rate, rate, sizeof rate);
    }
    if (right) {
        for (int part = 0; part < PART_COUNT; part++) {
            x -= parts[part][0] != '\0' ? text_width(FONT_SMALL, parts[part]) + 2 * PAD : 0;
        }
    }
    for (int part = 0; part < PART_COUNT; part++) {
        if (parts[part][0] == '\0') {
            continue;
        }
        int width = text_width(FONT_SMALL, parts[part]) + 2 * PAD;
        /* Cada segmento se pinta entero del color del borde y, salvo el primero, se vacia
         * por dentro: los bordes vecinos se solapan en una sola linea. */
        canvas_fill_rect(canvas, (Rect){x, top, width, FORMAT_TAG_HEIGHT}, fill);
        if (part > 0) {
            canvas_fill_rect(canvas, (Rect){x, top + 1, width - 1, FORMAT_TAG_HEIGHT - 2},
                             COLOR_VIEW);
        }
        draw_text(canvas, FONT_SMALL, part == 0 ? on_fill : ink, x + PAD, text_top, parts[part]);
        x += width;
    }
}
