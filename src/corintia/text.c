#include "corintia/text.h"

#include "core/string_builder.h"

void text_copy(char *target, size_t capacity, const char *source)
{
    StringBuilder builder = string_builder_make(target, capacity);
    string_builder_append(&builder, source);
}

void text_count(char *target, size_t capacity, uint32_t count, const char *one, const char *many)
{
    StringBuilder builder = string_builder_make(target, capacity);
    string_builder_append_unsigned(&builder, count);
    string_builder_append_char(&builder, ' ');
    string_builder_append(&builder, count == 1 ? one : many);
}

int text_compare_prefix(const char *left, const char *right, size_t length)
{
    const unsigned char *a = (const unsigned char *)left;
    const unsigned char *b = (const unsigned char *)right;
    for (; length > 0; length--, a++, b++) {
        if (*a != *b || *a == '\0') {
            return (int)*a - (int)*b;
        }
    }
    return 0;
}

int text_compare(const char *left, const char *right)
{
    return text_compare_prefix(left, right, (size_t)-1);
}
