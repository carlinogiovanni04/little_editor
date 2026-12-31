#include "fileio.h"
#include "arena.h"
#include "string8.h"

#include <string.h>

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

    state->pending_path[0] = '\0';
    if (filelist && filelist[0]) {
        copy_path(state->pending_path, filelist[0]);
    }

    SDL_MemoryBarrierRelease();
    SDL_SetAtomicInt(&state->pending_action, state->request_action);
}

void file_state_init(FileState *state, TextBuffer *buffer)
{
    memset(state, 0, sizeof(*state));
    state->buffer = buffer;
    SDL_SetAtomicInt(&state->pending_action, FILE_ACTION_NONE);
}

b32 file_open_path(FileState *state, const char *path)
{
    if (!state || !path || path[0] == '\0') return false;

    size_t size = 0;
    void *data = SDL_LoadFile(path, &size);
    if (!data) return false;

    text_buffer_set_text(state->buffer, (const u8 *)data, (u64)size);
    SDL_free(data);
    copy_path(state->current_path, path);
    return true;
}

b32 file_save_path(FileState *state, const char *path)
{
    if (!state || !path || path[0] == '\0') return false;

    Arena *arena = state->buffer->arena;
    u64 mark = arena->pos;
    String8 *content = text_buffer_to_string(state->buffer);
    b32 ok = false;
    if (content) {
        ok = SDL_SaveFile(path, content->data, (size_t)content->size);
    }
    arena_pop_to(arena, mark);

    if (ok) copy_path(state->current_path, path);
    return ok;
}

void file_open_dialog(FileState *state, SDL_Window *window)
{
    if (!state || state->dialog_active) return;

    state->request_action = FILE_ACTION_OPEN;
    state->pending_path[0] = '\0';
    SDL_SetAtomicInt(&state->pending_action, FILE_ACTION_NONE);
    state->dialog_active = true;

    const char *location = (state->current_path[0] != '\0') ? state->current_path : NULL;
    SDL_ShowOpenFileDialog(file_dialog_callback, state, window, file_filters,
                           (int)(sizeof(file_filters) / sizeof(file_filters[0])), location, false);
}

void file_save_dialog(FileState *state, SDL_Window *window)
{
    if (!state || state->dialog_active) return;

    state->request_action = FILE_ACTION_SAVE;
    state->pending_path[0] = '\0';
    SDL_SetAtomicInt(&state->pending_action, FILE_ACTION_NONE);
    state->dialog_active = true;

    const char *location = (state->current_path[0] != '\0') ? state->current_path : NULL;
    SDL_ShowSaveFileDialog(file_dialog_callback, state, window, file_filters,
                           (int)(sizeof(file_filters) / sizeof(file_filters[0])), location);
}

void file_save(FileState *state, SDL_Window *window)
{
    if (!state) return;
    if (state->current_path[0] != '\0') {
        file_save_path(state, state->current_path);
    } else {
        file_save_dialog(state, window);
    }
}

void file_state_update(FileState *state)
{
    if (!state) return;

    int action = SDL_GetAtomicInt(&state->pending_action);
    if (action == FILE_ACTION_NONE) return;

    SDL_MemoryBarrierAcquire();
    char path[FILE_PATH_MAX];
    copy_path(path, state->pending_path);
    SDL_SetAtomicInt(&state->pending_action, FILE_ACTION_NONE);
    state->dialog_active = false;

    if (path[0] == '\0') return;

    if (action == FILE_ACTION_OPEN) {
        file_open_path(state, path);
    } else if (action == FILE_ACTION_SAVE) {
        file_save_path(state, path);
    }
}
