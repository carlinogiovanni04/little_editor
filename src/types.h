/* date = October 29th 2026 5:10 pm */

#ifndef TYPES_H
#define TYPES_H

typedef			 __int8  i8;
typedef			 __int16 i16;
typedef			 __int32 i32;
typedef			 __int64 i64;
typedef unsigned __int8  u8;
typedef unsigned __int16 u16;
typedef unsigned __int32 u32;
typedef unsigned __int64 u64;

typedef float  f32;
typedef double f64;

typedef i32 b32;
#define true 1
#define false 0

//NOTE(Giovanni): need a better position for this
typedef struct{
    u8 r,g,b,a;
} Color;

#define ISASCII(c)  ((c & ~0x7F) == 0)

#ifdef _WIN32
#include <Windows.h>
#define DEBUG_BREAK() DebugBreak()
#define THROW_EXCEPTION(msg)                                            \
    do {                                                                \
    MessageBox(NULL, (msg), "Fatal Error", MB_OK | MB_ICONERROR);       \
    DEBUG_BREAK();                                                      \
    PostQuitMessage(0xFF);                                              \
    }while(0)
#else
#include <unistd.h>
#define THROW_EXCEPTION(msg) perror(msg)
#define DEBUG_BREAK (void(0))
#endif


#endif //TYPES_H
