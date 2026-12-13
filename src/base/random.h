/*
random.h
2026-10-25, onion
*/

typedef struct random_series random_series;
struct random_series
{
    u32 state;
};

static u32 XOrShift32(random_series *s)
{
    u32 x = s->state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    s->state = x;
    return x;
}

static f32 Random01(random_series *s)
{
    f32 result = (f32)(XOrShift32(s) >> 1) / (f32)(U32MAX >> 1);
    return result;
}


static random_series global_entropy = {0xFEED};

static u32 QuickRandomU32()
{
    u32 result = XOrShift32(&global_entropy);
    return result++;
}

