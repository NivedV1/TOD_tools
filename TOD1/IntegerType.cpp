#include "IntegerType.h"
#include "NumberType.h"
#include "TruthType.h"
#include "Node.h"

IntegerType::IntegerType(ScriptTypeId typeId, const char* const typeName, ScriptTypeSize typeSize) : DataType(typeId, typeName, typeSize)
{
    MESSAGE_CLASS_CREATED(IntegerType);
}

IntegerType::~IntegerType()
{
    MESSAGE_CLASS_DESTROYED(IntegerType);
}

void* IntegerType::ReturnNew(void* a1) const
{
    *(int*)a1 = 0;
    return a1;
}

String& IntegerType::PrintFormattedValue(String& outstr, void* val, int precision) const
{
    char _outstr[16] = {};

    if (precision)
    {
        char formatstr[16] = {};

        sprintf(formatstr, "%%%dd", precision >> 16);
        sprintf(_outstr, formatstr, *(int*)val);

        outstr = _outstr;
        return outstr;
    }
    else
    {
        sprintf(_outstr, "%d", *(int*)val);

        outstr = _outstr;
        return outstr;
    }
}

int IntegerType::MakeFromString(const char* const input, char* const outdata) const
{
    return ParseNumberString(input, (int*)outdata);
}

void IntegerType::CallGetterFunction(const Node* callerNode, EntityGetterFunction getterPtr, int a3, int virtualMethodIndex, int a5, uint8_t* const outResult) const
{
    //  Getter ABI taken from the native IntegerType::CallGetterFunction @0x489450:
    //      00489469  LEA ECX,[EDX + EAX*0x1]         ; this = callerNode + a3 (__thiscall)
    //      0048946c  CALL EDI                        ; call the getter
    //      0048946e  MOV ECX,dword ptr [ESP + 0x1c]  ; ECX = outResult
    //      00489472  MOV dword ptr [ECX],EAX         ; store EAX -- int returned BY VALUE
    //  The getter returns an int in EAX, it is not a pointer. This slot is shared by the
    //  integer-family vtables, so correcting it here fixes all of them.
    typedef int32_t (Entity::*IntGetter)(void);
    const IntGetter g = *(const IntGetter*)&getterPtr;

    int32_t result = 0;
    if (a5)
        result = ((Entity*)((const char*)callerNode + a3 + virtualMethodIndex + *(int*)(*(int*)callerNode + virtualMethodIndex) + a5)->*g)();
    else
        result = ((Entity*)((const char*)callerNode + a3)->*g)();

    memcpy(outResult, &result, sizeof(result));
}

void IntegerType::CallSetterFunction(const void* data, Node* callerNode, EntitySetterFunction setterPtr, int a4, int virtualMethodIndex, int a6) const
{
    //  This override was missing, so every integer property write fell through to the empty
    //  base DataType::CallSetterFunction. The native integer-family vtables carry the same
    //  setter slot @0x4894A0 as NumberType; mirror it and pass the value dword by value.
    typedef void (Entity::*IntSetter)(int32_t);
    const IntSetter s = *(const IntSetter*)&setterPtr;

    if (a6)
        (((Entity*)((char*)callerNode + a4 + virtualMethodIndex + *(int*)(*(int*)((char*)callerNode + virtualMethodIndex) + a6)))->*s)(*(const int32_t*)data);
    else
        (((Entity*)((char*)callerNode + a4))->*s)(*(const int32_t*)data);
}

bool IntegerType::NotEqualTo(const void* const arg1, const void* const arg2) const
{
    return *(int*)arg1 != *(int*)arg2;
}

void IntegerType::ParseOperationString(const char* const operation, int* outopid, DataType** outoprestype, char* a4) const
{
    *a4 = 1;

    if (strcmp(operation, "+(integer)") == NULL)
    {
        *outopid = 0;
        *outoprestype = tINTEGER;
    }

    if (strcmp(operation, "-(integer)") == NULL)
    {
        *outopid = 1;
        *outoprestype = tINTEGER;
    }

    if (strcmp(operation, "*(integer)") == NULL)
    {
        *outopid = 2;
        *outoprestype = tINTEGER;
    }

    if (strcmp(operation, "/(integer)") == NULL)
    {
        *outopid = 3;
        *outoprestype = tINTEGER;
    }

    if (strcmp(operation, "%(integer)") == NULL)
    {
        *outopid = 4;
        *outoprestype = tINTEGER;
    }
    if (strcmp(operation, "^(integer)") == NULL)
    {
        *outopid = 5;
        *outoprestype = tINTEGER;
    }

    if (strcmp(operation, "^(number)") == NULL)
    {
        *outopid = 6;
        *outoprestype = tNUMBER;
    }

    if (strcmp(operation, "==(integer)") == NULL)
    {
        *outopid = 7;
        *outoprestype = tTRUTH;
    }

    if (strcmp(operation, "!=(integer)") == NULL)
    {
        *outopid = 8;
        *outoprestype = tTRUTH;
    }

    if (strcmp(operation, ">(integer)") == NULL)
    {
        *outopid = 9;
        *outoprestype = tTRUTH;
    }
    if (strcmp(operation, "<(integer)") == NULL)
    {
        *outopid = 10;
        *outoprestype = tTRUTH;
    }

    if (strcmp(operation, ">=(integer)") == NULL)
    {
        *outopid = 11;
        *outoprestype = tTRUTH;
    }

    if (strcmp(operation, "<=(integer)") == NULL)
    {
        *outopid = 12;
        *outoprestype = tTRUTH;
    }

    if (strcmp(operation, "-") == NULL)
    {
        *outopid = 13;
        *outoprestype = tINTEGER;
    }

    DataType::ParseOperationString(operation, outopid, outoprestype, a4);
}

void IntegerType::PerformOperation(int operationId, void* params) const
{
    switch (operationId)
    {
    case 0:
        *(int*)params = *((int*)params + 1) + *((int*)params + 2);
        break;
    case 1:
        *(int*)params = *((int*)params + 2) - *((int*)params + 1);
        break;
    case 2:
        *(int*)params = *((int*)params + 2) * *((int*)params + 1);
        break;
    case 3:
        *(float*)params = *((float*)params + 2) / *((float*)params + 1);
        break;
    case 4:
        *(int*)params = *((int*)params + 2) % *((int*)params + 1);
        break;
    case 5:
        *(int*)params = (int)pow(*((float*)params + 2), *((float*)params + 1));
        break;
    case 6:
        *(float*)params = (float)pow(*((float*)params + 2), *((float*)params + 1));
        break;
    case 7:
        *(bool*)params = AreEqual((int*)params + 2, (int*)params + 1);
        break;
    case 8:
        *(bool*)params = NotEqualTo((int*)params + 2, (int*)params + 1);
        break;
    case 9:
        *(bool*)params = *((int*)params + 2) > *((int*)params + 1);
        break;
    case 10:
        *(bool*)params = *((int*)params + 2) < *((int*)params + 1);
        break;
    case 11:
        *(bool*)params = *((int*)params + 2) >= *((int*)params + 1);
        break;
    case 12:
        *(bool*)params = *((int*)params + 2) <= *((int*)params + 1);
        break;
    case 13:
        *(int*)params = -*((int*)params + 1);
        break;
    default:
        break;
    }
}

bool IntegerType::IsValidValueForType(const void*) const
{
    return true;
}