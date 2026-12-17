#include "AssetManager.h"
#include <algorithm>
#include "Globals.h"
#include "File.h"
#include "LogDump.h"
#include "Timer.h"
#include "Progress.h"
#include "ScriptDatabase.h"
#include "GfxInternal.h"
#include "Scene.h"
#include "Model.h"

#ifdef PLATFORM_LINUX
#include <cstdint>
#include <cstring>
#include <string>
#include "LoadScreenInfo.h"

namespace
{
    // Compute the occupied span of the trailing lighting lists from the
    // pristine record. All serialized offsets are relative to their field.
    size_t LightingRecordSpan(const char* record, size_t available)
    {
        constexpr size_t header = 0x50;
        if (available < header)
            return available;
        auto word = [record](size_t offset) {
            uint32_t value;
            std::memcpy(&value, record + offset, sizeof(value));
            return value;
        };
        const uint64_t table = 0x40ull + word(0x40);
        if (table < header || table + 16 > available)
            return header;
        const uint32_t count = word(table);
        const uint64_t lists = table + 8 + word(table + 8);
        uint64_t end = lists + 16ull * count;
        if (end > available)
            return header;
        for (uint32_t i = 0; i < count; ++i)
        {
            const size_t entry = lists + 16ull * i;
            const uint32_t length = word(entry + 4);
            if (!length)
                continue;
            const uint64_t dataEnd = uint64_t(entry) + word(entry) + 8ull * length;
            if (dataEnd > available)
                return header;
            end = std::max(end, dataEnd);
        }
        return static_cast<size_t>(end);
    }

    // Compiled animation records contain serialized lists whose trailing padding
    // depends on their contents, so the extent computed by ApplyAssetData can
    // land a few bytes short of the next record. Every record starts with a
    // small type tag followed by a relative path, which is distinctive enough
    // to recover the real boundary from the info buffer itself.
    const char* AlignToNextAssetRecord(const char* start, const char* end)
    {
        const auto plausible = [end](const char* p) -> bool
        {
            if (end - p < 8)
                return false;
            uint32_t kind = 0;
            int32_t nameRel = 0;
            std::memcpy(&kind, p, sizeof(kind));
            std::memcpy(&nameRel, p + 4, sizeof(nameRel));
            if (kind > 10 || nameRel <= 0 || nameRel >= 0x200)
                return false;
            if (end - p < 4 + nameRel + 8)
                return false;
            const char* name = p + 4 + nameRel;
            if (name[0] != '/')
                return false;
            size_t len = 0;
            while (name + len < end && name[len] && len < 0x100)
                ++len;
            if (len < 6 || len >= 0x100 || name[len - 1] == '.' || name[len - 1] == '/')
                return false;
            for (size_t i = 0; i < len; ++i)
                if (static_cast<unsigned char>(name[i]) < 0x20 ||
                    static_cast<unsigned char>(name[i]) > 0x7e)
                    return false;
            bool hasExtension = false;
            for (size_t i = len > 12 ? len - 12 : 0; i < len; ++i)
                if (name[i] == '.')
                    hasExtension = true;
            return hasExtension;
        };

        if (plausible(start))
            return start;
        // Localized text records can be tens of KiB long, so the next header
        // may be well beyond the computed extent. Never fall back to `end`:
        // that would skip the rest of the block and crash on the next record.
        const size_t scanSize = std::min<size_t>(end - start, 0x100000);
        for (size_t offset = 4; offset + 8 <= scanSize; offset += 4)
            if (plausible(start + offset))
                return start + offset;
        return start;
    }
}
#endif

AssetManager* g_AssetManager;
bool AssetManager::ChecksumChecked;
bool AssetManager::_A3D7C0;

void AssetManager::CorrectTextureResourcePath(String& outPath, const char* respath, RegionCode region, PlatformId platform)
{
    const char* const pcplatformdir = strstr(respath, "pc_lores");
    if (!platform)
    {
        if (!pcplatformdir)
        {
            outPath = respath;
            return;
        }

        char pathfinal[128] = {};
;
        strncpy(pathfinal, respath, pcplatformdir - respath);
        strcat(pathfinal, "pc_lores");
        strcat(pathfinal, &respath[pcplatformdir - respath + 8]);

        outPath = pathfinal;
        return;
    }

    if (platform != PlatformId::PS2)
    {
        if (platform != PlatformId::XBOX)
        {
            outPath = respath;
            return;
        }

        if (!pcplatformdir)
        {
            outPath = respath;
            return;
        }

        char pathfinal[128] = {};

        strncpy(pathfinal, respath, pcplatformdir - respath);
        
        if (!region)
        {
            strcat(pathfinal, "xbox_ntsc");
            strcat(pathfinal, &respath[pcplatformdir - respath + 8]);

            outPath = pathfinal;
            return;
        }

        if (region != REGION_USA)
        {
            outPath = pathfinal;
            return;
        }

        strcat(pathfinal, "xbox_pal");
        strcat(pathfinal, &respath[pcplatformdir - respath + 8]);

        outPath = pathfinal;
        return;
    }

    if (!pcplatformdir)
    {
        outPath = respath;
        return;
    }

    const char* const pathsuffix = &respath[pcplatformdir - respath + 8];
    char pathprefix[128] = {};

    if (region)
    {
        if (region != REGION_USA)
        {
            //  NOTE (resolved 2026-12-13, dead branch -- no longer tracked): the
            //  native body (@876500) is a SecuROM slot thunk
            //  (`jmp ds:0x12AF388` = 0x1313EA0 into .securom; re-verified by
            //  objdump against TOD_full.exe, ImageBase 0x400000), so this arm
            //  cannot be checked statically. It is also provably unreachable
            //  on PC: the only caller (LoadScreenInfo::LoadTexture,
            //  LoadScreenInfo.cpp:23) passes PlatformId::PC, and the native
            //  PC caller passes region GfxInternal::GetRegion(). That getter
            //  is `xor eax,eax; ret` at @420160 (dumped 2026-12-13), i.e. it
            //  returns 0 unconditionally, so `region != 0` never holds and
            //  this branch can never execute on PC -- nor be reached by a PC
            //  runtime capture. Kept only so the PS2/Xbox path stays readable.
            //  As written it would append the suffix to the full respath
            //  (duplicating it); the XBOX branch above has the analogous gap
            //  for REGION_ASIA. Do not port @876500 for this: it is dead code
            //  on every platform this port targets.
            outPath = respath;
            outPath.Append(pathsuffix);
            return;
        }

        strncpy(pathprefix, respath, pcplatformdir - respath);
        outPath = pathprefix;
        outPath.Append("ps2_pal");
        outPath.Append(pathsuffix);
        return;
    }

    strncpy(pathprefix, respath, pcplatformdir - respath);
    outPath = pathprefix;
    outPath.Append("ps2_ntsc");
    outPath.Append(pathsuffix);
}

AssetManager::RegionCode AssetManager::RegionIdByName(const String& region)
{
    if (region.Equal("europe"))
        return REGION_EUROPE;
    else
        if (region.Equal("usa"))
            return REGION_USA;
        else
            if (region.Equal("asia"))
                return REGION_ASIA;
            else
                return REGION_NOT_SET;
}

//  NOTE: @875770 is a SecuROM hook thunk (jmp through the IAT slot at 0x12AF460,
//  which resolves at runtime to encrypted code in the .securom section). The real
//  body is not recoverable from the static dump. Derived canonicalisation from
//  authored<->registered path pairs in the shipped .main blocks: nested fragment
//  props are authored relative to the owning fragment's directory (e.g.
//  "Missions/Missions.fragment", bare "AnimDict.fragment") or rooted at
//  "/Scripts/..." while registration uses the full "/data/..." form, so the
//  previous identity pass-through made every block-0 nested fragment in
//  overdose.scene miss its loaded asset and silently skip apply (62-node
//  skeleton trace: only the top fragment applied). Resolution uses the
//  loaded-assets directory stack (scene dir pushed by OpenScene, fragment
//  dirs pushed by Fragment::ApplyFragment). Lookup is case-insensitive
//  (FindLoadedAsset), so only the structural form matters here.
void AssetManager::GetResourcePath(String& outStr, const char* path) const
{
    if (!path || !*path)
        return;

    if (!strncasecmp(path, "/data/", 6))
    {
        outStr = path;
        return;
    }
    if (path[0] == '/')
    {
        outStr = "/data";
        outStr.Append(path);
        return;
    }
    if (!strncasecmp(path, "data/", 5))
    {
        outStr = "/";
        outStr.Append(path);
        return;
    }
    if (!m_LoadedAssetsNames.empty())
    {
        outStr = m_LoadedAssetsNames.back();
        outStr.Append(path);
        return;
    }

    outStr = path;
}

void AssetManager::IncreaseResourceReferenceCount(Asset* _res)
{
    ++_res->m_Flags.ReferenceCount;
}

void AssetManager::DecreaseResourceReferenceCount(Asset* _res)
{
    --_res->m_Flags.ReferenceCount;
}

const char* AssetManager::GetCurrentSceneName() const
{
    return m_LoadedAssetsNames.size() ? m_LoadedAssetsNames.end()->m_Str : nullptr;
}

void AssetManager::BuildFastFindNodeVector()
{
    FastFindInfo ffi;
    FillFastFindNodeVector(Scene::SceneInstance, &ffi);
    m_FastFindNodeVector.push_back(ffi);
    m_FastFindNodeVectorSorted = false;
}

void AssetManager::DeleteFastFindNodeVector()
{
    m_FastFindNodeVector.clear();
    m_FastFindNodeVectorSorted = true;
}

void AssetManager::FillFastFindNodeVector(Node* baseNode, FastFindInfo* ffi)
{
    Node* child = baseNode->m_FirstChild;
    while (child)
    {
        String childName(child->GetName());
        //  NOTE: String::Empty() in this tree is inverted (true means
        //  non-empty; see StringsPool.h), so test the length directly:
        //  untaken, every named node fell into the unnamed branch and
        //  was never registered in the fast-find vector.
        if (childName.m_Length == 0)
        {
            EntityType* scriptEntity = child->m_ScriptEntity;

            //  Port guard: a freed/stale ScriptEntity tree (observed
            //  after the MM092 teardown) can be a non-null pointer to
            //  a reused chunk, so even reading ->Parent crashes. Validate
            //  each link against the live DataType registry and bound
            //  the walk; treat an unregistered link as "not a model".
            auto isKnownType = [](const EntityType* t) -> bool {
                if (!t || (uintptr_t)t < 0x1000000 || ((uintptr_t)t & 3) != 0)
                    return false;
                for (DataType* registered : TypesList)
                    if (static_cast<EntityType*>(registered) == t)
                        return true;
                return false;
            };
            for (int walkGuard = 0; scriptEntity && tModel != scriptEntity && walkGuard < 64; ++walkGuard)
            {
                if (!isKnownType(scriptEntity))
                {
                    scriptEntity = nullptr;
                    break;
                }
                scriptEntity = scriptEntity->Parent;
            }

            if (!scriptEntity || !((Model*)child)->m_ModelRes)
            {
                if (child->m_FirstChild)
                    FillFastFindNodeVector(child, ffi);

                child = child->m_NextSibling;
                continue;
            }

            ModelAsset* modelAsset = ((Model*)child)->m_ModelRes.GetAsset<ModelAsset>();
            FileBuffer::ExtractFileName(childName, modelAsset->GetName());
        }
        else
        {
            childName.ToLowerCase();
        }

        const int32_t nameChecksum = Utils::CalcCRC32(childName.m_Str, childName.m_Length);

        FastFindInfo ffiTemp;
        ffiTemp.m_Index = ffi->m_Index;
        ffiTemp.m_Node = child;
        ffiTemp.m_NodeNameCRC = nameChecksum;

        m_FastFindNodeVector.push_back(ffiTemp);
        m_FastFindNodeVectorSorted = false;

        ffi->m_Index++;

        if (child->m_FirstChild)
            FillFastFindNodeVector(child, ffi);

        child = child->m_NextSibling;
    }
}

AllocatorIndex AssetManager::GetAllocatorType() const
{
    if (m_LoadBlocks && m_ActiveBlockId >= NULL)
        return Asset::AllocatorIndexByBlockType(g_AssetManager->m_ActiveBlockId);
    else
        return DEFAULT;
}

int AssetManager::AddAssetReference(Asset* a)
{
    m_HasDanglingEntities = 1;

    if (m_ResourcesInstancesList.size() <= 1)
    {
        unsigned int _ind = m_ResourcesInstancesList.size();
        AddTypesListItemAtPos(a, _ind);

        return _ind;
    }

    unsigned int ind = 0;
    for (unsigned int i = 1; i < m_ResourcesInstancesList.size(); i++)
        if (!m_ResourcesInstancesList[i])
            ind = i;

    if (!ind)
        ind = m_ResourcesInstancesList.size();

    AddTypesListItemAtPos(a, ind);

    return ind;
}

#ifdef INCLUDE_FIXES
void AssetManager::GetPlatformSpecificPath(char* outStr, const char* respath, const char* resext, PlatformId platform)
#else
void AssetManager::GetPlatformSpecificPath(String& outStr, const char* respath, const char* resext, PlatformId platform)
#endif
{
    char buff[1024] = {};

    switch (platform)
    {
    case PlatformId::PC:
        strcpy(buff, "/data_pc");
        break;
    case PlatformId::PS2:
        strcpy(buff, "/data_ps2");
        break;
    case PlatformId::XBOX:
        strcpy(buff, "/data_xbox");
        break;
    }

    String respath_str;
    GetResourcePath(respath_str, respath);
    char res_dir[1024] = {};
    char res_name[128] = {};
    char res_ext[16] = {};
    FileBuffer::ExtractFilePath(respath_str.m_Str, res_dir, res_name, res_ext);

    strcat(buff, res_dir + 5);
    strcat(buff, res_name);

    if (resext && strcmp(resext, ""))
    {
        strcat(buff, ".");
        strcat(buff, resext);
    }

#ifdef INCLUDE_FIXES
    strcpy(outStr, buff);
#else
    outStr = buff;
#endif
}

const char* AssetManager::GetResourcePathSceneRelative(const char* const path)
{
    //  Scene fragment assets instantiated from block records can have
    //  a null path (record offset field never converted); native
    //  crashes the same way if reached, so callers must not rely on
    //  it - but teardown (Scene::Destroy -> GetFragment -> GetName)
    //  reaches it legitimately. Pass null through (String handles it).
    if (!path)
        return path;

    const String& scenename = m_LoadedAssetsNames.back();
    if (strncmp(path, scenename.m_Str, scenename.m_Length))
        if (strstr(scenename.m_Str, "/data/") &&
            strstr(path, "/data/"))
            return path + 5;
        else
            return path;
    else
        return &path[scenename.m_Length];
}

AssetHeaderStruct_t::FingerprintDecoder::FingerprintDecoder()
{
    MESSAGE_CLASS_CREATED(FingerprintDecoder);
}

void AssetHeaderStruct_t::FingerprintDecoder::DecodeFingerprintKey(const char* const privateKey, char* text)
{
    PrepareKey(privateKey);

    const size_t textSize = strlen(text);
    for (size_t i = 0; i < textSize; ++i)
    {
        char ch = text[i];
        DecodeInternal(&ch);
        text[i] = ch;
    }
}

void AssetHeaderStruct_t::FingerprintDecoder::PrepareKey(const char* key)
{
    strcpy(OriginalKey, key);

    _f20 = (uint8_t)key[3] | (((uint8_t)key[2] | (((uint8_t)key[1] | (0x00 | (key[0] << 8))) << 8)) << 8);
    if (!_f20)
        _f20 = 0x13579BDF;

    _f24 = (uint8_t)key[7] | (((uint8_t)key[6] | (((uint8_t)key[5] | ((uint8_t)key[4] << 8)) << 8)) << 8);
    if (!_f24)
        _f24 = 0x2468ACE0;

    _f28 = (uint8_t)key[11] | (((uint8_t)key[10] | (((uint8_t)key[9] | ((uint8_t)key[8] << 8)) << 8)) << 8);
    if (!_f28)
        _f28 = 0xFDB97531;
}

void AssetHeaderStruct_t::FingerprintDecoder::DecodeInternal(char* key)
{
    uint32_t uVar1;
    uint8_t bVar2;
    uint32_t uVar3;
    uint8_t bVar4;
    uint8_t bVar5;
    uint32_t uVar6;
    size_t round;
    uint8_t local_9;
    uint32_t local_8;
    uint32_t local_4;

    uVar6 = _f20;
    local_8 = _f24 & 1;
    local_4 = _f28 & 1;
    local_9 = 0;
    round = 2;
    do
    {
        bVar4 = (uint8_t)local_8;
        if ((uVar6 & 1) == 0)
        {
            uVar3 = uVar6 >> 1 & _f38;
            uVar1 = _f28;
            if ((uVar1 & 1) == 0)
            {
                _f28 = uVar1 >> 1 & _f40;
                local_4 = 0;
            }
            else
            {
                _f28 = (_f34 ^ uVar1) >> 1 | _f4C;
                local_4 = 1;
            }
        }
        else
        {
            uVar1 = _f24;
            uVar3 = (_f2C ^ uVar6) >> 1 | _f44;
            if ((uVar1 & 1) == 0) {
                bVar4 = 0;
                _f24 = uVar1 >> 1 & _f3C;
                local_8 = 0;
            }
            else
            {
                bVar4 = 1;
                _f24 = (_f30 ^ uVar1) >> 1 | _f48;
                local_8 = 1;
            }
        }
        bVar4 = bVar4 ^ (uint8_t)local_4;
        if ((uVar3 & 1) == 0)
        {
            uVar3 = uVar3 >> 1 & _f38;
            uVar1 = _f28;
            if ((uVar1 & 1) == 0) {
                _f28 = uVar1 >> 1 & _f40;
                local_4 = 0;
            }
            else
            {
                _f28 = (_f34 ^ uVar1) >> 1 | _f4C;
                local_4 = 1;
            }
        }
        else
        {
            uVar3 = (_f2C ^ uVar3) >> 1 | _f44;
            uVar1 = _f24;
            if ((uVar1 & 1) == 0) {
                _f24 = uVar1 >> 1 & _f3C;
                local_8 = 0;
            }
            else
            {
                _f24 = (_f30 ^ uVar1) >> 1 | _f48;
                local_8 = 1;
            }
        }
        bVar2 = (uint8_t)local_8 ^ (uint8_t)local_4;
        if ((uVar3 & 1) == 0)
        {
            uVar3 = uVar3 >> 1 & _f38;
            uVar1 = _f28;
            if ((uVar1 & 1) == 0)
            {
                _f28 = uVar1 >> 1 & _f40;
                local_4 = 0;
            }
            else
            {
                _f28 = (_f34 ^ uVar1) >> 1 | _f4C;
                local_4 = 1;
            }
        }
        else
        {
            uVar3 = (_f2C ^ uVar3) >> 1 | _f44;
            uVar1 = _f24;
            if ((uVar1 & 1) == 0)
            {
                _f24 = uVar1 >> 1 & _f3C;
                local_8 = 0;
            }
            else
            {
                _f24 = (_f30 ^ uVar1) >> 1 | _f48;
                local_8 = 1;
            }
        }
        bVar5 = (uint8_t)local_8 ^ (uint8_t)local_4;
        if ((uVar3 & 1) == 0)
        {
            uVar6 = uVar3 >> 1 & _f38;
            uVar1 = _f28;
            if ((uVar1 & 1) == 0)
            {
                _f28 = uVar1 >> 1 & _f40;
                local_4 = 0;
            }
            else
            {
                _f28 = (_f34 ^ uVar1) >> 1 | _f4C;
                local_4 = 1;
            }
        }
        else
        {
            uVar6 = (_f2C ^ uVar3) >> 1 | _f44;
            uVar1 = _f24;
            if ((uVar1 & 1) == 0)
            {
                _f24 = uVar1 >> 1 & _f3C;
                local_8 = 0;
            }
            else
            {
                _f24 = (_f30 ^ uVar1) >> 1 | _f48;
                local_8 = 1;
            }
        }

        local_9 = (uint8_t)local_8 ^ (uint8_t)local_4 | (bVar5 | (bVar2 | (bVar4 | local_9 << 1) << 1) << 1) << 1;
    } while (--round > 0);

    _f20 = uVar6;

    *key ^= local_9;
    if (!*key)
        *key = local_9;
}

Asset* AssetManager::LoadNativeResource(const char* const respath)
{
    if (!respath || !respath[0])
        return nullptr;

    AssetInstance* assinst = AssetInstance::GetAssetInstanceByName(respath);
    if (_A3D7C0 && assinst == TextureAsset::Instance)
    {
        TextureAsset* texass = (TextureAsset*)TextureAsset::Instance->m_Creator();
        if (texass->SetResourcePlaceholder())
        {
            texass->m_ResourceTimestamp = NULL;
            texass->m_Flags.HasPlaceHolder = true;
        }

        texass->SetResourcePath(respath);
        return texass;
    }

    if (!assinst)
        return nullptr;

    String resdir;
    assinst->SetResourcePathAndGetResourcesDir(resdir, respath, Asset::PlatformId::PC);

    if (resdir.Empty())
    {
        Asset* asset = assinst->m_Creator();
        asset->SetResourcePath(respath);
        LoadOriginalVersion(asset);

        return asset;
    }

    return nullptr;
}

void* AssetManager::LoadResourceBlock(FileBuffer* file, int* resbufferptr, unsigned int* resdatasize, unsigned int resblockid)
{
    LogDump::LogA("Loading resource block with ID=%i...\n", resblockid);
    unsigned int timeStart = Timer::GetMilliseconds();

    if (resblockid == 1)
    {
        AssetHeaderStruct_t assetHeaderStruct;

        //  NOTE: ID 1 used for 'map/submap'.
        //      For some reason, these have 'fingerprint' stuff before header. Engine doesn't use them anyway, maybe some editor leftover stuff?
        char keydatabuf[256] = {};
        char filekey[56] = {};

        //  NOTE: this part is ignored.
        for (unsigned int i = 0; i < 36; i++)
            filekey[i] = file->ReadBlock();

        //  NOTE: this reads 255 bytes, but next function will only read this buffer until the point null terminator is found.
        for (unsigned int i = 0; i < 255; i++)
            keydatabuf[i] = file->ReadBlock();

        assetHeaderStruct.FingerprintKey.DecodeFingerprintKey("1E564E3B-D243-4ec5-AFB7", keydatabuf);
        strcpy(m_FingerprintKey, keydatabuf);

        int dummy = NULL;
        file->Read(&dummy, sizeof(dummy));
        file->Read(&field_108, sizeof(field_108));
    }

    unsigned int assettimestamp = NULL;
    file->Read(&assettimestamp, sizeof(assettimestamp));

    if (m_CheckTimestamp && assettimestamp != m_EngineVersionTimestamp)
    {
        LogDump::LogA("Time stamp of engine changed. Ignoring asset block.\n");
        return nullptr;
    }

    if (ChecksumChecked)
    {
        unsigned int dummy = NULL;
        file->Read(&dummy, sizeof(dummy));
        file->Read(&dummy, sizeof(dummy));
    }
    else
    {
        unsigned int checksum = NULL;
        file->Read(&checksum, sizeof(checksum));

        if (GetGlobalPropertyListChecksum() != checksum)
#ifndef INCLUDE_FIXES
            return nullptr;
#else
            LogDump::LogA("Properties checksum mismatch! Asset has %x, engine has %x\n", checksum, GlobalPropertyListChecksum);
#endif

        file->Read(&checksum, sizeof(checksum));
        if (GetGlobalCommandListChecksum() != checksum)
#ifndef INCLUDE_FIXES 
            return nullptr;
#else
            LogDump::LogA("Commands checksum mismatch! Asset has %x, engine has %x\n", checksum, GlobalCommandListChecksum);
#endif

        ChecksumChecked = true;
    }

    unsigned int totalResources = NULL;
    unsigned int resourcesInfoSize = NULL;
    unsigned int maximumAssetSize = NULL;
    char*   resourcesInfoBuffer = nullptr;
    char*   resourceDataBuffer = nullptr;

    file->Read(&totalResources, sizeof(totalResources));
    file->Read(&resourcesInfoSize, sizeof(resourcesInfoSize));
    file->Read(&maximumAssetSize, sizeof(maximumAssetSize));

    const bool trackBlock = Scene::LoadingAssetBlock && g_ProgressBase;
    if (trackBlock)
        g_Progress->BeginPhase(totalResources, __rdtsc());

    *resdatasize = resourcesInfoSize;
    Asset::AllocateResourceForBlockLoad(resourcesInfoSize, (int**)&resourcesInfoBuffer, resbufferptr, resblockid);
    //  The native hierarchy stages block data from the RENDERLIST (BestFit)
    //  arena. BestFitAllocator now has clean best-fit semantics (derived
    //  rewrite, churn-tested in step8_tests; the native split helper
    //  @479290 is a SecuROM VM thunk), so re-enable that path with a
    //  DEFAULT fallback when the 10 MiB arena cannot satisfy the request.
    resourceDataBuffer = (char*)MemoryManager::AllocateByType(RENDERLIST, maximumAssetSize);
    if (!resourceDataBuffer)
        resourceDataBuffer = (char*)MemoryManager::AllocateByType(DEFAULT, maximumAssetSize);
    g_Progress->UpdateProgressTime(NULL, __rdtsc());

    file->SetPosAligned(0);
    file->Read(resourcesInfoBuffer, resourcesInfoSize);
#ifdef PLATFORM_LINUX
    // Asset::Instantiate converts relative pointers in place, so keep a pristine
    // copy for locating record boundaries.
    char* const realBufferBegin = resourcesInfoBuffer;
    std::vector<char> infoSnapshot(resourcesInfoBuffer, resourcesInfoBuffer + resourcesInfoSize);
    const char* const infoBufferBegin = infoSnapshot.data();
    const char* const infoBufferEnd = infoBufferBegin + infoSnapshot.size();
#endif

    std::vector<Asset*> ResList;

    if (totalResources > 0)
        ResList.resize(totalResources);

    time_t fileTimestamp = FileBuffer::GetFileTimestamp(file->GetFileName());
    int* resDataSizeTable = new int[totalResources];

    file->SetPosAligned(0);
    file->Read(resDataSizeTable, totalResources * sizeof(int32_t));

    if (totalResources > 0)
    {
        auto it = ResList.begin();
        for (unsigned int i = totalResources, j = 0; i; i--, j++)
        {
            Timer::GetMilliseconds();

            const uint32_t assetSize = resDataSizeTable[j];
            if (assetSize > 0)
            {
                file->SetPosAligned(0);
                file->Read(resourceDataBuffer, assetSize);
            }

            CompiledAssetInfo compasset(CompiledAssetInfo::tAssetType::THREE, resourcesInfoBuffer, resourceDataBuffer, 0, 2, -1);
            //  Asset::Instantiate is verified against @851510 (type-THREE
            //  vtable fixup, ParseAssetData on the +4 name field,
            //  AddAssetReference, virtual ApplyAssetData), and the
            //  ZERO-type ApplyAssetData/GetAssetSize advance below matches
            //  the native loop at @8759E0. The remaining divergence in this
            //  loop is the Linux-only record-boundary recovery
            //  (AlignToNextAssetRecord below) for records whose ported
            //  ApplyAssetData undersizes the extent; closing that needs the
            //  per-asset size accounting, not this call site.
            Asset::Instantiate(&compasset, (Asset*)resourcesInfoBuffer);

            Asset* currasset = (Asset*)resourcesInfoBuffer;
            *it = currasset;

            CompiledAssetInfo readyasset(CompiledAssetInfo::tAssetType::ZERO, nullptr, nullptr, 0, 2, -1);
            currasset->ApplyAssetData(&readyasset);

            size_t advance = readyasset.GetAssetSize() + AssetInstance::AssetAlignment[0] - 1;
            advance &= ~(static_cast<size_t>(AssetInstance::AssetAlignment[0]) - 1);
#ifdef PLATFORM_LINUX
            const size_t currentOffset = static_cast<size_t>(resourcesInfoBuffer - realBufferBegin);
            const size_t remaining = infoSnapshot.size() - currentOffset;
            const char* record = infoBufferBegin + currentOffset;
            uint32_t kind;
            std::memcpy(&kind, record, sizeof(kind));
            if (kind == 10 && advance == 0)
            {
                const size_t span = LightingRecordSpan(record, remaining);
                const size_t alignment = AssetInstance::AssetAlignment[0];
                advance = (span + alignment - 1) & ~(alignment - 1);
            }
            const char* const computedNext = record + std::min(advance, remaining);
            const char* const nextRecord = AlignToNextAssetRecord(computedNext, infoBufferEnd);
            advance = static_cast<size_t>(nextRecord - infoBufferBegin) - currentOffset;
#endif
            resourcesInfoBuffer += advance;

            currasset->m_ResourceTimestamp = fileTimestamp;
            currasset->m_Flags.ReferenceCount = -1;
            if (trackBlock)
                g_Progress->UpdateProgressTime(1, __rdtsc());

            it++;
        }
    }

    delete[] resDataSizeTable;

    if (totalResources > 0)
    {
        m_AssetsList.resize(totalResources);

        for (unsigned int i = 0; i < totalResources; ++i)
            m_AssetsList[i] = ResList[i];
    }

    LogDump::LogA("Done. Loading %d resource took %.2f secs.\n", totalResources, (Timer::GetMilliseconds() - timeStart) * 0.001f);
    MemoryManager::ReleaseMemory(resourceDataBuffer, false);

    return resourcesInfoBuffer;
}

Entity* AssetManager::FindFirstEntity()
{
    unsigned int nodeid = FindNodeById(0x100000);
    if (nodeid)
        return (m_NodesList[(nodeid >> 20) & 7][nodeid & 0xFF8FFFFF]);
    else
        return nullptr;
}

Entity* AssetManager::FindNextEntity(Entity* node)
{
    //  Rebuild the composite id from the entity's split fields; the decompiled
    //  `m_Id.Id >> 8` truncated the index to block 0 and would loop forever
    //  now that FindNodeById actually searches (native body is packed).
    const unsigned int composite =
        (node->m_Id.Id & 0x7FFF) | ((node->m_Id.BlockId & 7) << 20);
    unsigned int nodeid = FindNodeById(composite);
    if (nodeid)
        return (m_NodesList[(nodeid >> 20) & 7][nodeid & 0xFF8FFFFF]);
    else
        return nullptr;
}

void AssetManager::DestroySceneNodesFrameBuffers(const int)
{
    g_GfxInternal->Render(nullptr, false, -1, -1);
    MemoryManager::AllocatorsList[AllocatorIndex::RENDERLIST]->GetUsedBlocksTotal();
    MemoryManager::AllocatorsList[AllocatorIndex::RENDERLIST]->GetFreeMemory();

    if (Scene::SceneInstance)
    {
        for (Node* child = Scene::SceneInstance->m_FirstChild; child; child = child->m_NextSibling)
        {
            child->DestroyFrameBuffers();
            child->DestroyChildren();
        }
    }

    int alloc = MemoryManager::AllocatorsList[AllocatorIndex::RENDERLIST]->GetUsedBlocksTotal();
    MemoryManager::AllocatorsList[AllocatorIndex::RENDERLIST]->GetFreeMemory();

    if (alloc > 4 && Scene::SceneInstance)
        Scene::SceneInstance->ProfileMemory(0);

    g_GfxInternal->SetRenderBufferIsEmpty(false);
}

AssetManager::RegionCode AssetManager::GetRegion() const
{
    return m_RegionId;
}

String& AssetManager::GetDataPath(String& outstr) const
{
    outstr = "/data/";
    return outstr;
}

Asset* AssetManager::FindFirstLoadedAsset() const
{
    if (m_ResourcesInstancesList.size() <= 1)
        return nullptr;

    for (unsigned int i = 1; i < m_ResourcesInstancesList.size(); ++i)
        if (m_ResourcesInstancesList[i])
            return m_ResourcesInstancesList[i];

    return nullptr;
}

void AssetManager::DestroyTextureAsset(TextureAsset& ass)
{
    ass.DestroyResource();
    m_HasDanglingEntities = 1;
}

Asset* AssetManager::GetNextLoadedAsset(const Asset* a) const
{
    unsigned int i = a->m_GlobalResourceId + 1;
    if (i >= m_ResourcesInstancesList.size())
        return m_ResourcesInstancesList[0];

    for (; i < m_ResourcesInstancesList.size(); ++i)
        if (m_ResourcesInstancesList[i])
            return m_ResourcesInstancesList[i];

    return m_ResourcesInstancesList.empty() ? nullptr : m_ResourcesInstancesList[0];
}

void AssetManager::_878030()
{
    if (!m_LoadBlocks)
        return;

    m_DefragmentatorList.clear();

    Asset* loadedAsset = FindFirstLoadedAsset();
    if (loadedAsset)
    {
        do
        {
            const char* assetPath = (const char*)ALIGN_4BYTES(loadedAsset->m_ResourcePath);
            String loadedAssetName(!assetPath ? nullptr : assetPath);
            loadedAssetName.ToLowerCase();

            const int32_t loadedAssetNameChecksum = Utils::CalcCRC32(loadedAssetName.m_Str, loadedAssetName.m_Length);
            AssetInfo assetInfoTemp;
            assetInfoTemp.m_AssetNameCRC = loadedAssetNameChecksum;
            assetInfoTemp.m_Asset = loadedAsset;

            m_DefragmentatorList.push_back(assetInfoTemp);

            uint32_t nextAssetIndex = loadedAsset->m_GlobalResourceId + 1;
            if (nextAssetIndex >= m_ResourcesInstancesList.size())
            {
                nextAssetIndex = 0;
            }
            else
            {
                Asset** freeAssetPtr = &m_ResourcesInstancesList[nextAssetIndex];
                while (!*freeAssetPtr)
                {
                    nextAssetIndex++;
                    freeAssetPtr++;

                    if (nextAssetIndex >= m_ResourcesInstancesList.size())
                    {
                        nextAssetIndex = 0;
                        break;
                    }
                }
            }

            loadedAsset = m_ResourcesInstancesList[nextAssetIndex];
        } while (loadedAsset);
    }

    //  Sort the defragmentator list by asset-name checksum (helper @879B50).
    std::sort(m_DefragmentatorList.begin(), m_DefragmentatorList.end(),
        [](const AssetInfo& lhs, const AssetInfo& rhs)
        {
            return static_cast<int32_t>(lhs.m_AssetNameCRC) < static_cast<int32_t>(rhs.m_AssetNameCRC);
        });
}

void AssetManager::MakeSpaceForAssetsList()
{
    if (!m_LoadBlocks)
        return;

    m_AssetsList.reserve(1);
}

//  NOTE: @878220 is a SecuROM hook thunk (jmp through the IAT slot at 0x12AE8CC,
//  which resolves at runtime to encrypted code in the .securom section). The real
//  body is not recoverable from the static dump: the code following the thunk is an
//  orphaned fragment with an overwritten prologue that itself calls further
//  SecuROM-wrapped helpers. Keep returning false rather than inventing a loader.
//  Purpose: load a loose compiled asset from disc into a creator-made
//  asset (the LoadNativeResource path, used for load-screen textures).
//  The native body is a SecuROM thunk; the on-disc layout (documented
//  by restools TextureResourceReader and verified against
//  blocks.naz entries) is a 20-byte header [timestamp, structSize,
//  dataSize, isLocalised, localisationLength] + localisation string +
//  asset struct + asset data blob. On Linux this decodes TextureAsset
//  instances: locate the GfxTexture record via the struct+0x28
//  relative offset and decode the blob with CreateFromGfxRecord (the
//  same decoder block-allocated textures use), storing the result in
//  m_Texture_1. Other asset types keep the previous stub behaviour.
bool AssetManager::LoadOriginalVersion(Asset * asset)
{
#ifdef PLATFORM_LINUX
    if (!asset || !asset->m_ResourcePath ||
        asset->GetInstancePtr() != TextureAsset::Instance)
        return false;

    char platformPathBuffer[1024] = {};
    GetPlatformSpecificPath(platformPathBuffer, asset->m_ResourcePath, "texture_pc", AssetManager::PlatformId::PC);
    String platformPath = platformPathBuffer;
    // Intro nodes name source bitmaps. The PC archive puts their compiled
    // counterparts in a generated subdirectory beside the source names.
    if (LoadScreenInfo::IsLoadingLoadScreenTexture)
    {
        std::string generated(platformPathBuffer);
        const auto slash = generated.rfind('/');
        if (slash != std::string::npos)
        {
            generated.insert(slash + 1, "generated/");
            if (FileBuffer::FindFileEverywhere(generated.c_str(), FILE_READ_DATA))
                platformPath = generated.c_str();
        }
    }

    //  Zip entries are registered under lower-cased paths; fall back
    //  to the lower-cased spelling when the authored-case path misses.
    FileBuffer file(platformPath.m_Str, FILE_READ_DATA | 0x20, true);
    FileBuffer* source = &file;
    if (!file.IsFileOpen())
    {
        String lowerPath = platformPath;
        String::ToLowerCase(const_cast<char*>(lowerPath.m_Str));
        source = new FileBuffer(lowerPath.m_Str, FILE_READ_DATA | 0x20, true);
        if (!source->IsFileOpen())
        {
            delete source;
            return false;
        }
    }

    const unsigned int fileSize = source->GetSize();
    if (fileSize < 20)
    {
        if (source != &file)
            delete source;
        return false;
    }

    char* buffer = new char[fileSize];
    source->Read(buffer, fileSize);
    if (source != &file)
        delete source;

    auto wordAt = [&](size_t offset) {
        uint32_t value = 0;
        if (offset + sizeof(value) <= fileSize)
            std::memcpy(&value, buffer + offset, sizeof(value));
        return value;
    };

    const uint32_t structSize = wordAt(4);
    const uint32_t dataSize = wordAt(8);
    const uint32_t localisationLength = wordAt(16);
    const size_t structOffset = 20u + localisationLength;
    const size_t dataOffset = structOffset + structSize;

    bool loaded = false;
    if (structSize >= 0x2C && dataSize > 0 &&
        dataOffset <= fileSize && dataOffset + dataSize <= fileSize)
    {
        const uint8_t* assetStruct =
            reinterpret_cast<const uint8_t*>(buffer + structOffset);
        int32_t gfxRelOffset = 0;
        std::memcpy(&gfxRelOffset, assetStruct + 0x28, sizeof(gfxRelOffset));
        const uint8_t* gfxRecord = assetStruct + 0x28 + gfxRelOffset;
        if (gfxRecord >= assetStruct &&
            gfxRecord + 0x2C <= assetStruct + structSize)
        {
            if (Texture* tex = TextureAsset::CreateFromGfxRecord(
                    gfxRecord,
                    reinterpret_cast<const uint8_t*>(buffer + dataOffset)))
            {
                static_cast<TextureAsset*>(asset)->m_Texture_1 = tex;
                loaded = true;
            }
        }
    }

    delete[] buffer;
    return loaded;
#else
    (void)asset;
    return false;
#endif
}

Asset* AssetManager::FindLoadedAsset(const char* const assetname)
{
    char* assnamelowered = (char*)assetname;
    String::ToLowerCase(assnamelowered);

    if (m_DefragmentatorList.size())
    {
        const unsigned int assnamechecksum = Utils::CalcCRC32(assnamelowered, strlen(assnamelowered));

        std::vector<AssetInfo>::iterator assresult = std::find(m_DefragmentatorList.begin(), m_DefragmentatorList.end(), AssetInfo{ assnamechecksum, nullptr });
        if (assresult != m_DefragmentatorList.end() && assnamechecksum == assresult->m_AssetNameCRC && strcasecmp(assnamelowered, assresult->m_Asset->m_ResourcePath) == 0)
            return assresult->m_Asset;
        else
            return nullptr;
    }

    for (Asset* ass : m_ResourcesInstancesList)
    {
        if (ass && ass->m_ResourcePath && strcasecmp(assnamelowered, ass->m_ResourcePath) == 0)
            return ass;
    }

    return nullptr;
}

void AssetManager::InstantiateAssetsAndClearAssetsList()
{
    for (unsigned int i = 0; i < m_AssetsList.size(); ++i)
    {
        CompiledAssetInfo cmpassinf(CompiledAssetInfo::tAssetType::FOUR, (char*)m_AssetsList[i], nullptr, NULL, NULL, -1);
        Asset::Instantiate(&cmpassinf, m_AssetsList[i]);
    }

    m_AssetsList.clear();
}

Node* AssetManager::FindEntityById(const int id)
{
    const Entity::EntityId idValue = *(const Entity::EntityId*)&id;

    int blockId = idValue.BlockId;
    if (blockId == 0)
        if (m_ActiveBlockId == -1)
            blockId = 0;
        else
            blockId = m_ActiveBlockId;
    else
        blockId -= 1;

    int foundBlockId = -1;
    unsigned int foundEntIndex = 0;
    if (m_EntityIdsMap)
    {
        auto foundEntityRef = m_EntityIdsMap->find(id);
        if (foundEntityRef != m_EntityIdsMap->end())
        {
            //  The map stores fragment node id -> engine entity id; resolve the
            //  mapped id, not the fragment-side key.
            const int mappedId = foundEntityRef->second;
            unsigned int foundEntIndex = mappedId & 0xFF8FFFFF;
            int mappedBlockId = ((mappedId >> 20) & 7) - 1;
            if (mappedBlockId < 0 || mappedBlockId >= 6)
                return 0;
            auto& entList = m_NodesList[mappedBlockId];

            if (foundEntIndex <= 0 || foundEntIndex >= entList.size())
                return 0;
            else
                return (Node*)entList[foundEntIndex];
        }
    }

    foundEntIndex = id & 0xFF8FFFFF;
    foundBlockId = ((id >> 20) & 7) - 1;
    //  Fragment-local ids not present in m_EntityIdsMap have a zero
    //  block field and cannot resolve directly; return not-found
    //  instead of indexing m_NodesList[-1] (or [6] for block field 7).
    if (foundBlockId < 0 || foundBlockId >= 6)
        return 0;
    auto& entList = m_NodesList[foundBlockId];

    if (foundEntIndex <= 0 || foundEntIndex >= entList.size())
        return 0;
    else
        return (Node*)entList[foundEntIndex];
}

void AssetManager::_8794B0(const char* const respath)
{
    DestroyDanglingAssets(nullptr, nullptr);

    String resourcePath(respath);
    resourcePath.ToLowerCase();

    for (unsigned int i = 0; i < 3; ++i)
    {
        if (m_ResourcesInstancesList.size() <= 1)
            return;

        unsigned int occupiedAssetIndex = 1;
        while (!m_ResourcesInstancesList[occupiedAssetIndex++])
            if (occupiedAssetIndex >= m_ResourcesInstancesList.size())
                return;

        if (!occupiedAssetIndex || !m_ResourcesInstancesList[occupiedAssetIndex])
            return;

        bool assetLoaded = false;
        do
        {
            if (!resourcePath.Empty())
            {
                String currentResourcePath(m_ResourcesInstancesList[occupiedAssetIndex]->m_ResourcePath);
                currentResourcePath.ToLowerCase();

                if (!strstr(currentResourcePath.m_Str, resourcePath.m_Str))
                {
                    if ((size_t)(m_ResourcesInstancesList[occupiedAssetIndex]->m_GlobalResourceId + 1) < m_ResourcesInstancesList.size())
                    {
                        while (!m_ResourcesInstancesList[occupiedAssetIndex++])
                            if (occupiedAssetIndex >= m_ResourcesInstancesList.size())
                                occupiedAssetIndex = 0;
                    }
                    else
                        occupiedAssetIndex = 0;

                    continue;
                }
            }

            if (LoadOriginalVersion(m_ResourcesInstancesList[occupiedAssetIndex]))
                assetLoaded = true;

            if ((size_t)(m_ResourcesInstancesList[occupiedAssetIndex]->m_GlobalResourceId + 1) < m_ResourcesInstancesList.size())
            {
                while (!m_ResourcesInstancesList[occupiedAssetIndex++])
                    if (occupiedAssetIndex >= m_ResourcesInstancesList.size())
                        occupiedAssetIndex = 0;
            }
            else
                occupiedAssetIndex = 0;
        } while (m_ResourcesInstancesList[occupiedAssetIndex]);

        if (!assetLoaded)
            return;
    }
}

void AssetManager::DestroyDanglingAssets(const char* const resourceBufferDataBegin, const char* const resourceBufferDataEnd)
{
    if (m_ResourcesInstancesList.size() <= 1)
        return;

    //  Native @875910 (observed): scans are bounded by the list count
    //  before every read; the inner loop ends when the index reaches
    //  the count, then the outer pass repeats while anything was
    //  destroyed. (The previous do/while(occupiedAssetIndex) form
    //  read one past the end when the scan exhausted the list.)
    bool danglingAssetFound;
    do
    {
        danglingAssetFound = false;
        unsigned int occupiedAssetIndex = 1;
        while (occupiedAssetIndex < m_ResourcesInstancesList.size() &&
               !m_ResourcesInstancesList[occupiedAssetIndex])
            occupiedAssetIndex++;

        if (occupiedAssetIndex >= m_ResourcesInstancesList.size())
            return;

        do
        {
            Asset* assetRef = m_ResourcesInstancesList[occupiedAssetIndex];
            if (!assetRef->m_Flags.ReferenceCount &&
                (!resourceBufferDataBegin || (char*)assetRef >= resourceBufferDataBegin) &&
                (!resourceBufferDataEnd || (char*)assetRef < resourceBufferDataEnd))
            {
                assetRef->DestroyResource();
                m_HasDanglingEntities = true;
                Asset::Destroy(assetRef);
                danglingAssetFound = true;
            }

            ++occupiedAssetIndex;
            while (occupiedAssetIndex < m_ResourcesInstancesList.size() &&
                   !m_ResourcesInstancesList[occupiedAssetIndex])
                occupiedAssetIndex++;
        } while (occupiedAssetIndex < m_ResourcesInstancesList.size());
    } while (danglingAssetFound);
}

void AssetManager::AddTypesListItemAtPos(Asset* element, unsigned int index)
{
    if (index >= m_ResourcesInstancesList.size())
        m_ResourcesInstancesList.resize(index + 1, nullptr);
    m_ResourcesInstancesList[index] = element;
    m_HasDanglingEntities = 1;
}

unsigned int AssetManager::FindNodeById(uint32_t id)
{
    //  Native @0x875570: decode the block as ((id >> 20) & 7) - 1 and start at
    //  (id & 0xFF8FFFFF) + 1, returning the first occupied slot at or after
    //  that index. If the block has no occupied slot left, continue with the
    //  next block from index 1. Blocks are 0..5; a block field of 0 decodes to
    //  -1 and is skipped. The composite id returned is
    //  ((block + 1) << 20) | index, matching AddEntity.
    int block = static_cast<int>((id >> 20) & 7) - 1;
    unsigned int index = (id & 0xFF8FFFFF) + 1;

    for (; block < 6; ++block, index = 1)
    {
        if (block < 0)
            continue;

        const std::vector<Entity*>& nodes = m_NodesList[block];
        for (; index < nodes.size(); ++index)
        {
            if (nodes[index])
                return (static_cast<unsigned int>(block + 1) << 20) | index;
        }
    }

    return NULL;
}

AssetManager::AssetManager(bool loadBlocks)
{
    MESSAGE_CLASS_CREATED(AssetManager);

    m_Defragmentator = MemoryManager::GetDefragmentator(DEFRAGMENTING);
    m_LoadBlocks = loadBlocks;

    g_AssetManager = this;

    m_NodesList[0].resize(11200);
    m_NodesList[1].resize(4100);
    m_NodesList[2].resize(6000);
    m_NodesList[3].resize(2800);
    m_NodesList[5].resize(100);

    m_NodesInNodeList[0] = 1;
    m_NodesInNodeList[1] = 1;
    m_NodesInNodeList[2] = 1;
    m_NodesInNodeList[3] = 1;
    m_NodesInNodeList[4] = 1;
    m_NodesInNodeList[5] = 1;
    m_HasDanglingEntities = NULL;
    m_RegionId = REGION_NOT_SET;
    m_ResourcesInstancesList.reserve(1);
    m_FragmentMainNodeId = NULL;
    m_BlocksUnloaded = NULL;
    m_EntityIdsMap = nullptr;
    m_CheckTimestamp = false;
    m_EngineVersionTimestamp = NULL;
    m_ActiveBlockId = -1;
    field_108 = 2;
}

AssetManager::~AssetManager()
{
    MESSAGE_CLASS_DESTROYED(AssetManager);

    Asset* assetRef = FindFirstLoadedAsset();
    if (assetRef)
    {
        unsigned int assetIndex = 0;
        do
        {
            if ((size_t)(assetRef->m_GlobalResourceId + 1) < m_ResourcesInstancesList.size())
            {
                while (!m_ResourcesInstancesList[assetIndex++])
                    if (assetIndex >= m_ResourcesInstancesList.size())
                        assetIndex = 0;
            }

            if (assetRef->m_ResourceTimestamp > 0)
            {
                assetRef->DestroyResource();
                m_HasDanglingEntities = true;
            }

            Asset::Destroy(assetRef);
            assetRef = m_ResourcesInstancesList[assetIndex];
        } while (assetRef);
    }

    g_AssetManager = nullptr;

    m_AssetsList.clear();
    m_LoadedAssetsNames.clear();
    m_ResourcesInstancesList.clear();

    for (unsigned int i = 0; i < 6; i++)
        m_NodesList[i].clear();

    m_FastFindNodeVector.clear();
    m_FastFindNodeVectorSorted = true;
}

void AssetManager::AddLoadedAssetName(const char* assetName)
{
    String sceneDir;
    FileBuffer::ExtractFileDir(sceneDir, assetName);

    if (sceneDir.m_Length > 0 && sceneDir.m_Str[sceneDir.m_Length - 1] != '/')
        sceneDir.Append("/");

    m_LoadedAssetsNames.push_back(sceneDir);
}

const char* const AssetManager::GetLastLoadedAssetName() const
{
    return m_LoadedAssetsNames.size() ? m_LoadedAssetsNames[m_LoadedAssetsNames.size() - 1].m_Str : nullptr;
}

unsigned int AssetManager::FindFirstLoadedAsset(unsigned int startIndex) const
{ 
    unsigned int nextIndex = startIndex + 1;
    if (nextIndex >= m_ResourcesInstancesList.size())
        return 0;

    for (const Asset* res = m_ResourcesInstancesList[nextIndex]; !res; res++)
        if (++nextIndex >= m_ResourcesInstancesList.size())
            return 0;

    return nextIndex;
}

unsigned int AssetManager::AddEntity(Entity* ent)
{
    unsigned int listind = m_ActiveBlockId == -1 ? 0 : m_ActiveBlockId;
    unsigned int listcap;

    if (m_FragmentMainNodeId)
    {
        listcap = m_FragmentMainNodeId;
        m_FragmentMainNodeId = NULL;
    }
    else
        listcap = m_NodesInNodeList[listind];
    listcap = listcap & 0xFF8FFFFF;

    if (listcap >= m_NodesList[listind].size())
    {
        LogDump::LogA("Warning: vEntity[%d] is grown to size %d. Please adjust reserve() calls.\n", listind, listcap);
        m_NodesList[listind].resize(listcap + 1);
    }

    // The id returned to the entity encodes listcap, so the entity must live
    // at that index (the vector is pre-sized/reserved, not appended to).
    m_NodesList[listind][listcap] = ent;
    m_NodesInNodeList[listind]++;

    return listcap | ((listind + 1) << 20);
}

void AssetManager::SetRegion(RegionCode id)
{
    m_RegionId = id;
}

CompiledAssetInfo::CompiledAssetInfo(const tAssetType assettype, const char* assetinstanceinfo, const char* assetdata, const int alignment, const int a5, const int a6)
{
    MESSAGE_CLASS_CREATED(CompiledAssetInfo);

    AssetType = assettype;
    InstanceDataSize = 0;
    DataSize = 0;
    AlignmentIndex = alignment;

    AssetDataPtr = (char*)assetdata;
    DataStartPtr = (char*)assetdata;
    AssetInstanceDataPtr = (char*)assetinstanceinfo;
    HeaderDataStartPtr = (char*)assetinstanceinfo;

    _f30 = a6;
    _f34 = a5 & 1;
    _f35 = (a5 & 2) != 0;
}

void CompiledAssetInfo::ParseInfo(const uint8_t** assetPtr, CompiledAssetInfo** assetBufferPtr, const size_t assetClassSize, const int32_t a4, const int32_t a5)
{
    if (_f30 == -1 || a5 != -1 && _f30 == a5)
    {
        if (*assetPtr)
        {
            switch (AssetType)
            {
            case ZERO:
                IncreaseSize(assetClassSize, a4, -1);
                *assetBufferPtr = (CompiledAssetInfo*)*assetPtr;
                break;
            case ONE:
                memcpy(GetDataPtr(a4), *assetPtr, assetClassSize);
                *assetBufferPtr = (CompiledAssetInfo*)GetDataPtr(a4);
                IncreaseBufferPtr(assetClassSize, a4, -1);
                break;
            case TWO:
                *assetBufferPtr = (CompiledAssetInfo*)*assetPtr;
                RememberBufferPosition(assetPtr, a4);
                break;
            case THREE:
                OffsetToPtr(assetPtr, (tOffsetType)a4);
                *assetBufferPtr = (CompiledAssetInfo*)*assetPtr;
                break;
            case FOUR:
                *assetBufferPtr = (CompiledAssetInfo*)*assetPtr;
                break;
            default:
                return;
            }
        }
        else
        {
            *assetBufferPtr = nullptr;
        }
    }
    else
    {
        *assetBufferPtr = (CompiledAssetInfo*)*assetPtr;
    }
}

// @406AB0 (not ported; census 2026-12-10): CompiledAssetInfo
// thiscall (this, uint32_t* srcSlot, uint32_t* dstSlot, flags,
// filter), ret 0x10, bounds 0x406AB0-0x406CF7, switch table
// @0x406CFC cases 0..4 -> 406B5C/406BD3/406CAD/406CC1/406CDB
// (dwords read from the image). Entry calls the empty stub
// 0x40CB80(0,4) (ret 8), then the gate: _f30 == -1 or
// _f30 == filter -> switch; else the move path @0x406AD8
// (0x4069F0-free the tagged dest when the aligned slot words
// differ, *dstSlot = *srcSlot, *srcSlot &= ~3; equal slots
// return at once). Switch zero path @0x406B13: *srcSlot
// aligned == 0 -> clear *dstSlot (0x4069F0-free if tagged).
// Case 0: temp ZERO via 0x40CCD0 (flags =
// (_f35?2:0)|(_f34?1:0), -1), 0x4063C0(*srcSlot&~3, &temp),
// Instance/DataSize += temp sizes (0x40CB00/0x40CB10),
// 0x406A50(dstSlot, srcSlot), 0x406300(&temp). Case 1:
// *dstSlot &= ~3, temp0 ZERO + temp1 ONE (this's
// AssetInstanceDataPtr/AssetDataPtr, flags = _f35?2:0),
// 0x4063C0 x2, GetDataPtr (0x4062E0, flags) stored via
// 0x406A80(dstSlot, ...), ptr/size accumulate into
// +0x20/+0x24, 0x406300 x2. Case 2: RememberBufferPosition
// (0x40CDA0) then common. Case 3: OffsetToPtr (0x40CB20),
// *srcSlot = (*srcSlot&~2)|2, then common. Case 4/common
// @0x406CDB: 0x4063C0(*srcSlot&~3, this),
// 0x406A50(dstSlot, srcSlot). Callees with repo ports:
// 0x4069F0/0x4069C0 (FragmentInfo tagged-tree free), 0x406300
// (temp vector-buffer free; repo temp dtor equivalent),
// 0x4062E0/0x40CB00/0x40CB10/0x40CDA0/0x40CB20/0x40CCD0 above.
// Blockers -- three SecuROM VM thunks whose bodies do not
// decode:
// 0x4063C0 (jmp *[0x12B0258] = 0x0131A190; sole callers are
// the four @0x406AB0 sites) -- its plaintext continuation
// @0x4063D0 DOES decode as a tail: [this+0x94] bit 0x200
// (Has2DEmitter in the m_Flags dword at ParticleSystemInfo+
// 0x34) := stack-arg byte bit 0 (movzbl [esp+4], xor/and
// 0x200 idiom), ecx += 0x60, push fake ret 0x406406
// (ret 4), tail-jmp 0x4250C0. Cf. the plaintext twin
// @0x8E6CC0 (bit 0x100 idiom, ecx += 0x60, call 0x4250C0,
// ret 4) among the ParticleSystem flag setters: `this` is a
// record with ParticleSystemInfo embedded at +0x60
// (ParticleSystem::m_Properties; normal 0x4250C0 calls do
// lea ecx,[esi+0x60]), so *srcSlot points at a
// ParticleSystem-shaped instance. But @0x406AB0 passes a
// CompiledAssetInfo* (&temp / this) as the stack arg, so the
// bool at [esp+4] on resume is a transform of that pointer
// computed inside the encrypted VM body -- not determinable.
// 0x406A50 (jmp *[0x12AFB40] = 0x013156B0): continuation
// @0x406A56 is an anti-tamper stub (edx = ~[0x12AE2E0] ^
// *[0x8730F4], deref, jmp to mid-Proc_74B760 @0x74B854 --
// that block runs on Proc_74B760's frame/registers, a
// shared-fragment decoy). 0x406A80 (jmp *[0x12B018C] =
// 0x01317790): continuation @0x406A86 (ror edi by a byte from
// [0x8579DE], xchg with saved edi, jmp 0x96A0B1) lands in an
// unrelated mid-function fragment -- likewise a decoy.
// Call-site context suggests slot stores (406A50(dst, src),
// 406A80(dst, GetDataPtr result); the only other 0x406A80
// caller is @0x4066C2) but that is inference, not body
// disasm, so @0x406AB0 is not ported; its only VM-free path
// is the move path (taken iff filter == -1 && _f30 != -1),
// and porting that alone would guess the state machine.
// External callers: the @0x8FFC10 continuation tail-jmp
// (@0x8FFC93) and Helper_745DA0's callback (see
// master_control_load_ctrl.h for the this-binding census).
// 0x4250C0 (ParticleSystemInfo::CalculateEmitterLength;
// empty repo stub in ParticleSystem.cpp) DOES decode
// standalone: bounds 0x4250C0-0x425124 (ret; int3 pad to
// 0x425130), entry jmp *[0x12AE8EC] = 0x012F9F00, plaintext
// body from @0x4250CD -- if ((*(uint32_t*)(this+0x10) &
// 0xFFF00) == 0 || !m_Flags.Is3D (bit 0x100 at +0x34) ||
// m_Flags.Has2DEmitter (bit 0x200)) then
// m_EmitterLength (+0x2C) = FLT_MAX bits [0x9B3B78] =
// 0x7F7FFFFF; else m_EmitterLength = ratio^2 with
// ratio = CharToFloatLimited(m_EmitterRadius /*char +0x2B*/,
// 100.f) / ((float)m_EmitterFadeThreshold /*char +0x2A*/ *
// [0x9B3B7C] = 0x3B4D9A67 = 0.8f/255). Its port belongs in
// ParticleSystem.cpp, outside this file's slice.

// Second census (2026-12-10, call-site pass): all four
// 0x4063C0 sites in @406AB0 push exactly one stack arg, a
// CompiledAssetInfo* -- case0 @406B92: lea edx,[esp+0x10]
// (&temp0, post-ctor) pushed @406B8E; case1 @406C08: lea
// edx,[esp+0x14] (&temp0) pushed @406C04; case1 @406C53: lea
// ecx,[esp+0x4C] (&temp1) pushed @406C4D; common @406CDF:
// push esi (this) @406CDE -- with ecx = *srcSlot & ~3 at every
// site (@406B88/@406BFE/@406C4E, common via @406B1B/@406CBD/
// @406CD1). No immediate, no _f34/_f35 field byte, and no
// flags/filter arg of @406AB0 is pushed. The bool consumed
// at @4063D0 (byte [esp+4] bit0 -> [ecx+0x94] bit0x200) thus
// comes from the encrypted VM body (slot [0x12B0258] =
// 0x0131A190; entry jmp @4063C0, resume @4063D0), which must
// dereference that pointer: it also fills the temp's
// Instance/DataSize (+0x04/+0x08), since case0 (@406B97/
// @406BAC) and case1 (@406C0D onward) accumulate
// GetAssetSize/GetDataSize (0x40CB00/0x40CB10) from a temp
// whose ctor zeroed +0x04/+0x08 (@40CCDE/@40CCE1) with no
// other writer between ctor and query. Stack neutrality
// forces the resume frame shape (the fragment's ret 4
// @406406 must land on the caller's retaddr with no caller
// esp cleanup at any site, so resume esp == entry esp, as
// with @8FFC10's identity frame), but not the arg-slot
// content VM-side: which field (or computed local) becomes
// the bool, and the size fill, live in that VM body and are
// not statically decodable. @4063C0 therefore stays blocked;
// no tail-only helper is ported (it would guess the
// transform and omit the fill). Layout: native
// CompiledAssetInfo is 0x38 bytes per the ctor @40CCD0 store
// map (AssetType +0x00, sizes +0x04/+0x08 zeroed, AlignmentIndex
// +0x0C, DataPositionBuffer at +0x10 -- ctor zeroes
// +0x10/+0x14/+0x18 and stores 0x8B00 at +0x1C -- ptrs
// +0x20/+0x24/+0x28/+0x2C, _f30 +0x30, _f34 +0x34, _f35
// +0x35), so [ecx+0x94] is no CompiledAssetInfo field; with
// ecx += 0x60 before the @4250C0 tail-jmp it is
// ParticleSystem::m_Properties (ParticleSystemInfo at +0x60;
// m_Flags dword at +0x34 of it, bit0x200 = Has2DEmitter --
// cf. the plaintext SetIs3D twin @8E6CC0: bit0x100 stored to
// [ecx+0x34] after ecx += 0x60, call @4250C0, ret 4).
// Helper_745DA0 second pass: the continuation prologue
// @745DB0-@745DDE has no 0x40CCD0 call (sub/push/mov, the
// ParseInfo arg pushes, mov esi,ecx, then the jmp to
// @85AE90), so no temp CompiledAssetInfo is built there.
// Frames recomputed from both callers (@74B4CD: ecx =
// *(*esi) = pBlock, lea edx,&buf, push edx, push edi =
// thread, [esp+0x28] = ecx, call @74B4E1, add esp,8; @74BAB8
// in Proc_74B760: ecx = *(edi_elem), lea edx,&buf, push edx,
// push esi = thread, call @74BACA, add esp,8) plus the ret-4
// epilogue @745E23 force resume esp = entry-4 with
// edi = [resume+4] from the VM-built frame (contrast
// @8FFC10: one pushed arg, no caller cleanup, identity
// frame, edi = that arg). Thread, &buf, pBlock and the
// retaddr all start with a vtable/pointer/code word > 4, so
// none is a valid CompiledAssetInfo* for ParseInfo (its
// default would leave the output slot 0 and @406AB0 would
// deref a null dstSlot on the move path); the inserted
// slot's content stays VM-only (slot [0x12B07F8] =
// 0x013152C0) -- Helper_745DA0's binding remains blocked.

//  Modelled SecuROM VM callees of _406AB0 (runtime captures
//  dbg_tod15/tod16, 2026-12-12; see the census above):
//  _4063C0's VM body parses the source asset data into the
//  target CompiledAssetInfo, filling its Instance/DataSize
//  exactly as ParseAssetData accumulates them (case0 temp:
//  DataSize filled 868/11116/... from ctor-zero, Instance
//  stayed 0; common-path this sizes unchanged). The @4063D0
//  continuation (ParticleSystem flag toggle +
//  CalculateEmitterLength) never fires for CompiledAssetInfo
//  args (0 hits at 4063D0 in tod16 vs 1172 ParticleSystem
//  hits in tod15), so no toggle is modelled here.
//  _406A50 has no observable slot effect (18 tod16
//  entry/post pairs: *dstSlot/*srcSlot identical), modelled
//  as a no-op. _406A80 is the dst slot store (case 1 only;
//  unexercised in captures, modelled from its call site).
namespace
{
    void Vm4063C0Parse(const uint32_t srcWord, CompiledAssetInfo& cai)
    {
        const uint8_t* dp = (const uint8_t*)(uintptr_t)(srcWord & ~3u);
        int dummy = 0;
        const int flags = (cai._f35 ? 2 : 0) | (cai._f34 ? 1 : 0);
        cai.ParseAssetData(&dp, &dummy, flags, -1);
    }

    void Vm406A50(uint32_t*, uint32_t*)
    {
    }

    //  FragmentInfo::_4069F0/_4069C0 tagged-tree free on a raw
    //  slot word (FragmentInfo is private to FragmentAsset;
    //  field_0 is the slot's first word, as at the native
    //  ecx = dstSlot call sites).
    void FreeTaggedTree4069F0(uint32_t* slot)
    {
        const uint32_t field0 = *slot;
        if (field0 && (field0 & 1) == 0)
        {
            if ((field0 & ~3u) != 0 && (field0 & 2) != 0)
            {
                uint32_t* const fi = (uint32_t*)(uintptr_t)(field0 & ~3u);
                const uint32_t unk = fi[2];
                if (!unk || (unk & 1) != 0)
                    MemoryManager::ReleaseMemory((void*)(uintptr_t)(unk & ~3u), false);
                FreeTaggedTree4069F0(fi);
            }
        }
        else
        {
            uint32_t* const fi = (uint32_t*)(uintptr_t)(field0 & ~3u);
            if (!fi)
                return;
            const uint32_t unk = *(uint32_t*)(uintptr_t)(field0 + 8);
            if (!unk || (unk & 1) != 0)
                MemoryManager::ReleaseMemory((void*)(uintptr_t)(unk & ~3u), false);
            FreeTaggedTree4069F0(fi);
            MemoryManager::ReleaseMemory(fi, false);
        }
    }
}

//  @406AB0: CompiledAssetInfo thiscall (this, srcSlot, dstSlot,
//  flags, filter), ret 0x10. Purpose: copy/convert the tagged
//  asset word at *srcSlot into *dstSlot according to this
//  info's AssetType, accumulating parsed sizes into this.
//  Runs from Helper_745DA0's callback (load_ctrl blockload)
//  and the AssetManager parse loop (@8FFC9C). Entry calls the
//  empty stub 40CB80(4,0) (omitted). Gate: _f30 == -1 or
//  _f30 == filter -> switch; else the move path. Switch zero
//  path (*srcSlot aligned == 0) clears *dstSlot (tagged-tree
//  free when nonzero). Cases: 0 temp ZERO parse + accumulate
//  + 406A50; 1 temp0 ZERO + temp1 ONE parses, GetDataPtr
//  stored via 406A80, temp0 sizes added to this ptrs; 2
//  RememberBufferPosition then common; 3 OffsetToPtr,
//  *srcSlot = (*srcSlot & ~2) | 2, then common; 4/common:
//  4063C0 parse into this + 406A50. Temp vector buffers are
//  RAII-freed here (native 406300).
void CompiledAssetInfo::_406AB0(uint32_t* srcSlot, uint32_t* dstSlot, int flags, int filter)
{
    if (_f30 == -1 || filter != -1 && _f30 == filter)
    {
        if ((*srcSlot & ~3u) == 0)
        {
            if ((*dstSlot & ~3u) != 0)
                FreeTaggedTree4069F0(dstSlot);
            *dstSlot = 0;
            return;
        }
        switch (AssetType)
        {
        case ZERO:
        {
            CompiledAssetInfo temp(ZERO, nullptr, nullptr, AlignmentIndex,
                                   (_f35 ? 2 : 0) | (_f34 ? 1 : 0), -1);
            Vm4063C0Parse(*srcSlot, temp);
            InstanceDataSize += temp.GetAssetSize();
            DataSize += (int)temp.GetDataSize();
            Vm406A50(dstSlot, srcSlot);
            break;
        }
        case ONE:
        {
            *dstSlot &= ~3u;
            CompiledAssetInfo temp0(ZERO, nullptr, nullptr, AlignmentIndex,
                                    (_f35 ? 2 : 0) | (_f34 ? 1 : 0), -1);
            Vm4063C0Parse(*srcSlot, temp0);
            const int instSize = temp0.GetAssetSize();
            const size_t dataSize = temp0.GetDataSize();
            CompiledAssetInfo temp1(ONE, AssetInstanceDataPtr, AssetDataPtr, AlignmentIndex,
                                    (_f35 ? 2 : 0), -1);
            Vm4063C0Parse(*srcSlot, temp1);
            *dstSlot &= ~3u;
            *dstSlot = (uint32_t)(uintptr_t)GetDataPtr(flags); // 406A80 slot store
            *dstSlot &= ~3u;
            AssetDataPtr += dataSize;
            AssetInstanceDataPtr += instSize;
            break;
        }
        case TWO:
            RememberBufferPosition((const uint8_t**)srcSlot, flags);
            goto common;
        case THREE:
            OffsetToPtr((const uint8_t**)srcSlot, (tOffsetType)flags);
            *srcSlot = (*srcSlot & ~2u) | 2u;
            goto common;
        case FOUR:
            goto common;
        default:
            return;
        common:
            Vm4063C0Parse(*srcSlot, *this);
            Vm406A50(dstSlot, srcSlot);
        }
    }
    else if (dstSlot != srcSlot)
    {
        if (((*srcSlot ^ *dstSlot) & ~3u) != 0)
            FreeTaggedTree4069F0(dstSlot);
        *dstSlot = *srcSlot;
        *srcSlot &= ~3u;
    }
}

void CompiledAssetInfo::ParseAssetData(const uint8_t** assetdataptr, int* dataptr, int flags, int a4)
{
    if (_f30 != -1 || a4 != -1 && _f30 != a4)
        return;

    switch (AssetType)
    {
    //  READ_SIZED_INCREASE_BUFFER_SIZE
    case ZERO:
    {
        if (_f30 != -1)
            break;

        size_t slen = ALIGN_4BYTES(*assetdataptr) ? strlen((const char*)ALIGN_4BYTES(*assetdataptr)) + 1 : NULL;
        slen = ALIGN_4BYTES(slen + 3);
        if ((flags & 2) != 0)
            DataSize += slen;
        else
            InstanceDataSize += slen;
        break;
    }
    //  READ_SIZED_BUFFER_AND_ADVANCE
    case ONE:
    {
        if (!ALIGN_4BYTES(*assetdataptr))
            break;

        size_t slen = ALIGN_4BYTES((strlen((const char*)ALIGN_4BYTES(*assetdataptr)) + 4));
        *dataptr = ALIGN_4BYTES(*dataptr);

        memcpy(GetDataPtr(flags), (const void*)ALIGN_4BYTES(*assetdataptr), slen);
        *dataptr = ALIGN_4BYTES(*dataptr);
        *dataptr = (int)GetDataPtr(flags);
        *dataptr = ALIGN_4BYTES(*dataptr);

        if (_f30 == -1)
            if (flags & 2)
                AssetDataPtr += ALIGN_4BYTES(slen + 3);
            else
                AssetInstanceDataPtr += ALIGN_4BYTES(slen + 3);
        break;
    }
    //  REMEMBER_POSITION
    case TWO:
        if (ALIGN_4BYTES(*assetdataptr))
            RememberBufferPosition(assetdataptr, flags);
        break;
    //  CONVERT_OFFSET_POINTER
    case THREE:
        OffsetToPtr(assetdataptr, (tOffsetType)flags);
        *assetdataptr = (uint8_t*)ALIGN_4BYTES(*assetdataptr);
        break;
    default:
        break;
    }
}

int CompiledAssetInfo::GetAssetSize() const
{
    return InstanceDataSize;
}

void CompiledAssetInfo::AlignDataOrSize(unsigned int alignment, unsigned char flags, int a3)
{
    if (_f30 == -1 || a3 != -1 && _f30 == a3)
    {
        switch (AssetType)
        {
        case ZERO:
            if ((a3 & 2) != 0)
                DataSize = ALIGN_4BYTES( ((~(alignment - 1) & (alignment + DataSize - 1)) + 3) );
            else
                InstanceDataSize = ALIGN_4BYTES( ((~(alignment - 1) & (InstanceDataSize + alignment - 1)) + 3) );
            break;
        case ONE:
            if ((a3 & 2) != 0)
                AssetDataPtr = (char*)ALIGN_4BYTES( ((~(alignment - 1) & (unsigned int)&AssetDataPtr[alignment - 1]) + 3) );
            else
                AssetInstanceDataPtr = (char*)ALIGN_4BYTES( ((~(alignment - 1) & (unsigned int)&AssetInstanceDataPtr[alignment - 1]) + 3) );
            break;
        default:
            break;
        }
    }
}

/// <summary>
/// Convert a number pointed to by a 'dataptr' pointer into an actual data pointer. The 'flags' decides what number that is - an absolute offset, offset from header, etc.
/// </summary>
/// <param name="dataptr">A pointer to a pointer that has an actual 'data' to be converted into a pointer</param>
/// <param name="flags">One of 'tOffsetType' enum value, see enum description</param>
void CompiledAssetInfo::OffsetToPtr(const uint8_t** dataptr, tOffsetType flags) const
{
    if ((flags & 1) == 0)
    {
        if (*dataptr)
        {
            if ((uint32_t)*dataptr == (uint32_t)0x80000000)
                *dataptr = NULL;

            const uint8_t* actualData = (*dataptr + (uint32_t)dataptr);
            *dataptr = actualData;

            if ((flags & 2) != 0)
            {
                if ((flags & 4) == 0)
                    *dataptr = &actualData[DataStartPtr - HeaderDataStartPtr];
            }
            else
                if ((flags & 4) != 0)
                    *dataptr = &actualData[HeaderDataStartPtr - DataStartPtr];
        }
    }
}

void CompiledAssetInfo::_85E160(uint8_t** dataptr, uint8_t** a2, uint32_t flags, uint32_t a4)
{
    if (AssetType == THREE && dataptr && *dataptr)
    {
        OffsetToPtr(const_cast<const uint8_t**>(dataptr), static_cast<tOffsetType>(flags));
        uint32_t* fi = reinterpret_cast<uint32_t*>(*dataptr);
        if (fi[0] && fi[0] != 0x80000000u)
            fi[0] += reinterpret_cast<uint32_t>(&fi[0]);
        else
            fi[0] = 0;

        uint32_t* ch = reinterpret_cast<uint32_t*>(fi[0]);
        while (ch)
        {
            const uint32_t nextOff = ch[0];
            ch[0] = (nextOff && nextOff != 0x80000000u)
                        ? (nextOff + reinterpret_cast<uint32_t>(&ch[0]))
                        : 0;
            if (ch[2] && ch[2] != 0x80000000u)
                ch[2] += reinterpret_cast<uint32_t>(&ch[2]);
            else
                ch[2] = 0;
            ch = reinterpret_cast<uint32_t*>(ch[0]);
        }
    }
    (void)a2;
    (void)a4;
}

const size_t CompiledAssetInfo::GetDataSize() const
{
    return DataSize;
}

void CompiledAssetInfo::RememberBufferPosition(const uint8_t** dataptr, const int32_t flags)
{
    if (flags & 1)
        return;

    DataPositionBuffer.push_back({ const_cast<uint8_t**>(dataptr), flags });
}

char* CompiledAssetInfo::GetDataPtr(const int flags)
{
    return flags & 2 ? AssetDataPtr : AssetInstanceDataPtr;
}

void CompiledAssetInfo::IncreaseSize(const size_t amount, const int8_t flags, const int32_t a3)
{
    if (_f30 == -1 || a3 != -1 && _f30 == a3)
    {
        if ((flags & 2) != 0)
            DataSize += ALIGN_4BYTESUP(amount);
        else
            InstanceDataSize += ALIGN_4BYTESUP(amount);
    }
}

void CompiledAssetInfo::IncreaseBufferPtr(const size_t amount, const int8_t flags, const int32_t a3)
{
    if (_f30 == -1 || a3 != -1 && _f30 == a3)
    {
        if ((flags & 2) != 0)
            AssetDataPtr += ALIGN_4BYTESUP(amount);
        else
            AssetInstanceDataPtr += ALIGN_4BYTESUP(amount);
    }
}
