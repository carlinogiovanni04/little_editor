#include "arena.h"
#include <stdint.h>
#include <string.h>

Arena *arena_init(u64 size)
{
    if (size <= sizeof(Arena)) return NULL;

    Arena *result = (Arena *)malloc((size_t)size);
    if (!result) return NULL;

    memset(result, 0, sizeof(Arena));
    result->pos = sizeof(Arena);
    result->capacity = size;
    return result;
}

static u64 align_up_u64(u64 val, u64 align)
{
    return (val + (align - 1)) & ~(align - 1);
}

void *arena_push(Arena *arena, u64 size)
{
    if (!arena || size == 0) return NULL;

    u64 aligned_pos = align_up_u64(arena->pos, 8);
    if (size > UINT64_MAX - aligned_pos) return NULL;

    u64 new_pos = aligned_pos + size;
    if (new_pos > arena->capacity) return NULL;

    u8 *out = (u8 *)arena + aligned_pos;
    arena->pos = new_pos;

    memset(out, 0, (size_t)size);
    return out;
}

void arena_pop(Arena *arena, u64 size)
{
    if (!arena || size == 0) return;
    if (size >= arena->pos - sizeof(Arena)) {
        arena->pos = sizeof(Arena);
        return;
    }
    arena->pos -= size;
}

void arena_pop_to(Arena *arena, u64 pos)
{
    if (!arena || pos < sizeof(Arena) || pos > arena->pos) return;
    arena->pos = pos;
}

void arena_destroy(Arena *arena)
{
    free(arena);
}

void *arena_realloc(Arena *arena, void *old_ptr, u64 new_size, u64 old_size)
{
    if (!arena || new_size == 0)
    {
        THROW_EXCEPTION("Cannot allocate zero size memory");
        return NULL;
    }

    void *result = arena_push(arena, new_size);
    if (!result) return NULL;

    if (old_ptr && old_size > 0)
    {
        memcpy(result, old_ptr, (size_t)((old_size < new_size) ? old_size : new_size));
    }

    return result;
}
