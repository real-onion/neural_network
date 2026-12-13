/*
simple_string.h
2026-11-04, onion
*/

// NOTE: this is meant to be a _read-only_ view into the memory that contains string information.
typedef struct string string;
struct string
{
    u32 count;
    u8 *data;
};
typedef string string_view;

// NOTE: this macro is meant to work with string literals only!
// Also should work for fixed size arrays, like `int arr[32];`
#define STRING(literal) (String(sizeof(literal)-1, (u8*)(literal)))

// NOTE: this is same as string_view, but when we use array_view we imply that we work
// with modify-able bytes, and they're not meant to represent read-only strings specifically.
// I would have used typedef here, but then the compiler wouldn't error when we
// specify array_view instead of string_view, or vise versa. At least I think it works this
// way, I might be wrong.
// struct array_view
// {
//     u32 count;
//     u8 *data;
// };

#define STRING_WITH_NULL_TERMINATOR(literal) (String(sizeof(literal), (u8*)(literal)))

typedef string_view array_view;
typedef array_view array;

typedef struct string_node string_node;
struct string_node
{
    string_node *next;
    string str;
};

typedef struct string_list string_list;
struct string_list
{
    string_node *first;
    string_node *last;
    u32 total_length;
};

#define STING_BUILDER_BUFFER_SIZE KILOBYTES(16)

typedef struct string_builder string_builder;
struct string_builder
{
    u32 count;
    u8 buffer[STING_BUILDER_BUFFER_SIZE];
};

static string StringView(u32 count, u8 *data)
{
    string result;
    result.count = count;
    result.data = data;
    return result;
}
static string String(u32 count, u8 *data)
{
    string result;
    result.count = count;
    result.data = data;
    return result;
}

static array Array(u32 count, u8 *data)
{
    string result;
    result.count = count;
    result.data = data;
    return result;
}

u32 CStringLength(const char *str)
{
    u32 res = 0;
    while (*str++)
    {
        res++;
    }
    return res;
}

static void Append(string_builder *builder, u32 count, u8 *str)
{
    ASSERT(builder->count + count < STING_BUILDER_BUFFER_SIZE);
    for (u32 i = 0; i < count; i++)
    {
        builder->buffer[builder->count++] = str[i];
    }
}

static void AppendString(string_builder *builder, string str)
{
    ASSERT(builder->count + str.count < STING_BUILDER_BUFFER_SIZE);
    for (u32 i = 0; i < str.count; i++)
    {
        builder->buffer[builder->count++] = str.data[i];
    }
}

static void AppendReverseEndian(string_builder *builder, u32 count, u8 *str)
{
    ASSERT(builder->count + count < STING_BUILDER_BUFFER_SIZE);
    for (u32 i = 0; i < count; i++)
    {
        builder->buffer[builder->count++] = str[count-1-i];
    }
}

// TODO: do we need this?
static string BuilderToStringView(string_builder *builder)
{
    string_view result;
    result.count = builder->count;
    result.data = builder->buffer;
    return result;
}

// NOTE: allocates memory, copies accumulated string and resets builder
static string BuilderCompleteString(string_builder *builder, MemoryArena *arena)
{
    string_view result = {};
    u8 *memory = ArenaPushArray(arena, builder->count, u8);
    for (u32 i = 0; i < builder->count; i++)
    {
        memory[i] = builder->buffer[i];
        result.count = builder->count;
        result.data = memory;
    }
    builder->count = 0;
    return result;
}

static void StringListAppend(MemoryArena *arena, string_list *list, string str)
{
    string_node *node = ArenaPushType(arena, string_node);
    node->str = str;
    if (list->first == 0)
    {
        list->first = list->last = node;
        node->next = 0;
    }
    else
    {
        list->last->next = node;
        list->last = node;
        node->next = 0;
    }

    list->total_length += str.count;
}

static string ListCompleteString(string_list *list, MemoryArena *arena)
{
    string result = {};
    result.data = ArenaPushArray(arena, list->total_length, u8);
    for (string_node *node = list->first; node != 0; node = node->next)
    {
        for (u32 i = 0; i < node->str.count; i++)
        {
            result.data[result.count++] = node->str.data[i];
        }
    }

    ZeroMemorySize(sizeof(*list), list);

    return result;
}

// We should probably convert this to general byte array copy?
static b32 CopyString(string src, array dest)
{
    b32 safe_to_write = src.count <= dest.count;
    ASSERT(safe_to_write);
    if (safe_to_write)
    {
        for (u32 i = 0; i < src.count; i++)
        {
            dest.data[i] = src.data[i];
        }
    }
    return safe_to_write;
}

static b32 AreStringsEqual(string src, string dest) // TODO: rename params?
{
    b32 equal = true;
    if (src.count != dest.count)
    {
        equal = false;
    }
    else
    {
        for (u32 i = 0; i < src.count; i++)
        {
            if (src.data[i] != dest.data[i])
            {
                equal = false;
                break;
            }
        }
    }
    
    return equal;
}

static b32 StartsWith(string str, string pattern)
{
    b32 result = true;
    if (pattern.count <= str.count)
    {
        for (u32 i = 0; i < pattern.count; i++)
        {
            if (pattern.data[i] != str.data[i])
            {
                result = false;
                break;
            }
        }
    }
    else
    {
        result = false;
    }
    return result;
}

static string TrimLeft(string str, u32 number)
{
    u32 trim = MIN(number, str.count);
    string result = String(str.count - trim, str.data + trim);
    return result;
}

static string TrimRight(string str, u32 number)
{
    u32 trim = MIN(number, str.count);
    string result = String(str.count - trim, str.data);
    return result;
}
static string LastNBytes(string str, u32 number)
{
    u32 n = MIN(number, str.count);
    string result;
    result.data = str.data + str.count - n;
    result.count = str.count - n;
    return result;
}
static string FirstNBytes(string str, u32 number)
{
    u32 n = MIN(number, str.count);
    string result;
    result.data = str.data;
    result.count = n;
    return result;
}

static const char *StringToCString(MemoryArena *arena, string str)
{
    u32 cstr_length = str.count + 1;
    char *cstr = ArenaPushArrayNoZero(arena, cstr_length, char);
    for (u32 i = 0; i < str.count; i++)
    {
        cstr[i] = str.data[i];
    }
    cstr[cstr_length-1] = '\0';
    return cstr;
}

// struct concat_result
// {
//     b32 valid;
//     array_view remaining;
// };

// NOTE: this is the weird version of concat where instead of allocating new string
// we try to make it work with accumulative buffer. So if we want to chain
// concatinations we could allocate one big buffer and append strings.

// TODO: maybe delete this and just use string builder instead? Not like we gain that
// much performance, we could probably just go piggie mode and allocate on each concat
// most of the time, at least with strings that aren't big
// static concat_result Concat(array_view bytes, string_view s1, string_view s2)
// {
//     concat_result result = {};
//     if (bytes.count >= s1.count + s2.count)
//     {
//         result.valid = true;
//         array_view remaining = bytes;
        
//         for (i32 i = 0; i < s1.count; i++)
//         {
//             remaining.data[i] = s1.data[i];
//         }
//         remaining.data += s1.count;
//         remaining.count -= s1.count;

//         for (i32 i = 0; i < s2.count; i++)
//         {
//             remaining.data[i] = s2.data[i];
//         }
//         remaining.data += s2.count;
//         remaining.count -= s2.count;

//         result.remaining = remaining;
//     }
//     return result;
// }

// TODO: should return type be array_view or string_view?
static string Concat(MemoryArena *arena, string_view s1, string_view s2)
{
    string result = {};
    u32 total_length = s1.count + s2.count;
    u8 *memory = ArenaPushArray(arena, total_length, u8);
    if (memory)
    {
        result.data = memory;
        for (u32 i = 0; i < s1.count; i++)
        {
            result.data[result.count++] = s1.data[i];
        }
        for (u32 i = 0; i < s2.count; i++)
        {
            result.data[result.count++] = s2.data[i];
        }
    }
    return result;
}

static void WriteStringToMemory(array_view memory, string str)
{
    if (memory.count >= str.count)
    {
        for (u32 i = 0; i < str.count; i++)
        {
            memory.data[i] = str.data[i];
        }
    }
    else
    {
        ASSERT(0);
    }
}

// misc

// NOTE: at the moment parses strings that look like "ff a0 A3" or "ffa0A3"
static void StringViewToBytes(string_view str, u8 *bytes, u32 count)
{
    //ASSERT(count*2 == str.count);
    i32 j = 0;
    for (i32 i = str.count-1; i >= 1;)
    {
        char c = str.data[i];
        i--;
        int value = 0;
        if (c >= '0' && c <= '9')
        {
            value = c - '0';
        }
        else if (c >= 'a' && c <= 'f')
        {
            value = 10 + c - 'a';
        }
        else
        {
            //ASSERT(0);
            continue;
        }

        c = str.data[i];
        i--;
        int value2 = 0;
        if (c >= '0' && c <= '9')
        {
            value2 = c - '0';
        }
        else if (c >= 'a' && c <= 'f')
        {
            value2 = 10 + c - 'a';
        }
        else
        {
            ASSERT(0);
            //continue;
        }
        value += value2 << 4;
        i32 index = count-1-j;
        ASSERT(index >= 0);
        bytes[index] = (u8)value;
        j++;
    }
}
static void StringToBytes(string str, array_view memory)
{
    StringViewToBytes(str, (u8*)memory.data, memory.count);
}
static array_view TextBytesToMemory(MemoryArena *arena, string_view str)
{
    u32 valid_char_count = 0;
    for (u32 i = 0; i < str.count; i++)
    {
        char c = str.data[i];
        if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))
        {
            valid_char_count++;
        }
    }
    ASSERT((valid_char_count & 1) == 0);
    u32 actual_count = valid_char_count / 2;
    array result = Array(actual_count, ArenaPushArray(arena, actual_count, u8));
    StringToBytes(str, result);
    return result;
}

static b32 IsWhitespace(char c)
{
    b32 result = (c == ' ' ) ||
                 (c == '\t') ||
                 (c == '\r') ||
                 (c == '\n');
    return result;
}

string_node global_nil_string_node = {&global_nil_string_node};

static string TrimRightWhitespace(string str)
{
    while (str.count && IsWhitespace(str.data[str.count-1]))
    {
        str.count--;
    }
    return str;
}

static string TrimLeftWhitespace(string str)
{
    while (str.count && IsWhitespace(str.data[0]))
    {
        str.count--;
        str.data++;
    }
    return str;
}

static string TrimWhitespace(string str)
{
    str = TrimRightWhitespace(str);
    str = TrimLeftWhitespace(str);
    return str;
}

/// hello_/
//        ^
//  length:7

static string_node* SplitString(MemoryArena *arena, string str)
{
    string_node *result = &global_nil_string_node;
    str = TrimWhitespace(str);

    while (str.count)
    {
        string word = String(0, str.data+str.count);
        do
        {
            str.count--;
            word.count++;
            word.data--;
        } while (str.count && !IsWhitespace(word.data[-1]));
        
        
        string_node *node = ArenaPushType(arena, string_node);
        node->str = word;
        node->next = result;
        result = node;
        
        str = TrimRightWhitespace(str);
    }

    return result;
}

static string_node* SplitStringByLines(MemoryArena *arena, string str)
{
    string_node *result = &global_nil_string_node;
    str = TrimWhitespace(str);

    while (str.count)
    {
        // NOTE: "word" is a bit of a misnomer here, consider it a line
        string word = String(0, str.data+str.count);
        do
        {
            str.count--;
            word.count++;
            word.data--;
        } while (str.count && (word.data[-1] != '\n'));
        
        
        string_node *node = ArenaPushType(arena, string_node);
        node->str = word;
        node->next = result;
        result = node;
        
        str = TrimRightWhitespace(str);
    }

    return result;
}


static i32 ConcatSafe(i32 src1_count, char *src1, i32 src2_count, char *src2, i32 dest_count, char *dest)
{
	i32 dest_idx = 0;
	for (i32 i = 0; i < src1_count && i < dest_count; i++)
	{
		dest[dest_idx++] = src1[i];
	}
	for (i32 i = 0; i < src2_count && i < dest_count; i++)
	{
		dest[dest_idx++] = src2[i];
	}
	return 0;
}
// NOTE: NT stands for null terminated strings
static void ConcatNT(char *src1, char *src2, char *dest)
{
	while ((*dest++ = *src1++));
	dest--;
	while ((*dest++ = *src2++));
}
