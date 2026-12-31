#include "types.h"
#include "string8.h"
#include "textfont.h"
#include "arena.h"
#include <stdio.h> // I hate it.
#include <ctype.h> // hate this too, yeah...

#include <Windows.h>
#include <SDL3\SDL.h>

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow)
{
    Arena *arena = arena_init(1024 * 1024 * 1024);
    
    SDL_Init(SDL_INIT_VIDEO);
    TTF_Init();
    
    Color textColor = {255,255,255,255};
    String8 *buf = string8_create(arena, "");
    
    // NOTE(Giovanni): Need to handle failure on most of these..
    SDL_Window *window = SDL_CreateWindow("little editor", 1280, 720, 0);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, "");
    SDL_SetRenderVSync(renderer, true);
    
    TextFont *font = text_font_init(arena, "data/Iosevka.ttf", 32.0f);
    
    
    //TTF_Font  *font = TTF_OpenFont("data/Iosevka.ttf", fontSize);
    TTF_TextEngine *engine = TTF_CreateRendererTextEngine(renderer);
    TTF_Text *text = TTF_CreateText(engine, font->obj, (const char*)buf->data, buf->size);
    //if (!text || !engine || !font || !renderer || !window)
    //{
    //OutputDebugStringA("Uuuh, something happened, error code: ");
    //OutputDebugStringA(SDL_GetError());
    //OutputDebugStringA("\n");
    //__debugbreak();
    //}
    
    
    
    
    i32 lines = 0;
    
    static b32 running = true;
    b32 shiftDown = false;
    b32 ctrlDown = false;
    while (running)
    {
        SDL_Event event;
        SDL_PollEvent(&event);
        SDL_StartTextInput(window);
        
        switch (event.type)
        {
            
            
            case SDL_EVENT_QUIT: {
                running = false;   
            }break;
            
            case SDL_EVENT_KEY_UP:{
                if (event.key.scancode == SDL_SCANCODE_LSHIFT || event.key.scancode == SDL_SCANCODE_RSHIFT)
                    shiftDown = false;
                if (event.key.scancode == SDL_SCANCODE_LCTRL || event.key.scancode == SDL_SCANCODE_RCTRL)
                    ctrlDown = false;
            } break;
            case SDL_EVENT_TEXT_INPUT:
            {
                u8 insert = (u8)event.text.text[0];
                if (shiftDown)
                {
                    event.key.key -= 32;
                }
                
                buf = string8_join_char(arena, buf, insert);
                text = TTF_CreateText(engine, font->obj, (const char*)buf->data, buf->size);
            } break;
            
            case SDL_EVENT_KEY_DOWN:
            {
                if (event.key.scancode == SDL_SCANCODE_ESCAPE) { running = false; }
                // CTRL / CAPS LOCK / SHIFT HANDLING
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
                
                //
                if (event.key.scancode == SDL_SCANCODE_BACKSPACE)
                {
                    
                    if(buf->size == 0) break;
                    if(ctrlDown)
                    {
                        // NOTE(Giovanni): stupidly simple for now
                        // Just delete 5 characters
                        //
                        for(u64 i = 0; i <= buf->size && i < 5; ++i)
                        {
                            buf = string8_delete_last(arena, buf);
                        }
                        
                    }
                    else{
                        
                        buf = string8_delete_last(arena, buf);
                    }
                    text = TTF_CreateText(engine, font->obj, (const char*)buf->data, buf->size);
                }
                else if (event.key.scancode == SDL_SCANCODE_TAB)
                {
                    String8 insert = {"    ", 4};
                    buf = string8_join_string8(arena, buf, &insert);
                    text = TTF_CreateText(engine, font->obj, (const char*)buf->data, buf->size);
                    //lines += 1;
                }
                else if (event.key.scancode == SDL_SCANCODE_RETURN)
                {
                    u8 insert = '\n';
                    buf = string8_join_char(arena, buf, insert);
                    text = TTF_CreateText(engine, font->obj, (const char*)buf->data, buf->size);
                    lines += 1;
                }
                
                // COLOR CHANGING
                else if(event.key.scancode == SDL_SCANCODE_F1)
                {
                    textColor.r = 255;
                    textColor.g = 0;
                    textColor.b = 0;
                    textColor.a = 255;
                }
                else if(event.key.scancode == SDL_SCANCODE_F2)
                {
                    textColor.r = 0;
                    textColor.g = 255;
                    textColor.b = 0;
                    textColor.a = 255;
                }
                else if(event.key.scancode == SDL_SCANCODE_F3)
                {
                    textColor.r = 0;
                    textColor.g = 0;
                    textColor.b = 255;
                    textColor.a = 255;
                }
                else if(event.key.scancode == SDL_SCANCODE_F4)
                {
                    textColor.r = textColor.g = textColor.b = textColor.a = 255;
                }
                
                if(event.key.scancode == SDL_SCANCODE_F10)
                {
                    FILE *file;
                    fopen_s(&file, "text.txt", "wb");
                    if(file)
                    {
                        fwrite(buf->data, buf->size - 1, 1, file); 
                        fclose(file);
                    }
                    //fclose(file);
                }
                if(event.key.scancode == SDL_SCANCODE_F11)
                {
                    FILE *file;
                    fopen_s(&file, "text.txt", "rb");
                    if(file)
                    {
                        strncpy_s(buf->data, 1, "", _TRUNCATE);
                        //fwrite(buf->data, buf->size - 1, 1, file); 
                        fseek(file, 0, SEEK_END); // seek to end of file
                        buf->size = ftell(file) + 1; // get current file pointer
                        fseek(file, 0, SEEK_SET); // seek back to beginning of file
                        
                        fread(buf->data, buf->size, 1, file);
                        fclose(file);
                    }
                    text = TTF_CreateText(engine, font->obj, (const char*)buf->data, buf->size);
                    //fclose(file);
                }
                
                
                
                break;
            }
        }
        
        SDL_RenderClear(renderer);
        
        SDL_SetRenderDrawColor(renderer, textColor.r, textColor.g, textColor.b, textColor.a);
        
        TTF_SetTextColor(text, textColor.r, textColor.g, textColor.b, textColor.a);
        TTF_DrawRendererText(text, 0, 0);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        
        
        SDL_RenderPresent(renderer);
        
    }
    
    //TTF_CloseFont(font);
    //SDL_DestroyRenderer(renderer);
    //SDL_DestroyWindow(window);
    //SDL_Quit();
    
    return 0;
}
