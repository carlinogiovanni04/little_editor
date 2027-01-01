#ifndef CARET_H
#define CARET_H

#include "types.h"
#include "platform.h"
#include "textfont.h"
#include "textbuffer.h"
#include "theme.h"
#include "arena.h"


#include <SDL3/SDL.h>

typedef enum
{
        CARET_TYPE_LINE,
        CARET_TYPE_BLOCK
} CaretType;

typedef struct {
    PlatformWindow *window;
    Arena *arena;
    f32 alpha;
    u64 last_activity_ms;
    u64 blink_period_ms;
    f32 x;
    f32 y;
    f32 width;
    f32 height;
    f32 target_x;
    f32 target_y;
    f32 target_h;
    b32 initialized;
    b32 animated;
    CaretType type;
} Caret;

Caret *caret_init(Arena *arena, PlatformWindow *window, u64 last_activity_ms, u64 blink_period_ms, CaretType type, b32 animated);
void caret_draw(Caret *caret, Theme *theme);


void caret_notify_activity(Caret *caret);

u8 caret_alpha(const Caret *caret);
void caret_compute_rect(TextBuffer *buf, TTF_Font *font, f32 origin_x, f32 origin_y, f32 width, SDL_FRect *out);
void caret_update(Caret *caret, const SDL_FRect *target, f32 dt_ms);
void caret_get_rects(const Caret *caret, SDL_FRect *caret_rect, SDL_FRect *smear_rect, b32 *has_smear);

#endif
