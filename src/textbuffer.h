#ifndef TEXTBUFFER_H
#define TEXTBUFFER_H


#include "types.h"
#include "arena.h"
#include "string8.h"
#include "theme.h"
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>


#define TEXT_BUFFER_INDENT_SIZE 4
#define TEXT_LINE_MAX_LENGTH 1024

typedef struct
{
    Arena *arena;    // arena to allocate memory from
    String8** lines;  // array of TextLine structs
    u64 current;     // index of the current TextLine in the array
    u64 capacity;     // maximum number of TextLine structs that can be stored in the array
    u64 line_count;  // number of TextLine structs currently stored in the array
    u64 col;
} TextBuffer;

#define TEXT_BUFFER_INITIAL_CAPACITY 256

TextBuffer *text_buffer_create(Arena *arena);
u64 text_buffer_insert_line(TextBuffer *buffer, const wchar_t *text);
void text_buffer_remove_line(TextBuffer *buffer, u64 index);
void text_buffer_clear(TextBuffer *buffer);
void text_buffer_destroy(TextBuffer *buffer);
void text_buffer_remove_num_chars(TextBuffer *buffer, u64 num);
void text_buffer_insert_num_chars(TextBuffer *buffer, wchar_t to_insert, u64 num);
void text_buffer_move_cursor(TextBuffer *buffer, i64 d_line, i64 d_col);
void text_buffer_new_line_at_cursor(TextBuffer *buffer);
void text_buffer_backspace(TextBuffer *buffer, u64 count);
void text_buffer_delete_line(TextBuffer *buffer, u64 index);
void text_buffer_set_text(TextBuffer *buffer, const wchar_t *data, u64 size);
String8 *text_buffer_to_string(TextBuffer *buffer);
void text_buffer_draw(TextBuffer *tb, TTF_Text *text, SDL_Renderer* renderer, Theme theme);

#endif
