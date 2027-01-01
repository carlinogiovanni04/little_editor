#ifndef UI_H
#define UI_H

#include "types.h"
#include "string8.h"
#include "arena.h"
#include "textfont.h"

#include <SDL3/SDL.h>

#define UI_MAX_ELEMENTS 256

// NOTE(Giovanni): most of these are not implemented, still on the design phase
//    so don't fucking take inspiration from this codebase!
typedef enum {
    UI_ELEMENT_TYPE_EMPTY_RECT,
    UI_ELEMENT_TYPE_BUTTON,
    UI_ELEMENT_TYPE_TEXTBOX,
    UI_ELEMENT_TYPE_LABEL,
    UI_ELEMENT_TYPE_IMAGE,
    UI_ELEMENT_TYPE_SCROLLBAR,
    UI_ELEMENT_TYPE_LISTBOX,
    UI_ELEMENT_TYPE_CHECKBOX,
    UI_ELEMENT_TYPE_RADIOBUTTON,
    UI_ELEMENT_TYPE_COMBOBOX,
    UI_ELEMENT_TYPE_SLIDER,
} UiElementType;

typedef struct
{
    UiElementType type;
    const char* text;  // if a textbox / label, button etc...
    i32 id;            // unique identifier for the element
    i32  x; 
    i32  y; 
    i32 width;  
    i32 height;

    b32 hovered;
    b32 active;
    b32 clicked;
    b32 held;
    
    Color current_color;
    
    Color normal_color;
    Color hovered_color;
    Color active_color;
    Color clicked_color;
    
    Color text_color;
} UiElement;

typedef struct{
    Arena *arena;
    SDL_Renderer *renderer;
    TextFont *font;
    UiElement** elements;
    i32 count;
} UiContext;

UiContext* ui_context_create(Arena *arena, SDL_Renderer *renderer, TextFont *font);
void ui_context_draw(UiContext *context);
void ui_context_update(UiContext *context);

UiElement *ui_context_element_add(UiContext* context, UiElementType type, i32 width, i32 height, i32 x, i32 y, const char* text, Color normal_color, Color hovered_color, Color active_color, Color text_color);
UiElement* ui_context_element_get(UiContext* context, i32 id);
void ui_context_element_draw(UiContext *context, i32 id);
void ui_context_element_update(UiContext* context, i32 id);

void ui_context_begin_frame(UiContext *context);
void ui_context_handle_event(UiContext *context, const SDL_Event *event);
#endif
