#include "ListType.h"
#include "IntegerType.h"
#include "NothingType.h"
#include "StringType.h"
#include "TruthType.h"

ListType::ListType(DataType* elementsType) : DataType(TYPE_LIST, "list", TYPE_LIST_SIZE)
{
    MESSAGE_CLASS_CREATED(ListType);

    m_ListElementsType = elementsType;
    m_ListElementSize = elementsType->Size;

    char str[128] = {};
    sprintf(str, "list(%s)", elementsType->TypeName.m_Str);
    TypeName = str;

    m_ComplexType = (elementsType->TypeId == TYPE_STRING || elementsType->TypeId == TYPE_LIST || elementsType->TypeId == TYPE_DICT || elementsType->TypeId == TYPE_STRUCT);
}

ListType::~ListType()
{
    MESSAGE_CLASS_DESTROYED(ListType);
}

#pragma message(TODO_IMPLEMENTATION)
int ListType::GetSize(int*, int*)
{
    return 0;
}

#pragma message(TODO_IMPLEMENTATION)
void* ListType::ReturnNew(void*) const
{
    return nullptr;
}

#pragma message(TODO_IMPLEMENTATION)
void ListType::Delete(char*)
{
}

#pragma message(TODO_IMPLEMENTATION)
void ListType::Clone(int*, int*)
{
}

#pragma message(TODO_IMPLEMENTATION)
String& ListType::PrintFormattedValue(String& outstr, void*, int) const
{
    return outstr;
}

#pragma message(TODO_IMPLEMENTATION)
int ListType::MakeFromString(char*, void*) const
{
    return 0;
}

#pragma message(TODO_IMPLEMENTATION)
int ListType::CopyNoAllocate(char*, char*)
{
    return 0;
}

#pragma message(TODO_IMPLEMENTATION)
int ListType::CopyAndAllocate(char*, char*)
{
    return 0;
}

#pragma message(TODO_IMPLEMENTATION)
int ListType::AsString(char*, String&, int)
{
    return 0;
}

#pragma message(TODO_IMPLEMENTATION)
int ListType::stub12(char*, char*, int*)
{
    return 0;
}

#pragma message(TODO_IMPLEMENTATION)
bool ListType::NotEqualTo(void*, void*) const
{
    return false;
}

void ListType::ParseOperationString(const char* const operation, int* outopid, DataType** outoprestype, char* a4) const
{
    *a4 = 0;

    char operationstr[256] = {};
    sprintf(operationstr, "+(%s)", TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 0;
        *outoprestype = tSTRING;
        return;
    }

    sprintf(operationstr, "==(%s)", TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 1;
        *outoprestype = tTRUTH;
        return;
    }

    sprintf(operationstr, "!=(%s)", TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 2;
        *outoprestype = tTRUTH;
        return;
    }

    if (strcmp(operation, "clear") == NULL)
    {
        *outopid = 3;
        *outoprestype = tNOTHING;
        return;
    }

    if (strcmp(operation, "erase(integer)") == NULL)
    {
        *outopid = 4;
        *outoprestype = tNOTHING;
        return;
    }

    if (strcmp(operation, "size") == NULL)
    {
        *outopid = 5;
        *outoprestype = tINTEGER;
        return;
    }

    sprintf(operationstr, "count(%s)", m_ListElementsType->TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 6;
        *outoprestype = tINTEGER;
        return;
    }

    sprintf(operationstr, "index(%s)", m_ListElementsType->TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 7;
        *outoprestype = tINTEGER;
        return;
    }

    sprintf(operationstr, "rindex(%s)", m_ListElementsType->TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 8;
        *outoprestype = tINTEGER;
        return;
    }

    sprintf(operationstr, "push_back(%s)", m_ListElementsType->TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 9;
        *outoprestype = tNOTHING;
        return;
    }

    if (strcmp(operation, "[](integer)") == NULL)
    {
        *outopid = 10;
        *outoprestype = m_ListElementsType;
        return;
    }

    sprintf(operationstr, "[](integer,%s)", m_ListElementsType->TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 11;
        *outoprestype = tNOTHING;
        return;
    }

    *outopid = -1;
}

#pragma message(TODO_IMPLEMENTATION)
void ListType::PerformOperation(int operationId, void* params) const
{
}

#pragma message(TODO_IMPLEMENTATION)
char ListType::IsReferenced(int, int)
{
    return 0;
}