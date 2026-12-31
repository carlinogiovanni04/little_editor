/* date = October 29th 2026 5:10 pm */

#ifndef TYPES_H
#define TYPES_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

typedef int8_t   i8;
typedef int16_t  i16;
typedef int32_t  i32;
typedef int64_t  i64;
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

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
#define DEBUG_BREAK() __debugbreak()
#else
#define DEBUG_BREAK() ((void)0)
#endif

#define THROW_EXCEPTION(msg)                                            \
    do {                                                                \
    fprintf(stderr, "%s\n", (msg));                                     \
    DEBUG_BREAK();                                                      \
    abort();                                                            \
    }while(0)


#endif //TYPES_H
