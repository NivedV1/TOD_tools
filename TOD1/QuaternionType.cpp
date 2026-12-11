#include "QuaternionType.h"
#include "BuiltinType.h"
#include "TruthType.h"
#include "VectorType.h"
#include "NumberType.h"
#include "Node.h"
#include <directxmath/include/DirectXMath.h>

QuaternionType::QuaternionType(ScriptTypeId typeId, const char* const typeName, ScriptTypeSize typeSize) : DataType(typeId, typeName, typeSize)
{
    MESSAGE_CLASS_CREATED(QuaternionType);
}

QuaternionType::~QuaternionType()
{
    MESSAGE_CLASS_DESTROYED(QuaternionType);
}

void* QuaternionType::ReturnNew(void* a1) const
{
    *(Orientation*)a1 = BuiltinType::Orient;
    return a1;
}

String& QuaternionType::PrintFormattedValue(String& outstr, void* val, int precision) const
{
    char _outstr[16] = {};

    if (precision)
    {
        char formatstr[16] = {};

        sprintf(formatstr, "%%%d.%df %%%d.%df %%%d.%df %%%d.%df", precision >> 16, (short)precision, precision >> 16, (short)precision, precision >> 16, (short)precision, precision >> 16, (short)precision);
        sprintf(_outstr, formatstr, *((float*)val + 3), *(float*)val, *((float*)val + 1), *((float*)val + 2));

        outstr = _outstr;
        return outstr;
    }
    else
    {
        sprintf(_outstr, "%f %f %f %f", *((float*)val + 3), *(float*)val, *((float*)val + 1), *((float*)val + 2));

        outstr = _outstr;
        return outstr;
    }
}

int QuaternionType::MakeFromString(const char* const input, char* const outdata) const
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

    if (!isspace(input[digitsread + digitsread_2 + digitsread_3]))
        return -1;

    while (isspace((unsigned char)input[digitsread + digitsread_2 + digitsread_3]))
        ++digitsread_3;

    int digitsread_4 = ParseFloatNumberString(&input[digitsread + digitsread_2 + digitsread_3], (float*)outdata + 3);
    if (digitsread_4 < 0)
        return -1;

    while (isspace((unsigned char)input[digitsread + digitsread_2 + digitsread_3 + digitsread_4]))
        ++digitsread_4;

    return digitsread + digitsread_2 + digitsread_3 + digitsread_4;
}

//  Purpose: marshals an Orientation-returning property getter into the
//  script result buffer (native @8659E0). Like VectorType::CallGetter
//  (@864850), the getter returns by value through a hidden scratch
//  (lea edx,[esp+0xc]; push edx; call edi @865A12) and exactly four
//  dwords are copied out (@865A19-865A30). The receiver arithmetic is
//  byte-wise on (const char*callerNode) — the previous port scaled it
//  by sizeof(Node) and copied sizeof(result)*Size bytes through a
//  pointer-typed local.
void QuaternionType::CallGetterFunction(const Node* callerNode, EntityGetterFunction getterPtr, int a3, int virtualMethodIndex, int a5, uint8_t* const outResult) const
{
    typedef Orientation (Entity::*QuaternionGetter)(void);
    const QuaternionGetter g = *(const QuaternionGetter*)&getterPtr;

    Orientation result;
    if (a5)
        result = ((Entity*)((const char*)callerNode + a3 + virtualMethodIndex + *(int*)(*(int*)callerNode + virtualMethodIndex) + a5)->*g)();
    else
        result = ((Entity*)((const char*)callerNode + a3)->*g)();

    memcpy(outResult, &result, sizeof(Orientation));
}

void QuaternionType::CallSetterFunction(const void* data, Node* callerNode, EntitySetterFunction setterPtr, int a4, int virtualMethodIndex, int a6) const
{
    typedef void (Entity::*QuaternionSetter)(const Orientation&);
    const QuaternionSetter s = *(const QuaternionSetter*)&setterPtr;

    Orientation value;
    memcpy(&value, data, sizeof(value));

    if (a6)
        (((Entity*)((char*)callerNode + a4 + virtualMethodIndex + *(int*)(*(int*)((char*)callerNode + virtualMethodIndex) + a6)))->*s)(value);
    else
        (((Entity*)((char*)callerNode + a4))->*s)(value);
}

bool QuaternionType::NotEqualTo(const void* const arg1, const void* const arg2) const
{
    float a = 0.f;
    float b = 0.f;

    float ab_w = fabsf(*(float*)arg1 - *(float*)arg2);
    float ab_x = fabsf(*((float*)arg1 + 1) - *((float*)arg2 + 1));
    float ab_y = fabsf(*((float*)arg1 + 2) - *((float*)arg2 + 2));
    float ab_z = fabsf(*((float*)arg1 + 3) - *((float*)arg2 + 3));

    if (ab_w >= 0.f)
    {
        a = ab_w;
        b = ab_w;
    }

    if (b <= ab_x)
    {
        a = ab_x;
        b = ab_x;
    }

    if (b <= ab_y)
    {
        a = ab_y;
        b = ab_y;
    }

    if (b <= ab_z)
        a = ab_z;

    // FIXME: value @A3A064 is never initialized!
    return _A3A064 < a;
}

void QuaternionType::ParseOperationString(const char* const operation, int* outopid, DataType** outoprestype, char* a4) const
{
    *a4 = 0;

    if (strcmp(operation, "*(quaternion)") == NULL)
    {
        *outopid = 0;
        *outoprestype = tQUATERNION;
    }

    if (strcmp(operation, "==(quaternion)") == NULL)
    {
        *outopid = 1;
        *outoprestype = tTRUTH;
    }

    if (strcmp(operation, "!=(quaternion)") == NULL)
    {
        *outopid = 2;
        *outoprestype = tTRUTH;
    }

    if (strcmp(operation, "!") == NULL)
    {
        *outopid = 3;
        *outoprestype = tQUATERNION;
    }

    if (strcmp(operation, "applytopoint(vector)") == NULL)
    {
        *outopid = 4;
        *outoprestype = tVECTOR;
    }

    if (strcmp(operation, "getangle") == NULL)
    {
        *outopid = 5;
        *outoprestype = tNUMBER;
    }

    if (strcmp(operation, "getaxis") == NULL)
    {
        *outopid = 6;
        *outoprestype = tVECTOR;
    }

    if (strcmp(operation, "length") == NULL)
    {
        *outopid = 7;
        *outoprestype = tNUMBER;
    }

    if (strcmp(operation, "interpolate(quaternion,number)") == NULL)
    {
        *outopid = 8;
        *outoprestype = tQUATERNION;
    }

    if (strcmp(operation, "getnormalized") == NULL)
    {
        *outopid = 9;
        *outoprestype = tQUATERNION;
    }

    if (strcmp(operation, "createangleaxis(number,vector)") == NULL)
    {
        *outopid = 10;
        *outoprestype = tQUATERNION;
    }

    if (strcmp(operation, "createbaseaxis(vector,vector,vector)") == NULL)
    {
        *outopid = 11;
        *outoprestype = tQUATERNION;
    }

    if (strcmp(operation, "rotatex(number)") == NULL)
    {
        *outopid = 12;
        *outoprestype = tQUATERNION;
    }

    if (strcmp(operation, "rotatey(number)") == NULL)
    {
        *outopid = 13;
        *outoprestype = tQUATERNION;
    }

    if (strcmp(operation, "rotatez(number)") == NULL)
    {
        *outopid = 14;
        *outoprestype = tQUATERNION;
    }

    if (strcmp(operation, "rotateyintovector(vector)") == NULL)
    {
        *outopid = 15;
        *outoprestype = tQUATERNION;
    }

    if (strcmp(operation, "rotatezintovector(vector)") == NULL)
    {
        *outopid = 16;
        *outoprestype = tQUATERNION;
    }

    if (strcmp(operation, "w") == NULL)
    {
        *outopid = 17;
        *outoprestype = tNUMBER;
    }

    if (strcmp(operation, "w(number)") == NULL)
    {
        *outopid = 18;
        *outoprestype = tQUATERNION;
    }

    if (strcmp(operation, "x") == NULL)
    {
        *outopid = 19;
        *outoprestype = tNUMBER;
    }

    if (strcmp(operation, "x(number)") == NULL)
    {
        *outopid = 20;
        *outoprestype = tQUATERNION;
    }

    if (strcmp(operation, "y") == NULL)
    {
        *outopid = 21;
        *outoprestype = tNUMBER;
    }

    if (strcmp(operation, "y(number)") == NULL)
    {
        *outopid = 22;
        *outoprestype = tQUATERNION;
    }

    if (strcmp(operation, "z") == NULL)
    {
        *outopid = 23;
        *outoprestype = tNUMBER;
    }

    if (strcmp(operation, "z(number)") == NULL)
    {
        *outopid = 24;
        *outoprestype = tQUATERNION;
    }
}

void QuaternionType::PerformOperation(int operationId, void* params) const
{
    switch (operationId)
    {
    case 0:
    {
        Orientation* firstvec = (Orientation*)((float*)params + tQUATERNION->Size);
        Orientation* secondvec = (Orientation*)((float*)params + (tQUATERNION->Size * 2));

        *((Orientation*)params) =
        {
         (secondvec->z * firstvec->x) + ((firstvec->y * secondvec->x) - (secondvec->y * firstvec->x)),
         (firstvec->x * secondvec->z) + ((secondvec->x * firstvec->z) + ((secondvec->y * firstvec->w) - (firstvec->y * secondvec->w))),
         ((firstvec->y * secondvec->z) + ((secondvec->y * firstvec->z) + ((firstvec->x * secondvec->w) - (secondvec->x * firstvec->w)))),
         ((firstvec->z * secondvec->z) - (((firstvec->y * secondvec->y) + (firstvec->x * secondvec->x)) + (firstvec->w * secondvec->w)))
        };
    }
    break;
    case 1:
        *(bool*)params = AreEqual((int*)params + 5, (int*)params + 1);
        break;
    case 2:
        *(bool*)params = NotEqualTo((int*)params + 5, (int*)params + 1);
        break;
    case 3:
    {
        Orientation* secondvec = (Orientation*)((float*)params + tQUATERNION->Size);
        *((Orientation*)params) = { 0.f - secondvec->w, 0.f - secondvec->x, 0.f - secondvec->y, 0.f - secondvec->z };
    }
    break;
    case 4:
    {
        // NOTE: this was painful :( .
        Orientation* firstvec = (Orientation*)((float*)params + tVECTOR->Size);
        Orientation* secondvec = (Orientation*)((float*)params + tVECTOR->Size);
        float delim = 1.f / sqrtf((secondvec->w * secondvec->w + secondvec->z * secondvec->z) + (secondvec->y * secondvec->y + secondvec->x * secondvec->x));
        Orientation thirdvec =
        {
         ((secondvec->z * delim) * firstvec->w) + ((firstvec->y * (0.f - (secondvec->x * delim))) - ((0.f - (secondvec->y * delim)) * firstvec->x)),
         (firstvec->x * (secondvec->z * delim)) + ((0.f - (secondvec->y * delim) - (firstvec->y * (0.f - (secondvec->w * delim))))),
         (firstvec->y * (secondvec->z * delim)) + ((firstvec->x * (0.f - (secondvec->w * delim))) - (0.f - (secondvec->x * delim) * firstvec->w)),
         (0.f - ((firstvec->y * (0.f - (secondvec->y * delim)) + (firstvec->x * (0.f - (secondvec->x * delim)))) + (firstvec->w * (0.f - (secondvec->w * delim)))))
        };

        *(Vector3f*)params =
        {
         (thirdvec.z * secondvec->w) + ((secondvec->z * thirdvec.w) + ((thirdvec.x * secondvec->y) - (thirdvec.y * secondvec->x))),
         (thirdvec.z * secondvec->x) + ((thirdvec.x * secondvec->z) + ((thirdvec.y * secondvec->w) - (secondvec->y * thirdvec.w))),
         (thirdvec.z * secondvec->y) + ((thirdvec.y * secondvec->z) + ((secondvec->x * thirdvec.w) - (thirdvec.x * secondvec->w)))
        };
    }
    break;
    case 5:
    {
        Orientation* firstvec = (Orientation*)((float*)params + tNUMBER->Size);

        if (firstvec->z >= 1.f || firstvec->z <= -1.f)
            *(float*)params = 0.f;
        else
            *(float*)params = acosf(firstvec->z) * 2;
    }
    break;
    case 6:
    {
        Orientation* firstvec = (Orientation*)((float*)params + tVECTOR->Size);
        float inv = 1.f / sqrtf(1.f - firstvec->z * firstvec->z);

        if (firstvec->z >= 1.f || firstvec->z <= -1.f)
            *(Vector3f*)params = { 1.f, 0.f, 0.f };
        else
            *(Vector3f*)params = { firstvec->w * inv, firstvec->x * inv, firstvec->y * inv };
    }
    break;
    case 7:
    {
        Orientation* firstvec = (Orientation*)((float*)params + tNUMBER->Size);

        *(float*)params = sqrtf(firstvec->w * firstvec->w + firstvec->z * firstvec->z + firstvec->y * firstvec->y + firstvec->x * firstvec->x);
    }
    break;
    case 8:
    {
        DirectX::FXMVECTOR* firstvec = (DirectX::FXMVECTOR*)((float*)params + tNUMBER->Size + 2 * tQUATERNION->Size);
        DirectX::FXMVECTOR* secondvec = (DirectX::FXMVECTOR*)((float*)params + tQUATERNION->Size);
        float t = *((float*)params + tQUATERNION->Size * 2);
        DirectX::XMVECTOR outquat = DirectX::XMQuaternionSlerp(*firstvec, *secondvec, t);

        *(Orientation*)params = outquat;
    }
    break;
    case 9:
    {
        Orientation* secondvec = (Orientation*)((float*)params + tQUATERNION->Size);
        float delim = 1.f / sqrtf(secondvec->w * secondvec->w + secondvec->z * secondvec->z + secondvec->y * secondvec->y + secondvec->x * secondvec->x);

        *(Orientation*)params = { secondvec->w * delim, secondvec->x * delim, secondvec->y * delim, secondvec->z * delim };
    }
    break;
    case 10:
    {
        Orientation* firstvec = (Orientation*)((float*)params + tQUATERNION->Size + tNUMBER->Size);
        float t = *((float*)params + tQUATERNION->Size) * -0.5f;
        float tcosf = cosf(t);
        float tsinf = sinf(t);
        float mul = fabsf(tsinf) >= std::numeric_limits<float>::epsilon() ? tsinf : 0.f;

        *(Orientation*)params =
        {
         mul * firstvec->w,
         mul * firstvec->x,
         mul * firstvec->y,
         fabsf(tcosf) >= std::numeric_limits<float>::epsilon() ? tcosf : 0.f
        };
    }
    break;
    case 11:
    {
        Orientation* firstvec = (Orientation*)((float*)params + tQUATERNION->Size);
        Orientation* secondvec = (Orientation*)((float*)params + tQUATERNION->Size + tVECTOR->Size);
        Orientation* thirdvec = (Orientation*)((float*)params + (tVECTOR->Size * 2) + tQUATERNION->Size);
        DirectX::XMMATRIX mat;
        mat.r[0] = DirectX::XMVectorSet(firstvec->w, firstvec->x, firstvec->y, 0.0f);
        mat.r[1] = DirectX::XMVectorSet(secondvec->w, secondvec->x, secondvec->y, 0.0f);
        mat.r[2] = DirectX::XMVectorSet(thirdvec->w, thirdvec->x, thirdvec->y, 0.0f);
        mat.r[3] = DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 1.0f);

        *(DirectX::XMVECTOR*)params = DirectX::XMQuaternionRotationMatrix(mat);
    }
    break;
    case 12:
        *(Orientation*)params = { sinf(*((float*)params + tQUATERNION->Size) * -0.5f), 0.f, 0.f, cosf(*((float*)params + tQUATERNION->Size) * -0.5f) };
        break;
    case 13:
        *(Orientation*)params = { 0.f, sinf(*((float*)params + tQUATERNION->Size) * -0.5f), 0.f, cosf(*((float*)params + tQUATERNION->Size) * -0.5f) };
        break;
    case 14:
        *(Orientation*)params = { 0.f, 0.f, sinf(*((float*)params + tQUATERNION->Size) * -0.5f), cosf(*((float*)params + tQUATERNION->Size) * -0.5f) };
        break;
    case 15:
    {
        Orientation* firstvec = (Orientation*)((float*)params + tQUATERNION->Size);
        float delim = 1.f / sqrtf(firstvec->w * firstvec->w + firstvec->y * firstvec->y + firstvec->x * firstvec->x);

        if (delim * firstvec->x >= 0.99999899f || delim * firstvec->x <= -0.99999899f)
            *(Orientation*)params = BuiltinType::Orient;
        else
        {
            const float a = firstvec->w * delim;
            const float b = firstvec->x * delim;
            const float c = firstvec->y * delim;
            const float inv = 1.f / sqrtf(a * a + c * c);
            const float angle = acosf(b) * -0.5f;
            const float sinAngle = sinf(angle);
            const float cosAngle = cosf(angle);
            const float sinHalf = fabsf(sinAngle) >= std::numeric_limits<float>::epsilon() ? sinAngle : 0.f;
            const float cosHalf = fabsf(cosAngle) >= std::numeric_limits<float>::epsilon() ? cosAngle : 0.f;

            *(Orientation*)params = { c * inv * sinHalf, 0.f, -(a * inv) * sinHalf, cosHalf };
        }
    }
    break;
    case 16:
    {
        Orientation* firstvec = (Orientation*)((float*)params + tQUATERNION->Size);
        float delim = 1.f / sqrtf(firstvec->w * firstvec->w + firstvec->y * firstvec->y + firstvec->x * firstvec->x);

        if (delim * firstvec->y >= 0.99999899f)
            *(Orientation*)params = BuiltinType::Orient;
        else if (delim * firstvec->y <= -0.99999899f)
            *(Orientation*)params = { 0.f, -1.f, 0.f, 0.f }; //  NOTE: reference computes sin/cos of -PI/2 here; only the sine reaches the result.
        else
        {
            const float a = firstvec->w * delim;
            const float b = firstvec->x * delim;
            const float c = firstvec->y * delim;
            const float inv = 1.f / sqrtf(a * a + b * b);
            const float angle = acosf(c) * -0.5f;
            const float sinAngle = sinf(angle);
            const float cosAngle = cosf(angle);
            const float sinHalf = fabsf(sinAngle) >= std::numeric_limits<float>::epsilon() ? sinAngle : 0.f;
            const float cosHalf = fabsf(cosAngle) >= std::numeric_limits<float>::epsilon() ? cosAngle : 0.f;

            *(Orientation*)params = { -(b * inv) * sinHalf, a * inv * sinHalf, 0.f, cosHalf };
        }
    }
    break;
    case 17:
        *(float*)params = *((float*)params + tNUMBER->Size + 3);
        break;
    case 18:
        *(Orientation*)params =
        {
         *((float*)params + tQUATERNION->Size + tNUMBER->Size),
         *((float*)params + tQUATERNION->Size + tNUMBER->Size + 1),
         *((float*)params + tQUATERNION->Size + tNUMBER->Size + 2),
         *((float*)params + tQUATERNION->Size)
        };
        break;
    case 19:
        *(float*)params = *((float*)params + tNUMBER->Size);
        break;
    case 20:
        *(Orientation*)params =
        {
         *((float*)params + tQUATERNION->Size),
         *((float*)params + tQUATERNION->Size + tNUMBER->Size + 1),
         *((float*)params + tQUATERNION->Size + tNUMBER->Size + 2),
         *((float*)params + tQUATERNION->Size + tNUMBER->Size + 3)
        };
        break;
    case 21:
        *(float*)params = *((float*)params + tNUMBER->Size + 1);
        break;
    case 22:
        *(Orientation*)params =
        {
         *((float*)params + tQUATERNION->Size + tNUMBER->Size),
         *((float*)params + tQUATERNION->Size),
         *((float*)params + tQUATERNION->Size + tNUMBER->Size + 2),
         *((float*)params + tQUATERNION->Size + tNUMBER->Size + 3)
        };
        break;
    case 23:
        *(float*)params = *((float*)params + tNUMBER->Size + 2);
        break;
    case 24:
        *(Orientation*)params =
        {
         *((float*)params + tQUATERNION->Size + tNUMBER->Size),
         *((float*)params + tQUATERNION->Size + tNUMBER->Size + 1),
         *((float*)params + tQUATERNION->Size),
         *((float*)params + tQUATERNION->Size + tNUMBER->Size + 3),
        };
        break;
    }
}

bool QuaternionType::IsValidValueForType(const void* a1) const
{
    return (!std::isnan(*(float*)a1)) &&
        (!std::isnan(*((float*)a1 + 1))) &&
        (!std::isnan(*((float*)a1 + 2))) &&
        (!std::isnan(*((float*)a1 + 3)));
}