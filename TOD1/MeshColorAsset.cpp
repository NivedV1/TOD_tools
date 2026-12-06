#include "MeshColorAsset.h"

AssetInstance* MeshColorAsset::Instance;

MeshColorAsset::MeshColorAsset() : Asset(false)
{
    MESSAGE_CLASS_CREATED(MeshColorAsset);

    //  @85E7F0: the two asset lists start empty and the colour buffers unset.
    field_1C = 0;
    m_List_1.clear();
    m_List_2.clear();
    field_40 = nullptr;
    field_44 = nullptr;
    field_48 = nullptr;
    field_4C = nullptr;
}

MeshColorAsset::~MeshColorAsset()
{
    MESSAGE_CLASS_DESTROYED(MeshColorAsset);

    //  @85EE90: release the lists before the Asset base is destroyed.
    m_List_1.clear();
    m_List_2.clear();
    field_40 = nullptr;
    field_44 = nullptr;
    field_48 = nullptr;
    field_4C = nullptr;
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