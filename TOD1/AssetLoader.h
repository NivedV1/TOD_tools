#pragma once
#include "StringsPool.h"
#include "Types.h"

class Asset;

//  Type-erased asset handle stored by value in asset-holder nodes
//  (AssetLoader m_Model[4], m_TextureAsset, ...). Intentionally not a
//  class template: the native handle is a plain {Asset* + sentinel}
//  pair (@89F190 assignment), and typed access is already provided by
//  the templated GetAsset<C>() accessor below. Moved out of
//  BaseAsset.h into its own header (BaseAsset.h includes this file).
class AssetLoader
{
public:
    Asset              *m_AssetPtr = nullptr;
    int                *m_Empty;

    inline AssetLoader(const char* const name)  //  NOTE: constructor inlined.
    {
        MESSAGE_CLASS_CREATED(AssetLoader);

        m_Empty = (int*)1;
        LoadAssetByName(name);
    };

    inline AssetLoader()
    {
        MESSAGE_CLASS_CREATED(AssetLoader);

        m_Empty = (int*)1;
    }

    explicit operator bool() const
    {
        return m_AssetPtr != nullptr;
    }

    template <class C>
    inline C*  GetAsset() const
    {
        return (C*)m_AssetPtr;
    }

    AssetLoader& operator=(const AssetLoader& rhs); //  @89F190

    ~AssetLoader();

    void* operator new(size_t size)
    {
        return MemoryManager::AllocatorsList[DEFAULT]->Allocate(size, __FILE__, __LINE__);
    }
    void operator delete(void* ptr)
    {
        if (ptr)
            MemoryManager::ReleaseMemory(ptr, false);
        ptr = nullptr;
    }

private:
    void                LoadAssetByName(const char* const name);    //  @8FFC10
};
