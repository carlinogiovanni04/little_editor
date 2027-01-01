#include "textbuffer.h"
#include "utf8.h"
#include "string8.h"
#include <string.h>
#include <wchar.h>
#include <SDL3_ttf/SDL_ttf.h>

static void text_buffer_clamp_cursor(TextBuffer *buffer)
{
    if (buffer->line_count == 0) {
        buffer->current = 0;
    } else if (buffer->current >= buffer->line_count) {
        buffer->current = buffer->line_count - 1;
    }
}

static bool text_buffer_grow(TextBuffer *buffer)
{
    if (buffer->line_count < buffer->capacity) return true;
    if (!buffer->arena) return false;

    u64 old_capacity = buffer->capacity;
    u64 new_capacity = (old_capacity == 0) ? 1 : old_capacity * 2;
    if (new_capacity > UINT64_MAX / sizeof(String8 *)) return false;

    String8 **grown = (String8 **)arena_realloc(
        buffer->arena,
        buffer->lines,
        new_capacity * sizeof(String8 *),
        old_capacity * sizeof(String8 *)
    );
    if (!grown) return false;

    buffer->lines = grown;
    buffer->capacity = new_capacity;
    return true;
}

static void text_buffer_append_line(TextBuffer *buffer, const wchar_t *data, u64 len)
{
    if (!text_buffer_grow(buffer)) return;
    String8 *line = string8_alloc_copy(buffer->arena, data, len);
    if (!line) return;
    buffer->lines[buffer->line_count] = line;
    buffer->line_count++;
}

TextBuffer *text_buffer_create(Arena *arena)
{
    if (!arena) return NULL;

    u64 initial_cap = (TEXT_BUFFER_INITIAL_CAPACITY > 0) ? TEXT_BUFFER_INITIAL_CAPACITY : 1;
    TextBuffer *buffer = (TextBuffer *)arena_push(arena, sizeof(TextBuffer));
    if (!buffer) return NULL;

    buffer->arena = arena;
    buffer->lines = (String8 **)arena_push(arena, initial_cap * sizeof(String8 *));
    if (!buffer->lines) return NULL;

    buffer->line_count = 0;
    buffer->capacity = initial_cap;
    buffer->current = 0;
    buffer->col = 0;
    return buffer;
}

u64 text_buffer_insert_line(TextBuffer *buffer, const wchar_t *text)
{
    if (!buffer) return 0;

    u64 len = text ? (u64)wcslen(text) : 0;
    text_buffer_append_line(buffer, text, len);
    buffer->current = (buffer->line_count > 0) ? (buffer->line_count - 1) : 0;
    return buffer->current;
}

void text_buffer_remove_line(TextBuffer *buffer, u64 index)
{
    if (!buffer || index >= buffer->line_count) return;

    for (u64 i = index; i < buffer->line_count - 1; i++) {
        buffer->lines[i] = buffer->lines[i + 1];
    }
    buffer->line_count--;
    text_buffer_clamp_cursor(buffer);
}

void text_buffer_clear(TextBuffer *buffer)
{
    if (!buffer) return;
    buffer->line_count = 0;
    buffer->current = 0;
    buffer->col = 0;
}

void text_buffer_destroy(TextBuffer *buffer)
{
    if (!buffer) return;
    buffer->lines = NULL;
    buffer->line_count = 0;
    buffer->capacity = 0;
    buffer->current = 0;
    buffer->col = 0;
    buffer->arena = NULL;
}

void text_buffer_insert_num_chars(TextBuffer *buffer, wchar_t to_insert, u64 num)
{
    if (!buffer || !buffer->arena || to_insert == L'\0' || num == 0) return;

    if (buffer->line_count == 0) {
        text_buffer_insert_line(buffer, L"");
        if (buffer->line_count == 0) return;
    }
    text_buffer_clamp_cursor(buffer);

    String8 *line = buffer->lines[buffer->current];
    u64 old_size = line ? line->size : 0;
    u64 col = (buffer->col > old_size) ? old_size : buffer->col;

    if (old_size > UINT64_MAX - num) return;
    u64 new_size = old_size + num;
    if (new_size > (UINT64_MAX / sizeof(wchar_t)) - 1) return;

    String8 *updated = (String8 *)arena_push(buffer->arena, sizeof(String8));
    if (!updated) return;
    updated->data = (wchar_t *)arena_push(buffer->arena, (new_size + 1) * sizeof(wchar_t));
    if (!updated->data) return;

    if (col > 0 && line && line->data) {
        memcpy(updated->data, line->data, col * sizeof(wchar_t));
    }
    for (u64 i = 0; i < num; ++i) {
        updated->data[col + i] = to_insert;
    }
    if (col < old_size && line && line->data) {
        memcpy(updated->data + col + num, line->data + col, (old_size - col) * sizeof(wchar_t));
    }
    updated->data[new_size] = L'\0';
    updated->size = new_size;

    buffer->lines[buffer->current] = updated;
    buffer->col = col + num;
}

void text_buffer_remove_num_chars(TextBuffer *buffer, u64 num)
{
    if (!buffer || buffer->line_count == 0 || num == 0) return;
    text_buffer_clamp_cursor(buffer);

    String8 *line = buffer->lines[buffer->current];
    if (!line || !line->data || line->size == 0 || buffer->col == 0) return;

    u64 col = (buffer->col > line->size) ? line->size : buffer->col;
    u64 remove_count = (num > col) ? col : num;
    u64 new_col = col - remove_count;
    u64 tail_len = line->size - col;

    if (tail_len > 0) {
        memmove(line->data + new_col, line->data + col, tail_len * sizeof(wchar_t));
    }
    u64 new_size = line->size - remove_count;
    line->data[new_size] = L'\0';
    line->size = new_size;
    buffer->col = new_col;
}

void text_buffer_move_cursor(TextBuffer *buffer, i64 d_line, i64 d_col)
{
    if (!buffer || buffer->line_count == 0) return;
    text_buffer_clamp_cursor(buffer);

    i64 target_line = (i64)buffer->current + d_line;
    if (target_line < 0) target_line = 0;
    if ((u64)target_line >= buffer->line_count) target_line = (i64)(buffer->line_count - 1);
    buffer->current = (u64)target_line;

    String8 *line = buffer->lines[buffer->current];
    u64 line_len = line ? line->size : 0;

    if (d_line != 0 && d_col == 0) {
        if (buffer->col > line_len) buffer->col = line_len;
        return;
    }

    i64 target_col = (i64)buffer->col + d_col;
    if (target_col < 0) {
        if (buffer->current > 0) {
            buffer->current--;
            line = buffer->lines[buffer->current];
            buffer->col = line ? line->size : 0;
        } else {
            buffer->col = 0;
        }
    } else if ((u64)target_col > line_len) {
        if (buffer->current + 1 < buffer->line_count) {
            buffer->current++;
            buffer->col = 0;
        } else {
            buffer->col = line_len;
        }
    } else {
        buffer->col = (u64)target_col;
    }
}

void text_buffer_new_line_at_cursor(TextBuffer *buffer)
{
    if (!buffer) return;
    if (buffer->line_count == 0) {
        text_buffer_insert_line(buffer, L"");
        buffer->col = 0;
        return;
    }
    text_buffer_clamp_cursor(buffer);

    String8 *cur = buffer->lines[buffer->current];
    u64 len = cur ? cur->size : 0;
    u64 col = (buffer->col > len) ? len : buffer->col;

    const wchar_t *data = (cur && cur->data) ? cur->data : L"";
    String8 *head = string8_from_parts(buffer->arena, data, col, NULL, 0);
    String8 *tail = string8_from_parts(buffer->arena, data + col, len - col, NULL, 0);
    if (!head || !tail) return;

    if (!text_buffer_grow(buffer)) return;

    u64 insert_idx = buffer->current + 1;
    for (u64 i = buffer->line_count; i > insert_idx; --i) {
        buffer->lines[i] = buffer->lines[i - 1];
    }

    buffer->lines[buffer->current] = head;
    buffer->lines[insert_idx] = tail;
    buffer->line_count++;
    buffer->current = insert_idx;
    buffer->col = 0;
}

void text_buffer_delete_line(TextBuffer *buffer, u64 index)
{
    if (!buffer || index >= buffer->line_count) return;

    text_buffer_remove_line(buffer, index);
    if (buffer->line_count == 0) {
        buffer->col = 0;
        return;
    }
    text_buffer_clamp_cursor(buffer);
    String8 *line = buffer->lines[buffer->current];
    u64 len = line ? line->size : 0;
    if (buffer->col > len) buffer->col = len;
}

void text_buffer_backspace(TextBuffer *buffer, u64 count)
{
    if (!buffer || buffer->line_count == 0 || count == 0) return;
    text_buffer_clamp_cursor(buffer);

    String8 *line = buffer->lines[buffer->current];
    u64 len = line ? line->size : 0;
    u64 col = (buffer->col > len) ? len : buffer->col;

    if (col > 0) {
        buffer->col = col;
        text_buffer_remove_num_chars(buffer, count);
        return;
    }

    if (buffer->current > 0) {
        u64 prev_idx = buffer->current - 1;
        String8 *prev = buffer->lines[prev_idx];
        u64 prev_len = prev ? prev->size : 0;
        const wchar_t *prev_data = (prev && prev->data) ? prev->data : L"";
        const wchar_t *cur_data  = (line && line->data) ? line->data : L"";

        String8 *merged = string8_from_parts(buffer->arena, prev_data, prev_len, cur_data, len);
        if (!merged) return;
        buffer->lines[prev_idx] = merged;

        text_buffer_remove_line(buffer, buffer->current);
        buffer->current = prev_idx;
        buffer->col = prev_len;
    } else if (buffer->line_count == 1 && len == 0) {
        text_buffer_clear(buffer);
        buffer->col = 0;
    }
}

void text_buffer_set_text(TextBuffer *buffer, const wchar_t *data, u64 size)
{
    if (!buffer) return;
    text_buffer_clear(buffer);
    if (!data || size == 0) return;

    u64 start = 0;
    for (u64 i = 0; i <= size; ++i) {
        if (i == size || data[i] == L'\n') {
            u64 end = i;
            if (end > start && data[end - 1] == L'\r') end--;
            text_buffer_append_line(buffer, data + start, end - start);
            start = i + 1;
        }
    }
    buffer->current = 0;
    buffer->col = 0;
}

String8 *text_buffer_to_string(TextBuffer *buffer)
{
    if (!buffer || !buffer->arena) return NULL;

    String8 *out = string8_create(buffer->arena, L"");
    if (!out) return NULL;

    for (u64 i = 0; i < buffer->line_count; ++i) {
        if (buffer->lines[i]) {
            out = string8_join_string8(buffer->arena, out, buffer->lines[i]);
            if (!out) return NULL;
        }
        if (i + 1 < buffer->line_count) {
            out = string8_join_char(buffer->arena, out, L'\n');
            if (!out) return NULL;
        }
    }
    return out;
}


void text_buffer_draw(TextBuffer *buf, TTF_Text *text, SDL_Renderer *renderer, Theme theme)
{
    if (!buf || !text || !renderer) return;

    String8 *frame_text = text_buffer_to_string(buf);
    if (frame_text && frame_text->data) {
        size_t utf8_len = 0;
        char *utf8 = wchar_to_utf8_arena(buf->arena, frame_text->data, frame_text->size, &utf8_len, buf->col);
        if (utf8) {
            TTF_SetTextString(text, utf8, 0);
        }
    }
    TTF_SetTextColor(text, theme.text.r, theme.text.g, theme.text.b, theme.text.a);

    SDL_SetRenderDrawColor(renderer, theme.background.r, theme.background.g, theme.background.b, theme.background.a);
    SDL_RenderClear(renderer);

    TTF_DrawRendererText(text, 0.0f, 0.0f);
}
