#include "IndexBuffer.h"
#include "GfxInternal_Dx9.h"
#include "AssetManager.h"

IndexBuffer::IndexBuffer(const unsigned int totalindicies, const unsigned int primitivetypeindex, const unsigned int a3)
{
    MESSAGE_CLASS_CREATED(IndexBuffer);

    m_BufferPtr = nullptr;
    m_Direct3DIndexBuffer = nullptr;
    m_Flags = a3;
    m_PrimitiveTypeIndex = primitivetypeindex;
    m_PrimitiveType = PrimitiveTypes[primitivetypeindex];
    m_TotalIndicies = totalindicies;
    field_14 &= 0xFFFFFFFE;
    m_LockMode = 0;

    m_BufferPtr = new char[4 * totalindicies];
    CreateDirect3DBuffer();

    IndexBufferMap->insert({ IndexBufferMap->size(), this });
}

IndexBuffer::IndexBuffer(IndexBuffer* rhs, const int a2)
{
    MESSAGE_CLASS_CREATED(IndexBuffer);

    m_BufferPtr = nullptr;
    m_Direct3DIndexBuffer = nullptr;
    m_Flags = (a2 & 4) ? rhs->m_Flags : a2;
    m_PrimitiveTypeIndex = rhs->m_PrimitiveTypeIndex;
    m_PrimitiveType = PrimitiveTypes[rhs->m_PrimitiveTypeIndex];
    m_TotalIndicies = rhs->m_TotalIndicies;
    field_14 ^= (field_14 ^ rhs->field_14) & 1;
    m_LockMode = 0;
    rhs->m_LockMode = 2;

    m_BufferPtr = new char[m_TotalIndicies * 4];
    memcpy(m_BufferPtr, rhs->m_BufferPtr, m_TotalIndicies * 2);

    if (rhs->m_LockMode == 1)
        rhs->FillFromBufferedData();

    CreateDirect3DBuffer();
    FillFromBufferedData();

    IndexBufferMap->insert({ IndexBufferMap->size(), this });
}

IndexBuffer::~IndexBuffer()
{
    MESSAGE_CLASS_DESTROYED(IndexBuffer);

#ifdef PLATFORM_LINUX
    m_Direct3DIndexBuffer = nullptr;
#else
    RELEASE_SAFE(m_Direct3DIndexBuffer);
#endif

    for (auto it = IndexBufferMap->begin(); it != IndexBufferMap->end(); it++)
    {
        if (it->second == this)
        {
            IndexBufferMap->erase(it);
            break;
        }
    }
}

char* IndexBuffer::LockAndGetBufferPtr(const int mode)
{
    m_LockMode = mode;
    return m_BufferPtr;
}

unsigned short* IndexBuffer::GetBufferPtr() const
{
    return (unsigned short*)m_BufferPtr;
}

void IndexBuffer::UnlockBuffer()
{
    if (m_LockMode == 1)
        FillFromBufferedData();

    m_LockMode = NULL;
}

void IndexBuffer::CreateDirect3DBuffer()
{
#ifdef PLATFORM_LINUX
    m_Direct3DIndexBuffer = nullptr;
    return;
#else
    LPDIRECT3DINDEXBUFFER9 ib = nullptr;
    g_GfxInternal_Dx9->m_Direct3DDevice->CreateIndexBuffer(m_TotalIndicies * sizeof(short), (m_Flags & 1) == 0 ? D3DUSAGE_WRITEONLY : D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &ib, NULL);

    RELEASE_SAFE(m_Direct3DIndexBuffer);

    if (ib)
        m_Direct3DIndexBuffer = ib;
    else
        m_Direct3DIndexBuffer = nullptr;
#endif
}

void IndexBuffer::DestroyDirect3DBuffer()
{
#ifdef PLATFORM_LINUX
    m_Direct3DIndexBuffer = nullptr;
#else
    RELEASE_SAFE(m_Direct3DIndexBuffer);
#endif
}

void IndexBuffer::FillFromBufferedData()
{
#ifdef PLATFORM_LINUX
    return;
#else
    void* data = nullptr;
    if (SUCCEEDED(m_Direct3DIndexBuffer->Lock(0, 0, &data, (m_Flags & 1) != 0 ? D3DLOCK_DISCARD : NULL)) && data)
    {
        size_t buflen = 4 * ((m_TotalIndicies * 2) >> 2);
        memcpy(data, m_BufferPtr, buflen);
        memcpy((char*)data + buflen, &m_BufferPtr[buflen], (m_TotalIndicies * 2) & 3);
        m_Direct3DIndexBuffer->Unlock();
    }
#endif
}

//  Rebuilds an IndexBuffer from a compiled asset record (@4609D0).
//
//  The record is described by a CompiledAssetInfo. ParseInfo() resolves it
//  according to its AssetType: inline instance data (ZERO), a copy placed in
//  the data area (ONE), a deferred pointer (TWO), a relative offset (THREE)
//  or an already valid pointer (FOUR).
void IndexBuffer::CreateFromAssetData(void* asset)
{
    CompiledAssetInfo* assetInfoPtr = (CompiledAssetInfo*)asset;

    //  The live instance itself is the source record passed to ParseInfo.
    const uint8_t* assetPtr = (const uint8_t*)this;
    CompiledAssetInfo* parsedBufferPtr = nullptr;
    assetInfoPtr->ParseInfo(&assetPtr, &parsedBufferPtr, sizeof(IndexBuffer), 1, -1);

    //  Device buffer bookkeeping. THREE stores a tagged offset pointer, TWO a
    //  deferred pointer fixed up later, so the device buffer is dropped here.
    if (assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::THREE)
        m_Direct3DIndexBuffer = (IDirect3DIndexBuffer9*)((uintptr_t)m_Direct3DIndexBuffer & ~(uintptr_t)3);

    if (assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::TWO)
    {
#ifdef PLATFORM_LINUX
        m_Direct3DIndexBuffer = nullptr;
#else
        RELEASE_SAFE(m_Direct3DIndexBuffer);
#endif
    }

    assetInfoPtr->AlignDataOrSize(4, 0, -1);

    //  Inline instance data: only account for the 16-bit index data, it
    //  directly follows the instance record in the asset buffer.
    if (assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::ZERO)
    {
        assetInfoPtr->IncreaseSize(m_TotalIndicies * 2, 0, -1);
        return;
    }

    //  The parsed record is an IndexBuffer copy, its index-data pointer is
    //  the fourth dword (offset 0xc), same layout as the live instance.
    IndexBuffer* parsedInstance = (IndexBuffer*)parsedBufferPtr;

    switch (assetInfoPtr->AssetType)
    {
    case CompiledAssetInfo::tAssetType::ONE:
    {
        //  The instance was copied into the data area; append the index data
        //  right after it and point the copy at it.
        char* dataPtr = assetInfoPtr->GetDataPtr(0);
        if (m_BufferPtr)
            memcpy(dataPtr, m_BufferPtr, m_TotalIndicies * 2);

        if (parsedInstance)
            parsedInstance->m_BufferPtr = dataPtr;

        assetInfoPtr->IncreaseBufferPtr(m_TotalIndicies * 2, 0, -1);
        break;
    }
    case CompiledAssetInfo::tAssetType::TWO:
        //  Serialized pointer: remember where it lives, it is fixed up once
        //  the whole asset is loaded.
        assetInfoPtr->RememberBufferPosition((const uint8_t**)&m_BufferPtr, 0);
        break;
    case CompiledAssetInfo::tAssetType::THREE:
        //  Serialized relative offset: turn it into a real pointer. The
        //  original tags the result with the ownership bit (| 2); the port
        //  keeps plain pointers, so the tag is not reproduced.
        if (m_BufferPtr)
            assetInfoPtr->OffsetToPtr((const uint8_t**)&m_BufferPtr, (CompiledAssetInfo::tOffsetType)0);

        if (parsedInstance && parsedInstance != this)
            parsedInstance->m_BufferPtr = m_BufferPtr;
        break;
    default:
        break;
    }

    //  A resolved offset means the buffer is live: build the device buffer
    //  and register it so it can be restored after a device reset.
    if (assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::THREE)
    {
        CreateDirect3DBuffer();
        FillFromBufferedData();
        field_14 |= 1;
        IndexBufferMap->insert({ IndexBufferMap->size(), this });
    }
}

const D3DPRIMITIVETYPE IndexBuffer::PrimitiveTypes[] =
{
 D3DPT_TRIANGLESTRIP,
 D3DPT_TRIANGLELIST,
 D3DPT_TRIANGLEFAN,
 D3DPT_POINTLIST,
 D3DPT_LINELIST,
 D3DPT_LINESTRIP
};

std::map<int, IndexBuffer*>* IndexBuffer::IndexBufferMap;

void IndexBuffer::CreateIndexBufferMap()
{
    IndexBufferMap = new std::map<int, IndexBuffer*>;
}

void IndexBuffer::DestroyIndexBufferMap()
{
    IndexBufferMap->clear();
    delete IndexBufferMap;
}

void IndexBuffer::FillMapFromBuffer()
{
#ifdef PLATFORM_LINUX
    return;
#else
    if (IndexBufferMap->begin() == IndexBufferMap->end())
        return;

    for (auto it = IndexBufferMap->begin(); it != IndexBufferMap->end(); it++)
    {
        it->second->CreateDirect3DBuffer();
        it->second->FillFromBufferedData(); // NOTE: original code has it inlined.
    }
#endif
}