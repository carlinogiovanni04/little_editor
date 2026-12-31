#include "caret.h"

void caret_notify_activity(Caret *caret)
{
    caret->last_activity_ms = SDL_GetTicks();
}

u8 caret_alpha(const Caret *caret)
{
    if(!caret->animated) return 255;
   
    u64 now = SDL_GetTicks();
    u64 elapsed = now - caret->last_activity_ms;

    if (elapsed < 350) return 255;

    f32 phase = (f32)((elapsed - 350) % caret->blink_period_ms) / (f32)caret->blink_period_ms;
    f32 wave = 0.5f + 0.5f * SDL_cosf(phase * 6.2831853f);
    return (u8)(wave * 255.0f);
}

void caret_compute_rect(TextBuffer *buf, TTF_Font *font, f32 origin_x, f32 origin_y, f32 width, SDL_FRect *out)
{
    int line_h = TTF_GetFontHeight(font);
    if (line_h <= 0) line_h = 32;

    u64 row = (buf->line_count == 0) ? 0 : buf->current;
    String8 *line = (buf->line_count == 0) ? NULL : buf->lines[row];
    u64 col = (line && buf->col > line->size) ? line->size : buf->col;

    int w = 0;
    if (line && line->data && col > 0) {
        TTF_GetStringSize(font, (const char *)line->data, (size_t)col, &w, NULL);
    }

    out->x = origin_x + (f32)w;
    out->y = origin_y + (f32)(row * (u64)line_h);
    out->w = 8;
    out->h = (f32)line_h;
}

void caret_update(Caret *caret, const SDL_FRect *target, f32 dt_ms)
{
    caret->target_x = target->x;
    caret->target_y = target->y;
    caret->target_h = target->h;

    if (!caret->initialized) {
        caret->x = target->x;
        caret->y = target->y;
        caret->h = target->h;
        caret->initialized = true;
        return;
    }

    switch(caret->type)
    {
    case CARET_TYPE_LINE: caret->width  = 2.0f;
    case CARET_TYPE_BLOCK: caret->width = 12.0f;    
    }
            
    if (dt_ms > 100.0f) dt_ms = 100.0f;
    if (dt_ms < 0.0f) dt_ms = 0.0f;

    f32 t = 1.0f;
    
    if(caret->animated) {  t = 1.0f - SDL_expf(-dt_ms / 45.0f); }
    
    caret->x += (target->x - caret->x) * t;
    caret->y += (target->y - caret->y) * t;
    caret->h += (target->h - caret->h) * t;

    if(!caret->animated) return;

    if (SDL_fabsf(target->x - caret->x) < 0.05f) caret->x = target->x;
    if (SDL_fabsf(target->y - caret->y) < 0.05f) caret->y = target->y;
    if (SDL_fabsf(target->h - caret->h) < 0.05f) caret->h = target->h;
    
}

void caret_get_rects(const Caret *caret, SDL_FRect *caret_rect, SDL_FRect *smear_rect, b32 *has_smear)
{
    caret_rect->x = caret->x;
    caret_rect->y = caret->y;
    caret_rect->w = caret->width;
    caret_rect->h = caret->h;

    smear_rect->x = 0.0f;
    smear_rect->y = 0.0f;
    smear_rect->w = 0.0f;
    smear_rect->h = 0.0f;
    *has_smear = false;

    f32 dx = SDL_fabsf(caret->target_x - caret->x);
    f32 dy = SDL_fabsf(caret->target_y - caret->y);

    if (dy > 0.5f) {
        f32 top = (caret->y < caret->target_y) ? caret->y : caret->target_y;
        f32 bottom_a = caret->y + caret->h;
        f32 bottom_b = caret->target_y + caret->target_h;
        f32 bottom = (bottom_a > bottom_b) ? bottom_a : bottom_b;
        smear_rect->x = caret->x;
        smear_rect->y = top;
        smear_rect->w = caret->width;
        smear_rect->h = bottom - top;
        *has_smear = true;
    } else if (dx > 0.5f) {
        f32 left = (caret->x < caret->target_x) ? caret->x : caret->target_x;
        smear_rect->x = left;
        smear_rect->y = caret->y;
        smear_rect->w = dx + caret->width;
        smear_rect->h = caret->h;
        *has_smear = true;
    }
}
