#include "caret.h"
#include "utf8.h"
#include <SDL3/SDL.h>
#include <stdint.h>
#include <wchar.h>


Caret *caret_init(Arena *arena, PlatformWindow *window, u64 last_activity_ms, u64 blink_period_ms, CaretType type, b32 animated)
{
    if (!arena) return NULL;

    Caret *result = (Caret *)arena_push(arena, sizeof(Caret));
    if (!result) return NULL;

    result->arena = arena;
    result->window = window;
    result->last_activity_ms = last_activity_ms;
    result->blink_period_ms = (blink_period_ms > 0) ? blink_period_ms : 900;
    result->type = type;
    result->animated = animated;
    result->width = (type == CARET_TYPE_LINE) ? 2.0f : 12.0f;

    return result;
}

void caret_notify_activity(Caret *caret)
{
    if (!caret) return;
    caret->last_activity_ms = platform_get_ticks();
}

u8 caret_alpha(const Caret *caret)
{
    if (!caret) return 255;
    if (!caret->animated || caret->blink_period_ms == 0) return 255;

    u64 now = platform_get_ticks();
    u64 elapsed = now - caret->last_activity_ms;

    if (elapsed < 350) return 255;

    f32 phase = (f32)((elapsed - 350) % caret->blink_period_ms) / (f32)caret->blink_period_ms;
    f32 wave = 0.5f + 0.5f * SDL_cosf(phase * 6.2831853f);
    return (u8)(wave * 255.0f);
}

void caret_compute_rect(TextBuffer *buf, TTF_Font *font, f32 origin_x, f32 origin_y, f32 width, SDL_FRect *out)
{
    if (!out) return;

    int line_h = font ? TTF_GetFontHeight(font) : 32;
    if (line_h <= 0) line_h = 32;

    u64 row = (buf && buf->line_count > 0) ? buf->current : 0;
    if (buf && buf->line_count > 0 && row >= buf->line_count) row = buf->line_count - 1;

    String8 *line = (buf && buf->line_count > 0) ? buf->lines[row] : NULL;
    u64 col = (line && buf->col > line->size) ? line->size : (buf ? buf->col : 0);

    int w = 0;
    if (font && line && line->data && col > 0) {
        char utf8[4096];
        size_t utf8_len = wchar_prefix_to_utf8(line->data, col, 4, utf8, sizeof(utf8));
        if (utf8_len > 0) {
            TTF_GetStringSize(font, utf8, utf8_len, &w, NULL);
        }
    }

    out->x = origin_x + (f32)w;
    out->y = origin_y + (f32)(row * (u64)line_h);
    out->w = (width > 0.0f) ? width : 2.0f;
    out->h = (f32)line_h;
}

void caret_update(Caret *caret, const SDL_FRect *target, f32 dt_ms)
{
    if (!caret || !target) return;

    caret->target_x = target->x;
    caret->target_y = target->y;
    caret->target_h = target->h;

    switch (caret->type)
    {
    case CARET_TYPE_LINE:
        caret->width = 2.0f;
        break;
    case CARET_TYPE_BLOCK:
        caret->width = 12.0f;
        break;
    default:
        caret->width = 2.0f;
        break;
    }

    if (!caret->initialized) {
        caret->x = target->x;
        caret->y = target->y;
        caret->height = target->h;
        caret->initialized = true;
        return;
    }

    if (dt_ms > 100.0f) dt_ms = 100.0f;
    if (dt_ms < 0.0f) dt_ms = 0.0f;

    f32 t = 1.0f;
    if (caret->animated) {
        t = 1.0f - SDL_expf(-dt_ms / 45.0f);
    }

    caret->x += (target->x - caret->x) * t;
    caret->y += (target->y - caret->y) * t;
    caret->height += (target->h - caret->height) * t;

    if (!caret->animated) return;

    if (SDL_fabsf(target->x - caret->x) < 0.05f) caret->x = target->x;
    if (SDL_fabsf(target->y - caret->y) < 0.05f) caret->y = target->y;
    if (SDL_fabsf(target->h - caret->height) < 0.05f) caret->height = target->h;
}

void caret_get_rects(const Caret *caret, SDL_FRect *caret_rect, SDL_FRect *smear_rect, b32 *has_smear)
{
    if (!caret || !caret_rect || !smear_rect || !has_smear) return;

    caret_rect->x = caret->x;
    caret_rect->y = caret->y;
    caret_rect->w = caret->width;
    caret_rect->h = caret->height;

    smear_rect->x = 0.0f;
    smear_rect->y = 0.0f;
    smear_rect->w = 0.0f;
    smear_rect->h = 0.0f;
    *has_smear = false;

    f32 dx = SDL_fabsf(caret->target_x - caret->x);
    f32 dy = SDL_fabsf(caret->target_y - caret->y);

    if (dy > 0.5f) {
        f32 top = (caret->y < caret->target_y) ? caret->y : caret->target_y;
        f32 bottom_a = caret->y + caret->height;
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
        smear_rect->h = caret->height;
        *has_smear = true;
    }
}

void caret_draw(Caret *caret, Theme *theme)
{
    if (!caret || !caret->window || !theme) return;
    SDL_Renderer *renderer = caret->window->renderer;

    SDL_FRect caret_rect;
    SDL_FRect smear_rect;
    b32 has_smear = false;
    caret_get_rects(caret, &caret_rect, &smear_rect, &has_smear);
    u8 alpha = caret_alpha(caret);

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    if (has_smear)
    {
        SDL_SetRenderDrawColor(renderer, theme->caret.r, theme->caret.g, theme->caret.b, (u8)(alpha * 0.35f));
        SDL_RenderFillRect(renderer, &smear_rect);
    }

    SDL_SetRenderDrawColor(renderer, theme->caret.r, theme->caret.g, theme->caret.b, alpha);
    SDL_RenderFillRect(renderer, &caret_rect);
}
