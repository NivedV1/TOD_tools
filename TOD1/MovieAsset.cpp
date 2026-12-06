#include "MovieAsset.h"

#ifdef PLATFORM_LINUX
#include "AssetManager.h"
#include <algorithm>
#include <cstdint>
#include <cstring>

namespace
{
    size_t MovieRecordEnd(const MovieAsset* asset)
    {
        const auto* base = reinterpret_cast<const uint8_t*>(asset);
        size_t end = sizeof(MovieAsset);

        // A compiled movie record contains only the three header fields and
        // the path, so the name is its final data.
        const auto* path = asset->m_ResourcePath;
        const uintptr_t pathAddress = reinterpret_cast<uintptr_t>(path);
        const uintptr_t baseAddress = reinterpret_cast<uintptr_t>(base);
        if (path && pathAddress >= baseAddress && pathAddress - baseAddress < kMaxAssetRecordOffset)
            end = std::max(end, static_cast<size_t>(pathAddress - baseAddress) +
                                     strnlen(path, kMaxAssetRecordOffset) + 1);
        return end;
    }
}
#endif

AssetInstance* MovieAsset::Instance;

MovieAsset::~MovieAsset()
{
    MESSAGE_CLASS_DESTROYED(MovieAsset);
}

AssetInstance* MovieAsset::GetInstancePtr() const
{
    return Instance;
}

#ifdef PLATFORM_LINUX
void MovieAsset::ApplyAssetData(CompiledAssetInfo* assetInfoPtr)
{
    if (assetInfoPtr && assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::ZERO)
    {
        const size_t extent = MovieRecordEnd(this);
        const unsigned int alignment = AssetInstance::AssetAlignment[0]
                                           ? AssetInstance::AssetAlignment[0]
                                           : 16;
        const size_t alignedExtent = (extent + alignment - 1) & ~(alignment - 1);
        assetInfoPtr->InstanceDataSize = std::max(assetInfoPtr->InstanceDataSize,
                                                  static_cast<int>(alignedExtent));
    }
}
#endif

void MovieAsset::DestroyResource()
{
    m_ResourceTimestamp = NULL;
}

void MovieAsset::CreateInstance()
{
    Instance = new AssetInstance("movie", (CREATOR)Create);
    Instance->m_FileExtensions.push_back("wmv");
    Instance->m_FileExtensions.push_back("bik");
    Instance->SetAlignment(16, 1);
    Instance->SetAlignment(16, 2);
    Instance->SetAlignment(16, 0);
}

MovieAsset* MovieAsset::Create()
{
    return new MovieAsset;
}