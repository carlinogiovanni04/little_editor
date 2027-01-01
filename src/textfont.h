/* date = October 29th 2026 5:29 pm */

#ifndef TEXTFONT_H
#define TEXTFONT_H

#include <SDL3_ttf/SDL_ttf.h>
#include "arena.h"
#include "types.h"
#include "string8.h"

typedef struct{
    const char *path;
    f32  size;
    TTF_Font *obj;
    //Color *color;
} TextFont;

TextFont *text_font_init(Arena *arena,const char* fontPath, f32 fontSize);



#endif //TEXTFONT_H
