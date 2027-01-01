#ifndef PLATFORM_H
#define PLATFORM_H

#include "arena.h"
#include "string8.h"
#include "types.h"
#include "theme.h"
#include "textfont.h"
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

typedef struct{
    TTF_Text *handle;
    TTF_TextEngine *engine;
    TextFont *font;
} PlatformText;

typedef struct{
    SDL_Window *handle;
    SDL_Renderer *renderer;
    SDL_Event event;
    Theme theme;
    i32 width;
    i32 height;
    i32 x;
    i32 y;
    String8 *title;
    b32 fullscreen;
    PlatformText *text;
} PlatformWindow;

void platform_init();
void platform_end(PlatformWindow *window);

PlatformWindow *platform_window_create(Arena *arena, const wchar_t *title, int width, int height, b32 fullscreen, const char *font_path, f32 font_size);
void            platform_window_toggle_fullscreen(PlatformWindow *window);
void            platform_window_start_text_input(PlatformWindow *window);
u64             platform_get_ticks();
b32             platform_window_poll_events(PlatformWindow *window);

void            platform_window_renderer_clear(PlatformWindow *window, Color color);
void            platform_window_renderer_present(PlatformWindow *window);

void            platform_window_text_set_string(PlatformText *text, const char *string, size_t length);
void            platform_text_draw(PlatformWindow *window);

#endif
