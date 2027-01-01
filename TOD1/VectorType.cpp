#include "VectorType.h"
#include "BuiltinType.h"
#include "NumberType.h"
#include "TruthType.h"
#include "Node.h"

VectorType::VectorType(ScriptTypeId typeId, const char* const typeName, ScriptTypeSize typeSize) : DataType(typeId, typeName, typeSize)
{
    MESSAGE_CLASS_CREATED(VectorType);
}

VectorType::~VectorType()
{
    MESSAGE_CLASS_DESTROYED(VectorType);
}

void* VectorType::ReturnNew(void* a1) const
{
    *(Vector3f*)a1 = *(Vector3f*)&BuiltinType::ZeroVector;

    return a1;
}

String& VectorType::PrintFormattedValue(String& outstr, void* val, int precision) const
{
    char _outstr[32] = {};

    if (precision)
    {
        char formatstr[32] = {};

        sprintf(formatstr, "%%%d.%df %%%d.%df %%%d.%df", precision >> 16, (short)precision, precision >> 16, (short)precision, precision >> 16, (short)precision);
        sprintf(_outstr, formatstr, *(float*)val, *((float*)val + 1), *((float*)val + 2));

        outstr = _outstr;
        return outstr;
    }
    else
    {
        sprintf(_outstr, "%f %f %f", *(float*)val, *((float*)val + 1), *((float*)val + 2));

        outstr = _outstr;
        return outstr;
    }
}

int VectorType::MakeFromString(const char* const input, char* const outdata) const
{
    int digitsread = ParseFloatNumberString(input, (float*)outdata);
    if (digitsread < 0)
        return -1;

    if (!isspace(input[digitsread]))
        return -1;

    while (isspace((unsigned char)input[digitsread]))
        ++digitsread;

    int digitsread_2 = ParseFloatNumberString(&input[digitsread], (float*)outdata + 1);
    if (digitsread_2 < 0)
        return -1;

    if (!isspace(input[digitsread + digitsread_2]))
        return -1;

    while (isspace((unsigned char)input[digitsread + digitsread_2]))
        ++digitsread_2;

    int digitsread_3 = ParseFloatNumberString(&input[digitsread + digitsread_2], (float*)outdata + 2);
    if (digitsread_3 < 0)
        return -1;

    // Only the first two components need a separator. Standalone defaults
    // such as the Common gravity vector end immediately after the third.
    return digitsread + digitsread_2 + digitsread_3;
}

void VectorType::CallGetterFunction(const Node* callerNode, EntityGetterFunction getterPtr, int a3, int virtualMethodIndex, int a5, uint8_t* const outResult) const
{
    //  Native VectorType::CallGetter @0x864850 takes a hidden &scratch argument and returns a
    //  pointer, which is MSVC's by-value struct return convention:
    //      00864882  LEA EDX,[ESP + 0xc]            ; local scratch Vector
    //      00864886  PUSH EDX                       ; getter takes &scratch
    //      00864887  CALL EDI                       ; call it
    //      00864889  MOV EDX,dword ptr [EAX]        ; returns a pointer; read [EAX + 0]
    //      0086488f  MOV dword ptr [ECX],EDX        ; out[0]
    //      00864891  MOV EDX,dword ptr [EAX + 0x4]  ; out[1]
    //      00864897  MOV EAX,dword ptr [EAX + 0x8]  ; out[2]
    //  Exactly three dwords are marshalled; the 4th component is not part of the wire format.
    typedef Vector4f (Entity::*VectorGetter)(void);
    const VectorGetter g = *(const VectorGetter*)&getterPtr;

    Vector4f v;
    if (a5)
        v = ((Entity*)((const char*)callerNode + a3 + virtualMethodIndex + *(int*)(*(int*)callerNode + virtualMethodIndex) + a5)->*g)();
    else
        v = ((Entity*)((const char*)callerNode + a3)->*g)();

    memcpy(outResult, &v, sizeof(float) * 3);
}

void VectorType::CallSetterFunction(const void* data, Node* callerNode, EntitySetterFunction setterPtr, int a4, int virtualMethodIndex, int a6) const
{
    //  Native VectorType::CallSetter @0x8648B0 copies exactly three floats from data, zeroes the
    //  fourth lane, and passes the address of that local to the setter:
    //      008648b4  MOVSS XMM0,[EDX] / [EDX+4] / [EDX+8]   ; three floats
    //      008648e8  XORPS XMM0 / MOVSS [ESP+0x20]          ; 4th component = 0.0
    //      008648f7  LEA EDX,[ESP+0x14] / PUSH EDX          ; setter takes the address
    typedef void (Entity::*VectorSetter)(const Vector4f&);
    const VectorSetter s = *(const VectorSetter*)&setterPtr;

    Vector4f v;
    v.x = ((const float*)data)[0];
    v.y = ((const float*)data)[1];
    v.z = ((const float*)data)[2];
    v.a = 0.f;

    if (a6)
        (((Entity*)((char*)callerNode + a4 + virtualMethodIndex + *(int*)(*(int*)((char*)callerNode + virtualMethodIndex) + a6)))->*s)(v);
    else
        (((Entity*)((char*)callerNode + a4))->*s)(v);
}

bool VectorType::NotEqualTo(const void* const arg1, const void* const arg2) const
{
    return (*(float*)arg1 != *(float*)arg2) ||
        (*((float*)arg1 + 1) != *((float*)arg2 + 1)) ||
        (*((float*)arg1 + 2) != *((float*)arg2 + 2));
}

void VectorType::ParseOperationString(const char* const operation, int* outopid, DataType** outoprestype, char* a4) const
{
    *a4 = 0;

    if (strcmp(operation, "+(vector)") == NULL)
    {
        *outopid = 0;
        *outoprestype = tVECTOR;
    }

    if (strcmp(operation, "-(vector)") == NULL)
    {
        *outopid = 1;
        *outoprestype = tVECTOR;
    }

    if (strcmp(operation, "*(vector)") == NULL)
    {
        *outopid = 2;
        *outoprestype = tNUMBER;
    }

    if (strcmp(operation, "*(number)") == NULL)
    {
        *outopid = 3;
        *outoprestype = tVECTOR;
    }

    if (strcmp(operation, "/(number)") == NULL)
    {
        *outopid = 4;
        *outoprestype = tVECTOR;
    }

    if (strcmp(operation, "^(vector)") == NULL)
    {
        *outopid = 5;
        *outoprestype = tVECTOR;
    }

    if (strcmp(operation, "==(vector)") == NULL)
    {
        *outopid = 6;
        *outoprestype = tTRUTH;
    }

    if (strcmp(operation, "!=(vector)") == NULL)
    {
        *outopid = 7;
        *outoprestype = tTRUTH;
    }

    if (strcmp(operation, "-") == NULL)
    {
        *outopid = 12;
        *outoprestype = tVECTOR;
    }

    if (strcmp(operation, "length") == NULL)
    {
        *outopid = 13;
        *outoprestype = tNUMBER;
    }

    if (strcmp(operation, "sqrlength") == NULL)
    {
        *outopid = 14;
        *outoprestype = tNUMBER;
    }

    if (strcmp(operation, "getnormalized") == NULL)
    {
        *outopid = 15;
        *outoprestype = tVECTOR;
    }

    if (strcmp(operation, "x") == NULL)
    {
        *outopid = 16;
        *outoprestype = tNUMBER;
    }

    if (strcmp(operation, "x(number)") == NULL)
    {
        *outopid = 17;
        *outoprestype = tVECTOR;
    }

    if (strcmp(operation, "y") == NULL)
    {
        *outopid = 18;
        *outoprestype = tNUMBER;
    }

    if (strcmp(operation, "y(number)") == NULL)
    {
        *outopid = 19;
        *outoprestype = tVECTOR;
    }

    if (strcmp(operation, "z") == NULL)
    {
        *outopid = 20;
        *outoprestype = tNUMBER;
    }

    if (strcmp(operation, "z(number)") == NULL)
    {
        *outopid = 21;
        *outoprestype = tVECTOR;
    }

    DataType::ParseOperationString(operation, outopid, outoprestype, a4);
}

void VectorType::PerformOperation(int operationId, void* params) const
{
    switch (operationId)
    {
    case 0:
    {
        float* firstvec = &((float*)params)[tVECTOR->Size];
        float* secondvec = &((float*)params)[tVECTOR->Size + tVECTOR->Size];

        *(float*)params = *firstvec + *secondvec;
        *((float*)params + 1) = firstvec[1] + secondvec[1];
        *((float*)params + 2) = firstvec[2] + secondvec[2];
    }
    break;
    case 1:
    {
        float* firstvec = &((float*)params)[tVECTOR->Size];
        float* secondvec = &((float*)params)[tVECTOR->Size + tVECTOR->Size];

        *(float*)params = *secondvec - *firstvec;
        *((float*)params + 1) = secondvec[1] - firstvec[1];
        *((float*)params + 2) = secondvec[2] - firstvec[2];
    }
    break;
    case 2:
    {
        float* firstvec = &((float*)params)[tNUMBER->Size];
        float* secondvec = &((float*)params)[tNUMBER->Size + tVECTOR->Size];

        *(float*)params = (*firstvec * *secondvec) + (firstvec[2] * secondvec[2]) + (firstvec[1] * secondvec[1]);
    }
    break;
    case 3:
    {
        float* secondvec = &((float*)params)[tVECTOR->Size + tNUMBER->Size];
        float mult = ((float*)params)[tVECTOR->Size];

        *(float*)params = *secondvec * mult;
        *((float*)params + 1) = secondvec[1] * mult;
        *((float*)params + 2) = secondvec[2] * mult;
    }
    break;
    case 4:
    {
        float* secondvec = &((float*)params)[tVECTOR->Size + tNUMBER->Size];
        float delim = 1.f / *((float*)params + tVECTOR->Size);

        *(float*)params = delim * *secondvec;
        *((float*)params + 1) = delim * secondvec[1];
        *((float*)params + 2) = delim * secondvec[2];
    }
    break;
    case 5:
    {
        float* secondvec = &((float*)params)[tVECTOR->Size];
        float* thirdvec = &((float*)params)[tVECTOR->Size * 2];

        *(float*)params = (secondvec[2] * thirdvec[1]) - (thirdvec[2] * secondvec[1]);
        *((float*)params + 1) = (thirdvec[2] * *secondvec) - (secondvec[2] * *thirdvec);
        *((float*)params + 2) = (secondvec[1] * *thirdvec) - (thirdvec[1] * *secondvec);
    }
    break;
    case 6:
        *(bool*)params = AreEqual((float*)params + 4, (float*)params + 1);
        break;
    case 7:
        *(bool*)params = NotEqualTo((float*)params + 4, (float*)params + 1);
        break;
    case 12:
    {
        float* secondvec = &((float*)params)[tVECTOR->Size];

        *(float*)params = 0.f - *secondvec;
        *((float*)params + 1) = 0.f - secondvec[1];
        *((float*)params + 2) = 0.f - secondvec[2];
    }
    break;
    case 13:
    {
        float* secondvec = &((float*)params)[tNUMBER->Size];
        *(float*)params = sqrtf(*secondvec * *secondvec + secondvec[2] * secondvec[2] + secondvec[1] * secondvec[1]);
    }
    break;
    case 14:
    {
        float* secondvec = &((float*)params)[tNUMBER->Size];
        *(float*)params = ((*secondvec * *secondvec) + (secondvec[2] * secondvec[2])) + (secondvec[1] * secondvec[1]);
    }
    break;
    case 15:
    {
        float* secondvec = &((float*)params)[tVECTOR->Size];

        if (((*secondvec * *secondvec) + (secondvec[1] * secondvec[1])) + (secondvec[2] * secondvec[2]) == 0.f)
        {
            *(float*)params = *secondvec;
            *((float*)params + 1) = secondvec[1];
            *((float*)params + 2) = secondvec[2];
        }
        else
        {
            float inv = 1.f / sqrtf(((*secondvec * *secondvec) + (secondvec[1] * secondvec[1])) + (secondvec[2] * secondvec[2]));
            *(float*)params = *secondvec / inv;
            *((float*)params + 1) = secondvec[1] / inv;
            *((float*)params + 2) = secondvec[2] / inv;
        }
    }
    break;
    case 16:
        *(float*)params = ((float*)params)[tNUMBER->Size];
        break;
    case 17:
    {
        float* secondvec = &((float*)params)[tVECTOR->Size + tNUMBER->Size];
        *secondvec = ((float*)params)[tVECTOR->Size];

        *(float*)params = *secondvec;
        *((float*)params + 1) = secondvec[1];
        *((float*)params + 2) = secondvec[2];
    }
    break;
    case 18:
        *(float*)params = ((float*)params)[tNUMBER->Size + 1];
        break;
    case 19:
    {
        float* secondvec = &((float*)params)[tVECTOR->Size + tNUMBER->Size];
        secondvec[1] = ((float*)params)[tVECTOR->Size];

        *(float*)params = *secondvec;
        *((float*)params + 1) = secondvec[1];
        *((float*)params + 2) = secondvec[2];
    }
    break;
    case 20:
        *(float*)params = ((float*)params)[tNUMBER->Size + 2];
        break;
    case 21:
    {
        float* secondvec = &((float*)params)[tVECTOR->Size + tNUMBER->Size];
        secondvec[2] = ((float*)params)[tVECTOR->Size];

        *(float*)params = *secondvec;
        *((float*)params + 1) = secondvec[1];
        *((float*)params + 2) = secondvec[2];
    }
    break;
    default:
        break;
    }
}

bool VectorType::IsValidValueForType(const void* a1) const
{
    return (!std::isnan(*(float*)a1)) &&
        (!std::isnan(*((float*)a1 + 1))) &&
        (!std::isnan(*((float*)a1 + 2)));
}