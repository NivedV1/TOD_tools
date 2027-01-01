#include "Folder.h"
#include "File.h"
#include "IntegerType.h"
#include "AssetManager.h"
#include "Scene.h"
#include "FrameBasedSubAllocator.h"
#include "Node.h"
#include "File.h"
#include "Timer.h"

EntityType* tFolder;

int Folder_::CurrentBlockId = -1;
//  Native table @0xA11B84 (TOD-GOG.exe .data): index by block id
//  gives the sibling block id _87E640 searches for (Submap 2 -> Map 1;
//  Map 1 -> 0 = none). Index 0 holds the adjacent global's value
//  (10171222); block-id-0 folders never match it and still resolve
//  to null. The former port table was shifted by one slot
//  ({0,1,0,...}), which made _87E640(SUBMAP) return null and
//  LoadMap's slot-0 recursion clear the submap slot before its
//  asset block ever loaded (jungle geometry missing).
int Folder_::_A11B84[9] =
{
    10171222, 0, 1, 0, 0, 0, -1, -1, -1
};

void Folder_::DestroyAllChildren()
{
    //  Native @88C1D0 (observed): re-read m_NextSibling from each child
    //  BEFORE destroying it, then advance. The previous port cached
    //  the first child's sibling once and never updated it, so the
    //  second child was destroyed repeatedly (use-after-free call
    //  through a freed vtable, trace51 teardown crash).
    Node* child = m_FirstChild;
    while (child)
    {
        Node* next = child->m_NextSibling;
        child->Destroy();
        child = next;
    }

    m_FirstChild = nullptr;
}

void Folder_::ReadAssetBlockFile(AssetInfo::ActualAssetInfo* assinfo, const char* const assfname) const
{
    FileBuffer assfile(assfname, 161, true);
#ifdef PLATFORM_LINUX
    // Match Scene::LoadResourceBlockIntoSceneBuffer: the loader writes the
    // aligned buffer pointer through this argument, so it needs its address.
    assinfo->m_ResourceDataBufferPtr = g_AssetManager->LoadResourceBlock(&assfile, (int*)&assinfo->m_ResourceAllocatedAlignedBufferPtr, &assinfo->m_ResourceDataBufferSize, m_BlockId);
#else
    assinfo->m_ResourceDataBufferPtr = g_AssetManager->LoadResourceBlock(&assfile, (int*)assinfo->m_ResourceAllocatedAlignedBufferPtr, &assinfo->m_ResourceDataBufferSize, m_BlockId);
#endif

    if (assinfo->m_ResourceDataBufferPtr)
        LogDump::LogA("Read asset block file: %s\n", assfname);
    else
        LogDump::LogA("Could not read the asset block file; probably due to checksums: %s\n", assfname);
}

void Folder_::FixDanglingAssets(AssetInfo::ActualAssetInfo* assinfo)
{
    g_AssetManager->DestroyDanglingAssets((char*)assinfo->m_ResourceDataBufferPtr, (char*)assinfo->m_ResourceDataBufferPtr + assinfo->m_ResourceDataBufferSize);
    uint32_t assetIndex = g_AssetManager->FindFirstLoadedAsset(0);
    Asset* assetInstance = nullptr;

    std::vector<Asset*> danglingAssets;

    if (assetIndex)
        assetInstance = g_AssetManager->m_ResourcesInstancesList[assetIndex];

    for (Asset* i = assetInstance; i; i = g_AssetManager->GetNextLoadedAsset(i))
    {
        if ((char*)i >= (char*)assinfo->m_ResourceDataBufferPtr && (char*)i < ((char*)assinfo->m_ResourceDataBufferPtr + assinfo->m_ResourceDataBufferSize))
            danglingAssets.push_back(i);
    }

    LogDump::LogA("\n*****************  Number of dangling assets : %d\n\n", danglingAssets.size());
    DWORD64 timeStart = __rdtsc();

    for (Node* entity = (Node*)g_AssetManager->FindFirstEntity(); entity; entity = (Node*)g_AssetManager->FindNextEntity(entity))
    {
        if (!entity->m_ScriptEntity)
            continue;

        EntityType* entityScript = entity->m_ScriptEntity;
        while (tNode != entityScript)
        {
            entityScript = entityScript->Parent;
            if (!entityScript)
                break;
        }

        if (entityScript)
            entity->nullsub_6((const std::vector<void*>&)danglingAssets);
    }

    DWORD64 timeEnd = __rdtsc();
    LogDump::LogA("time: %d\n", (timeEnd - timeStart) / Timer::ClockGetCyclesMilliseconds());

    g_AssetManager->DestroyDanglingAssets((char*)assinfo->m_ResourceDataBufferPtr, (char*)assinfo->m_ResourceDataBufferPtr + assinfo->m_ResourceDataBufferSize);

    assetIndex = g_AssetManager->FindFirstLoadedAsset(0);
    assetInstance = nullptr;

    if (assetIndex)
        assetInstance = g_AssetManager->m_ResourcesInstancesList[assetIndex];

    for (Asset* i = assetInstance; i; i = g_AssetManager->GetNextLoadedAsset(i))
    {
        if ((char*)i >= (char*)assinfo->m_ResourceDataBufferPtr && (char*)i < ((char*)assinfo->m_ResourceDataBufferPtr + assinfo->m_ResourceDataBufferSize))
            i->GetName();   //  NOTE: this was probably intended for some debugging purposes.
    }

    assinfo->m_ResourceDataBufferPtr = nullptr;
    MemoryManager::ReleaseMemory(assinfo->m_ResourceAllocatedAlignedBufferPtr, true);
    assinfo->m_ResourceAllocatedAlignedBufferPtr = nullptr;
    assinfo->m_ResourceDataBufferSize = 0;
}

void Folder_::GetResourcePathRelative(String& outPath, String resourceName, Asset::BlockTypeNumber blockType, const char* languageCode)
{
    char fileExt[16] = {};
    char fileDir[1024] = {};
    char fileName[128] = {};

    FileBuffer::ExtractFilePath(resourceName.m_Str, fileDir, fileName, fileExt);

    if (languageCode)
    {
        strcat(fileDir, languageCode);
        strcat(fileDir, "/");
    }
    else
        strcat(fileDir, "shared/");

    strcat(fileDir, fileName);

    if (languageCode)
    {
        strcat(fileDir, "_");
        strcat(fileDir, languageCode);
    }

    strcat(fileDir, ".");
    strcat(fileDir, blockType ? Asset::BlockTypeExtension[blockType] : Asset::BlockTypeExtension[Asset::BlockTypeNumber::MAIN]);

    outPath = fileDir;
}

Folder_::Folder_() : Node(NODE_MASK_EMPTY)
{
    MESSAGE_CLASS_CREATED(Folder_);

    m_BlockId = 0;
    _29 = false;
    m_TaggedForUnload = false;
    _31 = false;
    m_AssetBlockInfo = nullptr;
}

void Folder_::UnloadBlocks()
{
    m_Flags.HasFragment = false;

    if (m_Fragment)
    {
        if (!Scene::SceneInstance->m_PlayMode)
            CurrentBlockId = m_BlockId;

        if (m_BlockId < 0)
            g_AssetManager->m_BlocksUnloaded = 1;

        //  Folder_::UnloadBlocks replaces the fragment name with the asset's
        //  resource path below, so release the old one. It was allocated by
        //  Fragment::SetFragmentName with new char[], hence delete[] (a scalar
        //  delete here was an alloc-dealloc mismatch); the slot is cleared so
        //  ~Fragment cannot free it a second time.
        delete[] m_Fragment->m_Name;
        m_Fragment->m_Name = nullptr;
        if (m_Fragment->m_FragmentRes.GetAsset<FragmentAsset>()->m_ResourcePath)
        {
            const char* fragmentPath = m_Fragment->m_FragmentRes.GetAsset<FragmentAsset>()->m_ResourcePath;
            m_Fragment->m_Name = new char[strlen(fragmentPath) + 1];
            strcpy(m_Fragment->m_Name, fragmentPath);
        }
        else
            m_Fragment->m_Name = nullptr;

        m_Fragment->LoadResourceFile(nullptr);
        DestroyAllChildren();

        if (_31)
            g_AssetManager->m_BlocksUnloaded = false;

        CurrentBlockId = -1;
    }

    FrameBasedSubAllocator* framealloc = (FrameBasedSubAllocator*)MemoryManager::AllocatorsList[Asset::AllocatorIndexByBlockType(m_BlockId)];
    if (Scene::SceneInstance->m_PlayMode != 1)
    {
        LogDump::LogA("*** checking for dangling nodes ***\n");

        while (true)
        {
            Node* loadednode = (Node*)g_AssetManager->FindFirstEntity();
            if (!loadednode)
                break;

            while ( loadednode->m_Id.BlockId - 1 != (m_BlockId) )
            {
                loadednode = (Node*)g_AssetManager->FindNextEntity(loadednode);
                if (!loadednode)
                {
                    if (!strcmp(framealloc->GetAllocatorName(), "FrameBasedSubAllocator"))
                        framealloc->RemoveLast();

                    return;
                }
            }

            LogDump::LogA("deleting dangling node %s (id=%d) from block %d\n", loadednode->m_Name ? loadednode->m_Name : "", loadednode->m_Id.Id, loadednode->m_Id.BlockId - 1);
        }
    }

    if (!strcmp(framealloc->GetAllocatorName(), "FrameBasedSubAllocator"))
        framealloc->RemoveLast();
}

const int Folder_::GetBlockId() const
{
    return m_BlockId;
}

//  @87E6A0 block_id property setter. Purpose: record the
//  folder's block type (All=0|Map=1|Submap=2|Mission=3|
//  Cutscene=4|Playerdata=5) in the +0x50 word, clear
//  HasFragment for a nonzero id, and maintain m_AssetBlockInfo:
//  native allocates a zeroed 0x18 AssetInfo when the new id
//  (bits 0-28 of the word) is nonzero and the allocator is not
//  Released ([0xA3AFBC]), stores null when Released, and frees
//  the block when the id becomes 0. (The former port condition
//  on the _29/_31/tagged bits left m_AssetBlockInfo null for
//  authored folders, crashing LoadAssetBlock; the ctor also
//  left those bits uninitialized, hence run-to-run variance.)
void Folder_::SetBlockId(unsigned int blockid)
{
    if (m_BlockId == blockid)
        return;

    m_BlockId = blockid;
    if (blockid)
        m_Flags.HasFragment = false;

    if (!blockid)
    {
        delete m_AssetBlockInfo;
        m_AssetBlockInfo = nullptr;
    }
    else if (MemoryManager::Released)
    {
        m_AssetBlockInfo = nullptr;
    }
    else
    {
        m_AssetBlockInfo = new AssetInfo;
    }
}

void Folder_::UnloadAssets()
{
    if (m_BlockId >= 0)
    {
        _31 = 0;
        return;
    }

    FixDanglingAssets(&m_AssetBlockInfo->m_AssetInfo_Shared);
    FixDanglingAssets(&m_AssetBlockInfo->m_AssetInfo_Localised);

    FrameBasedSubAllocator* allocator = (FrameBasedSubAllocator*)MemoryManager::AllocatorsList[Asset::AllocatorIndexByBlockType(m_BlockId)];
    if (strcmp(allocator->GetAllocatorName(), "FrameBasedSubAllocator") == NULL)
        allocator->RemoveLast();

    _31 = 0;
}

void Folder_::LoadAssetBlock()
{
    char fragmentPlatformPath[512] = {};
    String folderFragmentName;
    String assetSharedPath, assetLocalisedPath;
    const char* const sceneFragmentName = Scene::SceneInstance->GetFragment();
    const Asset::BlockTypeNumber blockType = (Asset::BlockTypeNumber)(m_BlockId);

    g_AssetManager->GetPlatformSpecificPath(fragmentPlatformPath, sceneFragmentName, nullptr, AssetManager::PlatformId::PC);
    strcat(fragmentPlatformPath, "/");

    //  Guard: database descriptor folders (e.g. Map09_Jungle, whose
    //  fragment folders are its MAINMAP/SUBMAP children) carry no
    //  fragment of their own; natively only fragment folders reach
    //  here. Port-side null guard (native dereferences unchecked).
    if (m_Fragment && m_Fragment->m_Name)
        FileBuffer::ExtractFileName(folderFragmentName, m_Fragment->m_Name);
    strcat(fragmentPlatformPath, folderFragmentName.m_Str);

#ifdef PLATFORM_LINUX
    // The authored folder nodes have no fragment name, so the generic path
    // builder produces '/data_pcOverdose.scene/shared/.map'. Derive the block
    // path from the folder's own name (e.g. MAINMAP_Map10_RunawayTrain), which
    // matches the archive entry names.
    if (m_Name && *m_Name)
    {
        String blockName(m_Name);
        blockName.ToLowerCase();
        assetSharedPath = "/data_pc/overdose_the_game/overdose/shared/";
        assetSharedPath.Append(blockName.m_Str);
        assetSharedPath.Append(".");
        assetSharedPath.Append(Asset::BlockTypeExtension[blockType]);
        assetLocalisedPath = "/data_pc/overdose_the_game/overdose/uk/";
        assetLocalisedPath.Append(blockName.m_Str);
        assetLocalisedPath.Append("_uk.");
        assetLocalisedPath.Append(Asset::BlockTypeExtension[blockType]);
    }
#else
    GetResourcePathRelative(assetSharedPath, fragmentPlatformPath, blockType, nullptr);
    GetResourcePathRelative(assetLocalisedPath, fragmentPlatformPath, blockType, Script::GetCurrentCountryCode());
#endif

#ifndef PLATFORM_LINUX
    if (!g_AssetManager->m_LoadBlocks || Scene::SceneInstance->m_PlayMode == Scene::PlayMode::MODE_STOP)
        return;
#else
    // The editor-style Linux bootstrap loads its default working set while the
    // scene is in MODE_STOP; there is no script tick to switch play mode.
    if (!g_AssetManager->m_LoadBlocks)
        return;
#endif

    FileBuffer::FindFileEverywhere(assetSharedPath.m_Str, 0);

    FrameBasedSubAllocator* allocator = (FrameBasedSubAllocator*)MemoryManager::AllocatorsList[Asset::AllocatorIndexByBlockType(blockType)];
    if (strcmp(allocator->GetAllocatorName(), "FrameBasedSubAllocator") == NULL)
        allocator->MakeNew();

    ReadAssetBlockFile(&m_AssetBlockInfo->m_AssetInfo_Shared, assetSharedPath.m_Str);

    FileBuffer::FindFileEverywhere(assetLocalisedPath.m_Str, 0);

    ReadAssetBlockFile(&m_AssetBlockInfo->m_AssetInfo_Localised, assetLocalisedPath.m_Str);

    _31 = 1;
    AssetManager::_A3D7C0 = false;
}

void Folder_::LoadFragment()
{
    FrameBasedSubAllocator* allocator = (FrameBasedSubAllocator*)MemoryManager::AllocatorsList[Asset::AllocatorIndexByBlockType(m_BlockId)];
    if (strcmp(allocator->GetAllocatorName(), "FrameBasedSubAllocator") == NULL)
        allocator->MakeNew();

    m_Flags.HasFragment = true;

    Node* parent = this;
    do
    {
        parent = parent->m_Parent;
    } while (!parent->GetFragment());

    if (m_Fragment)
    {
        g_AssetManager->AddLoadedAssetName((const char*)ALIGN_4BYTES((unsigned int)(parent->m_Fragment->m_FragmentRes.m_AssetPtr->m_ResourcePath)));
        m_Fragment->LoadResourceFile(m_Fragment->m_Name);

        g_AssetManager->m_LoadedAssetsNames.pop_back();
        //  The name has been consumed by LoadResourceFile; release it and
        //  clear the slot, otherwise ~Fragment frees it again at teardown
        //  (the freed chunk gets reused by the game allocator and the second
        //  delete[] then hits a malloc'd buffer).
        delete[] m_Fragment->m_Name;
        m_Fragment->m_Name = nullptr;

        m_Fragment->ApplyFragment();

        InstantiateAllChildren();
    }
}

Node* Folder_::_87E640() const
{
    if (this == Scene::SceneInstance)
        return nullptr;

    const int32_t goodBlockId = _A11B84[m_BlockId];
    if (!goodBlockId)
        return nullptr;

    Node* child = m_Parent->m_FirstChild;
    if (!child)
        return nullptr;

    while (true)
    {
        EntityType* entityScript = child->m_ScriptEntity;
        if (entityScript)
        {
            while (tFolder != entityScript)
            {
                entityScript = entityScript->Parent;
                if (!entityScript)
                    break;
            }

            if (entityScript)
                if (((Folder_*)child)->m_BlockId == goodBlockId)
                    return child;
        }

        child = child->m_NextSibling;
        if (!child)
            return nullptr;
    }
}

void Folder_::Register()
{
    tFolder = new EntityType("Folder");
    tFolder->InheritFrom(tNode);
    tFolder->SetCreator((CREATOR)Create);

    tFolder->RegisterProperty(tINTEGER, "block_id", (EntityGetterFunction)&GetBlockId, (EntitySetterFunction)&SetBlockId, "control=dropdown|All=0|Map=1|Submap=2|Mission=3|Cutscene=4|Playerdata=5");

    tFolder->PropagateProperties();
}

Folder_* Folder_::Create()
{
    return new Folder_();
}