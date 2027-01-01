#define SDL_MAIN_HANDLED

#include "types.h"
#include "string8.h"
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
#include <stdio.h>

typedef struct{
    UiElement *btn_new_file;
    UiElement *btn_open_file;
    UiElement *btn_save_file;
} EditorUiElements;

static EditorUiElements editor_ui_elements_create(SDL_Window *window, UiContext *context, Theme theme)
{
    i32 win_w, win_h;
    SDL_GetWindowSize(window, &win_w, &win_h);

    int gap = 16;
    int btn_w = 180;
    int btn_h = 48;
    int base_y = win_h - btn_h - 16; // Window bottom margin
    int cur_x = 16;                  // Left margin

    UiElement *btn_new_file = ui_context_element_add(context, UI_ELEMENT_TYPE_BUTTON, btn_w, btn_h, cur_x, base_y, "New",
                                                     theme.ui_normal, theme.ui_hovered, theme.ui_active, theme.text);
    cur_x += btn_w + gap;
    UiElement *btn_open_file = ui_context_element_add(context, UI_ELEMENT_TYPE_BUTTON, btn_w, btn_h, cur_x, base_y, "Open",
                                                      theme.ui_normal, theme.ui_hovered, theme.ui_active, theme.text);
    cur_x += btn_w + gap;
    UiElement *btn_save_file = ui_context_element_add(context, UI_ELEMENT_TYPE_BUTTON, btn_w, btn_h, cur_x, base_y, "Save",
                                                      theme.ui_normal, theme.ui_hovered, theme.ui_active, theme.text);
    cur_x += btn_w + gap;

    return (EditorUiElements){
        btn_new_file,
        btn_open_file,
        btn_save_file,
    };

}

static void editor_ui_elements_update(SDL_Window *window, EditorUiElements elems, Theme theme)
{
    i32 win_w, win_h;
    SDL_GetWindowSize(window, &win_w, &win_h);

    int gap = 16;
    int btn_w = 180;
    int btn_h = 48;
    int base_y = win_h - btn_h - 16;
    int cur_x = 16;

    UiElement *btns[3] = { elems.btn_new_file, elems.btn_open_file, elems.btn_save_file };
    for (int i = 0; i < 3; ++i) {
        btns[i]->x = cur_x; 
        btns[i]->y = base_y;
        btns[i]->width = btn_w;
        btns[i]->height = btn_h;
        cur_x += btn_w + gap;
    }
    (void)theme;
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

    b32 found = false;
    for (int i = 0; i < count; ++i) {
        SDL_IOStream *io = SDL_IOFromFile(candidates[i], "rb");
        if (io) {
            SDL_CloseIO(io);
            SDL_snprintf(out, cap, "%s", candidates[i]);
            found = true;
            break;
        }
    }

    return found;
}

int main(int argc, char **argv)
{
    SDL_SetMainReady();
    SDL_Init(SDL_INIT_VIDEO);
    TTF_Init();

    Arena *arena = arena_init(1024ULL * 1024ULL * 1024ULL);

    Theme theme;
    char path[1024];
    if (find_data_file("theme.init", path, sizeof(path))) {
        theme_load(&theme, path);
    } else {
        theme_init_default(&theme);
    }

    char font_path[1024];
    if (!find_data_file("Iosevka.ttf", font_path, sizeof(font_path))) {
        SDL_snprintf(font_path, sizeof(font_path), "%s", "../data/Iosevka.ttf");
    }

    SDL_Window *window = SDL_CreateWindow("little editor", 1920, 1080, 0);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL);
    SDL_SetRenderVSync(renderer, true);

    TextFont *font = text_font_init(arena, font_path, 32.0f);
    TTF_TextEngine *engine = TTF_CreateRendererTextEngine(renderer);
    TextBuffer *buf = text_buffer_create(arena);
    FileState file_state;
    file_state_init(&file_state, buf);
    
    if (argc > 1) {
        file_open_path(&file_state, argv[1]);
    }

    TTF_Text *text = TTF_CreateText(engine, font->obj, "", 0);
    SDL_Event event = {0};
    UiContext *context = ui_context_create(arena, renderer, font);
    EditorUiElements elems = editor_ui_elements_create(window, context, theme);


//

/*
  Caret caret =
  {
  .last_activity_ms = SDL_GetTicks(),
  .blink_period_ms = 900,
  .type = CARET_TYPE_BLOCK,
  .animated = true
  };
*/  
    Caret *caret = caret_init(arena, renderer, SDL_GetTicks(), 900, CARET_TYPE_LINE, true);

    
    static b32 running = true;
    b32 shiftDown = false;
    b32 ctrlDown = false;

    SDL_StartTextInput(window);

    u64 last_frame_ms = SDL_GetTicks();

    b32 fullscreen = false;
    
    while (running)
    {

        ui_context_begin_frame(context);
        
         
        
        while (SDL_PollEvent(&event))
        {
            ui_context_handle_event(context, &event);
            
            switch (event.type)
            {
            case SDL_EVENT_QUIT:
            {
                running = false;
            }break;
            case SDL_EVENT_KEY_UP:
            {
                if (event.key.scancode == SDL_SCANCODE_LSHIFT || event.key.scancode == SDL_SCANCODE_RSHIFT)
                    shiftDown = false;
                if (event.key.scancode == SDL_SCANCODE_LCTRL || event.key.scancode == SDL_SCANCODE_RCTRL)
                    ctrlDown = false;
            }break;

            case SDL_EVENT_TEXT_INPUT:
            {
                if (event.text.text && event.text.text[0] != '\0') {
                    const char *p = event.text.text;
                    while (*p) {
                        wchar_t hi = 0, lo = 0;
                        int count = 0;
                        size_t step = utf8_next_wchar(p, &hi, &lo, &count);
                        if (step == 0 || count == 0) break;

                        text_buffer_insert_num_chars(buf, hi, 1);
                        if (count == 2) {
                            text_buffer_insert_num_chars(buf, lo, 1);
                        }
                        p += step;
                    }
                    caret_notify_activity(caret);
                }
            } break;
            case SDL_EVENT_KEY_DOWN:
            {

                if (event.key.scancode == SDL_SCANCODE_LSHIFT || event.key.scancode == SDL_SCANCODE_RSHIFT)
                {
                    shiftDown = true;
                }
                else if (event.key.scancode == SDL_SCANCODE_CAPSLOCK)
                {
                    shiftDown = !shiftDown;
                }

                if (event.key.scancode == SDL_SCANCODE_LCTRL || event.key.scancode == SDL_SCANCODE_RCTRL)
                {
                    ctrlDown = true;
                }

                if (event.key.scancode == SDL_SCANCODE_F11)
                {
                    fullscreen = !fullscreen;
                    SDL_SetWindowFullscreen(window, fullscreen);
                    
                    editor_ui_elements_update(window, elems, theme);
                    
                }
                
                if (event.key.scancode == SDL_SCANCODE_ESCAPE)
                {
                    running = false;
                }
                else if (ctrlDown && event.key.scancode == SDL_SCANCODE_S)
                {
                    if (shiftDown)
                    {
                        file_save_dialog(&file_state, window);
                    }
                    else
                    {
                        file_save(&file_state, window);
                    }
                }
                else if (ctrlDown && event.key.scancode == SDL_SCANCODE_O)
                {
                    file_open_dialog(&file_state, window);
                }
                else if (event.key.scancode == SDL_SCANCODE_BACKSPACE)
                {
                    if (ctrlDown && shiftDown)
                    {
                        text_buffer_delete_line(buf, buf->current);
                    }
                    else
                    {
                        text_buffer_backspace(buf, ctrlDown ? 5 : 1);
                    }
                    caret_notify_activity(caret);
                }
                else if (event.key.scancode == SDL_SCANCODE_K && ctrlDown && shiftDown)
                {
                    text_buffer_delete_line(buf, buf->current);
                    caret_notify_activity(caret);
                }
                else if (event.key.scancode == SDL_SCANCODE_TAB)
                {
                    text_buffer_insert_num_chars(buf, ' ', TEXT_BUFFER_INDENT_SIZE);
                    caret_notify_activity(caret);
                }
                else if (event.key.scancode == SDL_SCANCODE_RETURN)
                {
                    text_buffer_new_line_at_cursor(buf);
                    caret_notify_activity(caret);
                }

                // This is extremely simple, but I need it!
                else if (event.key.scancode == SDL_SCANCODE_LEFT && ctrlDown)
                {
                    text_buffer_move_cursor(buf, 0, -5);
                    caret_notify_activity(caret);
                }
                else if (event.key.scancode == SDL_SCANCODE_RIGHT && ctrlDown)
                {
                    text_buffer_move_cursor(buf, 0, 5);
                    caret_notify_activity(caret);
                }
                //
                
                else if (event.key.scancode == SDL_SCANCODE_LEFT)
                {
                    text_buffer_move_cursor(buf, 0, -1);
                    caret_notify_activity(caret);
                }
                else if (event.key.scancode == SDL_SCANCODE_RIGHT)
                {
                    text_buffer_move_cursor(buf, 0, 1);
                    caret_notify_activity(caret);
                }
                
                else if (event.key.scancode == SDL_SCANCODE_UP)
                {
                    text_buffer_move_cursor(buf, -1, 0);
                    caret_notify_activity(caret);
                }
                else if (event.key.scancode == SDL_SCANCODE_DOWN)
                {
                    text_buffer_move_cursor(buf, 1, 0);
                    caret_notify_activity(caret);
                }
            }break;
            
            }
        }

        file_state_update(&file_state);
        ui_context_update(context);
        
        if (elems.btn_new_file->clicked)       text_buffer_set_text(buf, L"", 1);
        else if (elems.btn_open_file->clicked) file_open_dialog(&file_state, window);
        else if (elems.btn_save_file->clicked) file_save_dialog(&file_state, window);

        u64 mark = arena->pos;
        text_buffer_draw(buf, text, renderer, theme);        
        arena_pop_to(arena, mark);

        u64 now_ms = SDL_GetTicks();
        f32 dt_ms = (f32)(now_ms - last_frame_ms);
        last_frame_ms = now_ms;
        SDL_FRect target_rect;
        
        caret_compute_rect(buf, font->obj, 0.0f, 0.0f, caret->width, &target_rect);
        caret_update(caret, &target_rect, dt_ms);
        caret_draw(caret, &theme);

        ui_context_draw(context);
        
        
        SDL_RenderPresent(renderer);
    }

    TTF_DestroyText(text);
    TTF_DestroyRendererTextEngine(engine);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();
    arena_destroy(arena);

    return 0;
}
