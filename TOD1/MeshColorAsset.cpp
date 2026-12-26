#include "MeshColorAsset.h"
#include "AssetManager.h"   // CompiledAssetInfo
#include <cstring>
#include <new>

AssetInstance* MeshColorAsset::Instance;

namespace
{
    // Marker stored in m_ColorFlags when m_Colors is a heap buffer we captured and own.
    constexpr uint32_t kCapturedColorsMarker = 0x600Du;
}

MeshColorAsset::MeshColorAsset() : Asset(false)
{
    MESSAGE_CLASS_CREATED(MeshColorAsset);

    //  @85E7F0: zero the native raw fields.
    field_1C = 0;
    m_Colors = nullptr;
    m_ColorCount = 0;
    m_ColorCap = 0;
    m_ColorFlags = 0;
    m_Table2 = nullptr;
    m_Table2Count = 0;
    m_Table2Cap = 0;
    m_Table2Flags = 0;
    field_40 = nullptr;
    field_44 = nullptr;
    field_48 = nullptr;
    field_4C = nullptr;
}

MeshColorAsset::~MeshColorAsset()
{
    MESSAGE_CLASS_DESTROYED(MeshColorAsset);

    //  Free only a buffer we captured ourselves. Block-overlay instances never run our
    //  constructor, so their fields can hold garbage; the marker makes the delete safe.
    if (m_ColorFlags == kCapturedColorsMarker && m_Colors)
    {
        delete[] m_Colors;
        m_Colors = nullptr;
        m_ColorCount = 0;
        m_ColorFlags = 0;
    }
    m_Table2 = nullptr;
    field_40 = nullptr;
    field_44 = nullptr;
    field_48 = nullptr;
    field_4C = nullptr;
}

void MeshColorAsset::ApplyAssetData(CompiledAssetInfo* assetInfoPtr)
{
    //  @85EBF0: the baked GI data is a dense 4-byte RGBA per-vertex array in the
    //  block's instance data (AssetInstanceDataPtr, DataSize bytes). MeshColor is
    //  applied twice: the THREE pass carries the data, the final ZERO pass does not.
    if (!assetInfoPtr ||
        assetInfoPtr->AssetType != CompiledAssetInfo::THREE ||
        assetInfoPtr->DataSize <= 0 ||
        !assetInfoPtr->AssetInstanceDataPtr)
        return;

    if (m_ColorFlags == kCapturedColorsMarker && m_Colors)
        return;  //  already captured

    const int colorCount = assetInfoPtr->DataSize / 4;
    if (colorCount <= 0)
        return;

    uint32_t* colors = new (std::nothrow) uint32_t[(size_t)colorCount];
    if (!colors)
        return;

    memcpy(colors, assetInfoPtr->AssetInstanceDataPtr, (size_t)colorCount * sizeof(uint32_t));
    m_Colors = colors;
    m_ColorCount = colorCount;
    m_ColorCap = colorCount;
    m_ColorFlags = kCapturedColorsMarker;  //  marks the buffer as ours
}

AssetInstance* MeshColorAsset::GetInstancePtr() const
{
    return Instance;
}

void MeshColorAsset::CreateInstance()
{
    Instance = new AssetInstance("meshcoor", (CREATOR)Create);

    Instance->m_FileExtensions.push_back("meshcolor");
    Instance->m_FileExtensions.push_back("lighting");
}

MeshColorAsset* MeshColorAsset::Create()
{
    return new MeshColorAsset;
}
