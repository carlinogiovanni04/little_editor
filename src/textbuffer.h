#include "types.h"

typedef struct
{
    const char* text;
    i64 length;
} TextBuffer;

void text_buffer_init(TextBuffer* buffer, const char* text, i64 length);
