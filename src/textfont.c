#include "textfont.h"
#include  "arena.h"
#include <Windows.h>

TextFont *text_font_init(Arena *arena, const char* fontPath, f32 fontSize){
    u64 size = sizeof(TextFont);
    TextFont *result = arena_push(arena, sizeof(TextFont));
    result->path = arena_push(arena, strlen(fontPath) + 1);
    strncpy_s((char*)result->path, strlen(fontPath) + 1, (char*)fontPath, _TRUNCATE);
    result->size = fontSize;
    result->obj = TTF_OpenFont(result->path, result->size);
    
    if(!result->obj)
        MessageBoxA(NULL, SDL_GetError(), "", MB_OK | MB_ICONERROR);
    return result;
}