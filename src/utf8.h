#ifndef UTF8_H
#define UTF8_H

#include "types.h"
#include "arena.h"

wchar_t *utf8_to_wchar_arena(Arena *arena, const u8 *src, size_t byte_len, u64 *out_wlen);
char *wchar_to_utf8_arena(Arena *arena, const wchar_t *src, u64 wlen, size_t *out_bytes, u64 col);
size_t utf8_next_wchar(const char *s, wchar_t *out_hi, wchar_t *out_lo, int *out_count);
size_t wchar_prefix_to_utf8(const wchar_t *src, u64 count, int tab_width, char *dst, size_t dst_cap);

#endif
