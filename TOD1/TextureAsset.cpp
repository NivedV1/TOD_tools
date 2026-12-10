#include "TextureAsset.h"
#include "AssetManager.h"
#include "GfxInternal.h"

#ifdef PLATFORM_LINUX
#include <algorithm>
#include <cstdint>
#include <cstring>

namespace
{
    size_t TextureRecordEnd(const TextureAsset* asset)
    {
        const auto* base = reinterpret_cast<const uint8_t*>(asset);
        size_t end = sizeof(TextureAsset);

        const auto* path = asset->m_ResourcePath;
        const auto pathAddress = reinterpret_cast<uintptr_t>(path);
        const auto baseAddress = reinterpret_cast<uintptr_t>(base);
        if (path && pathAddress >= baseAddress && pathAddress - baseAddress < kMaxAssetRecordOffset)
            end = std::max(end, static_cast<size_t>(pathAddress - baseAddress) +
                                     strnlen(path, kMaxAssetRecordOffset) + 1);

        const auto includeRelative = [&](size_t fieldOffset, size_t structureSize)
        {
            int32_t relative = 0;
            std::memcpy(&relative, base + fieldOffset, sizeof(relative));
            if (relative == 0 || relative == INT32_MIN)
                return;
            const int64_t target = static_cast<int64_t>(fieldOffset) + relative;
            if (target >= 0 && target < kMaxAssetRecordOffset)
                end = std::max(end, static_cast<size_t>(target) + structureSize);
        };

        // Source-derived compiled layouts: TextureInfo is 0x54 bytes and
        // GfxTexture is 0x2c bytes (AssetBlockReader.h). Their record-relative
        // offsets are embedded at TextureAsset +0x20 and +0x28.
        includeRelative(0x20, 0x54);
        includeRelative(0x28, 0x2c);
        return end;
    }
}
#endif

AssetInstance* TextureAsset::Instance;

TextureAsset::TextureAsset() : Asset(false)
{
    MESSAGE_CLASS_CREATED(TextureAsset);

    m_Texture = new Tex;
    m_Texture_1 = nullptr;

    SetReferenceCount(1);
}

TextureAsset::~TextureAsset()
{
    MESSAGE_CLASS_DESTROYED(TextureAsset);

    //  Record-cast assets (ctor never ran) never reach here:
    //  Asset::Destroy skips the dtor for unregistered assets
    //  (see CtorCreatedAssets in BaseAsset.cpp).
    delete m_Texture_1;
    delete m_Texture;
}

AssetInstance* TextureAsset::GetInstancePtr() const
{
    return Instance;
}

void TextureAsset::stub5(int)
{
    // @853720: if this asset still holds a placeholder, release the loaded
    // resource and ask the asset manager to reload the original version from
    // disc. The predicate at @8513D0 is a small bool-returning Asset accessor
    // whose body is not covered by any of the available dumps; the surrounding
    // path-resolution code treats its result as "an original version exists",
    // which is the placeholder state maintained by SetResourcePlaceholder.
    if (m_Flags.HasPlaceHolder)
    {
        DestroyResource();
        g_AssetManager->LoadOriginalVersion(this);
    }
}

void TextureAsset::GetResourcesDir(String& outDir, PlatformId platformId) const
{
    switch (platformId)
    {
    case PS2:
        outDir = "texture_ps2";
        break;
    case XBOX:
        outDir = "texture_x";
        break;
    case PC:
        outDir = "texture_pc";
        break;
    }
}

void TextureAsset::ApplyAssetData(CompiledAssetInfo* assetdata)
{
#ifdef PLATFORM_LINUX
    // @853930 parses the embedded TextureInfo/GfxTexture records and creates
    // the Direct3D texture. Its nested helpers @853C40/@853DB0 are SecuROM-
    // wrapped imports, so the exact creation sequence is not recoverable from
    // the static dump, and there is no D3D texture to create on Linux anyway.
    // This adapter therefore only computes the extent needed to walk the
    // serialized header. Asset::Instantiate has already resolved
    // m_ResourcePath, while the two embedded pointers remain record-relative
    // until a renderer-side texture loader is added.
    if (assetdata->AssetType == CompiledAssetInfo::tAssetType::ZERO)
    {
        const size_t extent = TextureRecordEnd(this);
        const unsigned int alignment = AssetInstance::AssetAlignment[0]
                                           ? AssetInstance::AssetAlignment[0]
                                           : 16;
        const size_t alignedExtent = (extent + alignment - 1) & ~(alignment - 1);
        assetdata->InstanceDataSize = std::max(assetdata->InstanceDataSize,
                                               static_cast<int>(alignedExtent));
    }
#else
    (void)assetdata;
#endif
}

char TextureAsset::SetResourcePlaceholder()
{
    if (strstr(m_ResourcePath, "pinkyellowcheckers.bmp") == NULL)
        m_Texture_1 = (Texture*)g_GfxInternal->m_CheckerboardTextures[0]->m_Mutable;
    else
        m_Texture_1 = (Texture*)g_GfxInternal->m_CheckerboardTextures[0]->m_Texture;

    return 1;
}

ScreenResolution& TextureAsset::GetTextureResolution(ScreenResolution& outRes)
{
    if (m_Texture_1)
        outRes = m_Texture_1->m_Resolution;

    return outRes;
}

void TextureAsset::CreateInstance()
{
    Instance = new AssetInstance("texture", (CREATOR)Create);

    Instance->m_FileExtensions.push_back("bmp");
    Instance->SetAlignment(16, 1);
    Instance->SetAlignment(128, 2);
    Instance->SetAlignment(16, 0);
}

TextureAsset* TextureAsset::Create()
{
    return new TextureAsset();
}

TextureAsset::Tex::~Tex()
{
    MESSAGE_CLASS_DESTROYED(Tex);
}
