#include "string8.h"
#include "types.h"

#include <Windows.h>

String8 *string8_create(Arena *arena, const char* cString)
{
	//ASSERT(cString);
    
	u64 len = strlen(cString) + 1;
    
	//String8 *result = (String8 *)VirtualAlloc(NULL, sizeof(String8), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	//ASSERT(result);
	String8 *result = (String8 *)arena_push(arena, sizeof(String8));
    
	result->data = VirtualAlloc(NULL, len, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	strncpy_s(result->data, len, cString, _TRUNCATE);
	result->size = len;
    
	return result;
}
String8 *string8_join_char(Arena *arena, String8 *first, u8 second)
{
	//ASSERT(cString);
    
	//String8 *result = (String8 *)VirtualAlloc(NULL, sizeof(String8), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	String8 *result = (String8 *)arena_push(arena, sizeof(String8));
    //ASSERT(result);
	u64 finalSize = first->size + 1;
	result->data = VirtualAlloc(result->data, finalSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	strncpy_s(result->data, first->size, first->data, _TRUNCATE);
	strcat_s(result->data, finalSize, &second);
	result->size = finalSize;
    
	return result;
}

String8 *string8_join_string8(Arena *arena, String8 *first, String8* second)
{
    //String8 *result = (String8 *)VirtualAlloc(NULL, sizeof(String8), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	//ASSERT(result);
    String8 *result = (String8 *)arena_push(arena, sizeof(String8));
	u64 finalSize = first->size + second->size;
	result->data = VirtualAlloc(result->data, finalSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	strncpy_s(result->data, first->size, first->data, _TRUNCATE);
	strcat_s(result->data, finalSize, second->data);
	result->size = finalSize;
    
	return result;
}

String8 *string8_delete_last(Arena *arena, String8 *str)
{
	//ASSERT(cString);
	if (str->size <= 1) return str;
    
	//String8 *result = (String8 *)VirtualAlloc(NULL, sizeof(String8), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    String8 *result = (String8 *)arena_push(arena, sizeof(String8));
	//ASSERT(result);
	u64 finalSize = str->size - 1;
	result->data = VirtualAlloc(result->data, finalSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	strncpy_s(result->data, str->size - 1, str->data, _TRUNCATE);
	result->size = finalSize;
    
	return result;
}

String8 *string8_delete_num(Arena *arena, String8 *str, u64 num)
{
    if(str->data == "" || str->size == 0 || num == 0) return str; 
    
    
    u64 finalSize = str->size - num;
    
    //String8 *result = (String8 *)VirtualAlloc(NULL, sizeof(String8), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    String8 *result = (String8 *)arena_push(arena, sizeof(String8));
    result->data = VirtualAlloc(result->data, finalSize , MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    strncpy_s(result->data, finalSize, str->data, _TRUNCATE);
    result->size = finalSize;
    return result;
}