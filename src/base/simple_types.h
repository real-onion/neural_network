/*
simple_types.h
2024-09-14, onion
*/
#include <stdint.h>
#include <stddef.h> // size_t

typedef uint64_t u64;
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t  u8;

typedef int64_t i64;
typedef int32_t i32;
typedef int16_t i16;
typedef int8_t  i8;

typedef float f32;
typedef double f64;

typedef int32_t b32;
typedef b32 b32x;

typedef uintptr_t uptr;

#define U32MAX ((u32)-1)
#define SIZE_T_MAX ((size_t)-1)


#define static_var static

#ifndef __cplusplus
# define true 1
# define false 0
#endif
