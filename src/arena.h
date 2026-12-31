/* date = October 29th 2026 5:33 pm */

#ifndef ARENA_H
#define ARENA_H

#include "types.h"

typedef struct{
    u64 capacity;
    u64 pos;
} Arena;

Arena *arena_init(u64 size);
void *arena_push(Arena *arena, u64 size);
void arena_pop(Arena *arena, u64 size);
void arena_pop_to(Arena *arena, u64 pos);
void arena_destroy(Arena *arena);
void *arena_realloc(Arena *arena, void *old_ptr, u64 new_size, u64 old_size);

#endif //ARENA_H
