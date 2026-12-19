#include "SceneSaveLoad.h"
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

void SceneSaveLoad::_874940()
{
    // NOTE: possible name is 'CurrentUndo'.
    //  @874940 is a six-byte jump thunk into the SecuROM section
    //  (`jmp *0x12B0748`); the real body is decrypted at runtime and is not
    //  present in any available dump, so it cannot be recovered.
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

    //  @8AAE20 initialises the transaction buffer's buffer-list entry with
    //  'compressedSize'. The helper is now ported
    //  (TransactionBuffer::_8AAE20, from TOD-GOG.exe plaintext); this
    //  call site's remaining arguments belong to the still-unported
    //  load-drain path below, so the entry is not set up here yet.
    (void)compressedSize;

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

    //  @8750C2: @8AAB10 drains the inflate stream into the transaction buffer.
    //  It is a SecuROM thunk with no recoverable body, so the loaded data can
    //  not be materialised in the port yet.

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

    //  @874DC3..@874E62: rewind the save transaction buffer.  The reference
    //  walks List_1 and releases every chunk through @8AA770 (an unported
    //  transaction-buffer routine); the port's list entries are plain values,
    //  so resetting the list to its sentinel entry releases them.
    TransactionBuffer* const transactionBuffer = m_SaveInfo.m_TransactionBuffer;
    transactionBuffer->List_1.clear();
    transactionBuffer->List_1.resize(1);
    transactionBuffer->ListHeadPtr = &transactionBuffer->List_1.begin();
    transactionBuffer->Size = 0;
    transactionBuffer->_f20 = 0;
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

    //  @8C99F0 Bullet::ClearBullets is ported (Bullet.cpp, GOG plaintext body).
    //  @874100 is a SecuROM thunk, called once per block (indices 0..5).

    m_SavedPlayMode = m_CurrentPlayMode;

    g_Progress->UpdateProgressTime(0, __rdtsc());

    //  The reference returns the result of the buffer-list walk (@8AA770);
    //  with the port's plain list there is nothing that can fail.
    return true;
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
            return (int*)&m_RewindDataBuffer[m_RewindDataBufferSize];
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

void SceneSaveLoad::Create()
{
    g_SceneSaveLoad = new SceneSaveLoad;
}