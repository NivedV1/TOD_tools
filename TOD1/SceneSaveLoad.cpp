#include "SceneSaveLoad.h"
#include "Node.h"
#include "TransactionBuffer.h"
#include "StreamedSoundBuffers.h"
#include "SavePoint.h"
#include "LogDump.h"
#include "ScriptDatabase.h"
#include "Scene.h"
#include "Progress.h"
#include "ParticleSystem.h"
#include "RealtimeFolder.h"
#include "DecalManager.h"
#include "Bullet.h"

SceneSaveLoad* g_SceneSaveLoad = nullptr;
z_stream SceneSaveLoad::BufferStream;
char SceneSaveLoad::CompressedRewindData[2048];

SceneSaveLoad::SceneSaveLoad()
{
    MESSAGE_CLASS_CREATED(SceneSaveLoad);

    m_SavedPlayMode = Scene::PlayMode::MODE_INGAME;
    m_SavePoint = nullptr;
    m_RewindDataBuffer = nullptr;
    m_RewindDataBufferSize = NULL;

    //  @874516..@874550: the 0x96000-byte transaction buffer belongs to the
    //  write-side SaveInfo; the read-side one is created per load.
    m_SaveInfo.m_TransactionBuffer = new TransactionBuffer(0x96000);
    m_SaveInfo_1.m_TransactionBuffer = nullptr;
}

namespace { void _874100(const int blockIndex); }

void SceneSaveLoad::_874940()
{
    // NOTE: possible name is 'CurrentUndo'.
    //  @874940 (TOD-GOG.exe plaintext body, 0x874940-0x8749F3): reset the
    //  current-undo state on scene start. Sets the saved play mode to 2,
    //  refreshes the six loaded-folder records from the scene's loaded blocks
    //  (slot 0 is always null), logs each, runs the per-block cleanup
    //  @874100, then flushes the write-side transaction buffer and points
    //  field_0 at it.
    m_SavedPlayMode = Scene::MODE_PAUSED;   //  native stores the literal 2.

    for (int i = 0; i < 6; ++i)
    {
        m_SaveInfo.m_LoadedFolders[i] = (i == 0 || !Scene::SceneInstance)
            ? nullptr
            : Scene::SceneInstance->GetLoadedBlockByIndex(i - 1);

        const Folder_* const folder = m_SaveInfo.m_LoadedFolders[i];
        LogDump::LogA("CurrentUndo loaded blocks %d = %s\n", i,
            folder ? (folder->m_Name ? folder->m_Name : "") : "<null>");

        _874100(i);
    }

    TransactionBuffer* const transactionBuffer = m_SaveInfo.m_TransactionBuffer;
    transactionBuffer->FlushList();
    field_0 = (int*)transactionBuffer->BufferData;
}

void SceneSaveLoad::ResetSavedPlayMode()
{
    m_SavedPlayMode = Scene::PlayMode::MODE_INGAME;
}

bool SceneSaveLoad::LoadSaveSummaryToBuffer(SavePoint* savepoint, SaveInfo* saveinfo)
{
    unsigned int saveVersion = NULL;

    if (savepoint->Read(&saveVersion, sizeof(saveVersion)) != sizeof(saveVersion))
        return false;

    if (saveVersion != SAVEPOINT_FILE_VERSION)
    {
        LogDump::LogA("Save point version mismatch (current is %d, file is %d)\n", SAVEPOINT_FILE_VERSION, saveVersion);
        return false;
    }

    unsigned int propertyChecksum = NULL;

    if (savepoint->Read(&propertyChecksum, sizeof(propertyChecksum)) != sizeof(propertyChecksum))
        return false;

    unsigned int propertyChecksumDefined = GetGlobalPropertyListChecksum();

    if (propertyChecksum != propertyChecksumDefined)
    {
        LogDump::LogA("Property checksum mismatch (current is %d, saved is %d)\n", propertyChecksumDefined, propertyChecksum);
        return false;
    }

    unsigned int saveEngineVersion = NULL;

    if (savepoint->Read(&saveEngineVersion, sizeof(saveEngineVersion)) != sizeof(saveEngineVersion))
        return false;

    if (saveEngineVersion != Utils::GetEngineVersionBuild())
    {
        LogDump::LogA("Savepoint created with a different engine (Current build version = %d, saved = %d)\n", Utils::GetEngineVersionBuild(), saveEngineVersion);
        return false;
    }

    unsigned int saveHeaderChecksum = NULL;

    if (savepoint->Read(&saveHeaderChecksum, sizeof(saveHeaderChecksum)) != sizeof(saveHeaderChecksum))
        return false;

    unsigned int saveHeaderEndPos = NULL;

    if (savepoint->Read(&saveHeaderEndPos, sizeof(saveHeaderEndPos)) != sizeof(saveHeaderEndPos))
        return false;

    const unsigned int saveCurrPos = savepoint->GetPosition();
    if (saveHeaderChecksum != savepoint->CalculateChecksum(savepoint, saveHeaderEndPos))
    {
        LogDump::LogA("Header checksum failed\n");
        return false;
    }

    savepoint->RewindFileToBeginning();
    savepoint->Seek(saveCurrPos);

    unsigned int saveBuffersCount = NULL;

    if (savepoint->Read(&saveBuffersCount, sizeof(saveBuffersCount)) != sizeof(saveBuffersCount))
        return false;

    if (saveBuffersCount != SAVEPOINT_FILE_BUFFERS)
    {
        LogDump::LogA("Save point number of buffers mismatch\n");
        return false;
    }

    if (savepoint->Read(&saveinfo->field_1C, sizeof(saveinfo->field_1C)) != sizeof(saveinfo->field_1C))
        return false;

    int summaryDataSize = -1;

    if (savepoint->Read(&summaryDataSize, sizeof(summaryDataSize)) != sizeof(summaryDataSize))
        return false;

    if (saveinfo->m_MemorySummaryNode)
    {
        int nodeSummarySize = -1;
        saveinfo->m_MemorySummaryNode->ReadScriptDataFromSavePoint(savepoint, &nodeSummarySize);

        if (nodeSummarySize < 0 || nodeSummarySize != summaryDataSize)
        {
            LogDump::LogA("Summary data size differ\n");
            return false;
        }
    }
    else if (summaryDataSize > 0)
    {
        //  No summary node: the summary payload is skipped byte by byte.
        char summaryByte;
        for (int i = summaryDataSize; i > 0; --i)
        {
            if (savepoint->Read(&summaryByte, 1) != 1)
                return false;
        }
    }

    for (unsigned int i = 0; i < 6; ++i)
    {
        int folderid = -1;

        if (savepoint->Read(&folderid, sizeof(folderid)) != sizeof(folderid))
            return false;

        saveinfo->m_LoadedFolders[i] = nullptr;

        if (folderid != -1)
            saveinfo->m_LoadedFolders[i] = (Folder_*)g_AssetManager->FindEntityById(folderid);
    }

    if (savepoint->Read(&saveinfo->m_SavedGameTimeMs, sizeof(saveinfo->m_SavedGameTimeMs)) != sizeof(saveinfo->m_SavedGameTimeMs))
        return false;

    return savepoint->Read(&saveinfo->m_SavedFrameNumber, sizeof(saveinfo->m_SavedFrameNumber)) == sizeof(saveinfo->m_SavedFrameNumber);
}

bool SceneSaveLoad::LoadSaveSummary(class SavePoint* savepoint, const class Node* summarynode)
{
    if (!savepoint)
        return false;

    m_SaveInfo_1.m_MemorySummaryNode = (Node*)summarynode;
    return LoadSaveSummaryToBuffer(savepoint, &m_SaveInfo_1);
}

bool SceneSaveLoad::LoadSaveInformation(SavePoint* sp, SaveInfo* outSaveInfo, char** outDeflatedBufferPtr, int* outDeflatedBufferSize)
{
    if (!LoadSaveSummaryToBuffer(sp, outSaveInfo))
        return false;

    //  This first size is handed to @8AAE20 together with the transaction
    //  buffer (see below); it is not the size of the deflated payload.
    int compressedSize = -1;

    if (sp->Read(&compressedSize, sizeof(compressedSize)) != sizeof(compressedSize))
        return false;

    if (sp->Read(outDeflatedBufferSize, sizeof(*outDeflatedBufferSize)) != sizeof(*outDeflatedBufferSize))
        return false;

    *outDeflatedBufferPtr = (char*)MemoryManager::AllocatorsList[CUTSCENE_OR_REWIND]->Allocate(*outDeflatedBufferSize * 4, __FILE__, __LINE__);

    if (!*outDeflatedBufferPtr)
        return false;

    g_Progress->UpdateProgressTime(0, __rdtsc());

    if (sp->Read(*outDeflatedBufferPtr, *outDeflatedBufferSize * 4) != *outDeflatedBufferSize * 4)
        return false;

    g_Progress->UpdateProgressTime(0, __rdtsc());

    //  @8748B0: record the just-read segment in the transaction buffer's
    //  list. The entry is {Size, 0, compressedSize, _f20, 0, 0}; the load
    //  drain (@8AAB10) replays [0, compressedSize) of the buffer through
    //  the inflate callback.
    outSaveInfo->m_TransactionBuffer->_8AAE20(0, compressedSize, 0, 0);

    return true;
}

bool SceneSaveLoad::LoadSavePointData(class SavePoint* sp, EntityType* ent, class Node* readFinishedCb)
{
    char* deflatedBuffer = nullptr;
    int deflatedBufferSize = 0;

    if (sp)
    {
        m_SaveInfo_1.m_TransactionBuffer = new TransactionBuffer(0x19000);

        if (!m_SaveInfo_1.m_TransactionBuffer || !m_SaveInfo_1.m_TransactionBuffer->BufferData)
        {
            delete m_SaveInfo_1.m_TransactionBuffer;
            m_SaveInfo_1.m_TransactionBuffer = nullptr;
            return false;
        }

        m_SaveInfo_1.m_MemorySummaryNode = (Node*)ent;

        if (!LoadSaveInformation(sp, &m_SaveInfo_1, &deflatedBuffer, &deflatedBufferSize))
        {
            delete m_SaveInfo_1.m_TransactionBuffer;
            m_SaveInfo_1.m_TransactionBuffer = nullptr;

            if (deflatedBuffer)
                MemoryManager::ReleaseMemory(deflatedBuffer, 0);

            return false;
        }

        if (readFinishedCb)
        {
            const int readFinishedCommand = GetCommandByName("memcard_read_finished");
            if (readFinishedCommand >= 0)
                readFinishedCb->TriggerGlobalScript(readFinishedCommand, nullptr);
        }

        Scene::GameTimeMs = m_SaveInfo_1.m_SavedGameTimeMs;
        Scene::NewFrameNumber = m_SaveInfo_1.m_SavedFrameNumber;
    }

    bool result = ResetGame((Node**)m_SaveInfo_1.m_LoadedFolders);

    if (sp)
    {
        //  @87504C..@8750A5: initialise the load-side inflate stream.  The
        //  reference keeps it in a second z_stream (@A3D780); the port declares
        //  only BufferStream and save/load operations never overlap.
        BufferStream.next_in = Z_NULL;
        BufferStream.avail_in = 0;
        BufferStream.next_out = Z_NULL;
        BufferStream.zalloc = Z_NULL;
        BufferStream.zfree = Z_NULL;
        BufferStream.opaque = Z_NULL;
        inflateInit(&BufferStream);

        BufferStream.avail_in = deflatedBufferSize * 4;
        BufferStream.next_in = (Bytef*)deflatedBuffer;
        m_SaveInfo_1.m_TransactionBuffer->ReadCompressedBufferData = UncompressSaveDataBuffer;
    }

    g_Progress->UpdateProgressTime(0, __rdtsc());

    //  @8750C2: drain the inflate stream into the transaction buffer. The
    //  sealed load segment is replayed through @8AA770, which pulls more
    //  bytes via UncompressSaveDataBuffer as it goes.
    if (sp && result && m_SaveInfo_1.m_TransactionBuffer)
        result = m_SaveInfo_1.m_TransactionBuffer->_8AAB10();

    g_Progress->UpdateProgressTime(0, __rdtsc());

    if (sp)
    {
        inflateEnd(&BufferStream);
        MemoryManager::ReleaseMemory(deflatedBuffer, 0);

        delete m_SaveInfo_1.m_TransactionBuffer;
        m_SaveInfo_1.m_TransactionBuffer = nullptr;
    }

    if (result)
    {
        if (Scene::RewindOrRetryFinishedCommand >= 0)
        {
            int finishedArgs = 0;
            Scene::TriggerScriptForAllChildren(Scene::RewindOrRetryFinishedCommand, Scene::SceneInstance, &finishedArgs);
        }
    }

    return result;
}

namespace
{
    //  RealtimeFolder::Instance is protected and only Scene is a friend of the
    //  class.  This accessor reproduces the @874DA6 lookup without having to
    //  edit another class's header.
    struct RealtimeFolderAccess : public RealtimeFolder
    {
        static RealtimeFolder* GetInstance() { return Instance; }
    };

    //  Purpose: per-block entity cleanup (@0x874100, __cdecl(int blockIndex);
    //  called once per block slot 0..5 at the end of SceneSaveLoad::ResetGame,
    //  and from the scene load/unload paths). Walks every asset-manager
    //  entity; for entities whose block id matches it and whose script type
    //  descends from tNode, it clears the script property slots and the
    //  "value present" flags of the parameter words. The native block test is
    //  ((m_Id >> 28) & 7) - 1; the port's EntityId exposes BlockId directly.
    void _874100(const int blockIndex)
    {
        for (Entity* entity = g_AssetManager->FindFirstEntity(); entity; entity = g_AssetManager->FindNextEntity(entity))
        {
            if ((int)entity->m_Id.BlockId - 1 != blockIndex)
                continue;

            EntityType* type = entity->m_ScriptEntity;
            while (type && type != tNode)
                type = type->Parent;

            if (!type)
                continue;

            entity->ClearPropertiesSlots();     //  @86A190

            Scriptbaked* const script = entity->m_ScriptEntity ? entity->m_ScriptEntity->Script : nullptr;
            if (script)
                script->ClearEntityPropertyFlags(entity);   //  @489880
        }
    }
}

bool SceneSaveLoad::ResetGame(Node** loadedBlocksArray)
{
    g_StreamedSoundBuffers->WaitForSoftPause();

    const int prepareBlockUnloadCommand = GetCommandByName("prepare_block_unload(entity)");

    for (int i = 1; i < 6; ++i)
    {
        g_Progress->UpdateProgressTime(0, __rdtsc());

        int blockNode = (int)loadedBlocksArray[i];
        Scene::TriggerScriptForAllChildren(prepareBlockUnloadCommand, Scene::SceneInstance, &blockNode);
    }

    g_Progress->UpdateProgressTime(0, __rdtsc());

    m_CurrentPlayMode = m_SavedPlayMode;
    m_SavedPlayMode = Scene::MODE_STOP;

    for (int i = 1; i < 6; ++i)
        Scene::SceneInstance->LoadMap(i - 1, nullptr);

    RealtimeFolder* const realtimeFolder = RealtimeFolderAccess::GetInstance();
    Node* const loadCtrlNode = realtimeFolder ? realtimeFolder->FindNode("LoadCtrl") : nullptr;
    Scene::SceneInstance->UpdateLoadedBlocks_Impl(0, loadCtrlNode);

    //  @874DC3..@874E62: rewind the save transaction buffer. The pending
    //  tail [Size, field_0) is sealed as a list entry through @8AAE20, the
    //  entry just sealed (the tail of List_1) is replayed through @8AA770
    //  with block mask 1, and the list is then flushed.
    TransactionBuffer* const transactionBuffer = m_SaveInfo.m_TransactionBuffer;
    const int tailLength = (int)(field_0 - (int*)transactionBuffer->BufferData) - (int)transactionBuffer->Size;
    const bool rewindResult = transactionBuffer->Rewind(tailLength, 1);
    field_0 = (int*)transactionBuffer->BufferData;

    for (int i = 1; i < 6; ++i)
    {
        if (i == 4 && loadedBlocksArray[4])
            continue;

        if (Scene::SceneInstance->GetLoadedBlockByIndex(i - 1) != (Folder_*)loadedBlocksArray[i])
            Scene::SceneInstance->LoadMap(i - 1, loadedBlocksArray[i]);
    }

    Node* const loadCtrlNode2 = realtimeFolder ? realtimeFolder->FindNode("LoadCtrl") : nullptr;
    Scene::SceneInstance->UpdateLoadedBlocks_Impl(1, loadCtrlNode2);

    g_Progress->UpdateProgressTime(0, __rdtsc());

    ParticleSystem::KillNewEffects((float)Scene::GameTimeMs);

    //  @8D2A90: re-instantiate every DecalManager entity.
    for (Node* node = (Node*)g_AssetManager->FindFirstEntity(); node; node = (Node*)g_AssetManager->FindNextEntity(node))
    {
        EntityType* scriptEntity = node->m_ScriptEntity;

        while (scriptEntity && scriptEntity != tDecalManager)
            scriptEntity = scriptEntity->Parent;

        if (scriptEntity)
            node->Instantiate();
    }

    //  @8C99F0: drop all live bullets' shells.
    Bullet::ClearBullets();

    //  @874EF9..@874F0C: per block slot, clear the property slots and the
    //  "value present" flags of every entity that belongs to it.
    for (int i = 0; i < 6; ++i)
        _874100(i);

    m_SavedPlayMode = m_CurrentPlayMode;

    g_Progress->UpdateProgressTime(0, __rdtsc());

    return rewindResult;
}

int SceneSaveLoad::UncompressSaveDataBuffer(char* outBuffer, const int size)
{
    const int requestedSize = size * 4;
    int remainingSize = requestedSize;

    BufferStream.next_out = (Bytef*)outBuffer;
    BufferStream.avail_out = remainingSize;

    if (remainingSize)
    {
        while (BufferStream.avail_in)
        {
            const int status = inflate(&BufferStream, Z_NO_FLUSH);
            remainingSize = BufferStream.avail_out;

            if (status == Z_STREAM_END)
                break;

            if (!remainingSize)
                break;
        }
    }

    return (requestedSize - remainingSize) >> 2;
}

int* SceneSaveLoad::GetEntityDataBuffer(const unsigned int nodeid)
{
    if (!Scene::SceneInstance)
        return nullptr;

    if (Scene::SceneInstance->m_PlayMode == Scene::PlayMode::MODE_INGAME || Scene::SceneInstance->m_PlayMode == Scene::PlayMode::MODE_PAUSED)
    {
        switch (m_SavedPlayMode)
        {
        case 2:
            return ((nodeid >> 20) & 7) == 1 ? field_0 : nullptr;
        case 3:
            //  @873BDA: m_RewindDataBufferSize is a DWORD count, so the
            //  native indexes the buffer as ints (lea eax,[eax+edx*4]).
            return (int*)m_RewindDataBuffer + m_RewindDataBufferSize;
        case 4:
            return (int*)&m_SaveInfo_1.m_TransactionBuffer->BufferData[m_SaveInfo_1.m_TransactionBuffer->Size + m_TransactionBufferSize];
        }
    }

    return nullptr;
}

void SceneSaveLoad::SaveEntityToDataBuffer(const unsigned int, const int* a2)
{
    switch (m_SavedPlayMode)
    {
    case Scene::PlayMode::MODE_REWIND:
    {
        m_RewindDataBufferSize = ((char*)a2 - (char*)m_RewindDataBuffer) >> 2;
        BufferStream.avail_in = m_RewindDataBufferSize * 4;
        BufferStream.next_in = (Bytef*)m_RewindDataBuffer;

        if (m_RewindDataBufferSize * 4 >= 8192)
        {
            m_RewindDataBufferSize = 0;
            while (BufferStream.avail_in)
            {
                BufferStream.avail_out = 2048;
                BufferStream.next_out = (Bytef*)CompressedRewindData;
                deflate(&BufferStream, 0);

                if (m_SavePoint->WriteBufferWithSize(CompressedRewindData, 2048 - BufferStream.avail_out) != 2048 - BufferStream.avail_out)
                    m_RewindDataBufferFull = 0;
            }
        }
        break;
    }
    case Scene::PlayMode::MODE_4:
        m_TransactionBufferSize += (int*)&a2[-m_TransactionBufferSize - m_SaveInfo_1.m_TransactionBuffer->Size] - (int*)m_SaveInfo_1.m_TransactionBuffer->BufferData;
        break;
    default:
        field_0 = (int*)a2;
        break;
    }
}

void SceneSaveLoad::Adapt()
{
    for (unsigned int i = 1; i < 6; ++i)
    {
        Folder_* fldr = Scene::SceneInstance->GetLoadedBlockByIndex(i - 1);
        if (m_SaveInfo.m_LoadedFolders[i] != fldr)
        {
            m_SaveInfo.m_LoadedFolders[i] = fldr;
            LogDump::LogA("Adapt: CurrentUndo loaded blocks %d = %s\n", i, fldr && fldr->m_Name ? fldr->m_Name : "<null>");
        }
    }
}

bool SceneSaveLoad::WriteDummySavePointData(class SavePoint* savepoint, unsigned int pad)
{
    if (savepoint->m_Status != STATUS_CLOSED)
    {
        if (savepoint->m_SaveFile)
        {
            --SavePoint::OpenFilesCount;
            delete savepoint->m_SaveFile;
        }

        savepoint->m_Status = STATUS_CLOSED;
    }

    if (savepoint->Open(STATUS_2))
    {
        savepoint->IsFileOpen(); // NOTE: why?
        unsigned int filePos = savepoint->GetPosition();
        LogDump::LogA("pad: %x, %x\n", filePos, pad);

        if (filePos <= pad)
        {
            char dummybuffer[9216] = {};
            if (pad - filePos >= sizeof(dummybuffer))
                for (unsigned int i = pad - filePos; i >= sizeof(dummybuffer); i--, filePos += sizeof(dummybuffer))
                    savepoint->WriteBufferWithSize(dummybuffer, sizeof(dummybuffer));
            savepoint->WriteBufferWithSize(dummybuffer, pad - filePos);

            return savepoint->CloseFile() != false;
        }
        else
            return true;
    }

    return false;
}

bool SceneSaveLoad::WriteSavePointFileData(class SavePoint* savepoint, SaveInfo* savedata)
{
    const unsigned int savefileversion = 9;
    const unsigned int propertychecksum = GetGlobalPropertyListChecksum();
    const unsigned int enginebuild = Utils::GetEngineVersionBuild();
    const unsigned int dummynull = NULL;
    const unsigned int folderstosave = 6;

    if (savepoint->WriteBufferWithSize((const char*)&savefileversion, sizeof(savefileversion) != sizeof(savefileversion)))
        return false;

    if (savepoint->WriteBufferWithSize((const char*)&propertychecksum, sizeof(propertychecksum)) != sizeof(propertychecksum))
        return false;

    if (savepoint->WriteBufferWithSize((const char*)&enginebuild, sizeof(enginebuild)) != sizeof(enginebuild))
        return false;

    const int checksumfilepos = savepoint->GetPosition();

    if (savepoint->WriteBufferWithSize((const char*)&dummynull, sizeof(dummynull)) != sizeof(dummynull))
        return false;

    if (savepoint->WriteBufferWithSize((const char*)&dummynull, sizeof(dummynull)) != sizeof(dummynull))
        return false;

    SaveFileHelper savefilehelper;

    if (savefilehelper.WriteBufferWithSize((const char*)&folderstosave, sizeof(folderstosave)) != sizeof(folderstosave))
        return false;

    if (savefilehelper.WriteBufferWithSize((const char*)&savedata->field_1C, sizeof(savedata->field_1C)) != sizeof(savedata->field_1C))
        return false;

    if (savedata->m_MemorySummaryNode)
    {
        const int filepos = savefilehelper.GetPosition();
        if (savefilehelper.WriteBufferWithSize((const char*)&dummynull, sizeof(dummynull)) == sizeof(dummynull))
        {
            //  SaveScriptDataToSavePoint returns -1 when the summary node
            //  has no script (Entity.cpp @86B110); keep it signed so the
            //  gate below can actually fail — as unsigned, `>= 0` was a
            //  tautology and -1 rewrote the placeholder as 0xFFFFFFFF.
            const int propertiessize = savedata->m_MemorySummaryNode->SaveScriptDataToSavePoint((SavePoint*)&savefilehelper);
            if (propertiessize >= 0)
            {
                savefilehelper._WriteBufferAndSetToStart();
                savefilehelper.Seek(filepos);

                if (savefilehelper.WriteBufferWithSize((const char*)&propertiessize, sizeof(propertiessize)) == sizeof(propertiessize))
                {
                    savefilehelper.WriteFromBuffer();

                    for (unsigned int i = 0; i < 6; ++i)
                    {
                        const int folderid = savedata->m_LoadedFolders[i] ? savedata->m_LoadedFolders[i]->m_Id.Id : -1;
                        if (savefilehelper.WriteBufferWithSize((const char*)&folderid, sizeof(folderid)) != sizeof(folderid))
                            break;
                    }

                    if (savefilehelper.WriteBufferWithSize((const char*)&savedata->m_SavedGameTimeMs, sizeof(savedata->m_SavedGameTimeMs)) &&
                        savefilehelper.WriteBufferWithSize((const char*)&savedata->m_SavedFrameNumber, sizeof(savedata->m_SavedFrameNumber)))
                    {
                        int crc = NULL;
                        char buf[256] = {};
                        unsigned int filesize = NULL;
                        Utils::crc32_init_default(&crc);
                        savefilehelper._WriteBufferAndSetToStart();

                        for (unsigned int len = savefilehelper.Read(buf, sizeof(buf)); len > 0; len = savefilehelper.Read(buf, sizeof(buf)))
                        {
                            Utils::generic_crc32(&crc, buf, len);
                            savepoint->WriteBufferWithSize(buf, len);

                            filesize += len;
                        }

                        Utils::crc32_gen(&crc);

                        const int endfilepos = savepoint->GetPosition();
                        savepoint->RewindFileToBeginning();
                        savepoint->Seek(checksumfilepos);

                        if (savepoint->WriteBufferWithSize((const char*)&crc, sizeof(crc)) == sizeof(crc) &&
                            savepoint->WriteBufferWithSize((const char*)&filesize, sizeof(filesize)) == sizeof(filesize))
                        {
                            savepoint->Seek(endfilepos);
                            return true;
                        }
                    }
                }
            }
        }
    }
    else
    {
        const int dummynegone = -1;

        if (savefilehelper.WriteBufferWithSize((const char*)&dummynegone, sizeof(dummynegone)) == sizeof(dummynegone))
        {
            for (unsigned int i = 0; i < 6; ++i)
            {
                const int folderid = savedata->m_LoadedFolders[i] ? savedata->m_LoadedFolders[i]->m_Id.Id : -1;
                if (savefilehelper.WriteBufferWithSize((const char*)&folderid, sizeof(folderid)) != sizeof(folderid))
                    break;
            }

            if (savefilehelper.WriteBufferWithSize((const char*)&savedata->m_SavedGameTimeMs, sizeof(savedata->m_SavedGameTimeMs)) &&
                savefilehelper.WriteBufferWithSize((const char*)&savedata->m_SavedFrameNumber, sizeof(savedata->m_SavedFrameNumber)))
            {
                int crc = NULL;
                char buf[256] = {};
                unsigned int filesize = NULL;
                Utils::crc32_init_default(&crc);
                savefilehelper._WriteBufferAndSetToStart();

                for (unsigned int len = savefilehelper.Read(buf, sizeof(buf)); len > 0; len = savefilehelper.Read(buf, sizeof(buf)))
                {
                    Utils::generic_crc32(&crc, buf, len);
                    savepoint->WriteBufferWithSize(buf, len);

                    filesize += len;
                }

                Utils::crc32_gen(&crc);

                const int endfilepos = savepoint->GetPosition();
                savepoint->RewindFileToBeginning();
                savepoint->Seek(checksumfilepos);

                if (savepoint->WriteBufferWithSize((const char*)&crc, sizeof(crc)) == sizeof(crc) &&
                    savepoint->WriteBufferWithSize((const char*)&filesize, sizeof(filesize)) == sizeof(filesize))
                {
                    savepoint->Seek(endfilepos);
                    return true;
                }
            }
        }
    }

    return false;
}

//  Purpose: finish a save into a savepoint (@0x874A00, __thiscall(
//  SavePoint*, EntityType*)). With a savepoint it stages the loaded-block
//  summary in m_SaveInfo, writes the save header, then walks the asset
//  manager's entities once (Node::SaveData) while each entity's property and
//  script records are deflated from the 0xC000 rewind staging buffer into the
//  file; the two header words reserved for the compressed sizes are patched
//  afterwards with the deflate input/output totals in dwords. Without a
//  savepoint it carries the loaded-block records over to the read-side
//  SaveInfo and seals the pending read-side transaction segment instead.
//  Returns m_RewindDataBufferFull (false once a file write comes up short).
bool SceneSaveLoad::CompressAndWriteSaveData(SavePoint* savepoint, EntityType* summaryEntity)
{
    g_StreamedSoundBuffers->WaitForSoftPause();    //  @43E800

    m_RewindDataBufferFull = true;
    m_SavedPlayMode = Scene::MODE_4;
    if (savepoint)
        m_SavedPlayMode = Scene::MODE_REWIND;

    int savedFilePosition = 0;

    if (m_SavedPlayMode == Scene::MODE_4)
    {
        //  @874A34..@874A9A: no savepoint. Copy the loaded-block records to
        //  the read-side SaveInfo, drop the staged transaction list and
        //  restart the segment size counter.
        for (int i = 1; i < 6; ++i)
            m_SaveInfo_1.m_LoadedFolders[i] = m_SaveInfo.m_LoadedFolders[i];

        m_SaveInfo_1.m_TransactionBuffer->FlushList();
        m_TransactionBufferSize = 0;
    }
    else
    {
        //  @874A9F..@874B73: stage the save in the rewind buffer and write
        //  the file header. The 0xC000 buffer comes from the TEMP allocator
        //  (skipped while MemoryManager::Released, @A3AFBC).
        m_RewindDataBuffer = MemoryManager::Released
            ? nullptr
            : (char*)MemoryManager::AllocatorsList[TEMP]->Allocate(0xC000, __FILE__, __LINE__);
        m_SaveInfo.m_MemorySummaryNode = (Node*)summaryEntity;
        m_RewindDataBufferSize = 0;
        m_SaveInfo.m_SavedGameTimeMs = Scene::GameTimeMs;
        m_SaveInfo.m_SavedFrameNumber = Scene::NewFrameNumber;

        if (!WriteSavePointFileData(savepoint, &m_SaveInfo))
        {
            m_SavedPlayMode = Scene::MODE_PAUSED;
            return false;
        }

        //  Two placeholder words; the tail below patches them with the
        //  deflate input/output sizes in dwords.
        int placeholderIn = 0;
        int placeholderOut = 0;
        if (savepoint->WriteBufferWithSize((const char*)&placeholderIn, sizeof(placeholderIn)) != sizeof(placeholderIn) ||
            savepoint->WriteBufferWithSize((const char*)&placeholderOut, sizeof(placeholderOut)) != sizeof(placeholderOut))
        {
            m_SavedPlayMode = Scene::MODE_PAUSED;
            return false;
        }

        m_SavePoint = savepoint;
        savedFilePosition = savepoint->GetPosition();   //  vtable+0x3C

        g_AssetManager->DestroySceneNodesFrameBuffers(1);    //  @875390

        //  @874B46: start the deflate stream (@A3D748 is BufferStream;
        //  deflateInit installs zcalloc/zfree when they are null).
        deflateInit(&BufferStream, Z_DEFAULT_COMPRESSION);
    }

    //  @874B76..@874BC8: one walk over the asset manager's entities. Every
    //  entity whose script type chain reaches tNode saves its property and
    //  script records (Node::SaveData, vtable+0x30 = @88C610), which land in
    //  the rewind staging buffer or the transaction buffer depending on
    //  m_SavedPlayMode.
    for (Entity* entity = g_AssetManager->FindFirstEntity(); entity; entity = g_AssetManager->FindNextEntity(entity))
    {
        for (EntityType* type = entity->m_ScriptEntity; type; type = type->Parent)
        {
            if (type == tNode)
            {
                static_cast<Node*>(entity)->SaveData();
                break;
            }
        }

        g_Progress->UpdateProgressTime(0, __rdtsc());
    }

    if (m_SavedPlayMode == Scene::MODE_4)
    {
        //  @874BCA..@874BF9: seal the read-side segment [0, size) and return.
        m_SaveInfo_1.m_TransactionBuffer->_8AAE20(0, m_TransactionBufferSize, Scene::GameTimeMs, Scene::RealTimeMs);
        m_SavedPlayMode = Scene::MODE_PAUSED;
        return m_RewindDataBufferFull;
    }

    //  @874BFC..@874CF4: finish the deflate stream, flushing 2KB chunks to
    //  the file until zlib reports Z_STREAM_END.
    int deflateStatus;
    do
    {
        BufferStream.avail_out = 2048;
        BufferStream.next_out = (Bytef*)CompressedRewindData;
        deflateStatus = deflate(&BufferStream, Z_FINISH);

        const int written = 2048 - BufferStream.avail_out;
        if (m_SavePoint->WriteBufferWithSize(CompressedRewindData, written) != written)
            m_RewindDataBufferFull = false;

        if (deflateStatus != Z_STREAM_END)
            g_Progress->UpdateProgressTime(0, __rdtsc());
    } while (deflateStatus != Z_STREAM_END);

    const int inputDwords = (int)(BufferStream.total_in >> 2);
    const int outputDwords = (int)(BufferStream.total_out >> 2);
    deflateEnd(&BufferStream);

    //  Patch the two placeholder words with the dword counts.
    m_SavePoint->RewindFileToBeginning();
    m_SavePoint->Seek(savedFilePosition - 8);

    if (m_SavePoint->WriteBufferWithSize((const char*)&inputDwords, sizeof(inputDwords)) != sizeof(inputDwords))
        m_RewindDataBufferFull = false;
    if (m_SavePoint->WriteBufferWithSize((const char*)&outputDwords, sizeof(outputDwords)) != sizeof(outputDwords))
        m_RewindDataBufferFull = false;

    m_SavePoint = nullptr;
    MemoryManager::ReleaseMemory(m_RewindDataBuffer, false);
    m_RewindDataBuffer = nullptr;
    m_RewindDataBufferSize = 0;
    m_SavedPlayMode = Scene::MODE_PAUSED;

    return m_RewindDataBufferFull;
}

void SceneSaveLoad::Create()
{
    g_SceneSaveLoad = new SceneSaveLoad;
}