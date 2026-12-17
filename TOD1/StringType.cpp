#include "StringType.h"

#include <cctype>
#include <cstring>
#include <cstdint>

#ifdef PLATFORM_LINUX
#include "Node.h"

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

//  @879FD0: strings compare by content; null and empty compare equal
//  (native null handling at 0x87A02D/0x87A03C).
bool StringType::NotEqualTo(const void* const arg1, const void* const arg2) const
{
    const char* const str1 = arg1 ? *reinterpret_cast<char* const*>(arg1) : nullptr;
    const char* const str2 = arg2 ? *reinterpret_cast<char* const*>(arg2) : nullptr;
    const bool empty1 = !str1 || !str1[0];
    const bool empty2 = !str2 || !str2[0];
    if (empty1 || empty2)
        return empty1 != empty2;
    return std::strcmp(str1, str2) != 0;
}

namespace
{
    char* DupString(const char* const src)
    {
        const size_t len = std::strlen(src);
        char* const copy = new char[len + 1];
        std::memcpy(copy, src, len + 1);
        return copy;
    }

    //  Native comparisons read the strings directly; the null guards are
    //  port-side (native would dereference).
    int CompareStrings(const char* const lhs, const char* const rhs)
    {
        return std::strcmp(lhs ? lhs : "", rhs ? rhs : "");
    }
}

//  @87A380 with its 12-entry jump table @87A7D4 (ops 0..0xB).
//  Frame convention: p[0] is the result slot, p[1..] are operand words
//  that hold char* values (int indices for op 0xA).
void StringType::PerformOperation(int operationId, void* params) const
{
    int** const p = reinterpret_cast<int**>(params);
    //  Port guard: every op writes its result through p[0], but some call
    //  sites pass a zero/low out slot (observed: Combo_Ctrl's {0, str} frame
    //  crashed the length op, then a not-equal frame). Native would fault on
    //  those as well; skip them instead of taking the game down.
    if (!p || (uintptr_t)p[0] < 0x1000000)
        return;

    const char* const operand1 = reinterpret_cast<const char*>(p[1]);
    const char* const operand2 = reinterpret_cast<const char*>(p[2]);

    switch (operationId)
    {
    case 0: //  out = p[2] + p[1] as a new owned string (either side may be null)
    {
        char* result = nullptr;
        if (!operand2)
            result = operand1 ? DupString(operand1) : nullptr;
        else if (!operand1)
            result = DupString(operand2);
        else
        {
            const size_t len2 = std::strlen(operand2);
            const size_t len1 = std::strlen(operand1);
            result = new char[len2 + len1 + 1];
            std::memcpy(result, operand2, len2);
            std::memcpy(result + len2, operand1, len1 + 1);
        }
        *p[0] = static_cast<int>(reinterpret_cast<uintptr_t>(result));
        break;
    }
    case 1: //  equal
        *p[0] = AreEqual(&p[1], &p[2]) ? 1 : 0;
        break;
    case 2: //  not equal
        *p[0] = NotEqualTo(&p[1], &p[2]) ? 1 : 0;
        break;
    case 3: //  p[2] > p[1]
        *p[0] = CompareStrings(operand2, operand1) > 0 ? 1 : 0;
        break;
    case 4: //  p[2] < p[1]
        *p[0] = CompareStrings(operand2, operand1) < 0 ? 1 : 0;
        break;
    case 5: //  p[2] >= p[1]
        *p[0] = CompareStrings(operand2, operand1) >= 0 ? 1 : 0;
        break;
    case 6: //  p[2] <= p[1]
        *p[0] = CompareStrings(operand2, operand1) <= 0 ? 1 : 0;
        break;
    case 7: //  out = length of p[1]
    {
        //  Native indexes the frame with a tINTEGER field (mov eax,[edx+0x18]
        //  then params[eax*4]). In the port that field is the type-list index,
        //  not a fixed VM slot, so follow the established {out, str} call
        //  convention instead and treat missing strings as empty.
        //  Port guard: some call sites pass a zero out slot (observed crash
        //  in Combo_Ctrl's {0, str} frame); native would fault there too.
        if (!p[0])
            break;
        const char* const str = reinterpret_cast<const char*>(p[1]);
        *p[0] = str ? static_cast<int>(std::strlen(str)) : 0;
        break;
    }
    case 8: //  lowercase in place
    {
        char* const str = reinterpret_cast<char*>(p[0]);
        for (char* c = str; c && *c; ++c)
            *c = static_cast<char>(std::tolower(static_cast<unsigned char>(*c)));
        break;
    }
    case 9: //  uppercase in place (native only maps chars >= 'A')
    {
        char* const str = reinterpret_cast<char*>(p[0]);
        for (char* c = str; c && *c; ++c)
            if (*c >= 'A')
                *c = static_cast<char>(std::toupper(static_cast<unsigned char>(*c)));
        break;
    }
    case 0xA: //  out = substr(p[3], p[1], p[2]) when the range is valid
    {
        const int start = p[1];
        const int end = p[2];
        const char* const src = reinterpret_cast<const char*>(p[3]);
        if (!src)
            break;
        const int len = static_cast<int>(std::strlen(src));
        if (start < 0 || start >= len || end < 0 || end > len || end < start)
            break;
        char* const result = new char[end - start + 1];
        std::memcpy(result, src + start, end - start);
        result[end - start] = '\0';
        *p[0] = static_cast<int>(reinterpret_cast<uintptr_t>(result));
        break;
    }
    case 0xB: //  out = index of p[1] inside p[2], or -1
    {
        const char* const found = (operand2 && operand1) ? std::strstr(operand2, operand1) : nullptr;
        *p[0] = found ? static_cast<int>(found - operand2) : -1;
        break;
    }
    default:
        break;
    }
}
