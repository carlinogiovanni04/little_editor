#ifndef FILEIO_H
#define FILEIO_H

#include "types.h"
#include "textbuffer.h"

#include <SDL3/SDL.h>

#define FILE_PATH_MAX 1024

typedef struct {
    TextBuffer *buffer;
    char current_path[FILE_PATH_MAX];
    char pending_path[FILE_PATH_MAX];
    SDL_AtomicInt pending_action;
    SDL_Mutex *mutex;
    int request_action;
    b32 dialog_active;
} FileState;

void file_state_init(FileState *state, TextBuffer *buffer);
b32 file_open_path(FileState *state, const char *path);
b32 file_save_path(FileState *state, const char *path);
void file_open_dialog(FileState *state, SDL_Window *window);
void file_save_dialog(FileState *state, SDL_Window *window);
void file_save(FileState *state, SDL_Window *window);
void file_state_update(FileState *state);

#endif
