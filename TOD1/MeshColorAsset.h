#pragma once
#include "BaseAsset.h"

struct CompiledAssetInfo;

// Native raw layout (upstream public repo GI-2, proven from ApplyAssetData @0x85ebf0 +
// GetColor @0x85e5d0). Native MeshColorAsset stores raw per-vertex color arrays and
// tables at these offsets, NOT std::vectors. The old std::vector fields meant the
// implicit vector dtor would try to free a raw native pointer.
class MeshColorAsset : public Asset
{
protected:
    int                    field_1C;         // +0x1C
    // per-vertex baked color array: N entries of 4-byte RGBA.
    uint32_t*             m_Colors;         // +0x20
    int                    m_ColorCount;    // +0x24
    int                    m_ColorCap;      // +0x28
    uint32_t               m_ColorFlags;    // +0x2C
    // second table: M records * 0x10 bytes (index/mapping).
    void*                  m_Table2;        // +0x30
    int                    m_Table2Count;   // +0x34
    int                    m_Table2Cap;     // +0x38
    uint32_t               m_Table2Flags;   // +0x3C
    int*                   field_40;        // +0x40
    int*                   field_44;        // +0x44
    int*                   field_48;        // +0x48
    int*                   field_4C;        // +0x4C

private:
    MeshColorAsset(); // @85E7F0
    virtual ~MeshColorAsset();  //  @85EE90

    static AssetInstance*   Instance; //  @A3CE78

public:
    virtual AssetInstance* GetInstancePtr() const override; //  @8612F0
    //  @85EBF0: capture the packed vertex-color blob from the block's instance data.
    virtual void            ApplyAssetData(CompiledAssetInfo* assetInfoPtr) override;

    int                      GetColorCount() const { return m_ColorCount; }
    const uint32_t*        GetColors() const { return m_Colors; }
    //  Baked color for vertex index i, packed R,G,B,A (bits 0-7=R, 8-15=G,
    //  16-23=B, 24-31=A), matching native GetColor @0x85e5d0's unpack.
    uint32_t                 GetColorPacked(int i) const
    {
        if (!m_Colors || i < 0 || i >= m_ColorCount) return 0;
        return m_Colors[i];
    }
    //  D3DCOLOR (ARGB 0xAARRGGBB) for vertex i, converted from the R,G,B,A source.
    uint32_t                 GetColorD3D(int i) const
    {
        const uint32_t c = GetColorPacked(i);
        if (!c) return 0;
        return (c & 0xff000000u) | ((c & 0xffu) << 16) | (c & 0xff00u) | ((c >> 16) & 0xffu);
    }

    static void            CreateInstance(); // @85E970
    static MeshColorAsset* Create(); // @85E950
};

ASSERT_CLASS_SIZE(MeshColorAsset, 80);
