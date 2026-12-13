//
// base.h - defines basic things that are used across multiple projects in one place.
// Trying to be compatible with both C and C++ and on all platforms.
// 2026-11-04, onion
//

#ifdef ENABLE_ASSERTS
#define ASSERT(e) if(!(e)) { *(volatile int*)0 = 0; } // TODO: proper assert
#else
// TODO: One thing to keep in mind when using asserts is that when they're
// disabled/compiled out of the program any function calls inside asserts that
// you may rely on will also be compiled out. So you have to be careful not to
// put functions in asserts, but we can also make it so that we don't have to
// worry about that. If instead of completely removing asserts we define them to
// be the following: ...
#define ASSERT(e) (void)(e)
// ...then we can lean on the optimizer, and use it to hopefully remove expressions
// that don't have side effects, while leaving the needed function calls in place.
// _This needs to be tested_.

// #define ASSERT(e)
#endif

#define INVALID_CODE_PATH ASSERT(!"This code path is invalid!")

#define GLUE_(A,B) A##B
#define GLUE(A,B) GLUE_(A,B)
#define STATIC_ASSERT(condition) static u8 GLUE(static_assert__at_line_, __LINE__)[(condition)?1:-1]

#define ARRAY_LENGTH(a) (sizeof(a) / sizeof(a[0]))

#define ABS(a) ((a) > 0 ? (a) : (-(a)))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define MIN(a, b) (((a) < (b)) ? (a) : (b))

#define IS_POWER_OF_TWO(x) ((x) > 0 && ((x) & ((x) - 1)) == 0)

#define KILOBYTES(b)  (1024ull*(b))
#define MEGABYTES(kb) (1024ull*(KILOBYTES(kb)))
#define GIGABYTES(mb) (1024ull*(MEGABYTES(mb)))
#define TERABYTES(gb) (1024ull*(GIGABYTES(gb)))

#define Defer(begin, end) for (i32 _i_ = ((begin), 0); !_i_; _i_++, (end))

#include "simple_types.h"

#define ZeroMemoryType(struct_to_zero) ZeroMemory(sizeof(struct_to_zero), &(struct_to_zero))
static void ZeroMemorySize(u64 size_to_clear, void *p)
{
    // TODO: check performance of this func
    u8 *byte = (u8 *)p;
    for (u64 i = 0; i < size_to_clear; i++)
    {
        *byte++ = 0;
    }
}

static void CopyMemorySize(u64 size_to_copy, void *src, void *dest)
{
    u8 *src_ = (u8 *)src;
    u8 *dest_ = (u8 *)dest;
    for (u64 i = 0; i < size_to_copy; i++)
    {
        *dest_++ = *src_++;
    }
}

#include "memory_arena.h"
#include "platform_metrics.h"
#include "simple_string.h"
#include "random.h"
