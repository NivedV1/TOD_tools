#pragma once
#include "BaseAsset.h"
#include "Texture.h"
#include <cstdint>

class TextureAsset : public Asset
{
    struct Tex
    {
        String                  field_0;
        String                  field_10;
        int                     field_14;
        int                     field_18;
        int                     field_1C;
        int                     field_20;
        short                   field_24;
        int                     field_28;
        int                     field_2C;
        int                     field_30;
        int                     field_34;
        int                     field_38;
        int                     field_3C;
        int                     field_40;
        int                     field_44;
        int                     field_48;
        int                     field_4C;
        int                     field_50;
        int                     field_54;
        int                     field_58;
        int                     field_5C;
        int                     field_60;
        int                     field_64;
        char                    field_68;
        int                     field_6C;
        int                     field_70;

        ~Tex(); // @853A90
    };

public:
    int                         m_BitsPerPixel;
    Tex                        *m_Texture; // NOTE: this pointer should be aligned by 4 bytes.
    char                        field_24;
    Texture                    *m_Texture_1; // NOTE: this too.
    int                         field_2C;

private:
    TextureAsset(); // NOTE: always inlined.

public:
    virtual                    ~TextureAsset(); // @853690
    virtual AssetInstance*      GetInstancePtr() const override; // @853AE0
    virtual void                stub5(int); // @853720
    virtual void                GetResourcesDir(String& outDir, PlatformId platformId) const override;  //  @853240
    virtual void                ApplyAssetData(CompiledAssetInfo*);   //  @853930
    virtual char                SetResourcePlaceholder();   //  @8537B0

    ScreenResolution&           GetTextureResolution(ScreenResolution& outRes); // @853650

#ifdef PLATFORM_LINUX
    //  Purpose (Linux): build a Texture from a compiled GfxTexture
    //  record (0x2c layout mirroring Texture) plus its level-0 pixel
    //  blob (the asset's CompiledAssetInfo data buffer). Decodes
    //  BC1/BC2/BC3 and the uncompressed formats to RGBA8 stored in
    //  Texture::m_TextureSurfaceBits for lazy GL upload; nullptr for
    //  unsupported formats or invalid records. Shared by
    //  TextureAsset::ApplyAssetData and the FontAsset loader (font
    //  atlas texture embedded after the Font record).
    static Texture*             CreateFromGfxRecord(const uint8_t* gfxRecord,
                                                    const uint8_t* dataBlob);
#endif

    static void                 CreateInstance(); // @853870
    static TextureAsset*        Create(); // @853830

    static AssetInstance*       Instance; // @A3BE28
};

ASSERT_CLASS_SIZE(TextureAsset, 48);