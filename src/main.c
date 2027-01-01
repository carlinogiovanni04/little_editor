#define SDL_MAIN_HANDLED

#include "types.h"
#include "string8.h"
#include "platform.h"
#include "textfont.h"
#include "utf8.h"
#include "ui.h"
#include "caret.h"
#include "textbuffer.h"
#include "arena.h"
#include "theme.h"
#include "fileio.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_ttf/SDL_ttf.h>

typedef struct{
    UiElement *btn_new_file;
    UiElement *btn_open_file;
    UiElement *btn_save_file;
    u64 count;
} EditorUiElements;

static EditorUiElements editor_ui_elements_create(UiContext *context)
{
    PlatformWindow *window = context->window;
    Theme *theme = &window->theme;
    int gap = 16, btn_w = 180, btn_h = 48, cur_x = 16;
    int base_y = window->height - btn_h - 16;

    UiElement *btn_new_file = ui_context_element_add(context, UI_ELEMENT_TYPE_BUTTON, btn_w, btn_h, cur_x, base_y, "New",
                                                     theme->ui_normal, theme->ui_hovered, theme->ui_active, theme->text);
    cur_x += btn_w + gap;
    UiElement *btn_open_file = ui_context_element_add(context, UI_ELEMENT_TYPE_BUTTON, btn_w, btn_h, cur_x, base_y, "Open",
                                                      theme->ui_normal, theme->ui_hovered, theme->ui_active, theme->text);
    cur_x += btn_w + gap;
    UiElement *btn_save_file = ui_context_element_add(context, UI_ELEMENT_TYPE_BUTTON, btn_w, btn_h, cur_x, base_y, "Save",
                                                      theme->ui_normal, theme->ui_hovered, theme->ui_active, theme->text);

    return (EditorUiElements){ btn_new_file, btn_open_file, btn_save_file, 3 };
}

static void editor_ui_elements_update(PlatformWindow *window, EditorUiElements elems)
{
    int gap = 16, btn_w = 180, btn_h = 48, cur_x = 16;
    int base_y = window->height - btn_h - 16;
    UiElement *btns[3] = { elems.btn_new_file, elems.btn_open_file, elems.btn_save_file };
    for (int i = 0; i < elems.count; ++i) {
        btns[i]->x = cur_x;
        btns[i]->y = base_y;
        btns[i]->width = btn_w;
        btns[i]->height = btn_h;
        cur_x += btn_w + gap;
    }
}

int main(int argc, char **argv)
{
    platform_init();
    Arena *arena = arena_init(1024ULL * 1024ULL * 1024ULL);
    PlatformWindow *window = platform_window_create(arena, L"Little Editor", 1280, 720, false, "Iosevka.ttf", 32.0f);

    TextBuffer *buf = text_buffer_create(arena);
    FileState file_state;
    file_state_init(&file_state, buf, window);
    if (argc > 1) file_open_path(&file_state, argv[1]);

    UiContext *context = ui_context_create(arena, window);
    EditorUiElements elems = editor_ui_elements_create(context);
    Caret *caret = caret_init(arena, window, platform_get_ticks(), 900, CARET_TYPE_LINE, true);

    b32 running = true, shiftDown = false, ctrlDown = false;
    platform_window_start_text_input(window);
    u64 last_frame_ms = platform_get_ticks();

    while (running)
    {
        ui_context_begin_frame(context);
        while (platform_window_poll_events(window))
        {
            const SDL_Event *event = &window->event;
            ui_context_handle_event(context);

            switch (event->type)
            {
            case SDL_EVENT_QUIT:
                running = false;
                break;
            case SDL_EVENT_KEY_UP:
            {
                SDL_Scancode sc = event->key.scancode;
                if (sc == SDL_SCANCODE_LSHIFT || sc == SDL_SCANCODE_RSHIFT) shiftDown = false;
                if (sc == SDL_SCANCODE_LCTRL || sc == SDL_SCANCODE_RCTRL) ctrlDown = false;
            } break;
            case SDL_EVENT_TEXT_INPUT:
                if (event->text.text && event->text.text[0] != '\0') {
                    const char *p = event->text.text;
                    while (*p) {
                        wchar_t hi = 0, lo = 0;
                        int count = 0;
                        size_t step = utf8_next_wchar(p, &hi, &lo, &count);
                        if (step == 0 || count == 0) break;
                        text_buffer_insert_num_chars(buf, hi, 1);
                        if (count == 2) text_buffer_insert_num_chars(buf, lo, 1);
                        p += step;
                    }
                    caret_notify_activity(caret);
                }
                break;
            case SDL_EVENT_KEY_DOWN:
            {
                SDL_Scancode sc = event->key.scancode;
                if (sc == SDL_SCANCODE_LSHIFT || sc == SDL_SCANCODE_RSHIFT) shiftDown = true;
                else if (sc == SDL_SCANCODE_CAPSLOCK) shiftDown = !shiftDown;
                if (sc == SDL_SCANCODE_LCTRL || sc == SDL_SCANCODE_RCTRL) ctrlDown = true;

                if (sc == SDL_SCANCODE_F11) {
                    platform_window_toggle_fullscreen(window);
                    editor_ui_elements_update(window, elems);
                }

                if (sc == SDL_SCANCODE_ESCAPE) running = false;
                else if (ctrlDown && sc == SDL_SCANCODE_S) {
                    if (shiftDown) file_save_dialog(&file_state);
                    else file_save(&file_state);
                }
                else if (ctrlDown && sc == SDL_SCANCODE_O) file_open_dialog(&file_state);
                else if (sc == SDL_SCANCODE_BACKSPACE) {
                    if (ctrlDown && shiftDown) text_buffer_delete_line(buf, buf->current);
                    else text_buffer_backspace(buf, ctrlDown ? 5 : 1);
                    caret_notify_activity(caret);
                }
                else if (sc == SDL_SCANCODE_K && ctrlDown && shiftDown) {
                    text_buffer_delete_line(buf, buf->current);
                    caret_notify_activity(caret);
                }
                else if (sc == SDL_SCANCODE_TAB) {
                    text_buffer_insert_num_chars(buf, ' ', TEXT_BUFFER_INDENT_SIZE);
                    caret_notify_activity(caret);
                }
                else if (sc == SDL_SCANCODE_RETURN) {
                    text_buffer_new_line_at_cursor(buf);
                    caret_notify_activity(caret);
                }
                else if (sc == SDL_SCANCODE_LEFT || sc == SDL_SCANCODE_RIGHT) {
                    i64 dir = sc == SDL_SCANCODE_LEFT ? -1 : 1;
                    text_buffer_move_cursor(buf, 0, dir * (ctrlDown ? 5 : 1));
                    caret_notify_activity(caret);
                }
                else if (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_DOWN) {
                    text_buffer_move_cursor(buf, sc == SDL_SCANCODE_UP ? -1 : 1, 0);
                    caret_notify_activity(caret);
                }
            } break;
            }
        }

        file_state_update(&file_state);
        ui_context_update(context);
        if (elems.btn_new_file->clicked) text_buffer_set_text(buf, L"", 1);
        else if (elems.btn_open_file->clicked) file_open_dialog(&file_state);
        else if (elems.btn_save_file->clicked) file_save_dialog(&file_state);

        u64 mark = arena->pos;
        text_buffer_draw(buf, window);
        arena_pop_to(arena, mark);

        u64 now_ms = platform_get_ticks();
        f32 dt_ms = (f32)(now_ms - last_frame_ms);
        last_frame_ms = now_ms;
        SDL_FRect target_rect;
        caret_compute_rect(buf, window->text->font->obj, 0.0f, 0.0f, caret->width, &target_rect);
        caret_update(caret, &target_rect, dt_ms);
        caret_draw(caret, &window->theme);

        ui_context_draw(context);
        platform_window_renderer_present(window);
    }

    platform_end(window);
    arena_destroy(arena);
    return 0;
}
