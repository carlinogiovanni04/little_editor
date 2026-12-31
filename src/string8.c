#include "string8.h"
#include "types.h"
#include <stdint.h>
#include <string.h>

u64 c_string_length(const char *cstr)
{
    u64 i = 0;
    while(cstr[i] != '\0') ++i;
    return i;
}

String8 *string8_create(Arena *arena, const char *cstr)
{
    u64 len = cstr ? c_string_length(cstr) : 0;
    String8 *result = (String8 *)arena_push(arena, sizeof(String8));
    result->data = (u8 *)arena_push(arena, len + 1);
    if (len > 0) memcpy(result->data, cstr, len);
    result->data[len] = '\0';
    result->size = len;
    return result;
}

String8 *string8_join_char(Arena *arena, String8 *first, u8 second)
{
    u64 len = first ? first->size : 0;
    String8 *result = (String8 *)arena_push(arena, sizeof(String8));
    result->data = (u8 *)arena_push(arena, len + 2);
    if (len > 0) memcpy(result->data, first->data, len);
    result->data[len] = second;
    result->data[len + 1] = '\0';
    result->size = len + 1;
    return result;
}

String8 *string8_delete_num(Arena *arena, String8 *str, u64 num)
{
    if (!str || str->size == 0 || num == 0) return str;
    u64 keep = (num >= str->size) ? 0 : (str->size - num);
    String8 *result = (String8 *)arena_push(arena, sizeof(String8));
    result->data = (u8 *)arena_push(arena, keep + 1);
    if (keep > 0) memcpy(result->data, str->data, keep);
    result->data[keep] = '\0';
    result->size = keep;
    return result;
}

String8 *string8_join_cstr(Arena *arena, String8 *first, const char *second)
{
    u64 second_len = c_string_length(second);
    u64 final_size = first->size + second_len;

    String8 *result = (String8 *)arena_push(arena, sizeof(String8));

    result->data = (u8 *)arena_push(arena, final_size + 1);

    if (first->size > 0)
    {
        memcpy(result->data, first->data, first->size);
    }
    if (second_len > 0)
    {
        memcpy(result->data + first->size, second, second_len);
    }
    result->data[final_size] = '\0';
    result->size = final_size;

    return result;
}

String8 *string8_join_string8(Arena *arena, String8 *first, String8 *second)
{
    if (!arena || !first || !second) {
        return NULL;
    }

    const u64 MAX_REASONABLE = 1024 * 1024 * 1024; // 1 GB
    if (first->size > MAX_REASONABLE || second->size > MAX_REASONABLE) {
        return NULL;
    }
    if (first->size > UINT64_MAX - second->size) {
        return NULL;
    }

    u64 final_size = first->size + second->size;
    String8 *result = (String8 *)arena_push(arena, sizeof(String8));
    result->data = (u8 *)arena_push(arena, final_size + 1);
    if (!result->data) {
        return NULL;
    }

    if (first->size > 0) memcpy(result->data, first->data, first->size);
    if (second->size > 0) memcpy(result->data + first->size, second->data, second->size);
    result->data[final_size] = '\0';
    result->size = final_size;
    return result;
}

String8 *string8_delete_last(Arena *arena, String8 *str)
{
    if (!arena || !str) return str;
    if (str->size == 0) return str;
    return string8_delete_num(arena, str, 1);
}

String8 *string8_alloc_copy(Arena *arena, const u8 *src, u64 len)
{
    String8 *result = (String8 *)arena_push(arena, sizeof(String8));
    result->data = (u8 *)arena_push(arena, len + 1);
    if (len > 0 && src) {
        memcpy(result->data, src, len);
    }
    result->data[len] = '\0';
    result->size = len;
    return result;
}
 String8 *string8_from_parts(Arena *arena,
                                   const u8 *a, u64 a_len,
                                   const u8 *b, u64 b_len)
{
    u64 total = a_len + b_len;
    String8 *out = (String8 *)arena_push(arena, sizeof(String8));
    out->data = (u8 *)arena_push(arena, total + 1);
    if (a && a_len > 0) memcpy(out->data, a, a_len);
    if (b && b_len > 0) memcpy(out->data + a_len, b, b_len);
    out->data[total] = '\0';
    out->size = total;
    return out;
}
