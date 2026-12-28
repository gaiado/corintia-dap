#include "corintia/lang.h"

#include "corintia/text.h"

static bool english;

void lang_use_english(bool use)
{
    english = use;
}

bool lang_is_english(void)
{
    return english;
}

const char *tr(const char *spanish)
{
    if (!english) {
        return spanish;
    }
    int low = 0;
    int high = TRANSLATION_COUNT - 1;
    while (low <= high) {
        int middle = low + (high - low) / 2;
        int order = text_compare(spanish, TRANSLATIONS[middle].spanish);
        if (order == 0) {
            return TRANSLATIONS[middle].english;
        }
        if (order < 0) {
            high = middle - 1;
        } else {
            low = middle + 1;
        }
    }
    return spanish;
}
