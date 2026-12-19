#include "TransactionBuffer.h"
#include "AssetManager.h"
#include "Node.h"
#include "ScriptThread.h"
#include "LogDump.h"
#include <algorithm>
#include <cstring>
#include <iterator>

float TransactionBuffer::_A11C90 = 1.f;

TransactionBuffer::TransactionBuffer(const uint32_t bufferSize)
{
    MESSAGE_CLASS_CREATED(TransactionBuffer);

    ChunksTotal = bufferSize / 4;
    BufferData = (uint32_t*)MemoryManager::AllocatorsList[MemoryManager::GetAllocatorByMemoryPointer(this)->AllocatorIndex]->Allocate(bufferSize, __FILE__, __LINE__);
    ReadCompressedBufferData = nullptr;
    Size = 0;
    _f20 = 0;
    List_1.resize(1);
    ListHeadPtr = &List_1.begin();
}

TransactionBuffer::~TransactionBuffer()
{
    MESSAGE_CLASS_DESTROYED(TransactionBuffer);

    MemoryManager::AllocatorsList[MemoryManager::GetAllocatorByMemoryPointer(this)->AllocatorIndex]->Free(BufferData);
}

void TransactionBuffer::FlushList()
{
    //  Native equivalent: @8751D0 (this = List_1 sub-object at
    //  buffer+0x10) unlinks and ReleaseMemory-frees every list
    //  node, resets the sentinel to itself and zeroes the count;
    //  @894BF0 then zeroes Size (+0x08) and _f20 (+0x20) and resets
    //  the head field (+0x14 -> +0x1C). The port's list is a
    //  std::list, so clear() is the node-freeing equivalent; the
    //  resize(1)/head reset mirrors this class's ctor init state.
    List_1.clear();
    List_1.resize(1);
    ListHeadPtr = &List_1.begin();
    Size = 0;
    _f20 = 0;
}

//  Purpose: truncate List_1 at the current node (@0x8AAD20,
//  __thiscall, no args; called on both rewind buffers by
//  Scene::ResetRewindBuffer(false) after Scene::_893A50). Native
//  walks from the current-node pointer (+0x1C) unlinking/freeing
//  each node up to the sentinel (+0x14), decrementing the node
//  count (+0x18) per node, and zeroes Size (+0x08) when the count
//  reaches 0. The port keeps no current-node pointer (ListHeadPtr
//  is only ever assigned, never dereferenced -- see FlushList)
//  and models the sentinel as List_1's first element (the
//  resize(1) invariant), so truncation is erase-all-but-first;
//  the count==0 -> Size=0 store is exact in port terms.
void TransactionBuffer::_8AAD20()
{
    if (List_1.size() > 1)
        List_1.erase(std::next(List_1.begin()), List_1.end());
    ListHeadPtr = &List_1.begin();
    if (List_1.size() <= 1)
        Size = 0;
}

//  Purpose: seal one recorded rewind segment into List_1
//  (@0x8AAE20, __thiscall(index, arg2, startTime, now); called by
//  Scene::ResetRewindBuffer(true) per buffer with the write-index
//  computed from the buffer data pointer, by Scene::Update's periodic
//  rewind collection, and by the save/load path). Native sequence:
//  @8AAFF0 seek (unlinks list nodes from the current node up to the
//  sentinel and writes the sentinel back into the current-pointer
//  slot), the @8aae95 head-expiry loop (evicts the head node while its
//  recorded window precedes the new segment's window), then
//  @8AB100/@8AAFB0 appends a 24-byte payload node at the tail and
//  @8AB1A0 bumps the count. The appended payload is
//  {Size, index, arg2, _f20, startTime, now} as captured on entry
//  (verified from the GOG plaintext body). Epilogue: current = sentinel;
//  with a non-empty list Size is recomputed from the new tail
//  (f0+f1+f2, or f1+f2-f3 when the seal wrapped) and _f20 is cleared;
//  an empty list zeroes both.
//  Port model: the seek prefix is empty by construction (no current-node
//  pointer -- see _8AAD20), and expiry evicts leading real entries whose
//  RealTimeMs precedes startTime (documented reconstruction of the
//  @8aae95 window test).
void TransactionBuffer::_8AAE20(int index, int arg2, int startTime, int now)
{
    const int sizeAtSeal = (int)Size;
    const int f20AtSeal = _f20;

    while (List_1.size() > 1)
    {
        const auto it = std::next(List_1.begin());
        if (it->RealTimeMs >= startTime)
            break;
        List_1.erase(it);
    }

    List_1.push_back(BufferList{ sizeAtSeal, index, arg2, (EntityType*)(intptr_t)f20AtSeal, startTime, now });
    ListHeadPtr = &List_1.begin();

    if (List_1.size() <= 1)
    {
        Size = 0;
        _f20 = 0;
        return;
    }

    const BufferList& tail = List_1.back();
    const int f3 = (int)(intptr_t)tail.ScriptEntity;
    const int f1f2 = tail._f4 + tail.TransactionBufferSize;
    Size = f3 ? (size_t)(f1f2 - f3) : (size_t)(tail.DataBufferSize + f1f2);
    _f20 = 0;
}

void TransactionBuffer::_8AA1F0(int** a1)
{
    **a1 = 0x80000000;

    int* a_ = *a1 + 1;
    *a1 = a_;

    _f20 = &a_[-Size] - (int*)BufferData;

    *a1 = (int*)BufferData;
}

//  @8AA350: walks the transaction records in [index, index + oldSize) and
//  compacts the buffer in place, dropping every record whose block type is set
//  in blockMask. Records are variable length, so each payload is consumed
//  through the owning entity's property type. Returns the number of remaining
//  DWORDs.
int TransactionBuffer::DeleteChangesInBlocks(const int index, const int oldSize, const int blockMask)
{
    uint32_t* read = BufferData + index;
    uint32_t* end = read + oldSize;
    uint32_t* write = read;
    uint32_t* keepRunStart = nullptr;

    const auto flushKeepRun = [&](uint32_t* const runEnd)
    {
        if (!keepRunStart)
            return;

        const int count = static_cast<int>(runEnd - keepRunStart);
        if (count > 0)
        {
            //  write <= keepRunStart, so a forward copy is safe (as in the original).
            memmove(write, keepRunStart, count * sizeof(uint32_t));
            write += count;
        }

        keepRunStart = nullptr;
    };

    while (read < end)
    {
        const uint32_t blockHeader = *read;
        uint32_t* const blockStart = read++;

        //  Header layout (matching the Node.cpp writers): property index in
        //  bits 0-11, block-1 in bits 12-15, entity id in bits 16-30 and the
        //  circular-buffer wrap marker written by _8AA1F0 in bit 31.
        const uint32_t entityId = (((blockHeader & 0xF000) + 0x1000) << 8) | ((blockHeader >> 16) & 0x7FFF);
        const int propertyIndex = blockHeader & 0xFFF;

        if (blockHeader & 0x80000000)
        {
            //  Wrap marker: the range continues at the start of the buffer.
            const int consumed = static_cast<int>(read - (BufferData + index));
            const int remaining = oldSize - consumed;
            end = remaining > 0 ? BufferData + remaining : BufferData;
            read = BufferData;
            continue;
        }

        const int blockIndex = (entityId >> 20) & 7;
        if (blockMask & (1u << ((blockIndex - 1) & 31)))
            flushKeepRun(blockStart);
        else if (!keepRunStart)
            keepRunStart = blockStart;

        //  Consume the payload: its length is defined by the property type, or
        //  for property index 0 by the script-thread size prefix.
        Node* const entity = g_AssetManager->FindEntityById(entityId);
        if (propertyIndex)
        {
            if (!entity || !entity->m_ScriptEntity)
                break;

            DataType* const propertyType = entity->m_ScriptEntity->PropertyByIndex(propertyIndex);
            if (!propertyType)
                break;

            read += propertyType->MakeCopy((char*)read);
        }
        else
        {
            const int threadDataSize = *read++;
            if (threadDataSize)
                read += *read;
        }
    }

    flushKeepRun(end);

    const int newSize = static_cast<int>(write - (BufferData + index));

    //  The original logs here via LogDump::LogA; its format string (@0x9D0110)
    //  is in the truncated part of the reference binary, so the wording is
    //  reconstructed while keeping the original argument order.
    LogDump::LogA((char*)"TransactionBuffer: %p: %d -> %d\n", write, oldSize, newSize);

    return newSize;
}
//  Purpose: replay one sealed segment of serialized entity records
//  (@0x8AA770, __thiscall(index, count, blockMask); called by
//  _8AAB10 and by SceneSaveLoad::ResetGame). Records live in
//  BufferData[index, index+count); a record header packs the property
//  index (bits 0-11), block-1 (bits 12-15), entity id (bits 16-30) and
//  a circular-buffer wrap marker (bit 31). While ReadCompressedBufferData
//  is set, the routine refills the buffer through it (initial read, then
//  a compacting memmove+read whenever the unread tail drops below
//  0x2000 dwords). Per record it either restores a script thread
//  (property index 0) or dispatches a property value through
//  EntityType::PropertyByIndex and Node::_86A860, skipping the payload
//  when the record's block is not selected by blockMask. A refill
//  failure flushes List_1, zeroes Size/_f20 and returns false.
bool TransactionBuffer::_8AA770(const int index, const int count, const uint32_t blockMask)
{
    uint32_t* const dst = BufferData + index;
    const int avail = (int)ChunksTotal - index;
    int remaining = count;
    int read = count;

    if (ReadCompressedBufferData)
    {
        read = ReadCompressedBufferData((char*)dst, std::min(count, avail));
        if (read < 0)
        {
            FlushList();
            LogDump::LogA((char*)"Error during refill\n");
            return false;
        }
        remaining = count - read;
    }

    uint32_t* end = dst + read;
    uint32_t* src = dst;

    while (src < end)
    {
        if (ReadCompressedBufferData && remaining > 0)
        {
            const int moved = (int)(end - src);
            if (moved < 0x2000)
            {
                memmove(dst, src, (size_t)moved * sizeof(uint32_t));
                const int got = ReadCompressedBufferData((char*)(dst + moved), std::min(remaining, avail - moved));
                if (got < 0)
                {
                    FlushList();
                    LogDump::LogA((char*)"Error during refill\n");
                    return false;
                }
                remaining -= got;
                end = dst + moved + got;
                src = dst;
            }
        }

        const uint32_t header = *src++;

        if (header & 0x80000000)
        {
            //  Wrap marker: the segment continues at BufferData.
            const int consumed = (int)(src - BufferData) - index;
            src = BufferData;
            end = BufferData + (count - consumed);
            continue;
        }

        const uint32_t entityId = (((header & 0xF000) + 0x1000) << 8) | ((header >> 16) & 0x7FFF);
        const int blockIndex = (int)((entityId >> 20) & 7) - 1;
        const int propertyIndex = (int)(header & 0xFFF);
        const bool blockSelected = (blockMask & (1u << (blockIndex & 31))) != 0;

        Node* const entity = (Node*)g_AssetManager->FindEntityById(entityId);

        if (propertyIndex != 0)
        {
            DataType* const propertyType = (entity && entity->m_ScriptEntity)
                ? entity->m_ScriptEntity->PropertyByIndex(propertyIndex) : nullptr;
            if (!propertyType)
                break;  //  Port guard: the native dereferences unchecked.

            if (blockSelected)
            {
                //  Native temp is the 16-byte stack slot at [esp+0x28];
                //  the larger port buffer only avoids an overflow for
                //  wide struct values.
                uint32_t temp[16] = {};
                const int payloadSize = propertyType->CopyAndAllocate((const char*)src, (char*)temp);
                if (payloadSize <= 0)
                    break;  //  Port guard: native would loop on a zero-sized copy.
                src += payloadSize;
                entity->_86A860(propertyIndex, temp);
                propertyType->Delete((char*)temp);
            }
            else
            {
                const int payloadSize = propertyType->MakeCopy((char*)src);
                if (payloadSize <= 0)
                    break;  //  Port guard: native would loop on a zero-sized copy.
                src += payloadSize;
            }
            continue;
        }

        if (entity == nullptr)
            break;  //  Port guard: the native dereferences the resolved entity unchecked.

        if (!blockSelected)
        {
            //  Skip script-thread data: [size][payload], payload length is
            //  the first payload word (@0x48CD40 is a plain *arg accessor).
            const uint32_t size = *src++;
            if (size)
                src += *src;
            continue;
        }

        //  ---- restore a script thread record ----
        if (entity->m_ScriptData && entity->m_ScriptData->m_ScriptThread)
        {
            entity->StoreScriptData();  //  @86B610

            Defragmentator* const defragmentator = entity->m_Defragmentator;
            EntityScriptData* const scriptData = entity->m_ScriptData;

            if (ScriptThread::LatestScriptDataCacheIndex == 6)
            {
                //  Cache full: release the script data chunk instead of
                //  caching it. Native divides by 6 off [defrag+0x10]
                //  (@48EE14 does the same); this matches the port's
                //  established mapping in ScriptThread::RunRestAndReset.
                defragmentator->Deallocate(((char*)scriptData - (char*)defragmentator->m_AllocatedSpace) / 12);
            }
            else
            {
                scriptData->m_ScriptThread->Reset();    //  @48E930
                scriptData->m_ScriptThread->ClearScriptNode();  //  native [thread+0x38] = 0
                ScriptThread::ScriptDataCache[ScriptThread::LatestScriptDataCacheIndex].m_ScriptData = scriptData;
                ScriptThread::ScriptDataCache[ScriptThread::LatestScriptDataCacheIndex].m_Defragmentator = defragmentator;
                ScriptThread::LatestScriptDataCacheIndex++;
            }

            entity->SetScriptData(nullptr, nullptr);   //  @48B700
        }

        const uint32_t marker = *src++;
        if (!marker)
            continue;

        entity->StoreScriptData();  //  @86B610

        Defragmentator* defragmentator = (Defragmentator*)MemoryManager::GetDefragmentator(AllocatorIndex::DEFRAGMENTING);
        EntityScriptData* scriptData;

        if (ScriptThread::LatestScriptDataCacheIndex)
        {
            //  Cache is a stack (top = idx-1); the native body reads at
            //  [idx] and then decrements, which reads the empty slot above
            //  the top -- the same quirk documented in Scriptbaked::_48A7E0.
            //  The port pops the top entry (pre-decrement).
            --ScriptThread::LatestScriptDataCacheIndex;
            const auto& entry = ScriptThread::ScriptDataCache[ScriptThread::LatestScriptDataCacheIndex];
            scriptData = entry.m_ScriptData;
            defragmentator = entry.m_Defragmentator;
            scriptData->m_ScriptThread->SetScriptNode(entity);   //  @48CCD0
        }
        else
        {
            //  Native allocates the thread from defragmentator 9 and
            //  placement-constructs it (@0x8AAA0F); the port creates the
            //  thread and registers it into a space slot (see
            //  Defragmentator::FindScriptThreadSpaceIndex).
            ScriptThread* const newThread = new ScriptThread(entity);
            scriptData = (EntityScriptData*)&defragmentator->m_AllocatedSpace[defragmentator->FindScriptThreadSpaceIndex(newThread)];
        }

        entity->SetScriptData(defragmentator, scriptData);  //  @48B700
        const int consumed = scriptData->m_ScriptThread->RestoreFromBuffer((int*)src);  //  @48E9E0
        if (consumed <= 0)
            break;  //  Port guard: native would loop on an empty restore.
        src += consumed;
    }

    return true;
}

//  Purpose: drain every sealed segment in List_1 (@0x8AAB10,
//  __thiscall, no args). Walks from the current node to the sentinel,
//  replaying each entry through _8AA770 with the whole block mask and
//  advancing Size to the sum of the entry's three size fields; stops
//  and returns false when a segment fails to replay.
bool TransactionBuffer::_8AAB10()
{
    if (List_1.size() > 1)
    {
        for (auto it = std::next(List_1.begin()); it != List_1.end(); ++it)
        {
            BufferList& entry = *it;
            if (!_8AA770(entry._f4 + entry.DataBufferSize, entry.TransactionBufferSize, 0xFFFFFFFF))
                return false;

            Size = (size_t)(entry.TransactionBufferSize + entry._f4 + entry.DataBufferSize);
        }
        ListHeadPtr = &List_1.begin();
    }

    return true;
}

//  Purpose: rewind the buffer to its sealed state, matching
//  SceneSaveLoad::ResetGame's native @874DC3..@874E62 sequence: seal the
//  pending tail [Size, Size+tailLength) via _8AAE20, replay the entry just
//  appended (List_1 tail) through _8AA770 with blockMask, keep the tail's
//  Size on success, and finally flush the list.
bool TransactionBuffer::Rewind(const int tailLength, const uint32_t blockMask)
{
    _8AAE20(tailLength, 0, 0, 0);

    bool result = true;
    if (List_1.size() > 1)
    {
        const BufferList& sealed = List_1.back();
        result = _8AA770(sealed.DataBufferSize, sealed._f4, blockMask);
        if (result)
            Size = (size_t)sealed.DataBufferSize;
    }

    FlushList();
    return result;
}
