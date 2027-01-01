#include "string8.h"
#include "types.h"
#include <stdint.h>
#include <string.h>
#include <wchar.h>

static b32 add_overflow_u64(u64 a, u64 b, u64 *out)
{
    if (a > UINT64_MAX - b) return true;
    *out = a + b;
    return false;
}

static wchar_t *alloc_wcs(Arena *arena, u64 count)
{
    u64 total_chars;
    if (add_overflow_u64(count, 1, &total_chars)) return NULL;
    if (total_chars > UINT64_MAX / sizeof(wchar_t)) return NULL;
    return (wchar_t *)arena_push(arena, total_chars * sizeof(wchar_t));
}

static String8 *alloc_string8_with_cap(Arena *arena, u64 len)
{
    if (!arena) return NULL;
    String8 *result = (String8 *)arena_push(arena, sizeof(String8));
    if (!result) return NULL;
    result->data = alloc_wcs(arena, len);
    if (!result->data) return NULL;
    result->size = len;
    return result;
}

String8 *string8_create(Arena *arena, const wchar_t *cstr)
{
    u64 len = cstr ? (u64)wcslen(cstr) : 0;
    String8 *result = alloc_string8_with_cap(arena, len);
    if (!result) return NULL;

    if (len > 0) {
        memcpy(result->data, cstr, len * sizeof(wchar_t));
    }
    result->data[len] = L'\0';
    return result;
}

String8 *string8_join_char(Arena *arena, String8 *first, wchar_t second)
{
    u64 len = (first && first->data) ? first->size : 0;
    u64 new_len;
    if (add_overflow_u64(len, 1, &new_len)) return NULL;

    String8 *result = alloc_string8_with_cap(arena, new_len);
    if (!result) return NULL;

    if (len > 0) {
        memcpy(result->data, first->data, len * sizeof(wchar_t));
    }
    result->data[len] = second;
    result->data[new_len] = L'\0';
    return result;
}

String8 *string8_delete_num(Arena *arena, String8 *str, u64 num)
{
    if (!arena || !str) return NULL;
    u64 keep = (num >= str->size) ? 0 : (str->size - num);

    String8 *result = alloc_string8_with_cap(arena, keep);
    if (!result) return NULL;

    if (keep > 0 && str->data) {
        memcpy(result->data, str->data, keep * sizeof(wchar_t));
    }
    result->data[keep] = L'\0';
    return result;
}

String8 *string8_join_cstr(Arena *arena, String8 *first, const wchar_t *second)
{
    if (!arena || !first || !second) return NULL;

    u64 first_len = first->data ? first->size : 0;
    u64 second_len = (u64)wcslen(second);
    u64 final_size;
    if (add_overflow_u64(first_len, second_len, &final_size)) return NULL;

    String8 *result = alloc_string8_with_cap(arena, final_size);
    if (!result) return NULL;

    if (first_len > 0) {
        memcpy(result->data, first->data, first_len * sizeof(wchar_t));
    }
    if (second_len > 0) {
        memcpy(result->data + first_len, second, second_len * sizeof(wchar_t));
    }
    result->data[final_size] = L'\0';
    return result;
}

String8 *string8_join_string8(Arena *arena, String8 *first, String8 *second)
{
    if (!arena || !first || !second) return NULL;

    const u64 MAX_REASONABLE = 1024ULL * 1024ULL * 1024ULL;
    if (first->size > MAX_REASONABLE || second->size > MAX_REASONABLE) return NULL;

    u64 final_size;
    if (add_overflow_u64(first->size, second->size, &final_size)) return NULL;

    String8 *result = alloc_string8_with_cap(arena, final_size);
    if (!result) return NULL;

    if (first->size > 0 && first->data) {
        memcpy(result->data, first->data, first->size * sizeof(wchar_t));
    }
    if (second->size > 0 && second->data) {
        memcpy(result->data + first->size, second->data, second->size * sizeof(wchar_t));
    }
    result->data[final_size] = L'\0';
    return result;
}

String8 *string8_delete_last(Arena *arena, String8 *str)
{
    if (!arena || !str) return NULL;
    if (str->size == 0) return string8_alloc_copy(arena, L"", 0);
    return string8_delete_num(arena, str, 1);
}

String8 *string8_alloc_copy(Arena *arena, const wchar_t *src, u64 len)
{
    String8 *result = alloc_string8_with_cap(arena, len);
    if (!result) return NULL;

    if (len > 0 && src) {
        memcpy(result->data, src, len * sizeof(wchar_t));
    }
    result->data[len] = L'\0';
    return result;
}

String8 *string8_from_parts(Arena *arena,
                            const wchar_t *a, u64 a_len,
                            const wchar_t *b, u64 b_len)
{
    u64 total;
    if (add_overflow_u64(a_len, b_len, &total)) return NULL;

    String8 *out = alloc_string8_with_cap(arena, total);
    if (!out) return NULL;

    if (a && a_len > 0) {
        memcpy(out->data, a, a_len * sizeof(wchar_t));
    }
    if (b && b_len > 0) {
        memcpy(out->data + a_len, b, b_len * sizeof(wchar_t));
    }
    out->data[total] = L'\0';
    return out;
}
