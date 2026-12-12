#include "StringType.h"

#ifdef PLATFORM_LINUX
#include "Node.h"
#include <cstring>

void StringType::CallSetterFunction(const void* data, Node* callerNode,
    EntitySetterFunction setter, int thisOffset, int methodOffset,
    int virtualAdjustment) const
{
    // Fragment names and other direct string properties take the decoded
    // character pointer, rather than the address of the scratch slot.
    if (!data || !callerNode || !setter || thisOffset || methodOffset || virtualAdjustment)
        return;

    const char* value;
    std::memcpy(&value, data, sizeof(value));
    (callerNode->*setter)(value);
}
#endif

StringType::StringType(ScriptTypeId typeId, const char* const typeName, ScriptTypeSize typeSize) : DataType(TYPE_STRING, "string", TYPE_STRING_SIZE)
{
    MESSAGE_CLASS_CREATED(StringType);
}

StringType::~StringType()
{
    MESSAGE_CLASS_DESTROYED(StringType);
}

int StringType::GetSize(int* a1, int* a2)
{
    int retsize = Size * 4;

    if (*a1)
        retsize += strlen((const char*)*a1) + 1;

    if (a2)
        a2[3] += retsize;

    return retsize;
}

void* StringType::ReturnNew(void* a1) const
{
    *(int*)a1 = NULL;
    return a1;
}

//  Purpose: parse a string value from text into a slot (native
//  StringType vtable MakeFromString): store a heap copy (paired
//  with Delete's delete[]) and return chars consumed. Accepts a
//  quoted "..." token (with \\ and \" escapes) or a bare token
//  ending at whitespace/,/]} (the list/dict element formats);
//  a whole default string with no delimiter is copied verbatim.
//  The missing override previously left defaulted string
//  property slots uninitialized (CopyScriptParameters), whose
//  stale heap words were later delete[]'d by AddProperty
//  (observed during the Map09/MM092 fragment applies).
int StringType::MakeFromString(const char* const input, char* const outdata) const
{
    if (!input || !outdata)
        return -1;

    char* copy = nullptr;
    int consumed = 0;
    if (input[0] == '"')
    {
        int pos = 1;
        while (input[pos] && input[pos] != '"')
        {
            if (input[pos] == '\\' && input[pos + 1])
                ++pos;
            ++pos;
        }
        if (input[pos] != '"')
            return -1;
        consumed = pos + 1;
        copy = new char[pos];
        int out = 0;
        for (int i = 1; i < pos; ++i)
        {
            if (input[i] == '\\' && input[i + 1])
                ++i;
            copy[out++] = input[i];
        }
        copy[out] = '\0';
    }
    else
    {
        int pos = 0;
        while (input[pos] && input[pos] != ' ' && input[pos] != '\t' &&
               input[pos] != ',' && input[pos] != ']' && input[pos] != '}')
            ++pos;
        consumed = pos;
        copy = new char[pos + 1];
        std::memcpy(copy, input, (size_t)pos);
        copy[pos] = '\0';
    }

    *reinterpret_cast<char**>(outdata) = copy;
    return consumed;
}

void StringType::Delete(char* a1)
{
    if (a1)
    {
        delete[] *reinterpret_cast<char**>(a1);
        *reinterpret_cast<char**>(a1) = nullptr;
    }
}

int StringType::CopyAndAllocate(const char* const from, char* to)
{
    if (!from || !to)
        return 0;

    const uint32_t* words = reinterpret_cast<const uint32_t*>(from);
    const uint32_t wordCount = words[0];
    if (wordCount == 0)
    {
        *reinterpret_cast<char**>(to) = nullptr;
        return 1;
    }

    const char* str = reinterpret_cast<const char*>(words + 1);
    const size_t maxBytes = static_cast<size_t>(wordCount) * 4;
    const size_t len = strnlen(str, maxBytes);
    char* copy = new char[len + 1];
    memcpy(copy, str, len);
    copy[len] = '\0';
    *reinterpret_cast<char**>(to) = copy;
    return static_cast<int>(1 + wordCount);
}

void StringType::Clone(const int* from, int* to)
{
    //  Deep copy: the destination slot gets its own owned copy of the
    //  source string (or null). The previous body never overrode
    //  DataType::Clone (wrong signature) and wrote to &a2 (a local),
    //  so virtual dispatch shallow-copied the pointer verbatim —
    //  creating slot aliases of borrowed buffers (double-free at
    //  teardown when both owners freed the same allocation).
    const char* const str = from ? *reinterpret_cast<char* const*>(from) : nullptr;
    if (!str)
    {
        *reinterpret_cast<char**>(to) = nullptr;
        return;
    }

    char* const copy = new char[std::strlen(str) + 1];
    std::strcpy(copy, str);
    *reinterpret_cast<char**>(to) = copy;
}
