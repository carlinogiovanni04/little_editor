#include "arena.h"
#include <Windows.h>

Arena *arena_init(u64 size)
{
    //ASSERT(size != 0);
    
    //NOTE(Giovanni): need execute, really?
    Arena *result = VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    result->pos = sizeof(Arena);
    result->capacity = size;
    return result;
}

void *arena_push(Arena *arena, u64 size){
    u64 newPos = arena->pos + size;
    if(newPos > arena->capacity)
        return NULL;
    
    arena->pos = newPos;
    u8 *out = (u8 *)arena + arena->pos;
    
    ZeroMemory(out, size);
    
    return out;
}
void arena_pop(Arena *arena, u64 size)
{
    if((arena->pos - size) < sizeof(Arena)) return;
    arena->pos -= size;
}
void arena_destroy(Arena *arena)
{
    VirtualFree(NULL, arena->capacity, MEM_DECOMMIT);
}
