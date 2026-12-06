#include "FontAsset.h"
#include "AssetManager.h"

#ifdef PLATFORM_LINUX
#include <algorithm>
#include <cstdint>
#include <cstring>

namespace
{
    size_t FontRecordEnd(const FontAsset* asset)
    {
        const auto* base = reinterpret_cast<const uint8_t*>(asset);
        size_t end = sizeof(FontAsset);

        const auto* path = asset->m_ResourcePath;
        const auto pathAddress = reinterpret_cast<uintptr_t>(path);
        const auto baseAddress = reinterpret_cast<uintptr_t>(base);
        if (path && pathAddress >= baseAddress && pathAddress - baseAddress < kMaxAssetRecordOffset)
            end = std::max(end, static_cast<size_t>(pathAddress - baseAddress) +
                                     strnlen(path, kMaxAssetRecordOffset) + 1);

        int32_t relative = 0;
        std::memcpy(&relative, base + 0x24, sizeof(relative));
        if (relative != 0 && relative != INT32_MIN)
        {
            const int64_t target = 0x24ll + relative;
            if (target >= 0 && target + 0x48 <= kMaxAssetRecordOffset)
            {
                uint32_t glyphCount = 0;
                std::memcpy(&glyphCount, base + target + 0x44, sizeof(glyphCount));
                if (glyphCount <= 0x1000)
                {
                    // Source-derived AssetBlockReader layout: Font=0x64,
                    // GfxTexture=0x2c, Glyph=0x20, plus a 20-byte tail.
                    const size_t fontEnd = static_cast<size_t>(target) + 0x64 + 0x2c +
                                           static_cast<size_t>(glyphCount) * 0x20 + 20;
                    end = std::max(end, fontEnd);
                }
            }
        }
        return end;
    }
}
#endif

AssetInstance* FontAsset::Instance;

FontAsset::~FontAsset()
{
    MESSAGE_CLASS_DESTROYED(FontAsset);

    delete m_Font;
    delete field_20;
}

AssetInstance* FontAsset::GetInstancePtr() const
{
    return Instance;
}

#pragma message(TODO_IMPLEMENTATION)
void FontAsset::ApplyAssetData(CompiledAssetInfo* assetInfoPtrk)
{
#ifdef PLATFORM_LINUX
    if (assetInfoPtrk->AssetType == CompiledAssetInfo::tAssetType::ZERO)
    {
        const size_t extent = FontRecordEnd(this);
        const unsigned int alignment = AssetInstance::AssetAlignment[0]
                                           ? AssetInstance::AssetAlignment[0]
                                           : 16;
        const size_t alignedExtent = (extent + alignment - 1) & ~(alignment - 1);
        assetInfoPtrk->InstanceDataSize = std::max(assetInfoPtrk->InstanceDataSize,
                                                   static_cast<int>(alignedExtent));
    }
#else
    (void)assetInfoPtrk;
#endif
}

void FontAsset::CreateInstance()
{
    Instance = new AssetInstance("font", (CREATOR)Create);

    Instance->m_FileExtensions.push_back("ttf");
    Instance->m_FileExtensions.push_back("font");
    Instance->SetAlignment(16, 1);
    Instance->SetAlignment(128, 2);
    Instance->SetAlignment(16, 0);
}

FontAsset* FontAsset::Create()
{
    return new FontAsset;
}
