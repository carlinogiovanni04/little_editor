#include "text_buffer.h"


void text_buffer_init(TextBuffer* buffer, const char* text, i64 length)
{
    buffer->text = text;
    buffer->length = length;
}
