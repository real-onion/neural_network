//
// platform_metrics.h - simple profiler that is meant to be a light low-friction tool to
// measure performance of the code. Needs some time to calibrate. The more time spent
// calibrating - the more precise the measurements are (few hundred milliseconds
//  should be enough), although precision is not a priority here, it's more about
// getting a general picture of how much time do certain parts of code occupy.
// 2026-11-17, onion
//

#ifdef ENABLE_PROFILER

# define NameConcat2(A, B) A##B
# define NameConcat(A, B) NameConcat2(A, B)
# define TIME_BANDWIDTH(label, ByteCount) cycle_timer NameConcat(timer_, __LINE__)(label, __COUNTER__ + 1, ByteCount)
# define TIME_BLOCK(label) TIME_BANDWIDTH(label, 0)
# define PROFILER_END_PROGRAM static_assert(__COUNTER__ < ARRAY_LENGTH(profiler::times), "Too many profiler timers!")

# define BEGIN_TIME_BANDWIDTH_(varname, label, ByteCount) \
    cycle_timer varname; \
    BeginTimeBlock(&varname, label, __COUNTER__ + 1, ByteCount)
# define BEGIN_TIME_BANDWIDTH(label, ByteCount) BEGIN_TIME_BANDWIDTH_(NameConcat(timer_, __LINE__), label, ByteCount)

# define BEGIN_TIME_BLOCK(label) BEGIN_TIME_BANDWIDTH(label, 0)
# define END_TIME EndTimeBlock()

#else

# define NameConcat(...)
# define TIME_BANDWIDTH(...)
# define PROFILER_END_PROGRAM

# define BEGIN_TIME_BLOCK(...)
# define END_TIME

#endif

#define TIME_FUNCTION TIME_BLOCK(__func__)

typedef struct measured_time measured_time;
struct measured_time
{
    const char *label;
    u64 elapsed_cycles;
    u64 children_elapsed_cycles;
    u64 hit_count;
    u64 byte_count;
    
    b32 in_progress;
};

typedef struct profiler profiler;
struct profiler
{
    measured_time times[1024];
    u64 cpu_frequency;
    u64 start;
    u64 end;
};

typedef struct cycle_timer cycle_timer;

static void BeginTimeBlock(cycle_timer *timer, const char *label_, u32 index_, u64 byte_count);
static void EndTimeBlock();

struct cycle_timer
{
    const char *label;
    u64 start;
    u64 end;
    u32 index;
    u32 ParentIndex;
    
    b32 is_recursive;
    
    // cycle_timer(const char *label_, u32 index_, u64 byte_count)
    // {
    //     BeginTimeBlock(this, label_, index, byte_count);
    // }
    
    // ~cycle_timer()
    // {
    //     EndTimeBlock();
    // }
};

typedef struct profiling_result profiling_result;
struct profiling_result
{
    u64 total_cycle_count;
    u32 measure_count;
    measured_time *times;
};

static profiler global_profiler;
static u32 GlobalProfilerParent;
static cycle_timer *global_timer_stack[64];
static u32 global_timer_stack_depth;


#if defined(_WIN32)
#include <windows.h>
static u64 GetOSTimerFreq(void)
{
    LARGE_INTEGER Freq;
    QueryPerformanceFrequency(&Freq);
    return Freq.QuadPart;
}
static u64 ReadOSTimer(void)
{
    LARGE_INTEGER Value;
    QueryPerformanceCounter(&Value);
    return Value.QuadPart;
}
#elif defined(__linux__)
# include <stdint.h>
# include <time.h>
# include <errno.h>
static u64 GetOSTimerFreq(void)
{
    u64 result = 0;
    timespec Res;
    if (clock_getres(CLOCK_MONOTONIC_RAW, &Res) == 0)
    {
        // NOTE: Resolution is nanoseconds per tick.
        result = 1000000000ULL;
    }
    
    return result;
}
static u64 ReadOSTimer(void)
{
    u64 result = 0;
    timespec Now;
    if (clock_gettime(CLOCK_MONOTONIC_RAW, &Now) == 0)
    {
        result = (u64)Now.tv_sec * 1000000000ULL + (u64)Now.tv_nsec;
    }
    return result;
}
#elif defined(__wasm__)
// NOTE: WASM doesn't really have access to platform cycle count, and
// the wall clock timer that javascript host provides is coarsed for
// security reasons. The extra cost to call functions from javascript
// layer is also not great, but we take what we can get.
static u64 GetOSTimerFreq(void)
{
    // NOTE: Pretend each cycle is 1 microsecond. So the frequency is 1000 cycles per second.
    return 1000000;
}
static u64 ReadOSTimer(void)
{
    f64 ms = get_timestamp_ms(); // NOTE: Must be provided by the host!
    u64 result = (u64)(ms*1000.0);
    return result;
}
#endif

#if defined(_WIN32)
static inline u64 ReadCPUTimer(void)
{
    return __rdtsc();
}
#elif defined(__x86_64__)
# include <immintrin.h>
static inline u64 ReadCPUTimer(void)
{
    return __rdtsc();
}
#elif defined(__aarch64__)
static inline u64 ReadCPUTimer(void)
{
    u64 Value;
    // NOTE: This isn't really a true CPU counter, so the cpu frequency
    // profiler variable is misnamed for this particular case. Apparently
    // this is some kind of system clock that is a close match to RDTSC.

    // TODO: could research this and maybe find a better CPU timer, if this
    // is of any interest.
    __asm__ volatile("mrs %0, cntvct_el0" : "=r"(Value) :: "memory");
    return Value;
}
#elif defined(__arm__)
static inline u64 ReadCPUTimer(void)
{
    u32 lo, hi;
    // Read the 64-bit virtual counter (CNTVCT) on ARMv7-A.
    // This is the same system counter used by cntvct_el0 on AArch64.
    __asm__ volatile("mrrc p15, 1, %0, %1, c14"
                     : "=r"(lo), "=r"(hi)
                     :
                     : "memory");
    return ((u64)hi << 32) | lo;
}
#elif defined(__wasm__)
static inline u64 ReadCPUTimer(void)
{
    return ReadOSTimer();
}
#endif


static u64 EstimateCPUFrequency(u64 MillisecondsToWait)
{
    u64 OSFreq = GetOSTimerFreq();
    u64 CPUStart = ReadCPUTimer();
    u64 OSStart = ReadOSTimer();
    u64 OSEnd = 0;
    u64 OSElapsed = 0;
    u64 OSWaitTime = (u64)((f64)OSFreq * MillisecondsToWait / 1000.0);
    while (OSElapsed < OSWaitTime)
    {
        OSEnd = ReadOSTimer();
        OSElapsed = OSEnd - OSStart;
    }
    
    u64 CPUEnd = ReadCPUTimer();
    u64 CPUElapsed = CPUEnd - CPUStart;
    u64 CPUFreq = 0;
    if (OSElapsed)
    {
        CPUFreq = OSFreq * CPUElapsed / OSElapsed;
    }
    return CPUFreq;
}

static void BeginTimeBlock(cycle_timer *timer, const char *label_, u32 index_, u64 byte_count)
{
    global_timer_stack[global_timer_stack_depth++] = timer;
    ASSERT(global_timer_stack_depth < ARRAY_LENGTH(global_timer_stack));
    
    timer->ParentIndex = GlobalProfilerParent;
    
    timer->index = index_;
    timer->label = label_;
    timer->start = ReadCPUTimer();

    GlobalProfilerParent = index_;

    global_profiler.times[index_].byte_count += byte_count;
    if (global_profiler.times[index_].in_progress)
    {
        timer->is_recursive = true;
    }
    else
    {
        timer->is_recursive = false;
        global_profiler.times[index_].in_progress = true;
    }
}

static void EndTimeBlock()
{
    cycle_timer *timer = global_timer_stack[--global_timer_stack_depth];
    ASSERT(global_timer_stack_depth < ARRAY_LENGTH(global_timer_stack));
    
    timer->end = ReadCPUTimer();
    u64 elapsed = timer->end - timer->start;
    GlobalProfilerParent = timer->ParentIndex;

    u32 index = timer->index;
    global_profiler.times[index].label = timer->label;
    if (timer->is_recursive)
    {
        global_profiler.times[index].children_elapsed_cycles -= elapsed;
        //global_profiler.times[index].elapsed_cycles += elapsed;
        global_profiler.times[timer->ParentIndex].children_elapsed_cycles += elapsed;
    }
    else
    {
        global_profiler.times[index].elapsed_cycles += elapsed;
        global_profiler.times[index].in_progress = false;
        global_profiler.times[timer->ParentIndex].children_elapsed_cycles += elapsed;
    }
    global_profiler.times[index].hit_count++;
}


static void BeginProfiling()
{
    global_profiler.start = ReadCPUTimer();
}

static profiling_result GatherTimingsAndReset(MemoryArena *arena)
{
    profiling_result result = {};

    global_profiler.end = ReadCPUTimer();
    result.total_cycle_count = global_profiler.end - global_profiler.start;
    if (!global_profiler.cpu_frequency)
    {
        global_profiler.cpu_frequency = EstimateCPUFrequency(100);
    }
    //f64 total_time_ms = (f64)(total_time) / (f64)(global_profiler.cpu_frequency);
    
    for (i32 i = 0; i < ARRAY_LENGTH(global_profiler.times); i++)
    {
        measured_time *time = global_profiler.times + i;
        if (time->elapsed_cycles)
        {
            ASSERT(!time->in_progress);
            
            //u64 elapsed_cycles = time->elapsed_cycles - time->children_elapsed_cycles;
            measured_time *time_copy = ArenaPushType(arena, measured_time);
            // *time_copy = time;
            CopyMemorySize(sizeof(measured_time), time, time_copy);
            if (!result.times)
            {
                result.times = time_copy;
            }
            result.measure_count++;

            time->elapsed_cycles = 0;
            time->children_elapsed_cycles = 0;
            time->hit_count = 0;
            time->byte_count = 0;
        }
    }

    global_profiler.start = global_profiler.end;
    
    return result;
}

// static void EndProfilingAndPrint()
// {
//     global_profiler.end = ReadCPUTimer();
//     u64 total_time = global_profiler.end - global_profiler.start;
//     u64 cpu_frequency = EstimateCPUFrequency(100);
//     f64 total_time_ms = (f64)(total_time) / cpu_frequency / 0.001;
//     printf("Total time: %fms (CPU freq %llu)\n", total_time_ms, cpu_frequency);
//     for (i32 i = 0; i < ARRAY_LENGTH(global_profiler.times); i++)
//     {
//         measured_time *time = global_profiler.times + i;
//         if (time->elapsed_cycles)
//         {
//             u64 elapsed_cycles = time->elapsed_cycles - time->children_elapsed_cycles;
//             printf("  %s[%llu]: %llu (%f%%", time->label, time->hit_count, elapsed_cycles, (f64)elapsed_cycles / total_time * 100.0);
//             if (time->children_elapsed_cycles)
//             {
//                 u64 elapsed_cycles_with_children = time->elapsed_cycles;
//                 printf(", with children: %f%%", (f64)elapsed_cycles_with_children / total_time * 100.0);
//             }			
            
//             printf(")");
            
//             if (time->byte_count)
//             {
//                 f64 Megabyte = 1024.0f*1024.0f;
//                 f64 Gigabyte = Megabyte*1024.0f;
                
//                 f64 Seconds = (f64)time->elapsed_cycles / (f64)cpu_frequency;
//                 f64 BytesPerSecond = (f64)time->byte_count / Seconds;
//                 f64 Megabytes = (f64)time->byte_count / (f64)Megabyte;
//                 f64 GigabytesPerSecond = BytesPerSecond / Gigabyte;
                
//                 printf("  %.3fmb at %.2fgb/s", Megabytes, GigabytesPerSecond);
//             }
            
//             printf("\n");
//         }
//     }
// }
