#include "TransactionBuffer.h"
#include "AssetManager.h"
#include "Node.h"
#include "LogDump.h"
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
//  computed from the buffer data pointer, and by the save/load
//  path). Native sequence: @8AAFF0 seek (evicts list nodes before
//  the current node, flushing entirely via @8751D0 when the list
//  is empty and current==sentinel), the @8aae95 head-expiry loop
//  (unlinks head nodes whose [GameTimeMs, +size] window precedes
//  the new segment window), then @8AB100/@8AAFB0 appends a 24-byte
//  payload node at the tail and @8AB1A0 bumps the count; the
//  epilogue resets current to the sentinel and zeroes
//  Size/_f20 when the count is 0. Port model: the seek prefix is
//  empty by construction (no current-node pointer -- see
//  _8AAD20), expiry evicts leading real entries whose RealTimeMs
//  precedes startTime (documented reconstruction of the @8aae95
//  window test), and the appended payload stores the four call
//  args by field name ({index, arg2, Size, nullptr, startTime, now}).
void TransactionBuffer::_8AAE20(int index, int arg2, int startTime, int now)
{
    while (List_1.size() > 1)
    {
        const auto it = std::next(List_1.begin());
        if (it->RealTimeMs >= startTime)
            break;
        List_1.erase(it);
    }

    List_1.push_back(BufferList{ index, arg2, (int)Size, nullptr, startTime, now });
    ListHeadPtr = &List_1.begin();
    //  Native epilogue zeroes Size/_f20 only when the node count
    //  is 0; after the append the count is >= 1, so no store here.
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