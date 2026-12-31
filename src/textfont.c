#include "textfont.h"
#include "arena.h"
#include <string.h>

TextFont *text_font_init(Arena *arena, const char* fontPath, f32 fontSize){
    TextFont *result = arena_push(arena, sizeof(TextFont));
    u64 len = strlen(fontPath);
    result->path = arena_push(arena, len + 1);
    memcpy((void *)result->path, fontPath, len + 1);

    result->size = fontSize;
    result->obj = TTF_OpenFont(result->path, result->size);

    if(!result->obj){
        THROW_EXCEPTION("Font not found");
    }
    return result;
}
