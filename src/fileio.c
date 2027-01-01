#include "fileio.h"
#include "arena.h"
#include "string8.h"
#include "utf8.h"

#include <SDL3/SDL.h>

#include <stdint.h>
#include <string.h>
#include <wchar.h>

enum {
    FILE_ACTION_NONE = 0,
    FILE_ACTION_OPEN = 1,
    FILE_ACTION_SAVE = 2
};

static const SDL_DialogFileFilter file_filters[] = {
    {"Text files", "txt"},
    {"All files", "*"}
};

static void copy_path(char *dst, const char *src)
{
    u64 i = 0;
    if (src) {
        for (; src[i] != '\0' && i < FILE_PATH_MAX - 1; ++i) {
            dst[i] = src[i];
        }
    }
    dst[i] = '\0';
}


static void SDLCALL file_dialog_callback(void *userdata, const char *const *filelist, int filter)
{
    (void)filter;
    FileState *state = (FileState *)userdata;
    if (!state) return;

    char tmp[FILE_PATH_MAX];
    tmp[0] = '\0';
    if (filelist && filelist[0]) {
        copy_path(tmp, filelist[0]);
    }

    if (state->mutex) SDL_LockMutex(state->mutex);
    copy_path(state->pending_path, tmp);
    int action = state->request_action;
    if (state->mutex) SDL_UnlockMutex(state->mutex);

    SDL_SetAtomicInt(&state->pending_action, action);
}

void file_state_init(FileState *state, TextBuffer *buffer, PlatformWindow *window)
{
    if (!state) return;
    memset(state, 0, sizeof(*state));
    state->buffer = buffer;
    state->window = window;
    state->mutex = SDL_CreateMutex();
    SDL_SetAtomicInt(&state->pending_action, FILE_ACTION_NONE);
}

b32 file_open_path(FileState *state, const char *path)
{
    if (!state || !state->buffer || !state->buffer->arena || !path || path[0] == '\0') {
        return false;
    }

    size_t size = 0;
    void *data = SDL_LoadFile(path, &size);
    if (!data) return false;

    Arena *arena = state->buffer->arena;
    u64 wlen = 0;
    wchar_t *wtext = utf8_to_wchar_arena(arena, (const u8 *)data, size, &wlen);
    SDL_free(data);

    if (!wtext) return false;

    text_buffer_set_text(state->buffer, wtext, wlen);
    copy_path(state->current_path, path);
    return true;
}

b32 file_save_path(FileState *state, const char *path)
{
    if (!state || !state->buffer || !state->buffer->arena || !path || path[0] == '\0') {
        return false;
    }

    Arena *arena = state->buffer->arena;
    u64 mark = arena->pos;
    String8 *content = text_buffer_to_string(state->buffer);
    b32 ok = false;
    if (content && content->data) {
        size_t utf8_len = 0;
        char *utf8 = wchar_to_utf8_arena(arena, content->data, content->size, &utf8_len, 0);
        if (utf8) {
            ok = SDL_SaveFile(path, utf8, utf8_len);
        }
    }
    arena_pop_to(arena, mark);

    if (ok) copy_path(state->current_path, path);
    return ok;
}

void file_open_dialog(FileState *state)
{
    if (!state || state->dialog_active) return;

    if (state->mutex) SDL_LockMutex(state->mutex);
    state->request_action = FILE_ACTION_OPEN;
    state->pending_path[0] = '\0';
    if (state->mutex) SDL_UnlockMutex(state->mutex);

    SDL_SetAtomicInt(&state->pending_action, FILE_ACTION_NONE);
    state->dialog_active = true;

    const char *location = (state->current_path[0] != '\0') ? state->current_path : NULL;
    SDL_ShowOpenFileDialog(file_dialog_callback, state, state->window->handle, file_filters,
                           (int)(sizeof(file_filters) / sizeof(file_filters[0])), location, false);
}

void file_save_dialog(FileState *state)
{
    if (!state || state->dialog_active) return;

    if (state->mutex) SDL_LockMutex(state->mutex);
    state->request_action = FILE_ACTION_SAVE;
    state->pending_path[0] = '\0';
    if (state->mutex) SDL_UnlockMutex(state->mutex);

    SDL_SetAtomicInt(&state->pending_action, FILE_ACTION_NONE);
    state->dialog_active = true;

    const char *location = (state->current_path[0] != '\0') ? state->current_path : NULL;
    SDL_ShowSaveFileDialog(file_dialog_callback, state, state->window->handle, file_filters,
                           (int)(sizeof(file_filters) / sizeof(file_filters[0])), location);
}

void file_save(FileState *state)
{
    if (!state) return;
    if (state->current_path[0] != '\0') {
        file_save_path(state, state->current_path);
    } else {
        file_save_dialog(state);
    }
}

void file_state_update(FileState *state)
{
    if (!state) return;

    int action = SDL_GetAtomicInt(&state->pending_action);
    if (action == FILE_ACTION_NONE) return;

    char path[FILE_PATH_MAX];
    if (state->mutex) SDL_LockMutex(state->mutex);
    copy_path(path, state->pending_path);
    state->pending_path[0] = '\0';
    if (state->mutex) SDL_UnlockMutex(state->mutex);

    SDL_SetAtomicInt(&state->pending_action, FILE_ACTION_NONE);
    state->dialog_active = false;

    if (path[0] == '\0') return;

    if (action == FILE_ACTION_OPEN) {
        file_open_path(state, path);
    } else if (action == FILE_ACTION_SAVE) {
        file_save_path(state, path);
    }
}
