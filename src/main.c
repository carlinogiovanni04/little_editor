#include <Windows.h>
#include <SDL3\SDL.h>
#include <SDL3_ttf\SDL_ttf.h>

#define EXCEPTION(m) MessageBoxA(0, (m), "Exception Thrown!", MB_ICONERROR|MB_OK); __debugbreak(); PostQuitMessage(0xff)
#define ASSERT(c) if(!c) { MessageBoxA(0, (c), "Exception Thrown!", MB_ICONERROR|MB_OK); __debugbreak(); PostQuitMessage(0xff);}
#define ISASCII(c)  ((c & ~0x7F) == 0)

typedef			 __int8  i8;
typedef			 __int16 i16;
typedef			 __int32 i32;
typedef			 __int64 i64;
typedef unsigned __int8  u8;
typedef unsigned __int16 u16;
typedef unsigned __int32 u32;
typedef unsigned __int64 u64;

typedef float  f32;
typedef double f64;

typedef i32 b32;
#define true 1
#define false 0

typedef struct{
	u8 *data;
	u64 size;
} String8;

typedef struct{
    u8 r,g,b,a;
} Color;

String8 *string8_create(const char* cString)
{
	//ASSERT(cString);
    
	u64 len = strlen(cString) + 1;
    
	String8 *result = (String8 *)VirtualAlloc(NULL, sizeof(String8), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	//ASSERT(result);
	
	result->data = VirtualAlloc(NULL, len, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	strncpy_s(result->data, len, cString, _TRUNCATE);
	result->size = len;
    
	return result;
}
String8 *string8_join_char(String8 *first, u8 second)
{
	//ASSERT(cString);
    
	String8 *result = (String8 *)VirtualAlloc(NULL, sizeof(String8), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	//ASSERT(result);
	u64 finalSize = first->size + 1;
	result->data = VirtualAlloc(result->data, finalSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	strncpy_s(result->data, first->size, first->data, _TRUNCATE);
	strcat_s(result->data, finalSize, &second);
	result->size = finalSize;
    
	return result;
}

String8 *string8_delete_last(String8 *str)
{
	//ASSERT(cString);
	if (str->size <= 1) return str;
    
	String8 *result = (String8 *)VirtualAlloc(NULL, sizeof(String8), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	//ASSERT(result);
	u64 finalSize = str->size - 1;
	result->data = VirtualAlloc(result->data, finalSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	strncpy_s(result->data, str->size - 1, str->data, _TRUNCATE);
	result->size = finalSize;
    
	return result;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
				   LPSTR lpCmdLine, int nCmdShow)
{
	SDL_Init(SDL_INIT_VIDEO);
	TTF_Init();
    Color textColor = {255,255,255,0};
	String8 *buf = string8_create("");
	float fontSize = 32.0f;
    
	// NOTE(Giovanni): Need to handle failure on most of these..
	SDL_Window *window = SDL_CreateWindow("little editor", 1280, 720, 0);
	SDL_Renderer *renderer = SDL_CreateRenderer(window, "");
	SDL_SetRenderVSync(renderer, true);
	TTF_Font  *font = TTF_OpenFont("data/Iosevka.ttf", fontSize);
	TTF_TextEngine *engine = TTF_CreateRendererTextEngine(renderer);
	TTF_Text *text = TTF_CreateText(engine, font, buf->data, buf->size);
    
	if (!text || !engine || !font || !renderer || !window)
	{
		OutputDebugStringA("Uuuh, something happened, error code: ");
		OutputDebugStringA(SDL_GetError());
		OutputDebugStringA("\n");
		__debugbreak();
	}
    
    
	f32 caretX = 0;
	f32 caretY = 0;
	f32 caretW = fontSize / 2;
	f32 caretH = (f32)TTF_GetFontHeight(font);
    
	i32 lines = 0;
    
	static b32 running = true;
	b32 shiftDown = false;
	while (running)
	{
		SDL_Event event;
		SDL_PollEvent(&event);
		SDL_StartTextInput(window);
        
		switch (event.type)
		{
            
            
            case SDL_EVENT_QUIT:
			running = false;
			break;
            case SDL_EVENT_KEY_UP:
			if (event.key.scancode == SDL_SCANCODE_LSHIFT || event.key.scancode == SDL_SCANCODE_RSHIFT)
				shiftDown = false;
			break;
            case SDL_EVENT_TEXT_INPUT:
            {
                u8 insert = (u8)event.text.text[0];
                if (shiftDown)
                {
                    event.key.key -= 32;
                }
                
                caretX += caretW;
                buf = string8_join_char(buf, insert);
                text = TTF_CreateText(engine, font, buf->data, buf->size);
            }
            case SDL_EVENT_KEY_DOWN:
			if (event.key.scancode == SDL_SCANCODE_ESCAPE) { running = false; }
			// CAPS LOCK / SHIFT HANDLING
			if (event.key.scancode == SDL_SCANCODE_LSHIFT || event.key.scancode == SDL_SCANCODE_RSHIFT)
			{
				shiftDown = true;
			}
			else if (event.key.scancode == SDL_SCANCODE_CAPSLOCK)
			{
				shiftDown = !shiftDown;
			}
			//
			else if (event.key.scancode == SDL_SCANCODE_BACKSPACE)
			{
				if (buf->size > 1)
				{
					if (buf->data[buf->size - 2] == '\n')
					{
						caretY -= caretH;
                        
						i64 i = 0;
						while (ISASCII(buf->data[i]) && buf->data[i] != '\n')
							i++;
						caretX = caretW * i;
						
					}
					else{
						caretX -= caretW;
						
					}
                    
				}
				buf = string8_delete_last(buf);
				text = TTF_CreateText(engine, font, buf->data, buf->size);
			}
			else if (event.key.scancode == SDL_SCANCODE_RETURN)
			{
				caretY += caretH;
				caretX = 0;
				u8 insert = '\n';
				buf = string8_join_char(buf, insert);
				text = TTF_CreateText(engine, font, buf->data, buf->size);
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
            
            // DEBUG
            if(event.key.scancode == SDL_SCANCODE_F11)
            {
                //NOTIMPLEMENTED
                // THIS SHOULD PRINT DEBUG STATS???
                // OR SOMETHING LIKE THAT
            }
            
			break;
		}
        
		SDL_RenderClear(renderer);
        
		SDL_SetRenderDrawColor(renderer, textColor.r, textColor.g, textColor.b, textColor.a);
        
        TTF_SetTextColor(text, textColor.r, textColor.g, textColor.b, textColor.a);
		TTF_DrawRendererText(text, 0, 0);
        SDL_FRect caret = { .x = caretX, .y = caretY, .w = caretW, .h = caretH };
		SDL_RenderFillRect(renderer, &caret);
		SDL_RenderRect(renderer, &caret);
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        
        
		SDL_RenderPresent(renderer);
		
	}
    
	TTF_CloseFont(font);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
    
	return 0;
}