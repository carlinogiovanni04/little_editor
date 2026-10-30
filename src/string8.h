/* date = October 29th 2026 5:11 pm */

#ifndef STRING8_H
#define STRING8_H

#include "types.h"

typedef struct{
	u8 *data;
	u64 size;
} String8;

// Creates string8 @TODO Should go in ARENA!!!
String8 *string8_create(const char* cString);

// Joins a char with a String8 (It can be done in a simpler way!)
String8 *string8_join_char(String8 *first, u8 second);

// Deletes the last character of a String8 and returns the string...
String8 *string8_delete_last(String8 *str);

// Joins two string8's and returns the resulting String8
String8 *string8_join_string8(String8 *first, String8 *second);

#endif //STRING8_H
