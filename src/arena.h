/* date = October 29th 2026 5:33 pm */

#ifndef ARENA_H
#define ARENA_H

#include "types.h"

typedef struct{
    u64 capacity;
    u64 pos;
} Arena;

// Creates an arena of the specified size. Returns NULL if failed.
Arena *arena_init(u64 size);

// Pushes size bytes to the arena. Returns NULL if failed.
void *arena_push(Arena *arena, u64 size);

// Pops size bytes from the arena. Returns if failed.
void arena_pop(Arena *arena, u64 size);

// Pops to a specific location in the arena. Returns if failed.
void arena_pop_to(Arena *arena, u64 pos);

// Frees the arena and gives back the memory to the OS. Returns if failed.
void arena_destroy(Arena *arena);

// Resizes a pointer in the arena to a new specified size. Returns NULL if failed.
void *arena_realloc(Arena *arena, void *old_ptr, u64 new_size, u64 old_size);

#endif //ARENA_H
