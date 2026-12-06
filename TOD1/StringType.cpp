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

void StringType::Clone(int* a1, int* a2)
{
    if (*a1)
        *(char**)&a2 = new char[45];
    else
        *(char**)&a2 = nullptr;
}
