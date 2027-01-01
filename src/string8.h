/* date = October 29th 2026 5:11 pm */

#ifndef STRING8_H
#define STRING8_H

#include "types.h"
#include "arena.h"

typedef struct{
	wchar_t *data;
	u64 size;
} String8;

// Strlen, but I like it more
u64 c_string_length(const wchar_t *cstr);

// Creates String8
String8 *string8_create(Arena *arena, const wchar_t* cString);

// Joins a char with a String8 (It can be done in a simpler way!)
String8 *string8_join_char(Arena *arena, String8 *first, wchar_t second);

// Joins a c-string with a String8
String8 *string8_join_cstr(Arena *arena, String8 *first, const wchar_t *second);

// Deletes the last character of a String8 and returns the string...
String8 *string8_delete_last(Arena *arena, String8 *str);

// Joins two string8's and returns the resulting String8
String8 *string8_join_string8(Arena *arena, String8 *first, String8 *second);

// Deletes num (number of) characters from a String8, returns String8
String8 *string8_delete_num(Arena *arena, String8 *str, u64 num);

String8 *string8_alloc_copy(Arena *arena, const wchar_t *src, u64 len);

String8 *string8_from_parts(Arena *arena, const wchar_t *a, u64 a_len, const wchar_t *b, u64 b_len);

#endif //STRING8_H
