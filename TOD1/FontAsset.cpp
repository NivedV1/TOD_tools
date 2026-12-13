#include "FontAsset.h"
#include "AssetManager.h"
#include "TextureAsset.h"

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
    // materialises Font/Texture objects via the SecuROM-wrapped
    // @41E620. Linux port: the THREE call materialises the runtime
    // Font from the compiled record (Font struct at the +0x24
    // relative offset, followed by its GfxTexture and glyph array;
    // pixel blob in AssetDataPtr) -- see the loader below. The ZERO
    // call only advances the serialized-record walk by the aligned
    // extent. The extent is cached at THREE time because writing
    // m_Font overwrites the +0x24 relative-offset slot the extent
    // walk still reads (same hazard as TextureAsset).
    if (!assetInfoPtr)
        return;

    static std::map<const FontAsset*, size_t> s_extentCache;

    if (assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::THREE)
    {
        s_extentCache[this] = FontRecordEnd(this);

        const bool alreadyCreated =
            m_Font && reinterpret_cast<uintptr_t>(m_Font) >= 0x1000000;
        const auto* base = reinterpret_cast<const uint8_t*>(this);
        const int64_t fontTarget = RelativeTarget(base, 0x24);
        if (!alreadyCreated && fontTarget > 0 && fontTarget < 0x100000)
        {
            const uint8_t* fontRec = base + static_cast<size_t>(fontTarget);
            // The atlas is aligned separately after the font header.
            // Follow both serialized pointers instead of reading padding as glyphs.
            const auto gfxOffset = RelativeTarget(fontRec, 0x3C);
            const auto glyphOffset = RelativeTarget(fontRec, 0x40);
            if (gfxOffset < 0x64 || gfxOffset > 0x100000 ||
                glyphOffset < gfxOffset + 0x2c || glyphOffset > 0x100000)
                return;
            const uint8_t* gfxRec = fontRec + gfxOffset;
            const uint8_t* glyphsRec = fontRec + glyphOffset;
            uint32_t glyphCount = 0;
            std::memcpy(&glyphCount, fontRec + 0x44, sizeof(glyphCount));
            if (glyphCount <= 0x1000)
            {
                auto wordAt = [&](size_t off) -> uint32_t {
                    uint32_t v = 0;
                    std::memcpy(&v, fontRec + off, sizeof(v));
                    return v;
                };
                auto floatAt = [&](size_t off) -> float {
                    float v = 0.f;
                    std::memcpy(&v, fontRec + off, sizeof(v));
                    return v;
                };
                auto shortAt = [&](size_t off) -> uint16_t {
                    uint16_t v = 0;
                    std::memcpy(&v, fontRec + off, sizeof(v));
                    return v;
                };

                Font* font = new Font();
                font->field_0 = wordAt(0x00);
                font->field_4 = wordAt(0x04);
                font->field_8 = wordAt(0x08);
                font->field_C = wordAt(0x0C);
                font->Color = wordAt(0x10);
                font->HorizontalSpacing = floatAt(0x14);
                font->VerticalSpacing = floatAt(0x18);
                font->ScaleX = floatAt(0x1C);
                font->ScaleY = floatAt(0x20);
                font->field_24 = floatAt(0x24);
                font->field_28 = floatAt(0x28);
                font->field_2C = floatAt(0x2C);
                font->field_30 = floatAt(0x30);
                font->field_34 = floatAt(0x34);
                font->field_38 = shortAt(0x38);
                font->field_3A = shortAt(0x3A);
                font->field_54 = wordAt(0x54);
                font->GlyphsTotalWidth = floatAt(0x58);
                font->field_5C = floatAt(0x5C);
                font->field_60 = floatAt(0x60);

                const uint8_t* blob =
                    reinterpret_cast<const uint8_t*>(assetInfoPtr->AssetDataPtr);
                font->FontTexture =
                    TextureAsset::CreateFromGfxRecord(gfxRec, blob);

                const auto* glyphs =
                    reinterpret_cast<const Font::Glyph*>(glyphsRec);
                font->GlyphsList.assign(glyphs, glyphs + glyphCount);
                font->FillGlyphMapInfo();

                m_Font = font;
            }
        }
    }
    if (assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::ZERO)
    {
        const auto cached = s_extentCache.find(this);
        const size_t extent = cached != s_extentCache.end()
                                  ? cached->second
                                  : FontRecordEnd(this);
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
