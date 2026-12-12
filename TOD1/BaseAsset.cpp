#include "BaseAsset.h"
#include "AssetManager.h"
#include "File.h"
#include "ScriptDatabase.h"

#include <unordered_set>

namespace
{
    //  Port-side ownership registry for m_ResourcePath heap buffers.
    //  Native @8516F5 frees the path only when odd-tagged
    //  (allocator-owned); buffer-converted pointers from
    //  ParseAssetData are skipped. Asset layout must stay native
    //  (record-cast instantiation), so ownership is tracked here
    //  instead of in a new member.
    std::unordered_set<const char*> OwnedResourcePaths;

    bool ReleaseOwnedResourcePath(const char* path)
    {
        if (!path)
            return false;
        const auto it = OwnedResourcePaths.find(path);
        if (it == OwnedResourcePaths.end())
            return false;
        OwnedResourcePaths.erase(it);
        delete[] const_cast<char*>(path);
        return true;
    }

    //  Port-side registry of assets whose ctor actually ran. Record-cast
    //  assets (Asset::Instantiate over file buffers, and CreateInstance
    //  allocations) never run derived ctors, so their member pointers
    //  hold file-record data, not allocations; calling their derived
    //  dtors dereferences garbage (observed in AssetManager teardown:
    //  TextureAsset m_Texture=0x28, FontAsset m_Font=0x1c). Asset::Destroy
    //  consults this registry and skips the dtor for unregistered
    //  assets. When the side-table parse for record-cast assets lands,
    //  Instantiate will need to register assets whose members it
    //  initializes, and this guard can be narrowed.
    std::unordered_set<Asset*> CtorCreatedAssets;
}

std::vector<String> Asset::OpenResourcesList;
unsigned int Asset::TotalResourcesCreated;
unsigned int Asset::TextureAssetAllocatorId;
const char* const Asset::BlockTypeExtension[] = { ".", "map", "submap", "mission", "cutscene", "playerdata", "main", "" };

unsigned int AssetInstance::AssetAlignment[3];
std::vector<AssetInstance*> AssetInstance::Assets;

AssetLoader::~AssetLoader()
{
    MESSAGE_CLASS_DESTROYED(AssetLoader);

    if (m_AssetPtr)
        g_AssetManager->DecreaseResourceReferenceCount(m_AssetPtr);

    if (m_Empty && m_Empty != (int*)1)
        delete m_Empty;
}

AssetLoader& AssetLoader::operator=(const AssetLoader& rhs)
{
    MESSAGE_CLASS_CREATED(AssetLoader);

    m_Empty = nullptr;

    if (m_AssetPtr)
        g_AssetManager->DecreaseResourceReferenceCount(m_AssetPtr);

    m_AssetPtr = rhs.m_AssetPtr;

    if (rhs.m_AssetPtr)
        g_AssetManager->IncreaseResourceReferenceCount(rhs.m_AssetPtr);

    return *this;
}

AssetInstance* AssetInstance::GetAssetInstanceByName(const char* const asspath)
{
    if (Assets.size() <= 0)
        return nullptr;

    char* asspath_ = (char*)asspath;
    String::ToLowerCase(asspath_);
    const char* const dot = strrchr(asspath_, '.');
    if (!dot)
        return nullptr;
    asspath_ = (char*)dot + 1;

    for (auto it = Assets.cbegin(); it != Assets.cend(); it++)
        if ((*it)->m_FileExtensions.size() <= 0)
            continue;
        else
            for (auto ext = (*it)->m_FileExtensions.cbegin(); ext != (*it)->m_FileExtensions.cend(); ext++)
                if (strcmp(ext->m_Str, asspath_) == 0)
                    return *it;

    return nullptr;
}

Asset::~Asset()
{
    MESSAGE_CLASS_DESTROYED(Asset);

    CtorCreatedAssets.erase(this);

    if (g_AssetManager && m_GlobalResourceId >= 0 &&
        static_cast<size_t>(m_GlobalResourceId) < g_AssetManager->m_ResourcesInstancesList.size() &&
        g_AssetManager->m_ResourcesInstancesList[m_GlobalResourceId] == this)
        g_AssetManager->m_ResourcesInstancesList[m_GlobalResourceId] = nullptr;

    --TotalResourcesCreated;

    //  Native @8516F5 frees m_ResourcePath only when odd-tagged
    //  (allocator-owned); buffer-converted pointers from
    //  ParseAssetData are skipped. Ownership is tracked in
    //  OwnedResourcePaths (Asset layout must stay native-sized).
    ReleaseOwnedResourcePath(m_ResourcePath);
    m_ResourcePath = nullptr;
}

bool Asset::stub3(unsigned char a1, int, int)
{
    m_Flags._18 = a1;
    return false;
}

bool Asset::stub4() const
{
    return m_Flags._18 & 1;
}

void Asset::stub5(int)
{
    return;
}

void Asset::GetResourcesDir(String& outDir, PlatformId platformId) const
{
    outDir = "";
}

void Asset::ApplyAssetData(CompiledAssetInfo* assetInfoPtr)
{
    return;
}

char Asset::SetResourcePlaceholder()
{
    return 0;
}

int Asset::stub9() const
{
    return (m_Flags._19 != 0) + 1;
}

void Asset::GetResourceName(String& outName, int originalVersionPath)
{

    if (originalVersionPath)
        GetInfoFilePath(outName, m_ResourcePath, 0, 0);
    else
        outName = m_ResourcePath;
}

void Asset::LoadResource(const char* const resPath)
{
    return;
}

void Asset::DestroyResource()
{
    m_ResourceTimestamp = NULL;
}

Asset::Asset(bool dontmakeglobal)
{
    MESSAGE_CLASS_CREATED(Asset);

    if (!TotalResourcesCreated)
        //  Fixed 10-entry ring in the binary (@A10F00); reserve() alone
        //  leaves the vector empty and GetName's operator[] is UB.
        OpenResourcesList.resize(10);

    TotalResourcesCreated++;
    m_ResourcePath = nullptr;

    m_ResourceTimestamp = NULL;

    if (dontmakeglobal)
        m_GlobalResourceId = NULL;
    else
        m_GlobalResourceId = g_AssetManager->AddAssetReference(this);

    m_Flags.NotUsed = true;
    m_Flags.HasPlaceHolder = true;
    m_Flags._18 = true;
    m_Flags._19 = 1;

    CtorCreatedAssets.insert(this);
}

const char* Asset::GetName() const
{
    //  NOTE: a special list to keep last open resources is an editor leftover.
    static unsigned int LastOpenResourceIndex;
    unsigned int resind = LastOpenResourceIndex;
    LastOpenResourceIndex = (LastOpenResourceIndex + 1) % 10;
    //  Placement-reconstruct instead of operator= (which frees the
    //  old buffer): a slot buffer can already have been freed via an
    //  aliased String (double-free in operator= during teardown,
    //  traces 60-69 - root aliasing writer not yet identified; the
    //  previous buffer is leaked, bounded by the 10-entry ring).
    new (&OpenResourcesList[resind]) String(g_AssetManager->GetResourcePathSceneRelative(m_ResourcePath));

    return OpenResourcesList[resind].m_Str;
}

//  NOTE: @851800 is a SecuROM hook thunk (jmp through the IAT slot at 0x12B0554,
//  which resolves at runtime to code in the .securom section). The real body is
//  not statically recoverable: the bytes after the thunk splice together
//  self-decrypting stubs and unrelated fragments. The decrypted .securom image
//  does show the path going through AssetManager::GetResourcePath, being split
//  with FileBuffer::ExtractFilePath and rebuilt as "<directory><file name>.info".
//  The exact meaning of the two boolean flags is not recoverable, so they are
//  accepted but not acted upon.
void Asset::GetInfoFilePath(String& outstr, const char* inpath, bool a3, bool a4) const
{
    if (!inpath || !inpath[0])
    {
        outstr = "";
        return;
    }

    String respath;
    if (a3 && g_AssetManager)
        g_AssetManager->GetResourcePath(respath, inpath);
    else
        respath = inpath;

    char directory[1024] = {};
    char filename[1024] = {};
    char extension[64] = {};
    FileBuffer::ExtractFilePath(respath.m_Str, directory, filename, extension);

    outstr = directory;
    outstr.Append(filename);
    outstr.Append(".info");
}

void Asset::Destroy(Asset* res)
{
    //  Skip the (virtual) destructor for assets whose ctor never ran
    //  (record-cast / CreateInstance allocations): their derived member
    //  pointers hold file-record data, and derived dtors dereference
    //  them (see CtorCreatedAssets). Leaking at teardown is preferable
    //  to crashing on garbage pointers.
    if (CtorCreatedAssets.find(res) != CtorCreatedAssets.end())
        res->~Asset();
    else if (g_AssetManager && res->m_GlobalResourceId >= 0 &&
             static_cast<size_t>(res->m_GlobalResourceId) < g_AssetManager->m_ResourcesInstancesList.size() &&
             g_AssetManager->m_ResourcesInstancesList[res->m_GlobalResourceId] == res)
        //  ~Asset would have nulled this slot; the AssetManager teardown
        //  loop rescans it, so clear it here to avoid revisiting res.
        g_AssetManager->m_ResourcesInstancesList[res->m_GlobalResourceId] = nullptr;

    if (res->m_Flags.NotUsed)
        MemoryManager::ReleaseMemory(res, false);
}

Asset* Asset::CreateInstance(size_t classsize)
{
    Asset* asset = nullptr;
    if (AssetInstance::AssetAlignment[0])
        asset = (Asset*)MemoryManager::AllocatorsList[TextureAssetAllocatorId]->AllocateAligned(classsize, AssetInstance::AssetAlignment[0], __FILE__, __LINE__);
    else
        asset = (Asset*)MemoryManager::AllocatorsList[TextureAssetAllocatorId]->Allocate(classsize, __FILE__, __LINE__);

    asset->m_Flags.NotUsed = 1;

    return asset;
}

void Asset::AllocateResourceForBlockLoad(const unsigned int size, int** bufaligned, int* buf, const unsigned int blockid)
{
    int* bufblock = (int*)MemoryManager::AllocateByType(AllocatorIndexByBlockType(blockid), AssetInstance::AssetAlignment[0] + size);

    *buf = (int32_t)bufblock;
    *bufaligned = (int*)( ~(AssetInstance::AssetAlignment[0] - 1) & ((int)bufblock + AssetInstance::AssetAlignment[0] - 1) );
}

void Asset::Instantiate(CompiledAssetInfo* assetBuffer, Asset* assetPtr)
{
    //  NOTE: first instantiate call will fill basic asset structure fields: vmt pointer, name pointer and global id.
    if (assetBuffer->AssetType == CompiledAssetInfo::tAssetType::THREE)
        *(uint32_t*)assetPtr = (uint32_t)AssetInstance::Assets[*(uint32_t*)assetPtr]->m_ResourceTypeMethods;

    // The compiled asset's resource-name relative offset is the second DWORD
    // in its record (record + 4). Pass the in-record pointer field itself:
    // OffsetToPtr uses the address of that field as the relative-offset base.
    auto* resourcePathField = reinterpret_cast<const uint8_t**>(
        reinterpret_cast<uint8_t*>(assetPtr) + sizeof(uint32_t));
    assetBuffer->ParseAssetData(resourcePathField, 0, 0, -1);
    //  Record-instantiated assets never heap-own m_ResourcePath (the
    //  field starts as a relative offset, converted in place above to
    //  a buffer pointer, which the ownership registry does not track
    //  and ~Asset therefore never frees; see OwnedResourcePaths).

    if (assetBuffer->AssetType == CompiledAssetInfo::tAssetType::THREE)
        assetPtr->m_GlobalResourceId = g_AssetManager->AddAssetReference(assetPtr);

    //  NOTE: depending on what asset this is, go further and parse rest of the data.
    assetPtr->ApplyAssetData(assetBuffer);
}

void Asset::SetReferenceCount(unsigned char count)
{
    m_Flags.ReferenceCount = count;
}

void Asset::EncodeCountryCode(const char* const countrycode)
{
    if (countrycode)
    {
        for (unsigned int i = 0; i < (sizeof(Script::CountryCodes) / sizeof(Script::CountryCodes[0])); ++i)
#ifdef INCLUDE_FIXES
            if (countrycode[0] == Script::CountryCodes[i][0] && countrycode[1] == Script::CountryCodes[i][1])
#else
            if (strcmp(countrycode, Script::CountryCodes[i]) == NULL)
#endif
            {
                m_Flags.AssetRegion = i;
                return;
            }
    }
    else
        m_Flags.AssetRegion = 6;
}

const char* const Asset::GetResourceCountryCode() const
{
    const unsigned int countrycode = m_Flags.AssetRegion;

    // NOTE: obvious fix - original code assumes that asset country code cannot be tampered with, since it's validated when loading.
#ifdef INCLUDE_FIXES
    if (countrycode < 6)
#else
    if (countrycode != 6)
#endif
        return Script::CountryCodes[countrycode];
    else
        return nullptr;
}

AssetInstance::AssetInstance(const char* const assetname, Asset* (*creatorptr)())
{
    MESSAGE_CLASS_CREATED(AssetInstance);

    m_ResourceTypeName = assetname;
    m_ResourceIndex = Assets.size();
    m_Creator = creatorptr;
    field_2C = 0;
    m_VerifyChecksum = false;
    m_Alignment[0] = m_Alignment[1] = m_Alignment[2] = 16;

    if (AssetAlignment[0] < 16)
        AssetAlignment[0] = 16;

    if (AssetAlignment[1] < 16)
        AssetAlignment[1] = 16;

    if (AssetAlignment[2] < 16)
        AssetAlignment[2] = 16;

    Assets.push_back(this);

    // NOTE: this is temporary just to get VMT pointer, so destroy after use.
    //      The custom 'new' operator for Asset will set a special flag, so the object is not free'd, but only constructor is called.
    Asset* asset = m_Creator();
    m_ResourceTypeMethods = (void*)(*(int*)asset);
    Asset::Destroy(asset);
}

void AssetInstance::SetAlignment(unsigned int size, unsigned int slot)
{
    m_Alignment[slot] = size;

    if (AssetAlignment[slot] < size)
        AssetAlignment[slot] = size;
}

void AssetInstance::SetResourcePathAndGetResourcesDir(String& outResourcesDir, const char* const resourcepath, const unsigned char platform) const
{
    Asset* asset = m_Creator();
    asset->SetResourcePath(resourcepath);
    asset->GetResourcesDir(outResourcesDir, (Asset::PlatformId)platform);
    Asset::Destroy(asset);
}

AllocatorIndex Asset::AllocatorIndexByBlockType(unsigned int blocktype)
{
    if (!blocktype ||
        !strcmp(BlockTypeExtension[blocktype], "map") ||
        !strcmp(BlockTypeExtension[blocktype], "submap"))
        return MAIN_ASSETS;

    if (!strcmp(BlockTypeExtension[blocktype], "mission"))
        return MISSION_ASSETS;

    if (!strcmp(BlockTypeExtension[blocktype], "cutscene"))
        return CUTSCENE_OR_REWIND;

    if (!strcmp(BlockTypeExtension[blocktype], "playerdata"))
        return PLAYER_DATA;

    return DEFAULT;
}

void Asset::SetResourcePath(const char* const respath)
{
    if (m_ResourcePath)
        ReleaseOwnedResourcePath(m_ResourcePath);

    size_t respathlen = strlen(respath);
    m_ResourcePath = new char[respathlen + 1];
    OwnedResourcePaths.insert(m_ResourcePath);
    //  Copy the terminator too: strncpy(..., respathlen) left the
    //  buffer unterminated, so every later strlen (String ctor,
    //  CRC, path compares) over-read the heap allocation.
    strncpy((char*)m_ResourcePath, respath, respathlen + 1);
}

void Asset::_851430(CompiledAssetInfo* assetInfoPtr, CompiledAssetInfo** assetInfoDataPtr)
{
    char* const pathBefore = m_ResourcePath;
    assetInfoPtr->ParseAssetData((const uint8_t**)&m_ResourcePath, &((*assetInfoDataPtr)->InstanceDataSize), 0, -1);

    //  ParseAssetData may rewrite m_ResourcePath to a buffer-owned
    //  pointer (type THREE offset conversion); release the superseded
    //  heap copy if owned, and leave the buffer pointer untracked so
    //  ~Asset never frees it (native odd-tag test @8516F5).
    if (m_ResourcePath != pathBefore)
        ReleaseOwnedResourcePath(pathBefore);

    if (assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::TWO)
    {
        m_Flags.ReferenceCount = NULL;
        m_Flags.NotUsed = true;
        m_GlobalResourceId = NULL;
        m_ResourceTimestamp = NULL;
        *(uint32_t*)this = GetInstancePtr()->m_ResourceIndex;
    }
}

void AssetLoader::LoadAssetByName(const char* const name)
{
    if (!name || !name[0])
        return;

    String respath;
    g_AssetManager->GetResourcePath(respath, name);
    m_AssetPtr = g_AssetManager->FindLoadedAsset(respath.m_Str);
    if (!m_AssetPtr)
    {
        static const bool fragmentTrace = std::getenv("TOD_FRAGMENT_TRACE") != nullptr;
        m_AssetPtr = g_AssetManager->LoadNativeResource(respath.m_Str);
        if (fragmentTrace)
            LogDump::LogA("[fragtrace] LoadAssetByName miss respath='%s' nativeFallback=%p timestamp=%u\n",
                          respath.m_Str, (void*)m_AssetPtr,
                          m_AssetPtr ? m_AssetPtr->m_ResourceTimestamp : 0u);
    }

    if (m_AssetPtr)
        g_AssetManager->IncreaseResourceReferenceCount(m_AssetPtr);
}
