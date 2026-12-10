#include "FontAsset.h"
#include "AssetManager.h"

#ifdef PLATFORM_LINUX
#include <algorithm>
#include <cstdint>
#include <cstring>

namespace
{
    // Reads one self-relative pointer from a compiled asset record. Compiled
    // data stores offsets relative to the pointer field itself, so the target
    // is fieldOffset + value (CompiledAssetInfo::OffsetToPtr adds the field
    // address in the same way). Returns -1 for a null pointer.
    int64_t RelativeTarget(const uint8_t* base, const size_t fieldOffset)
    {
        int32_t relative = 0;
        std::memcpy(&relative, base + fieldOffset, sizeof(relative));
        if (relative == 0 || relative == INT32_MIN)
            return -1;
        return static_cast<int64_t>(fieldOffset) + relative;
    }

    // @85B560 walks the compiled Font record: after the FontAsset header and
    // resource path it resolves the two embedded pointers at +0x20 (field_20)
    // and +0x24 (m_Font). m_Font points at the serialized Font object, which is
    // immediately followed by its GfxTexture, the Glyph array and a 20-byte
    // tail (restools/AssetBlockReader.h: Font=0x64, GfxTexture=0x2c,
    // Glyph=0x20; the tail holds the small objects referenced from the Font).
    // The glyph count is read back from the Font record at +0x44.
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

        const int64_t fontTarget = RelativeTarget(base, 0x24);
        if (fontTarget >= static_cast<int64_t>(sizeof(FontAsset)) &&
            fontTarget + 0x48 <= static_cast<int64_t>(kMaxAssetRecordOffset))
        {
            // Fixed part of the Font block: Font object, GfxTexture and tail.
            const size_t fontFixedEnd = static_cast<size_t>(fontTarget) + 0x64 + 0x2c + 20;
            end = std::max(end, fontFixedEnd);

            uint32_t glyphCount = 0;
            std::memcpy(&glyphCount, base + static_cast<size_t>(fontTarget) + 0x44, sizeof(glyphCount));
            if (glyphCount <= 0x1000)
                end = std::max(end, fontFixedEnd + static_cast<size_t>(glyphCount) * 0x20);
        }
        return end;
    }
}
#endif

AssetInstance* FontAsset::Instance;

FontAsset::~FontAsset()
{
    MESSAGE_CLASS_DESTROYED(FontAsset);

    //  Record-cast assets never reach here (see Asset::Destroy /
    //  CtorCreatedAssets in BaseAsset.cpp).
    delete m_Font;
    delete field_20;
}

AssetInstance* FontAsset::GetInstancePtr() const
{
    return Instance;
}

void FontAsset::ApplyAssetData(CompiledAssetInfo* assetInfoPtr)
{
#ifdef PLATFORM_LINUX
    // @85B560 parses the Font metadata through CompiledAssetInfo and
    // materialises Font/Texture objects. The helper it uses for that
    // (@41E620) is a SecuROM-wrapped import and the texture creation path is
    // Direct3D-only, so the Linux port reproduces the observable part: the
    // aligned extent of the serialized record, which lets AssetManager find
    // the next asset. Asset::Instantiate has already resolved m_ResourcePath;
    // m_Font/field_20 stay record-relative until a font loader is added.
    if (assetInfoPtr && assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::ZERO)
    {
        const size_t extent = FontRecordEnd(this);
        const unsigned int alignment = AssetInstance::AssetAlignment[0]
                                           ? AssetInstance::AssetAlignment[0]
                                           : 16;
        const size_t alignedExtent = (extent + alignment - 1) & ~(alignment - 1);
        assetInfoPtr->InstanceDataSize = std::max(assetInfoPtr->InstanceDataSize,
                                                  static_cast<int>(alignedExtent));
    }
#else
    (void)assetInfoPtr;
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
