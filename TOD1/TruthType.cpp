#include "TruthType.h"
#include "Node.h"

TruthType::TruthType(ScriptTypeId typeId, const char* const typeName, ScriptTypeSize typeSize) : DataType(typeId, typeName, typeSize)
{
    MESSAGE_CLASS_CREATED(TruthType);
}

TruthType::~TruthType()
{
    MESSAGE_CLASS_DESTROYED(TruthType);
}

void* TruthType::ReturnNew(void* a1) const
{
    *(int*)a1 = 0;
    return a1;
}

String& TruthType::PrintFormattedValue(String& outstr, void* a2, int) const
{
    outstr = *(bool*)a2 ? "true" : "false";
    return outstr;
}

int TruthType::MakeFromString(const char* const input, char* const outdata) const
{
    if (strcmp(input, "true") == NULL)
    {
        // Script truth values occupy a full word; state machines compare the
        // complete value, so parsing must clear any previous upper bytes.
        *(int*)outdata = 1;
        return 4;
    }

    if (strcmp(input, "false") == NULL ||
        strcmp(input, "0") == NULL)
    {
        *(int*)outdata = 0;
        return 5;
    }

    return -1;
}

void TruthType::CallGetterFunction(const Node* callerNode, EntityGetterFunction getterPtr, int a3, int virtualMethodIndex, int a5, uint8_t* const outResult) const
{
    //  Native TruthType::CallGetterFunction @0x8644B0:
    //      008644c9  LEA ECX,[EDX + EAX*0x1]         ; this = callerNode + a3 (__thiscall)
    //      008644cc  CALL EDI                        ; call the getter
    //      008644ce  MOV EDX,dword ptr [ESP + 0x1c]  ; EDX = outResult
    //      008644d2  MOVZX ECX,AL                    ; bool returned BY VALUE in AL
    //      008644d5  MOV dword ptr [EDX],ECX         ; store a FULL DWORD (0 or 1)
    //  The old code dereferenced the return as a bool* and wrote a single byte, which left the
    //  upper three bytes of the out-buffer stale.
    typedef bool (Entity::*TruthGetter)(void);
    const TruthGetter g = *(const TruthGetter*)&getterPtr;

    bool result = false;
    if (a5)
        result = ((Entity*)((const char*)callerNode + a3 + virtualMethodIndex + *(int*)(*(int*)callerNode + virtualMethodIndex) + a5)->*g)();
    else
        result = ((Entity*)((const char*)callerNode + a3)->*g)();

    *(uint32_t*)outResult = result ? 1u : 0u;
}

void TruthType::CallSetterFunction(const void* data, Node* callerNode, EntitySetterFunction setterPtr, int a4, int virtualMethodIndex, int a6) const
{
    //  Native TruthType::CallSetterFunction @0x864500:
    //      00864521  CMP dword ptr [EDX],0x0     ; read the FULL DWORD at data
    //      00864524  SETNZ AL                    ; normalize to 0/1
    //      00864527  PUSH EAX / CALL             ; pass as a dword argument
    typedef void (Entity::*TruthSetter)(bool);
    const TruthSetter s = *(const TruthSetter*)&setterPtr;

    const bool value = (*(const int*)data != 0);
    if (a6)
        (((Entity*)((char*)callerNode + a4 + virtualMethodIndex + *(int*)(*(int*)((char*)callerNode + virtualMethodIndex) + a6)))->*s)(value);
    else
        (((Entity*)((char*)callerNode + a4))->*s)(value);
}

void TruthType::ParseOperationString(const char* const operation, int* outopid, DataType** outoprestype, char* a4) const
{
    *a4 = 1;

    if (strcmp(operation, "==(truth)") == NULL)
    {
        *outopid = 0;
        *outoprestype = tTRUTH;
    }

    if (strcmp(operation, "!=(truth)") == NULL)
    {
        *outopid = 1;
        *outoprestype = tTRUTH;
    }

    if (strcmp(operation, "!") == NULL)
    {
        *outopid = 2;
        *outoprestype = tTRUTH;
    }

    if (strcmp(operation, "||(truth)") == NULL)
    {
        *outopid = 3;
        *outoprestype = tTRUTH;
    }

    if (strcmp(operation, "&&(truth)") == NULL)
    {
        *outopid = 4;
        *outoprestype = tTRUTH;
    }

    DataType::ParseOperationString(operation, outopid, outoprestype, a4);
}

void TruthType::PerformOperation(int operationId, void* params) const
{
    switch (operationId)
    {
    case 0:
        *(bool*)params = AreEqual((bool*)params + 2, (bool*)params + 1);
        break;
    case 1:
        *(bool*)params = NotEqualTo((bool*)params + 2, (bool*)params + 1);
        break;
    case 2:
        *(bool*)params = *((bool*)params + 1) == false;
        break;
    case 3:
        if (*((bool*)params + 2) || *((bool*)params + 1))
            *(bool*)params = true;
        else
            *(bool*)params = false;
        break;
    case 4:
        if (*((bool*)params + 2) && *((bool*)params + 1))
            *(bool*)params = true;
        else
            *(bool*)params = false;
        break;
    default:
        break;
    }
}
