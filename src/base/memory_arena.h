//
// memory_arena.h - Memory Arena, a simple allocator
// 2025-03-17, onion
//

typedef struct
{
    void *base;
    u64 size;
    u64 used;
} MemoryArena;

typedef struct TempMemory TempMemory;
struct TempMemory
{
    MemoryArena *arena;
    u64 pos;
};

static void InitializeArena(MemoryArena *arena, u64 Size, void *base)
{
    arena->base = base;
    arena->size = Size;
    arena->used = 0;
}

static MemoryArena Arena(u64 Size, void *base)
{
    MemoryArena result = {};
    result.base = base;
    result.size = Size;
    return result;
}

static void* ArenaPush(MemoryArena *arena, u64 size_to_push, b32 zero)
{
    ASSERT(arena->size >= arena->used + size_to_push);
    void *result = 0;
    if (arena->size >= arena->used + size_to_push)
    {
        result = (u8 *)arena->base + arena->used;
        arena->used += size_to_push;

        if (zero)
        {
            ZeroMemorySize(size_to_push, result);
        }
    }
    return result;
}

static MemoryArena* SubArena(MemoryArena *arena, u64 sub_arena_size)
{
    MemoryArena *result = 0;

    u64 total_size = sub_arena_size + sizeof(*result);
    result = (MemoryArena *)ArenaPush(arena, total_size, false);
    result->base = ((u8 *)result) + sizeof(*result);
    result->used = 0;
    result->size = sub_arena_size;
    
    return result;
}

static void ResetArena(MemoryArena *arena)
{
    arena->used = 0;
}

static TempMemory BeginTempMemory(MemoryArena *arena)
{
    TempMemory result = {arena, arena->used};
    return result;
}
static void EndTempMemory(TempMemory temp)
{
    temp.arena->used = temp.pos;
}

#define ArenaPushArray(arena, elem_count, type) (type*)ArenaPush((arena), (elem_count)*sizeof(type), true)
#define ArenaPushArrayNoZero(arena, elem_count, type) (type*)ArenaPush((arena), (elem_count)*sizeof(type), false)
#define ArenaPushType(arena, type) (type*)ArenaPush((arena), sizeof(type), true)
#define ArenaPushTypeNoZero(arena, type) (type*)ArenaPush((arena), sizeof(type), true)
