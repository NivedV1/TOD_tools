#include "DecalManager.h"
#include "StringType.h"
#include "IntegerType.h"
#include "VertexBuffer.h"
#include "FrameBuffer.h"

#include <algorithm>
#include <cmath>

EntityType* tDecalManager;

//  Both SetDecal entry points feed the decal normal through @46BD70, which builds
//  the shortest-arc quaternion taking +Y onto the direction, and convert it back
//  to a matrix inline. The net result is the plain shortest-arc rotation; a
//  zero-length or exactly opposite direction yields identity, matching the
//  reference's cross-product length test against 1e-6f (@9B7044).
static DirectX::XMMATRIX DecalRotationFromDirection(const float x, const float y, const float z)
{
    using namespace DirectX;

    const XMVECTOR up = XMVectorSet(0.f, 1.f, 0.f, 0.f);
    const XMVECTOR direction = XMVectorSet(x, y, z, 0.f);
    const XMVECTOR axis = XMVector3Cross(up, direction);

    const float axisLength = XMVectorGetX(XMVector3Length(axis));
    if (axisLength <= 1e-6f)
        return XMMatrixIdentity();

    const XMVECTOR normalisedDirection = XMVector3Normalize(direction);
    const float cosine = XMVectorGetX(XMVector3Dot(up, normalisedDirection));
    const float angle = acosf(std::max(-1.f, std::min(1.f, cosine)));

    return XMMatrixRotationAxis(XMVectorScale(axis, 1.f / axisLength), angle);
}

DecalManager* DecalManager::Create(AllocatorIndex)
{
    return new DecalManager;
}

void DecalManager::Register()
{
    tDecalManager = new EntityType("DecalManager");
    tDecalManager->InheritFrom(tNode);
    tDecalManager->SetCreator((CREATOR)Create);

    tDecalManager->RegisterProperty(tSTRING, "texture", (EntityGetterFunction)&GetTexture, (EntitySetterFunction)&SetTexture, "control=resource|type=*.bmp");
    tDecalManager->RegisterProperty(tINTEGER, "BufferSize", (EntityGetterFunction)&GetBufferSize, (EntitySetterFunction)&SetBufferSize, "control=slider|min=1|max=100");
    tDecalManager->RegisterProperty(tINTEGER, "PerFrameFillSize", (EntityGetterFunction)&GetPerFrameFillSize, (EntitySetterFunction)&SetPerFrameFillSize, "control=slider|min=1|max=10");

    tDecalManager->RegisterScript("SetDecal(vector,vector,number)", (EntityFunctionMember)&SetDecal);
    tDecalManager->RegisterScript("SetDecal(vector,vector,number,number,number,number)", (EntityFunctionMember)&SetDecal_A);

    tDecalManager->PropagateProperties();
}

DecalManager::DecalInfo::DecalInfo()
{
    MESSAGE_CLASS_CREATED(DecalManager::DecalInfo);

    m_VertexBuffer = nullptr;
    m_BufferSize = 0;
    m_PerFrameFillSize = 2;
    m_DecalsInThisFrame = 0;
    m_VBFreeSpace = 0;
}

DecalManager::DecalInfo::~DecalInfo()
{
    MESSAGE_CLASS_DESTROYED(DecalManager::DecalInfo);

    delete m_VertexBuffer;
}

void DecalManager::DecalInfo::SubmitFrameBufferData(FrameBuffer* fb)
{
    fb->SubmitEnableMipMappingCommand(false);
    fb->SubmitSetTextureAddressModeCommand(1, 0);

    if (m_VBFreeSpace < m_BufferSize)
    {
        fb->SubmitRenderVertexBufferCommand(m_VertexBuffer, 3 * (m_VBFreeSpace + m_PerFrameFillSize), m_BufferSize - m_VBFreeSpace);
        if (m_VBFreeSpace)
            fb->SubmitRenderVertexBufferCommand(m_VertexBuffer, 0, m_VBFreeSpace);
    }
    else
    {
        fb->SubmitRenderVertexBufferCommand(m_VertexBuffer, 3 * (m_VBFreeSpace - m_BufferSize), m_BufferSize);
    }

    fb->SubmitSetTextureAddressModeCommand(0, 0);
    fb->SubmitEnableMipMappingCommand(true);
    m_DecalsInThisFrame = 0;
}

//  @430760: appends one decal to the ring vertex buffer. The decal is a single
//  triangle in the decal's local XZ plane, transformed by `mat`: its corners are
//  (-3, 0, -1), (1, 0, -1) and (1, 0, 3), with texture coordinates (-1, 0),
//  (1, 0) and (1, 2). Vertices use FVF index 8 (XYZ | DIFFUSE | TEX1, stride 24)
//  and the diffuse colour is white with the opacity in the alpha byte.
//  NOTE: m_VertexBuffer is created by SetupParameters (@430B50), which is not
//  ported yet, so this only fills an already configured buffer.
void DecalManager::DecalInfo::_430760(const DirectX::XMMATRIX& mat, const float& opacity)
{
    using namespace DirectX;

    if (m_DecalsInThisFrame >= m_PerFrameFillSize)
        return;

    struct DecalVertex
    {
        XMFLOAT3        m_Position;
        unsigned int    m_Color;
        XMFLOAT2        m_TexCoord;
    };

    const XMVECTOR corners[3] =
    {
        XMVector4Transform(XMVectorSet(-3.f, 0.f, -1.f, 1.f), mat),
        XMVector4Transform(XMVectorSet( 1.f, 0.f, -1.f, 1.f), mat),
        XMVector4Transform(XMVectorSet( 1.f, 0.f,  3.f, 1.f), mat)
    };
    static const XMFLOAT2 texCoords[3] =
    {
        XMFLOAT2(-1.f, 0.f), XMFLOAT2(1.f, 0.f), XMFLOAT2(1.f, 2.f)
    };

    const unsigned int color = ((unsigned int)(int)(opacity * 255.f) << 24) | 0xffffff;

    DecalVertex vertices[3];
    for (int i = 0; i < 3; ++i)
    {
        XMStoreFloat3(&vertices[i].m_Position, corners[i]);
        vertices[i].m_Color = color;
        vertices[i].m_TexCoord = texCoords[i];
    }

    //  The reference passes a non-null `outdata` so SetData locks with
    //  D3DLOCK_NOOVERWRITE; the Linux SetData ignores it.
    const int baseVertex = m_VertexBuffer->SetData(3, vertices, (void*)1);

    ++m_DecalsInThisFrame;
    m_VBFreeSpace = (baseVertex / 3 + 1) % (m_BufferSize + m_PerFrameFillSize);
}

DecalManager::~DecalManager()
{
    MESSAGE_CLASS_DESTROYED(DecalManager);

    delete m_DecalInfo;
    delete m_FrameBuffer;
}

const char* DecalManager::GetTexture() const
{
    return m_Texture.m_AssetPtr ? m_Texture.m_AssetPtr->GetName() : nullptr;
}

void DecalManager::SetTexture(const char* texturepath)
{
    AssetLoader assload(texturepath);
    m_Texture.m_AssetPtr = (TextureAsset*)assload.m_AssetPtr;

    m_Id._3 = true;
}

const int DecalManager::GetBufferSize() const
{
    return m_BufferSize;
}

void DecalManager::SetBufferSize(const char buffersize)
{
    m_BufferSize = buffersize > 255 ? -1 : buffersize;

    TryInstantiate();
}

const int DecalManager::GetPerFrameFillSize() const
{
    return m_PerFrameFillSize;
}

void DecalManager::SetPerFrameFillSize(const int size)
{
    m_PerFrameFillSize = size > 20 ? 20 : size;

    TryInstantiate();
}

//  @8D3D80: args = position (vector), normal (vector), yaw (number).
void DecalManager::SetDecal(int* args)
{
    const float* const values = (const float*)args;

    DirectX::XMMATRIX transform =
        DirectX::XMMatrixRotationY(values[6]) *
        DecalRotationFromDirection(values[3], values[4], values[5]);
    transform.r[3] = DirectX::XMVectorSet(values[0], values[1], values[2], 1.f);

    m_DecalInfo->_430760(transform, 1.f);
    m_Id._3 |= 1;
}

//  @8D2B30: args = position (vector), normal (vector), yaw, x scale, z scale, opacity.
void DecalManager::SetDecal_A(int* args)
{
    const float* const values = (const float*)args;

    DirectX::XMMATRIX transform =
        DirectX::XMMatrixScaling(values[7], 1.f, values[8]) *
        DirectX::XMMatrixRotationY(values[6]) *
        DecalRotationFromDirection(values[3], values[4], values[5]);
    transform.r[3] = DirectX::XMVectorSet(values[0], values[1], values[2], 1.f);

    m_DecalInfo->_430760(transform, values[9]);
    m_Id._3 |= 1;
}