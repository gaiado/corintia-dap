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
