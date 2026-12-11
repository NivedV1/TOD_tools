#include "TextureAsset.h"
#include "AssetManager.h"
#include "GfxInternal.h"
#include "LogDump.h"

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

    //  Extent cache: the THREE-apply below overwrites the +0x28 slot
    //  (m_Texture_1) that held the GfxTexture relative offset, which
    //  the ZERO-apply extent walk (TextureRecordEnd) still needs.
    //  The extent is captured before the overwrite, keyed by record.
    std::map<const TextureAsset*, size_t> ExtentCache;

    void Expand565(const unsigned int c, unsigned char& r, unsigned char& g, unsigned char& b)
    {
        const unsigned int r5 = (c >> 11) & 31, g6 = (c >> 5) & 63, b5 = c & 31;
        r = static_cast<unsigned char>((r5 << 3) | (r5 >> 2));
        g = static_cast<unsigned char>((g6 << 2) | (g6 >> 4));
        b = static_cast<unsigned char>((b5 << 3) | (b5 >> 2));
    }

    //  Purpose: decode one compressed level (BC1/BC2/BC3 = DXT1/DXT3/DXT5
    //  families, format indices 7/9+8, 11+10) from the asset data blob
    //  into tightly packed RGBA8 at surface size. Returns false for
    //  unsupported formats (P8 palette / UNKNOWN have no JPEG-style
    //  fallback here; callers keep the null-texture solid path).
    bool DecodeCompressedLevel(const uint8_t* src, const int format,
                               const unsigned int w, const unsigned int h,
                               uint8_t* outRgba)
    {
        const unsigned int blocksX = (w + 3) / 4, blocksY = (h + 3) / 4;
        const unsigned int blockBytes = format == 7 ? 8 : 16;
        for (unsigned int by = 0; by < blocksY; ++by)
            for (unsigned int bx = 0; bx < blocksX; ++bx)
            {
                const uint8_t* block = src + (by * blocksX + bx) * blockBytes;
                const uint8_t* colorBlock = format == 7 ? block : block + 8;
                unsigned int c0v, c1v;
                std::memcpy(&c0v, colorBlock, 2);
                std::memcpy(&c1v, colorBlock + 2, 2);
                const unsigned short c0 = static_cast<unsigned short>(c0v);
                const unsigned short c1 = static_cast<unsigned short>(c1v);
                unsigned char r0, g0, b0, r1, g1, b1;
                Expand565(c0, r0, g0, b0);
                Expand565(c1, r1, g1, b1);
                const bool threeColor = format == 7 && c0 <= c1;
                unsigned char er[4], eg[4], eb[4], ea[4];
                er[0] = r0; eg[0] = g0; eb[0] = b0; ea[0] = 255;
                er[1] = r1; eg[1] = g1; eb[1] = b1; ea[1] = 255;
                if (threeColor)
                {
                    er[2] = static_cast<unsigned char>((2 * r0 + r1) / 3);
                    eg[2] = static_cast<unsigned char>((2 * g0 + g1) / 3);
                    eb[2] = static_cast<unsigned char>((2 * b0 + b1) / 3);
                    ea[2] = 255;
                    er[3] = eg[3] = eb[3] = ea[3] = 0;
                }
                else
                {
                    er[2] = static_cast<unsigned char>((2 * r0 + r1) / 3);
                    eg[2] = static_cast<unsigned char>((2 * g0 + g1) / 3);
                    eb[2] = static_cast<unsigned char>((2 * b0 + b1) / 3);
                    ea[2] = 255;
                    er[3] = static_cast<unsigned char>((r0 + 2 * r1) / 3);
                    eg[3] = static_cast<unsigned char>((g0 + 2 * g1) / 3);
                    eb[3] = static_cast<unsigned char>((b0 + 2 * b1) / 3);
                    ea[3] = 255;
                }
                uint32_t indices = 0;
                std::memcpy(&indices, colorBlock + 4, 4);
                unsigned char alphaTable[16];
                for (int i = 0; i < 16; ++i)
                    alphaTable[i] = 255;
                if (format == 9 || format == 8)
                {
                    for (int i = 0; i < 16; ++i)
                    {
                        const unsigned int nib =
                            (block[i / 2] >> ((i % 2) * 4)) & 15;
                        alphaTable[i] = static_cast<unsigned char>(nib * 17);
                    }
                }
                else if (format == 11 || format == 10)
                {
                    const unsigned int a0 = block[0], a1 = block[1];
                    unsigned char at[8];
                    at[0] = static_cast<unsigned char>(a0);
                    at[1] = static_cast<unsigned char>(a1);
                    if (a0 > a1)
                    {
                        for (int i = 0; i < 6; ++i)
                            at[2 + i] = static_cast<unsigned char>(
                                ((6 - i) * a0 + (i + 1) * a1) / 7);
                    }
                    else
                    {
                        at[2] = static_cast<unsigned char>((4 * a0 + a1) / 5);
                        at[3] = static_cast<unsigned char>((3 * a0 + 2 * a1) / 5);
                        at[4] = static_cast<unsigned char>((2 * a0 + 3 * a1) / 5);
                        at[5] = static_cast<unsigned char>((a0 + 4 * a1) / 5);
                        at[6] = 0;
                        at[7] = 255;
                    }
                    uint64_t bits = 0;
                    std::memcpy(&bits, block + 2, 6);
                    for (int i = 0; i < 16; ++i)
                        alphaTable[i] = at[(bits >> (i * 3)) & 7];
                }
                for (unsigned int y = 0; y < 4; ++y)
                    for (unsigned int x = 0; x < 4; ++x)
                    {
                        const unsigned int px = bx * 4 + x, py = by * 4 + y;
                        if (px >= w || py >= h)
                            continue;
                        const unsigned int i = y * 4 + x;
                        const unsigned int ci = (indices >> (i * 2)) & 3;
                        uint8_t* dst = outRgba + (py * w + px) * 4;
                        dst[0] = er[ci]; dst[1] = eg[ci]; dst[2] = eb[ci];
                        dst[3] = static_cast<unsigned char>(
                            format == 7 ? ea[ci] : alphaTable[i]);
                    }
            }
        return true;
    }

    //  Purpose: decode one uncompressed level (formats 0..4: R8G8B8,
    //  A8R8G8B8, R5G6B5, A1R5G5B5, A4R4G4B4) from the asset data blob
    //  into tightly packed RGBA8 at surface size.
    bool DecodeUncompressedLevel(const uint8_t* src, const int format,
                                 const unsigned int w, const unsigned int h,
                                 uint8_t* outRgba)
    {
        const unsigned int count = w * h;
        if (format == 1)
        {
            for (unsigned int i = 0; i < count; ++i)
            {
                outRgba[i * 4 + 0] = src[i * 4 + 2];
                outRgba[i * 4 + 1] = src[i * 4 + 1];
                outRgba[i * 4 + 2] = src[i * 4 + 0];
                outRgba[i * 4 + 3] = src[i * 4 + 3];
            }
            return true;
        }
        if (format == 0)
        {
            for (unsigned int i = 0; i < count; ++i)
            {
                outRgba[i * 4 + 0] = src[i * 3 + 0];
                outRgba[i * 4 + 1] = src[i * 3 + 1];
                outRgba[i * 4 + 2] = src[i * 3 + 2];
                outRgba[i * 4 + 3] = 255;
            }
            return true;
        }
        if (format == 2 || format == 3 || format == 4)
        {
            for (unsigned int i = 0; i < count; ++i)
            {
                unsigned int v;
                std::memcpy(&v, src + i * 2, 2);
                uint8_t* dst = outRgba + i * 4;
                if (format == 2)
                {
                    Expand565(v, dst[0], dst[1], dst[2]);
                    dst[3] = 255;
                }
                else if (format == 3)
                {
                    const unsigned int r5 = (v >> 10) & 31, g5 = (v >> 5) & 31, b5 = v & 31;
                    dst[0] = static_cast<uint8_t>((r5 << 3) | (r5 >> 2));
                    dst[1] = static_cast<uint8_t>((g5 << 3) | (g5 >> 2));
                    dst[2] = static_cast<uint8_t>((b5 << 3) | (b5 >> 2));
                    dst[3] = (v & 0x8000) ? 255 : 0;
                }
                else
                {
                    dst[0] = static_cast<uint8_t>(((v >> 8) & 15) * 17);
                    dst[1] = static_cast<uint8_t>(((v >> 4) & 15) * 17);
                    dst[2] = static_cast<uint8_t>((v & 15) * 17);
                    dst[3] = static_cast<uint8_t>(((v >> 12) & 15) * 17);
                }
            }
            return true;
        }
        return false;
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
    //  Purpose (Linux adapter for native @853930): the native body
    //  parses the embedded TextureInfo/GfxTexture records and creates
    //  the D3D texture via SecuROM-wrapped helpers @853C40 (PC) /
    //  @853DB0 (other platforms) fed with this CompiledAssetInfo --
    //  whose AssetDataPtr is the per-asset data blob holding the
    //  mipmapped pixel data. The wrapped creation sequence is not
    //  recoverable statically, so this port decodes level 0 itself:
    //  parse the GfxTexture record (record-relative offset at +0x28;
    //  layout mirrors Texture), decode the blob at AssetDataPtr to
    //  RGBA8, and store it in a new Texture's m_TextureSurfaceBits.
    //  The OGL backend uploads that buffer lazily at draw time (see
    //  TextureObjectFor in GfxInternal_Engine_Linux.cpp), keeping GL
    //  calls on the render thread. Only the THREE call (instance
    //  creation) has a live data blob; ZERO is the extent walk.
    if (assetdata->AssetType == CompiledAssetInfo::tAssetType::THREE)
    {
        //  Capture the record extent before m_Texture_1 overwrites
        //  the +0x28 relative-offset slot (see ExtentCache above).
        ExtentCache[this] = TextureRecordEnd(this);

        const bool alreadyCreated =
            m_Texture_1 && reinterpret_cast<uintptr_t>(m_Texture_1) >= 0x1000000;
        const auto* base = reinterpret_cast<const uint8_t*>(this);
        int32_t relGfx = 0;
        std::memcpy(&relGfx, base + 0x28, sizeof(relGfx));
        const uint8_t* gfx = base + 0x28 + relGfx;
        const unsigned int resW = *reinterpret_cast<const uint32_t*>(gfx + 0x0C);
        const unsigned int resH = *reinterpret_cast<const uint32_t*>(gfx + 0x10);
        const unsigned int surfW = *reinterpret_cast<const uint32_t*>(gfx + 0x14);
        const unsigned int surfH = *reinterpret_cast<const uint32_t*>(gfx + 0x18);
        const int format = *reinterpret_cast<const int*>(gfx + 0x1C);
        const unsigned short levelsWord =
            *reinterpret_cast<const unsigned short*>(gfx + 0x24);
        const unsigned short field26 =
            *reinterpret_cast<const unsigned short*>(gfx + 0x26);
        const unsigned char mipByte = gfx[0x28];
        const uint8_t* blob =
            reinterpret_cast<const uint8_t*>(assetdata->AssetDataPtr);

        const bool sane = relGfx > 0 && relGfx < 0x100000 &&
                          surfW > 0 && surfW <= 8192 && surfH > 0 && surfH <= 8192 &&
                          resW > 0 && resH > 0 && format >= 0 && format <= 11 && blob;
        if (sane && !alreadyCreated)
        {
            auto* rgba = new uint8_t[static_cast<size_t>(surfW) * surfH * 4];
            const bool decoded = format == 7 || format == 8 || format == 9 ||
                                         format == 10 || format == 11
                                     ? DecodeCompressedLevel(blob, format, surfW, surfH, rgba)
                                     : DecodeUncompressedLevel(blob, format, surfW, surfH, rgba);
            if (decoded)
            {
                Texture* tex = new Texture(ScreenResolution{static_cast<int>(resW),
                                                            static_cast<int>(resH)}, 1, 1);
                tex->m_Resolution = ScreenResolution{static_cast<int>(resW),
                                                     static_cast<int>(resH)};
                tex->m_SurfaceSize = ScreenResolution{static_cast<int>(surfW),
                                                      static_cast<int>(surfH)};
                tex->m_Format = static_cast<unsigned int>(format);
                tex->m_BitsPerPixel = 32;
                if (format < 15)
                    tex->field_20 = static_cast<char>(Texture::_A08980[format]);
                //  NOTE: the compiled m_Levels word (0xBAADF0xx tag
                //  template) is NOT copied: Sprite::Render tests
                //  bit 9 of the runtime descriptor as its ready flag
                //  ([tex+0x24]>>9)&1, and the template word has it set
                //  (0xF00B...), which would skip every sprite. The
                //  ctor-computed m_Levels/m_MipMapLevels (native
                //  Texture(res,fmt,levels) path) are kept instead.
                (void)levelsWord;
                (void)field26;
                (void)mipByte;
                tex->m_TextureSurfaceBits = reinterpret_cast<char*>(rgba);
                m_Texture_1 = tex;
            }
            else
            {
                delete[] rgba;
            }
        }
    }
    //  Extent walk for the serialized-header advance: prefer the
    //  extent captured at THREE time (before m_Texture_1 overwrote
    //  the +0x28 slot); fall back to parsing the record as-is.
    if (assetdata->AssetType == CompiledAssetInfo::tAssetType::ZERO)
    {
        const auto cached = ExtentCache.find(this);
        const size_t extent = cached != ExtentCache.end()
                                  ? cached->second
                                  : TextureRecordEnd(this);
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
