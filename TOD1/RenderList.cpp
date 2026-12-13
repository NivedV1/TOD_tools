#include "RenderList.h"
#include "GfxInternal.h"

RenderList* g_RenderBuffer = nullptr;
int RenderList::Buffer[RENDERBUFFER_DEFAULT_BUFFER_SIZE];
int RenderList::MeshBuffersDrawn = 0;

void RenderList::SetBufferSize(const unsigned int size)
{
    if (!size)
    {
        //  Allocator-owned buffer (AllocateByType/Realloc above);
        //  matched release, never delete[] (and never the static
        //  Buffer fallback, which the previous unconditional
        //  delete would have freed).
        if (m_ParamsArray && m_ParamsArray != Buffer)
            MemoryManager::ReleaseMemory(m_ParamsArray, false);
        m_ParamsArray = nullptr;

        m_CurrentParamIndex = 0;
        m_MaxParams = 0;

        return;
    }

    if (m_ParamsArray == Buffer || !m_ParamsArray)
        m_ParamsArray = (int*)MemoryManager::AllocateByType(m_AllocatorId, 4 * size);
    else
        m_ParamsArray = (int*)MemoryManager::Realloc(m_ParamsArray, 4 * size, false);

    if (m_ParamsArray)
    {
        m_MaxParams = size;
        if (m_CurrentParamIndex > size)
            m_CurrentParamIndex = size;
    }
    else
    {
        m_MaxParams = RENDERBUFFER_DEFAULT_BUFFER_SIZE;
        m_CurrentParamIndex = 0;
        m_ParamsArray = Buffer;

        g_GfxInternal->SetRenderBufferIsEmpty(false);
    }
}

RenderList::RenderList(const unsigned int maxParams, AllocatorIndex allocatorType)
{
    MESSAGE_CLASS_CREATED(RenderList);

    m_AllocatorId = allocatorType;
    m_MaxParams = maxParams;

    if (maxParams)
    {
        m_ParamsArray = (int*)MemoryManager::AllocatorsList[allocatorType]->Allocate_A(4 * maxParams, NULL, NULL);

        if (!m_ParamsArray)
        {
            m_ParamsArray = Buffer;
            m_MaxParams = RENDERBUFFER_DEFAULT_BUFFER_SIZE;
            g_GfxInternal->SetRenderBufferIsEmpty(true);
            m_CurrentParamIndex = NULL;
            m_PrevParamIndex = NULL;

            return;
        }
    }
    else
        m_ParamsArray = nullptr;

    m_CurrentParamIndex = NULL;
    m_PrevParamIndex = NULL;
}

RenderList::RenderList()
{
    MESSAGE_CLASS_CREATED(RenderList);
}

void RenderList::AdjustBufferSize(const unsigned int size)
{
    unsigned int currentcapacity = (m_MaxParams * 3) >> 1;

    SetBufferSize(currentcapacity <= size ? size : currentcapacity);
}

void RenderList::PushModelMatrix(const DirectX::XMMATRIX& mat)
{
    constexpr size_t matsize = sizeof(mat) / 4;
    if (m_MaxParams < m_CurrentParamIndex + matsize)
        //  Growth must cover the current index plus the item
        //  (every other Push* passes Current+size); passing
        //  matsize alone overflows when CurrentParamIndex > 0
        //  (observed heap-buffer-overflow via Character::Render).
        AdjustBufferSize(m_CurrentParamIndex + matsize);

    for (unsigned int r = 0; r < 4; ++r)
        for (unsigned int c = 0; c < 3; ++c)
            *(float*)&m_ParamsArray[m_CurrentParamIndex++] = XMMatrixComp(mat, r, c);
}

void RenderList::PopMatrix(DirectX::XMMATRIX& mat)
{
    constexpr size_t matargsize = sizeof(mat) / 4;
    m_PrevParamIndex = m_CurrentParamIndex - matargsize;

    //  Scalar 4x3 load (PushModelMatrix layout); the previous
    //  unaligned XMMATRIX& load could fault on odd param offsets.
    {
        DirectX::XMFLOAT4X4 values{};
        for (unsigned int r = 0; r < 4; ++r)
        {
            values.m[r][0] = *(const float*)&m_ParamsArray[m_PrevParamIndex + r * 3 + 0];
            values.m[r][1] = *(const float*)&m_ParamsArray[m_PrevParamIndex + r * 3 + 1];
            values.m[r][2] = *(const float*)&m_ParamsArray[m_PrevParamIndex + r * 3 + 2];
            values.m[r][3] = (r == 3) ? 1.0f : 0.0f;
        }
        mat = DirectX::XMLoadFloat4x4(&values);
    }

    m_PrevParamIndex += matargsize;
    m_CurrentParamIndex -= matargsize;
}

void RenderList::PopVector2i(Vector2<int>& vec)
{
    constexpr size_t vecargsize = sizeof(vec) / 4;
    m_PrevParamIndex = m_CurrentParamIndex - vecargsize;
    vec = *(Vector2<int>*) & m_ParamsArray[m_PrevParamIndex];

    m_PrevParamIndex += vecargsize;
    m_CurrentParamIndex -= vecargsize;
}

void RenderList::PopVector2i(Vector2<unsigned int>& vec)
{
    constexpr size_t vecargsize = sizeof(vec) / 4;
    m_PrevParamIndex = m_CurrentParamIndex - vecargsize;
    vec = *(Vector2<unsigned int>*) & m_ParamsArray[m_PrevParamIndex];

    m_PrevParamIndex += vecargsize;
    m_CurrentParamIndex -= vecargsize;
}

void RenderList::PopVector2f(Vector2f& vec)
{
    vec = *(Vector2f*)&m_ParamsArray[m_PrevParamIndex];
    m_PrevParamIndex += (sizeof(vec) / 4);
}

void RenderList::PopVector3f(Vector3f& vec)
{
    vec = *(Vector3f*)&m_ParamsArray[m_PrevParamIndex];

    m_PrevParamIndex += (sizeof(vec) / 4);
}

void RenderList::PopVector4f(Vector4f& vec)
{
    constexpr size_t vecargsize = sizeof(vec) / 4;
    m_PrevParamIndex = m_CurrentParamIndex - vecargsize;
    vec = *(Vector4f*)&m_ParamsArray[m_PrevParamIndex];

    m_PrevParamIndex += vecargsize;
    m_CurrentParamIndex -= vecargsize;
}

void RenderList::PopFloat(float& f)
{
    m_PrevParamIndex = m_CurrentParamIndex - sizeof(f);
    f = *(float*)&m_ParamsArray[m_PrevParamIndex];

    m_PrevParamIndex += sizeof(f);
    m_CurrentParamIndex -= sizeof(f);
}

void RenderList::PopBool(bool& b)
{
    m_PrevParamIndex = m_CurrentParamIndex - sizeof(b);
    b = *(bool*)&m_ParamsArray[m_PrevParamIndex];

    m_PrevParamIndex += sizeof(b);
    m_CurrentParamIndex -= sizeof(b);
}

void RenderList::PopQuaternion(Orientation& q)
{
    q = *(Orientation*)&m_ParamsArray[m_PrevParamIndex];
    m_PrevParamIndex += sizeof(q) / 4;
}

void RenderList::PopColor(ColorRGB& clr)
{
    clr = *(ColorRGB*)&m_ParamsArray[m_PrevParamIndex];
    m_PrevParamIndex += sizeof(clr) / 4;
}

void RenderList::PushColor(const ColorRGB& clr)
{
    if (m_MaxParams < m_CurrentParamIndex + sizeof(clr))
        AdjustBufferSize(m_CurrentParamIndex + sizeof(clr));

    *(float*)&m_ParamsArray[m_CurrentParamIndex++] = clr.r;
    *(float*)&m_ParamsArray[m_CurrentParamIndex++] = clr.g;
    *(float*)&m_ParamsArray[m_CurrentParamIndex++] = clr.b;
    *(float*)&m_ParamsArray[m_CurrentParamIndex++] = clr.a;
}

void RenderList::PushFloat(const float& f)
{
    if (m_MaxParams < m_CurrentParamIndex + sizeof(f))
        AdjustBufferSize(m_CurrentParamIndex + sizeof(f));

    *(float*)&m_ParamsArray[m_CurrentParamIndex++] = f;
}

void RenderList::PushInt(const int& i)
{
    if (m_MaxParams < m_CurrentParamIndex + sizeof(i))
        AdjustBufferSize(m_CurrentParamIndex + sizeof(i));

    m_ParamsArray[m_CurrentParamIndex++] = i;
}

void RenderList::PushBool(const bool& b)
{
    if (m_MaxParams < m_CurrentParamIndex + sizeof(b))
        AdjustBufferSize(m_CurrentParamIndex + sizeof(b));

    m_ParamsArray[m_CurrentParamIndex++] = b != false;
}

void RenderList::PushVector2i(const Vector2<int>& vec)
{
    constexpr size_t vecargsize = sizeof(vec) / 4;
    if (m_MaxParams < m_CurrentParamIndex + vecargsize)
        AdjustBufferSize(m_CurrentParamIndex + vecargsize);

    m_ParamsArray[m_CurrentParamIndex++] = vec.x;
    m_ParamsArray[m_CurrentParamIndex++] = vec.y;
}

void RenderList::PushVector2i(const ScreenResolution& vec)
{
    constexpr size_t vecargsize = sizeof(vec) / 4;
    if (m_MaxParams < m_CurrentParamIndex + vecargsize)
        AdjustBufferSize(m_CurrentParamIndex + vecargsize);

    *(unsigned int*)&m_ParamsArray[m_CurrentParamIndex++] = vec.x;
    *(unsigned int*)&m_ParamsArray[m_CurrentParamIndex++] = vec.y;
}

void RenderList::PushVector2f(const Vector2f& vec)
{
    constexpr size_t vecargsize = sizeof(vec) / 4;
    if (m_MaxParams < m_CurrentParamIndex + vecargsize)
        AdjustBufferSize(m_CurrentParamIndex + vecargsize);

    *(float*)&m_ParamsArray[m_CurrentParamIndex++] = vec.x;
    *(float*)&m_ParamsArray[m_CurrentParamIndex++] = vec.y;
}

void RenderList::PushMatrix(const DirectX::XMMATRIX& mat, const unsigned int ind)
{
    //  Port-side bounds guard: native writes unchecked; a stale
    //  recorded index (frame buffer reset/reallocated since the
    //  index was taken) must not walk off the params array.
    if (!m_ParamsArray || ind + 12 > m_MaxParams)
        return;

    //  Scalar 4x3 store matching PushModelMatrix's layout. The
    //  previous XMMATRIX& row copies faulted on unaligned param
    //  offsets (SSE aligned stores) and wrote a 3x4 layout the
    //  executor does not read.
    for (unsigned int r = 0; r < 4; ++r)
        for (unsigned int c = 0; c < 3; ++c)
            *(float*)&m_ParamsArray[ind + r * 3 + c] = XMMatrixComp(mat, r, c);
}

void RenderList::CreateRenderBuffer()
{
    g_RenderBuffer = new RenderList(RENDERBUFFER_MAX_PARAMS_SIZE, DEFAULT);
}