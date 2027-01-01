#include "utf8.h"
#include <limits.h>
#include <stdint.h>

static int utf8_decode_one(const u8 *s, size_t avail, u32 *out_cp, size_t *out_step)
{
    if (avail == 0) {
        *out_cp = 0xFFFDu;
        *out_step = 0;
        return 0;
    }

    u8 b0 = s[0];
    if (b0 < 0x80u) {
        *out_cp = b0;
        *out_step = 1;
        return 1;
    }

    if (b0 >= 0xC2u && b0 <= 0xDFu) {
        if (avail < 2) {
            *out_cp = 0xFFFDu;
            *out_step = avail;
            return 0;
        }
        u8 b1 = s[1];
        if ((b1 & 0xC0u) != 0x80u) {
            *out_cp = 0xFFFDu;
            *out_step = 1;
            return 0;
        }
        *out_cp = ((u32)(b0 & 0x1Fu) << 6) | (u32)(b1 & 0x3Fu);
        *out_step = 2;
        return 1;
    }

    if (b0 >= 0xE0u && b0 <= 0xEFu) {
        if (avail < 3) {
            *out_cp = 0xFFFDu;
            *out_step = 1;
            return 0;
        }
        u8 b1 = s[1];
        u8 b2 = s[2];
        if ((b1 & 0xC0u) != 0x80u || (b2 & 0xC0u) != 0x80u) {
            *out_cp = 0xFFFDu;
            *out_step = 1;
            return 0;
        }
        if (b0 == 0xE0u && b1 < 0xA0u) { /* overlong */
            *out_cp = 0xFFFDu;
            *out_step = 1;
            return 0;
        }
        if (b0 == 0xEDu && b1 >= 0xA0u) { /* UTF-16 surrogate */
            *out_cp = 0xFFFDu;
            *out_step = 1;
            return 0;
        }
        *out_cp = ((u32)(b0 & 0x0Fu) << 12) |
                  ((u32)(b1 & 0x3Fu) << 6) |
                  (u32)(b2 & 0x3Fu);
        *out_step = 3;
        return 1;
    }

    if (b0 >= 0xF0u && b0 <= 0xF4u) {
        if (avail < 4) {
            *out_cp = 0xFFFDu;
            *out_step = 1;
            return 0;
        }
        u8 b1 = s[1];
        u8 b2 = s[2];
        u8 b3 = s[3];
        if ((b1 & 0xC0u) != 0x80u || (b2 & 0xC0u) != 0x80u || (b3 & 0xC0u) != 0x80u) {
            *out_cp = 0xFFFDu;
            *out_step = 1;
            return 0;
        }
        if (b0 == 0xF0u && b1 < 0x90u) { /* overlong */
            *out_cp = 0xFFFDu;
            *out_step = 1;
            return 0;
        }
        if (b0 == 0xF4u && b1 > 0x8Fu) { /* > U+10FFFF */
            *out_cp = 0xFFFDu;
            *out_step = 1;
            return 0;
        }
        *out_cp = ((u32)(b0 & 0x07u) << 18) |
                  ((u32)(b1 & 0x3Fu) << 12) |
                  ((u32)(b2 & 0x3Fu) << 6) |
                  (u32)(b3 & 0x3Fu);
        *out_step = 4;
        return 1;
    }

    *out_cp = 0xFFFDu;
    *out_step = 1;
    return 0;
}

static size_t utf8_encode_cp(u32 cp, char dst[4])
{
    if (cp >= 0xD800u && cp <= 0xDFFFu) {
        cp = 0xFFFDu;
    }
    if (cp <= 0x7Fu) {
        dst[0] = (char)cp;
        return 1;
    }
    if (cp <= 0x7FFu) {
        dst[0] = (char)(0xC0u | (cp >> 6));
        dst[1] = (char)(0x80u | (cp & 0x3Fu));
        return 2;
    }
    if (cp <= 0xFFFFu) {
        dst[0] = (char)(0xE0u | (cp >> 12));
        dst[1] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
        dst[2] = (char)(0x80u | (cp & 0x3Fu));
        return 3;
    }
    if (cp <= 0x10FFFFu) {
        dst[0] = (char)(0xF0u | (cp >> 18));
        dst[1] = (char)(0x80u | ((cp >> 12) & 0x3Fu));
        dst[2] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
        dst[3] = (char)(0x80u | (cp & 0x3Fu));
        return 4;
    }
    dst[0] = (char)0xEFu;
    dst[1] = (char)0xBFu;
    dst[2] = (char)0xBDu;
    return 3;
}

wchar_t *utf8_to_wchar_arena(Arena *arena, const u8 *src, size_t byte_len, u64 *out_wlen)
{
    if (!arena || (!src && byte_len > 0)) return NULL;

    if (byte_len > (SIZE_MAX - 1) / 2) return NULL;
    u64 max_wchars = (u64)byte_len * 2u + 1u;
    if (max_wchars > UINT64_MAX / sizeof(wchar_t)) return NULL;

    wchar_t *out = (wchar_t *)arena_push(arena, max_wchars * sizeof(wchar_t));
    if (!out) return NULL;

    u64 wpos = 0;
    size_t i = 0;
    while (i < byte_len) {
        u32 cp = 0xFFFDu;
        size_t step = 1;
        utf8_decode_one(src + i, byte_len - i, &cp, &step);
        if (step == 0) step = 1;

#if WCHAR_MAX <= 0xFFFFu
        if (cp <= 0xFFFFu) {
            out[wpos++] = (wchar_t)cp;
        } else if (cp <= 0x10FFFFu) {
            u32 v = cp - 0x10000u;
            out[wpos++] = (wchar_t)(0xD800u | (v >> 10));
            out[wpos++] = (wchar_t)(0xDC00u | (v & 0x3FFu));
        } else {
            out[wpos++] = (wchar_t)0xFFFDu;
        }
#else
        if (cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu)) {
            cp = 0xFFFDu;
        }
        out[wpos++] = (wchar_t)cp;
#endif
        i += step;
    }

    out[wpos] = L'\0';
    if (out_wlen) *out_wlen = wpos;
    return out;
}

char *wchar_to_utf8_arena(Arena *arena, const wchar_t *src, u64 wlen, size_t *out_bytes, u64 col)
{
    if (!arena || (!src && wlen > 0)) return NULL;

    if (wlen > (UINT64_MAX - 1) / 4) return NULL;
    u64 alloc_bytes = wlen * 4u + 1u;
    if (alloc_bytes > (u64)SIZE_MAX) return NULL;

    char *out = (char *)arena_push(arena, alloc_bytes);
    if (!out) return NULL;

    size_t pos = 0;
    const u64 tab_width = 4;
    for (u64 i = 0; i < wlen; ++i) {
        if (src[i] == L'\t') {
            u64 spaces = tab_width - (col % tab_width);
            for (u64 s = 0; s < spaces; ++s) {
                out[pos++] = ' ';
                col++;
            }
            continue;
        }

        if (src[i] == L'\n') {
            out[pos++] = '\n';
            col = 0;
            continue;
        }

        u32 cp = (u32)src[i];
#if WCHAR_MAX <= 0xFFFFu
        if (cp >= 0xD800u && cp <= 0xDBFFu) {
            if (i + 1 < wlen) {
                u32 lo = (u32)src[i + 1];
                if (lo >= 0xDC00u && lo <= 0xDFFFu) {
                    cp = 0x10000u + (((cp - 0xD800u) << 10) | (lo - 0xDC00u));
                    ++i;
                } else {
                    cp = 0xFFFDu;
                }
            } else {
                cp = 0xFFFDu;
            }
        } else if (cp >= 0xDC00u && cp <= 0xDFFFu) {
            cp = 0xFFFDu;
        }
#endif
        char enc[4];
        size_t n = utf8_encode_cp(cp, enc);
        for (size_t k = 0; k < n; ++k) out[pos++] = enc[k];
        col++;
    }

    out[pos] = '\0';
    if (out_bytes) *out_bytes = pos;
    return out;
}

size_t utf8_next_wchar(const char *s, wchar_t *out_hi, wchar_t *out_lo, int *out_count)
{
    if (out_count) *out_count = 0;
    if (out_lo) *out_lo = 0;
    if (!s || s[0] == '\0' || !out_hi) return 0;

    const u8 *p = (const u8 *)s;
    size_t avail = 0;
    while (avail < 4 && p[avail] != '\0') avail++;

    u32 cp = 0xFFFDu;
    size_t consumed = 1;
    utf8_decode_one(p, avail, &cp, &consumed);
    if (consumed == 0) consumed = 1;

#if WCHAR_MAX <= 0xFFFFu
    if (cp <= 0xFFFFu) {
        *out_hi = (wchar_t)cp;
        if (out_count) *out_count = 1;
    } else {
        u32 v = cp - 0x10000u;
        *out_hi = (wchar_t)(0xD800u | (v >> 10));
        if (out_lo) *out_lo = (wchar_t)(0xDC00u | (v & 0x3FFu));
        if (out_count) *out_count = 2;
    }
#else
    if (cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu)) {
        cp = 0xFFFDu;
    }
    *out_hi = (wchar_t)cp;
    if (out_count) *out_count = 1;
#endif
    return consumed;
}

size_t wchar_prefix_to_utf8(const wchar_t *src, u64 count, int tab_width, char *dst, size_t dst_cap)
{
    if (!src || !dst || dst_cap == 0) return 0;

    size_t pos = 0;
    u64 col = 0;

    for (u64 i = 0; i < count; ++i) {
        wchar_t wc = src[i];
        if (wc == L'\t' && tab_width > 0) {
            u64 tw = (u64)tab_width;
            u64 spaces = tw - (col % tw);
            for (u64 s = 0; s < spaces; ++s) {
                if (pos + 1 >= dst_cap) goto done;
                dst[pos++] = ' ';
                col++;
            }
            continue;
        }

        u32 cp = (u32)wc;
#if WCHAR_MAX <= 0xFFFFu
        if (cp >= 0xD800u && cp <= 0xDBFFu) {
            if (i + 1 < count) {
                u32 lo = (u32)src[i + 1];
                if (lo >= 0xDC00u && lo <= 0xDFFFu) {
                    cp = 0x10000u + (((cp - 0xD800u) << 10) | (lo - 0xDC00u));
                    ++i;
                } else {
                    cp = 0xFFFDu;
                }
            } else {
                cp = 0xFFFDu;
            }
        } else if (cp >= 0xDC00u && cp <= 0xDFFFu) {
            cp = 0xFFFDu;
        }
#endif
        char enc[4];
        size_t enc_len = utf8_encode_cp(cp, enc);

        if (pos + enc_len >= dst_cap) break;
        for (size_t k = 0; k < enc_len; ++k) dst[pos++] = enc[k];
        col++;
    }

done:
    dst[pos] = '\0';
    return pos;
}
