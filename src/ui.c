#include "ui.h"
#include <string.h>
#include <SDL3_ttf/SDL_ttf.h>

static b32 mouse_in_rect(i32 x, i32 y, i32 width, i32 height)
{
    if (width <= 0 || height <= 0) return false;

    f32 mouse_x, mouse_y;
    SDL_GetMouseState(&mouse_x, &mouse_y);

    return mouse_x >= (f32)x && mouse_x < (f32)(x + width) &&
           mouse_y >= (f32)y && mouse_y < (f32)(y + height);
}

UiContext *ui_context_create(Arena *arena, PlatformWindow *window)
{
    if (!arena || !window) return NULL;

    UiContext *context = (UiContext *)arena_push(arena, sizeof(UiContext));
    if (!context) return NULL;

    context->elements = (UiElement **)arena_push(arena, sizeof(UiElement *) * UI_MAX_ELEMENTS);
    if (!context->elements) return NULL;

    context->arena = arena;
    context->count = 0;
    context->window = window;
    context->font = window->text->font;
    return context;
}

UiElement *ui_context_element_add(UiContext *context, UiElementType type, i32 width, i32 height, i32 x, i32 y,
                                  const char *text, Color normal_color, Color hovered_color, Color active_color, Color text_color)
{
    if (!context || !context->arena || context->count >= UI_MAX_ELEMENTS) return NULL;

    i32 id = context->count++;
    UiElement *element = (UiElement *)arena_push(context->arena, sizeof(UiElement));
    if (!element) {
        context->count--;
        return NULL;
    }

    element->id = id;
    element->type = type;
    element->x = x;
    element->y = y;
    element->width = width;
    element->height = height;
    element->text = text ? text : "";
    element->normal_color = normal_color;
    element->hovered_color = hovered_color;
    element->active_color = active_color;
    element->clicked_color = active_color;
    element->current_color = normal_color;
    element->text_color = text_color;
    element->active = false;
    element->clicked = false;
    element->hovered = false;
    element->held = false;

    context->elements[id] = element;
    return element;
}

UiElement *ui_context_element_get(UiContext *context, i32 id)
{
    if (!context || id < 0 || id >= context->count) return NULL;
    return context->elements[id];
}

static void ui_draw_centered_text(UiContext *context, const UiElement *e)
{
    if (!context || !context->window) return;
    if (!context->font || !context->font->obj || !e->text || e->text[0] == '\0') return;
    SDL_Renderer *renderer = context->window->renderer;

    size_t len = strlen(e->text);
    SDL_Color col = { e->text_color.r, e->text_color.g, e->text_color.b, e->text_color.a };
    SDL_Surface *surf = TTF_RenderText_Blended(context->font->obj, e->text, len, col);
    if (!surf) return;

    SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
    if (tex)
    {
        SDL_FRect dst = {
            (f32)e->x + ((f32)e->width  - (f32)surf->w) * 0.5f,
            (f32)e->y + ((f32)e->height - (f32)surf->h) * 0.5f,
            (f32)surf->w,
            (f32)surf->h
        };
        SDL_RenderTexture(renderer, tex, NULL, &dst);
        SDL_DestroyTexture(tex);
    }

    SDL_DestroySurface(surf);
}

void ui_context_element_draw(UiContext *context, i32 id)
{
    UiElement *e = ui_context_element_get(context, id);
    if (!e || !context->window) return;
    SDL_Renderer *renderer = context->window->renderer;

    switch (e->type)
    {
    case UI_ELEMENT_TYPE_EMPTY_RECT:
    case UI_ELEMENT_TYPE_BUTTON:
    {
        SDL_FRect r = { (f32)e->x, (f32)e->y, (f32)e->width, (f32)e->height };
        SDL_SetRenderDrawColor(renderer, e->current_color.r, e->current_color.g, e->current_color.b, e->current_color.a);
        SDL_RenderFillRect(renderer, &r);
        ui_draw_centered_text(context, e);
    } break;
    default:
        break;
    }
}

void ui_context_begin_frame(UiContext *context)
{
    if (!context) return;
    for (i32 i = 0; i < context->count; ++i)
    {
        UiElement *e = context->elements[i];
        if (e) e->clicked = false;
    }
}

void ui_context_handle_event(UiContext *context)
{
    if (!context || !context->window) return;
    const SDL_Event *event = &context->window->event;

    switch (event->type)
    {
    case SDL_EVENT_MOUSE_MOTION:
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        break;
    default:
        return;
    }

    for (i32 i = 0; i < context->count; ++i)
    {
        UiElement *e = context->elements[i];
        if (!e || e->type != UI_ELEMENT_TYPE_BUTTON) continue;

        b32 inside = mouse_in_rect(e->x, e->y, e->width, e->height);
        e->hovered = inside;

        switch (event->type)
        {
        case SDL_EVENT_MOUSE_MOTION:
            if (!inside) e->held = false;
            break;

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (event->button.button == SDL_BUTTON_LEFT && inside)
            {
                e->held = true;
            }
            break;

        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (event->button.button == SDL_BUTTON_LEFT)
            {
                if (e->held && inside)
                {
                    e->clicked = true;
                }
                e->held = false;
            }
            break;
        }
    }
}

void ui_context_element_update(UiContext *context, i32 id)
{
    UiElement *e = ui_context_element_get(context, id);
    if (!e) return;

    switch (e->type)
    {
    case UI_ELEMENT_TYPE_BUTTON:
    {
        b32 inside = mouse_in_rect(e->x, e->y, e->width, e->height);
        e->hovered = inside;
        if (!inside) e->held = false;

        if (e->held)
        {
            e->current_color = e->clicked_color;
        }
        else if (e->active)
        {
            e->current_color = e->active_color;
        }
        else if (e->hovered)
        {
            e->current_color = e->hovered_color;
        }
        else
        {
            e->current_color = e->normal_color;
        }
    } break;
    default:
        break;
    }
}

void ui_context_draw(UiContext *context)
{
    if (!context) return;
    for (i32 i = 0; i < context->count; ++i)
    {
        ui_context_element_draw(context, i);
    }
}

void ui_context_update(UiContext *context)
{
    if (!context) return;
    for (i32 i = 0; i < context->count; ++i)
    {
        ui_context_element_update(context, i);
    }
}

b32 ui_context_element_active(UiContext *context, i32 id)
{
    UiElement *e = ui_context_element_get(context, id);
    return e ? e->active : false;
}
