#define SDL_MAIN_HANDLED
#include "platform.h"
#include <SDL3/SDL_main.h>
#include "utf8.h"

void platform_init()
{
    SDL_SetMainReady();
    SDL_Init(SDL_INIT_VIDEO);
    TTF_Init();
}

void platform_end(PlatformWindow *window)
{
    TTF_DestroyText(window->text->handle);
    TTF_DestroyRendererTextEngine(window->text->engine);
    SDL_DestroyRenderer(window->renderer);
    SDL_DestroyWindow(window->handle);
    TTF_Quit();
    SDL_Quit();
}

static b32 find_data_file(const char *name, char *out, size_t cap)
{
    const char *base = SDL_GetBasePath();
    const char *base_str = base ? base : "";

    char candidates[4][1024];
    int count = 0;
    SDL_snprintf(candidates[count++], sizeof(candidates[0]), "%s../data/%s", base_str, name);
    SDL_snprintf(candidates[count++], sizeof(candidates[0]), "data/%s", name);
    SDL_snprintf(candidates[count++], sizeof(candidates[0]), "%sdata/%s", base_str, name);
    SDL_snprintf(candidates[count++], sizeof(candidates[0]), "%s%s", base_str, name);

    for (int i = 0; i < count; ++i) {
        SDL_IOStream *io = SDL_IOFromFile(candidates[i], "rb");
        if (io) {
            SDL_CloseIO(io);
            SDL_snprintf(out, cap, "%s", candidates[i]);
            return true;
        }
    }

    return false;
}

PlatformWindow *platform_window_create(Arena *arena, const wchar_t *title, int width, int height, b32 fullscreen, const char *font_path, f32 font_size)
{
    PlatformWindow *window = (PlatformWindow *)arena_push(arena, sizeof(PlatformWindow));
    window->title = string8_create(arena, title);
    window->width = width;
    window->height = height;
    window->fullscreen = fullscreen;

    char path[1024];
    if (find_data_file("theme.init", path, sizeof(path))) theme_load(&window->theme, path);
    else theme_init_default(&window->theme);

    char resolved_font[1024];
    if (!find_data_file(font_path, resolved_font, sizeof(resolved_font)))
        SDL_snprintf(resolved_font, sizeof(resolved_font), "../data/%s", font_path);

    char *title_utf8 = wchar_to_utf8_arena(arena, window->title->data, window->title->size, NULL, 0);
    window->handle = SDL_CreateWindow(title_utf8, width, height, fullscreen ? SDL_WINDOW_FULLSCREEN : 0);
    window->renderer = SDL_CreateRenderer(window->handle, NULL);
    SDL_SetRenderVSync(window->renderer, true);

    PlatformText *text = arena_push(arena, sizeof(PlatformText));
    text->font = text_font_init(arena, resolved_font, font_size);
    text->engine = TTF_CreateRendererTextEngine(window->renderer);
    text->handle = TTF_CreateText(text->engine, text->font->obj, "", 0);
    window->text = text;
    return window;
}

void platform_window_toggle_fullscreen(PlatformWindow *window)
{
    window->fullscreen = !window->fullscreen;
    SDL_SetWindowFullscreen(window->handle, window->fullscreen);
    SDL_GetWindowSize(window->handle, &window->width, &window->height);
}

void platform_window_start_text_input(PlatformWindow *window)
{
    SDL_StartTextInput(window->handle);
}

u64 platform_get_ticks() { return SDL_GetTicks(); }

static void platform_window_renderer_set_color(PlatformWindow *window, Color color)
{
    SDL_SetRenderDrawColor(window->renderer, color.r, color.g, color.b, color.a);
}

void platform_window_renderer_clear(PlatformWindow *window, Color color)
{
    platform_window_renderer_set_color(window, color);
    SDL_RenderClear(window->renderer);
}

void platform_window_renderer_present(PlatformWindow *window)
{
    SDL_RenderPresent(window->renderer);
}

void platform_window_text_set_string(PlatformText *text, const char *string, size_t length)
{
    TTF_SetTextString(text->handle, string, length);
}

b32 platform_window_poll_events(PlatformWindow *window)
{
    return SDL_PollEvent(&window->event);
}

void platform_text_draw(PlatformWindow *window)
{
    Color col = window->theme.text;
    TTF_SetTextColor(window->text->handle, col.r, col.g, col.b, col.a);
    platform_window_renderer_clear(window, window->theme.background);
    TTF_DrawRendererText(window->text->handle, 0.0f, 0.0f);
}
