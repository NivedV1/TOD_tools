#include "FragmentAsset.h"
#include "Scene.h"
#include "Progress.h"
#include "StringType.h"

AssetInstance* FragmentAsset::Instance;

FragmentAsset::FragmentInfo::FragmentInfo(FragmentInfo** rhs, AllocatorIndex(*FindSuitableAllocatorProc)(size_t desiredsize, FragmentAsset*), FragmentAsset* owner)
{
    MESSAGE_CLASS_CREATED(FragmentInfo);

    field_10 = FindSuitableAllocatorProc;
    field_0 = NULL;
    field_4 = nullptr;
    field_8 = 0x80000000;
    field_14 = owner;
    field_C = (rhs && *rhs) ? (*rhs)->field_C : 10240;

    if (rhs && *rhs)
    {
        uint32_t* prevChunk = nullptr;
        uint32_t* srcChunk = reinterpret_cast<uint32_t*>((*rhs)->field_0);
        while (srcChunk)
        {
            const uint32_t dataBytes = srcChunk[1];
            const uint32_t* srcData = reinterpret_cast<const uint32_t*>(srcChunk[2]);
            auto* dstChunk = static_cast<uint32_t*>(
                MemoryManager::AllocatorsList[DEFAULT]->Allocate_A(12 + dataBytes, __FILE__, __LINE__));
            dstChunk[0] = 0;
            dstChunk[1] = dataBytes;
            dstChunk[2] = reinterpret_cast<uint32_t>(dstChunk + 3);
            if (srcData && dataBytes)
                memcpy(dstChunk + 3, srcData, dataBytes);

            if (!prevChunk)
                field_0 = reinterpret_cast<uint32_t>(dstChunk);
            else
                prevChunk[0] = reinterpret_cast<uint32_t>(dstChunk);
            prevChunk = dstChunk;
            srcChunk = reinterpret_cast<uint32_t*>(srcChunk[0]);
        }
    }
}

FragmentAsset::FragmentInfo::~FragmentInfo()
{
    MESSAGE_CLASS_DESTROYED(FragmentInfo);
}

FragmentAsset::FragmentAsset(char a1) : Asset(a1)
{
    MESSAGE_CLASS_CREATED(FragmentAsset);

    FragmentData = new FragmentInfo;
    field_24 &= ~2u;
}

FragmentAsset::~FragmentAsset()
{
    MESSAGE_CLASS_DESTROYED(FragmentAsset);

    MemoryManager::ReleaseMemory(FragmentData, false);
}

AllocatorIndex FragmentAsset::GetAllocatorForAsset(size_t size, FragmentAsset* asset)
{
    const int32_t biggerSize = size + 1024;

    if (biggerSize <= MemoryManager::AllocatorsList[CUTSCENE_OR_REWIND]->GetBiggestUsedMemoryBlock())
        return CUTSCENE_OR_REWIND;

    if (Scene::LoadingAssetBlock && biggerSize <= MemoryManager::AllocatorsList[DEFRAGMENTING]->GetBiggestUsedMemoryBlock())
        return DEFRAGMENTING;

    if (Scene::LoadingAssetBlock && biggerSize <= MemoryManager::AllocatorsList[MISSION_ASSETS]->GetBiggestUsedMemoryBlock())
        return MISSION_ASSETS;

    if (biggerSize <= MemoryManager::AllocatorsList[RENDERLIST]->GetBiggestUsedMemoryBlock())
        return RENDERLIST;

    return DEFAULT;
}

AssetInstance* FragmentAsset::GetInstancePtr() const
{
    return Instance;
}

#pragma message(TODO_IMPLEMENTATION)
void FragmentAsset::ApplyAssetData(CompiledAssetInfo* assetInfoPtr)
{
    const uint8_t* assetPtr = (uint8_t*)this;
    CompiledAssetInfo* assetInfoDataPtr = nullptr;
    assetInfoPtr->ParseInfo(&assetPtr, &assetInfoDataPtr, sizeof(FragmentAsset), 1, -1);

    if (assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::ZERO ||
        assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::ONE ||
        assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::TWO)
        _851430(assetInfoPtr, &assetInfoDataPtr);

    assetInfoPtr->_85E160((uint8_t**)&FragmentData,
                          (uint8_t**)&assetInfoPtr->AssetDataPtr, 2, -1);

    if (assetInfoPtr->AssetType != CompiledAssetInfo::tAssetType::THREE)
        return;

    AllocatorIndexForSize GetAllocatorIndex = nullptr;
    AllocatorIndex suitableAllocatorIndex = DEFAULT;

    if ((field_24 & 1) != 0)
        GetAllocatorIndex = GetAllocatorForAsset;

    if (GetAllocatorIndex)
        suitableAllocatorIndex = GetAllocatorIndex(sizeof(FragmentInfo), this);

    FragmentInfo* srcInfo = FragmentData;
    FragmentData = (FragmentInfo*)MemoryManager::AllocatorsList[suitableAllocatorIndex]->Allocate_A(sizeof(FragmentInfo), nullptr, NULL);
    *FragmentData = FragmentInfo(&srcInfo, GetAllocatorIndex, this);
}

void FragmentAsset::CreateInstance()
{
    Instance = new AssetInstance("fragment", (CREATOR)Create);
    Instance->m_FileExtensions.push_back("fragment");
    Instance->m_FileExtensions.push_back("scene");
    Instance->m_VerifyChecksum = true;

    Instance->SetAlignment(16, 1);
    Instance->SetAlignment(16, 2);
    Instance->SetAlignment(16, 0);
}

FragmentAsset* FragmentAsset::Create()
{
    return new FragmentAsset(0);
}

void FragmentAsset::ApplyFragmentResource(const int32_t entityId, bool)
{
    if ((field_24 & 2) != 0)
        return;

    FragmentInfo* fragmentData = (FragmentInfo*)ALIGN_4BYTES(FragmentData);
    const auto firstFragmentNode = fragmentData ? fragmentData->FindFirstNode() : nullptr;
    if (!fragmentData || !firstFragmentNode)
    {
        LogDump::LogA("WARNING! Tried to apply free'd fragment '%s' - stuff may be missing; FIXME\n", GetName());
        return;
    }

    static uint32_t uniqueId0 = GetPropertyIdByName("unique_id0:integer");
    static uint32_t uniqueId1 = GetPropertyIdByName("unique_id1:integer");
    static uint32_t uniqueId2 = GetPropertyIdByName("unique_id2:integer");
    static uint32_t uniqueId3 = GetPropertyIdByName("unique_id3:integer");

    auto currentEntitiesIdsMap = g_AssetManager->m_EntityIdsMap;
    std::map<int, int> entitiesIdsMap;
    entitiesIdsMap[0] = entityId > 0
        ? ((entityId & 0xFF8FFFFF) | (1 << 20))
        : entityId;

    bool recordUnused;
    if (entityId <= 0)
    {
        g_AssetManager->m_EntityIdsMap = nullptr;
        recordUnused = false;
    }
    else
    {
        g_AssetManager->m_EntityIdsMap = &entitiesIdsMap;
        recordUnused = true;
    }

    g_Progress->UpdateProgressTime(NULL, __rdtsc());

    char nodePropertyData[128] = {};
    uint32_t* nextFragmentNodePtr = nullptr;
    for (auto fragmentNode = fragmentData->FindNextNode(firstFragmentNode); fragmentNode; fragmentNode = fragmentData->FindNextNode(nextFragmentNodePtr))
    {
        nextFragmentNodePtr = fragmentNode + 2;
        const auto nodeId = fragmentNode[0];
        const auto propertyIndex = fragmentNode[1] & 0xFFFFFF;
        const auto nodeType = (fragmentNode[1] >> 24) - 254;

        if (nodeType)
        {
            if (nodeType == 1)
            {
                nextFragmentNodePtr += tSTRING->CopyAndAllocate((char*)nextFragmentNodePtr, nodePropertyData);
                const char* scriptName = *reinterpret_cast<const char* const*>(nodePropertyData);
                auto script = (EntityType*)DataType::LoadScript(scriptName);
                tSTRING->Delete(nodePropertyData);

                if (!recordUnused)
                    g_AssetManager->m_FragmentMainNodeId = nodeId;

                auto scriptEntity = script ? (Entity*)script->CreateNode() : nullptr;
                if (recordUnused && scriptEntity)
                {
                    // Store a composite (index | (block+1)<<20) so
                    // AssetManager::FindEntityById can resolve it.
                    const int composite = (scriptEntity->m_Id.Id & 0xFF8FFFFF) |
                        (((int)scriptEntity->m_Id.BlockId & 7) << 20);
                    entitiesIdsMap[nodeId] = composite;
                }
            }
            else
            {
                const auto existingNode = g_AssetManager->FindEntityById(nodeId);
                if (propertyIndex >= GlobalPropertiesList.size())
                {
                    LogDump::LogA("Fragment property index %u out of range (max %zu) - stopping apply\n",
                                  propertyIndex, GlobalPropertiesList.size());
                    break;
                }
                auto* gp = GlobalProperty::GetById(propertyIndex);
                auto nodeProperty = gp->m_PropertyType;
                const int consumed = nodeProperty->CopyAndAllocate((char*)nextFragmentNodePtr, nodePropertyData);
                nextFragmentNodePtr += consumed;

                if (existingNode && !(*(Entity::EntityId*)&nodeId).BlockId)
                    existingNode->CallPropertySetter(propertyIndex, nodePropertyData);

                nodeProperty->Delete(nodePropertyData);
            }
        }
        else
        {
            auto existingNode = g_AssetManager->FindEntityById(nodeId);
            if (existingNode)
            {
                existingNode->Destroy();
                if (recordUnused)
                {
                    entitiesIdsMap[nodeId] = 0;
                }
            }
        }
    }

    g_AssetManager->m_EntityIdsMap = currentEntitiesIdsMap;
    entitiesIdsMap.clear();
}

#pragma message(TODO_IMPLEMENTATION)
uint32_t* FragmentAsset::FragmentInfo::FindFirstNode()
{
    if (field_8 >= 0)
    {
        /*if (_f4)
            _f4->_406350(DataSize & 0x7FFFFFFF);*/

        field_4 = nullptr;
        field_8 = 0x80000000;
    }

    field_4 = (uint32_t*)ALIGN_4BYTES(field_0);
    if (field_4)
        return (uint32_t*)ALIGN_4BYTES(field_4[2]);
    else
        return nullptr;
}

void FragmentAsset::FragmentInfo::_406490()
{
    if (ALIGN_4BYTES(field_0) != NULL)
        _4069F0();

    field_0 = NULL;
    field_4 = NULL;
    field_8 = NULL;
}

void FragmentAsset::FragmentInfo::_4069F0()
{
    if (field_0 && (field_0 & 1) == 0)
    {
        if (ALIGN_4BYTES(field_0) != NULL && (field_0 & 2) != NULL)
            _4069C0((FragmentInfo*)(ALIGN_4BYTES(field_0)));
    }
    else
    {
        FragmentInfo* fragmentInfo = (FragmentInfo*)(ALIGN_4BYTES(field_0));
        if (!fragmentInfo)
            return;

        uint32_t unk = *(uint32_t*)(field_0 + 8);
        if (!unk || (unk & 1) != 0)
            MemoryManager::ReleaseMemory((void*)(ALIGN_4BYTES(unk)), false);

        fragmentInfo->_4069F0();
        MemoryManager::ReleaseMemory(fragmentInfo, false);
    }
}

uint32_t* FragmentAsset::FragmentInfo::FindNextNode(uint32_t* data)
{
    if (data != (uint32_t*)(field_4[1] + ALIGN_4BYTES(field_4[2])))
        return data;

    field_4 = (uint32_t*)(ALIGN_4BYTES(field_4[0]));
    if (field_4)
        return (uint32_t*)(ALIGN_4BYTES(field_4[2]));
    else
        return nullptr;
}

void FragmentAsset::FragmentInfo::_4069C0(FragmentInfo* fragmentInfo)
{
    uint32_t unk = fragmentInfo->field_8;
    if (!unk || (unk & 1) != 0)
        MemoryManager::ReleaseMemory((void*)(ALIGN_4BYTES(unk)), false);

    fragmentInfo->_4069F0();
}
