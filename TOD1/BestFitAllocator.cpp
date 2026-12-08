#include "BestFitAllocator.h"
#include "LogDump.h"

uint32_t BestFitAllocator::MinimumSize;

uint32_t BestFitAllocator::FindSuitableBlock(const uint32_t size) const
{
    uint32_t j = 0;
    uint32_t i = 19;

    do
    {
        const uint32_t blockIndex = j + (i - j) / 2;
        if (size <= field_24[blockIndex].field_4)
            i = j + (i - j) / 2;

        if (size > field_24[blockIndex].field_4)
            j = blockIndex;
    } while (i > j + 1);

    if (size > field_24[j].field_4)
        return i;
    else
        return j;
}

//  Clean best-fit semantics (derived - the native split helper @479290 is a
//  SecuROM VM thunk with no recoverable body in the unpacked EXE, and the
//  previous in-tree bodies mixed up byte/word pointer arithmetic, which
//  corrupted the free lists on the first allocation; see step8 churn tests).
//  Physical layout per block (8-byte aligned addresses):
//    word[0] = next physical block header, or the block itself for the last
//    word[1] = (prev block header >> 2) | used bit30 | first-block bit31
//    word[2..3] (free blocks only) = free-list next/prev links
//  Data capacity = bytes to next block (or arena end) minus the 8-byte header.
//  Splits happen at 8-byte granularity; a remainder needs >= 32 total bytes
//  (header + free-list links + a usable data area) to become its own block.

namespace
{
    constexpr uint32_t kUsedBit = 0x40000000u;
    constexpr uint32_t kPrevMask = 0x3FFFFFFFu;
    constexpr uint32_t kFlagMask = 0xC0000000u;
    constexpr uint32_t kMinRemainderTotal = 32;
}

uint32_t* BestFitAllocator::BlockNext(uint32_t* ptr) const
{
    uint32_t* next = (uint32_t*)ptr[0];
    if (next <= ptr)
        next = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);
    return next;
}

uint32_t BestFitAllocator::BlockDataSize(uint32_t* ptr) const
{
    return (uint32_t)((uint8_t*)BlockNext(ptr) - (uint8_t*)ptr) - 8;
}

uint32_t* BestFitAllocator::BlockPrev(const uint32_t* ptr) const
{
    return (uint32_t*)(((uint32_t)ptr[1] & kPrevMask) << 2);
}

bool BestFitAllocator::IsBlockUsed(const uint32_t* ptr) const
{
    return (ptr[1] & kUsedBit) != 0;
}

void BestFitAllocator::RecomputeCounters()
{
    BlocksFree = 0;
    BlocksUsed = 0;
    BytesAvailable = 0;
    for (uint32_t* block = DataPtr; block;)
    {
        if (IsBlockUsed(block))
            ++BlocksUsed;
        else
        {
            ++BlocksFree;
            BytesAvailable += BlockDataSize(block);
        }
        uint32_t* next = (uint32_t*)block[0];
        if (next <= block)
            break;
        block = next;
    }
}

uint32_t* BestFitAllocator::_479290(uint32_t* ptr, const uint32_t a2, const uint32_t requestedSize)
{
    //  Split `ptr` (whose data capacity is a2) so its data capacity becomes
    //  requestedSize; the remainder becomes a new free block. Returns the
    //  remainder header, or nullptr without changing anything when the
    //  remainder would be too small to stand alone.
    if (!ptr || requestedSize > a2)
        return nullptr;

    const uint32_t total = a2 + 8;
    const uint32_t neededTotal = (uint32_t)ALIGN_8BYTESUP(8 + requestedSize);
    if (total - neededTotal < kMinRemainderTotal)
        return nullptr;

    const bool wasFree = !IsBlockUsed(ptr);
    if (wasFree)
        _478E80(ptr);

    uint32_t* remainder = (uint32_t*)((uint8_t*)ptr + neededTotal);
    const uint32_t oldNextRaw = ptr[0];

    remainder[0] = oldNextRaw;
    remainder[1] = ((uint32_t)ptr >> 2) & kPrevMask;
    remainder[2] = 0;
    remainder[3] = 0;
    remainder[4] = 0;
    remainder[5] = 0;

    ptr[0] = (uint32_t)remainder;

    uint32_t* oldNext = (uint32_t*)oldNextRaw;
    if (oldNext > remainder)
        oldNext[1] = (oldNext[1] & kFlagMask) | (((uint32_t)remainder >> 2) & kPrevMask);

    if (wasFree)
        _478F70(ptr);
    _478F70(remainder);

    return remainder;
}

void BestFitAllocator::_478E80(uint32_t* ptr)
{
    //  Remove a free block from its bucket list (derived clean semantics;
    //  the native @478E80 body operated on same-size sublists via header
    //  words [4]/[5], which this implementation does not maintain).
    if (!ptr)
        return;
    const uint32_t blockIndex = FindSuitableBlock(BlockDataSize(ptr));
    if (blockIndex >= 20)
        return;
    BlockInfo& bucket = field_24[blockIndex];

    uint32_t* prev = (uint32_t*)ptr[3];
    uint32_t* next = (uint32_t*)ptr[2];
    if (prev)
        prev[2] = (uint32_t)next;
    else if (bucket.DataPtr == ptr)
        bucket.DataPtr = next;
    if (next)
        next[3] = (uint32_t)prev;
    if (bucket.field_8 > 0)
        --bucket.field_8;
    ptr[2] = 0;
    ptr[3] = 0;
    ptr[4] = 0;
    ptr[5] = 0;
}

void BestFitAllocator::_478F70(uint32_t* ptr)
{
    //  Link a free block at the head of its size bucket. The native insert
    //  (@478F70) keeps buckets sorted ascending with same-size sublists;
    //  AllocateAligned scans the whole bucket for a fitting block, so head
    //  insertion is semantically equivalent here.
    if (!ptr)
        return;
    const uint32_t blockIndex = FindSuitableBlock(BlockDataSize(ptr));
    if (blockIndex >= 20)
        return;
    BlockInfo& bucket = field_24[blockIndex];

    ptr[3] = 0;
    ptr[2] = (uint32_t)bucket.DataPtr;
    if (bucket.DataPtr)
        bucket.DataPtr[3] = (uint32_t)ptr;
    bucket.DataPtr = ptr;
    ++bucket.field_8;
    ptr[4] = 0;
    ptr[5] = 0;
}

void BestFitAllocator::_478910(const uint32_t blockIndex)
{
    //  Derived no-op: the native rebalance moves blocks between neighbouring
    //  buckets to keep field_4 thresholds/search tight. With fixed ctor
    //  thresholds (bucket 19 = INT_MAX) and an upward bucket scan on each
    //  allocation it is a performance heuristic only, and it operated on the
    //  same-size sublists this implementation does not maintain.
    (void)blockIndex;
}

void BestFitAllocator::_4790C0(uint32_t* ptr, uint32_t* ptr1)
{
    //  Merge following physical blocks into `ptr` while they are free
    //  (stopping before `ptr1` when given). `ptr` keeps its used/free state.
    uint32_t* block = ptr;
    while (block)
    {
        uint32_t* next = (uint32_t*)block[0];
        if (next <= block || next == ptr1 || IsBlockUsed(next))
            break;

        const bool wasFree = !IsBlockUsed(block);
        if (wasFree)
            _478E80(block);
        _478E80(next);

        const uint32_t followingRaw = next[0];
        block[0] = followingRaw;
        uint32_t* following = (uint32_t*)followingRaw;
        if (following > next)
            following[1] = (following[1] & kFlagMask) | (((uint32_t)block >> 2) & kPrevMask);
        next[2] = next[3] = next[4] = next[5] = 0;

        if (wasFree)
            _478F70(block);
    }
}

void BestFitAllocator::_479180(uint32_t* ptr)
{
    //  Merge preceding physical blocks into a free block while they are free.
    uint32_t* block = ptr;
    while (block && !IsBlockUsed(block))
    {
        uint32_t* prev = BlockPrev(block);
        if (!prev || prev == block || (DataPtr && prev < DataPtr) || IsBlockUsed(prev))
            break;

        _478E80(block);
        _478E80(prev);

        prev[0] = block[0];
        uint32_t* next = (uint32_t*)block[0];
        if (next > block)
            next[1] = (next[1] & kFlagMask) | (((uint32_t)prev >> 2) & kPrevMask);
        block[2] = block[3] = block[4] = block[5] = 0;

        block = prev;
        _478F70(block);
    }
}

BestFitAllocator::BestFitAllocator()
{
    MESSAGE_CLASS_CREATED(BestFitAllocator);

    //  Native FUN_00478740 (observed): 20 buckets ascending from 32, each
    //  threshold grown by 1.5x. The decompiled loop here ran i=20..1, writing
    //  field_24[20] out of bounds, leaving field_24[0] uninitialised and the
    //  thresholds descending (FindSuitableBlock @479780 assumes ascending).
    uint32_t k = 32;
    for (uint32_t i = 0; i < 20; i++)
    {
        field_24[i].DataPtr = nullptr;
        field_24[i].field_4 = k;
        field_24[i].field_8 = 0;

        k = (uint32_t)((float)k * 1.5f);
    }

    field_24[19].field_4 = 0x7FFFFFFF;  //  NOTE: NaN.

    DataPtr = nullptr;
    BytesAvailable = NULL;
    BlocksFree = NULL;
    BlocksUsed = NULL;

    MinimumSize = 16;
}

void* BestFitAllocator::Allocate_A(size_t size, const char* const fileName, const unsigned int fileLineNumber)
{
    return AllocateAligned(size, 8, fileName, fileLineNumber);
}

void* BestFitAllocator::AllocateAligned(size_t size, size_t alignment, const char* const fileName, const unsigned int fileLineNumber)
{
    stub9();

    if (alignment < 8)
        alignment = 8;

    if (size < MinimumSize)
        size = MinimumSize;

    const uint32_t sizeAligned = ALIGN_4BYTESUP(size);
    uint32_t suitableBlockIndex = FindSuitableBlock(sizeAligned);

    if (suitableBlockIndex >= 20)
    {
        stub9();
        return nullptr;
    }

    //  Walk free-list buckets from the suitable bucket upward, trying each
    //  block until PlacementNewAligned succeeds (derived reconstruction of
    //  the @478820 loop; the bucket list links are words [2]/[3] here).
    for (uint32_t index = suitableBlockIndex; index < 20; ++index)
    {
        for (uint32_t* dataPtr = field_24[index].DataPtr; dataPtr;)
        {
            uint32_t* const nextFree = (uint32_t*)dataPtr[2];
            if (BlockDataSize(dataPtr) >= sizeAligned)
            {
                void* newDataPtr = (void*)PlacementNewAligned(dataPtr, sizeAligned, fileName, fileLineNumber, alignment);
                if (newDataPtr)
                {
                    stub9();
                    return newDataPtr;
                }
            }
            dataPtr = nextFree;
        }
    }

    stub9();
    return nullptr;
}

void BestFitAllocator::Free(void* ptr)
{
    stub9();

    if (!ptr)
        return;

    uint32_t* dataPtr = (uint32_t*)ptr - 2;
    dataPtr[1] &= ~kUsedBit;

    _478F70(dataPtr);
    _4790C0(dataPtr, nullptr);
    _479180(dataPtr);

    RecomputeCounters();
    stub9();
}

void BestFitAllocator::FreeAligned(void* ptr)
{
    Free(ptr);
}

void* BestFitAllocator::Realloc(void* oldptr, size_t newsize, const char* const fileName, const unsigned int fileLineNumber)
{
    stub9();

    uint32_t sizeAligned = (uint32_t)newsize;
    if (newsize < MinimumSize && newsize != 0)
        sizeAligned = MinimumSize;
    sizeAligned = ALIGN_4BYTESUP(sizeAligned);

    if (!oldptr)
        return Allocate_A(sizeAligned, fileName, fileLineNumber);

    if ((int)sizeAligned < 1)
    {
        Free(oldptr);
        return nullptr;
    }

    uint32_t* blockPtr = (uint32_t*)oldptr - 2;
    const uint32_t dataSize = BlockDataSize(blockPtr);

    //  Case 1: shrink or keep in place.
    if (sizeAligned <= dataSize)
    {
        _479290(blockPtr, dataSize, sizeAligned);
        uint32_t* remainder = (uint32_t*)blockPtr[0];
        if (remainder > blockPtr && !IsBlockUsed(remainder))
            _4790C0(remainder, nullptr);
        RecomputeCounters();
        stub9();
        return oldptr;
    }

    //  Case 2: merge the adjacent free block and try to expand in place.
    _4790C0(blockPtr, nullptr);
    const uint32_t expandedSize = BlockDataSize(blockPtr);

    if (sizeAligned <= expandedSize)
    {
        _479290(blockPtr, expandedSize, sizeAligned);
        uint32_t* remainder = (uint32_t*)blockPtr[0];
        if (remainder > blockPtr && !IsBlockUsed(remainder))
            _4790C0(remainder, nullptr);
        RecomputeCounters();
        stub9();
        return oldptr;
    }

    //  Case 3: allocate, copy, free the old block. On allocation failure the
    //  old block is left intact (the previous in-tree body freed it).
    void* newptr = Allocate_A(sizeAligned, fileName, fileLineNumber);
    if (!newptr)
    {
        stub9();
        return nullptr;
    }
    const uint32_t copySize = expandedSize < sizeAligned ? expandedSize : sizeAligned;
    memcpy(newptr, oldptr, copySize);
    Free(oldptr);
    stub9();
    return newptr;
}

uint32_t BestFitAllocator::GetDataSize(uint32_t* ptr)
{
    //  `ptr` is a user (data) pointer; report its block's data capacity.
    if (!ptr)
        return 0;
    return BlockDataSize(ptr - 2);
}

void BestFitAllocator::stub9()
{
    return;
}

void BestFitAllocator::CallMethodAtOffset20()
{
    return;
}

void BestFitAllocator::SetNameAndAllocatedSpaceParams(void* bufferptr, const char* const name, int size)
{
    Allocator::SetNameAndAllocatedSpaceParams(bufferptr, name, size);

    uint32_t* dataBlockPtr = (uint32_t*)(ALIGN_16BYTESUP((uint32_t)AllocatedSpacePtr) - 8);
    dataBlockPtr[0] = (uint32_t)dataBlockPtr;
    dataBlockPtr[1] = ((uint32_t)dataBlockPtr >> 2) & 0x3FFFFFFF | 0x80000000;  //  NOTE: bits: [30] -> is being used, [31] -> ? (set to 1 here).
    //  NOTE: neat trick to store additional info in the pointer without wasting space for additional member variable:
    //      since we know that all pointers are aligned by 16 bytes (lowest 2 bits) we can drop them and store that
    //      additional info in the highest 2 bits.
    dataBlockPtr[2] = 0;
    dataBlockPtr[3] = 0;
    dataBlockPtr[4] = 0;
    dataBlockPtr[5] = 0;

    const uint32_t bestBlock = FindSuitableBlock((uint32_t)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize - (uint8_t*)dataBlockPtr - 8));

    field_24[bestBlock].DataPtr = dataBlockPtr;
    field_24[bestBlock].field_8 = 1;

    DataPtr = dataBlockPtr;
    RecomputeCounters();
}

const int BestFitAllocator::GetFreeMemory() const
{
    return BytesAvailable;
}

const int BestFitAllocator::GetAllocatedElementsTotal() const
{
    return BlocksUsed;
}

const int BestFitAllocator::GetUsedBlocksTotal() const
{
    return BlocksUsed;
}

#ifdef INCLUDE_FIXES
const char* const BestFitAllocator::GetAllocatorName() const
{
    return "BestFitAllocator";
}
#endif

const int BestFitAllocator::GetFreeBlocksTotal() const
{
    return BlocksFree;
}

const int BestFitAllocator::GetBiggestUsedMemoryBlock() const
{
    //  Despite the name, this walks the free-list buckets and returns the size of the largest
    //  FREE block (native FUN_00478AE0). field_24[0..19] are the 20 free-list buckets.
    uint32_t biggestFreeBlock = 0;
    for (int i = 19; i >= 0; --i)
    {
        for (uint32_t* dataPtr = field_24[i].DataPtr; dataPtr; dataPtr = (uint32_t*)dataPtr[2])
        {
            const uint32_t currentBlockSize = BlockDataSize(dataPtr);
            if (currentBlockSize > biggestFreeBlock)
                biggestFreeBlock = currentBlockSize;
        }
    }
    return biggestFreeBlock;
}

const int BestFitAllocator::GetAvailableMemory() const
{
    //  Total data capacity of all free blocks (derived; the native body
    //  summed the same-size sublists this implementation does not keep).
    uint32_t memoryAvailable = 0;
    for (uint32_t i = 0; i < 20; ++i)
    {
        for (uint32_t* dataPtr = field_24[i].DataPtr; dataPtr; dataPtr = (uint32_t*)dataPtr[2])
            memoryAvailable += BlockDataSize(dataPtr);
    }
    return (int)memoryAvailable;
}

void BestFitAllocator::Dump() const
{
    LogDump::LogA("BestFitAllocator contents:\n");
    LogDump::LogA("-----------------------------\n");

    uint32_t blockIndex = 0;
    for (uint32_t* dataPtr = DataPtr; dataPtr; ++blockIndex)
    {
        const bool isUsed = IsBlockUsed(dataPtr);
        LogDump::LogA("%d\t: %x\t : %s\t : %d\n",
            blockIndex,
            dataPtr,
            isUsed ? "used" : "free",
            BlockDataSize(dataPtr)
        );
        uint32_t* next = (uint32_t*)*dataPtr;
        if (next <= dataPtr)
            break;
        dataPtr = next;
    }

    LogDump::LogA("-----------------------------\n");
}

int BestFitAllocator::PlacementNew(uint32_t* ptr, const uint32_t size, const char* const fileName, const unsigned int fileLineNumber)
{
    return PlacementNewAligned(ptr, size, fileName, fileLineNumber, 8);
}

int BestFitAllocator::PlacementNewAligned(uint32_t* ptr, const uint32_t size, const char* const fileName, const unsigned int fileLineNumber, int alignment)
{
    //  Native FUN_00479350, clean-semantics body (derived): align the data
    //  area by splitting off a pad block, split off any tail remainder, then
    //  unlink from the free list and mark the block used (bit 30).
    CallMethodAtOffset20();

    if (!ptr) {
        CallMethodAtOffset20();
        return NULL;
    }
    if (alignment < 8)
        alignment = 8;

    uint32_t* block = ptr;

    //  If the data area (block + 8 bytes) is not aligned, split off a pad
    //  block first; the returned remainder block's data area is aligned.
    const uint32_t dataAddr = (uint32_t)((uint8_t*)block + 8);
    const uint32_t modulo = dataAddr % (uint32_t)alignment;
    if (modulo != 0) {
        //  First block keeps padData bytes of data capacity; its total size
        //  (8 + padData) then puts the remainder's data area (header + 8)
        //  exactly on the alignment boundary. Bumped by whole alignment
        //  steps so the pad block keeps at least MinimumSize of data.
        int32_t padData = (int32_t)alignment - (int32_t)modulo - 8;
        while (padData < (int32_t)MinimumSize)
            padData += (int32_t)alignment;
        uint32_t* remainder = _479290(block, BlockDataSize(block), (uint32_t)padData);
        if (!remainder) {
            CallMethodAtOffset20();
            return NULL;
        }
        block = remainder;
    }

    const uint32_t availData = BlockDataSize(block);
    if (availData < size) {
        CallMethodAtOffset20();
        return NULL;
    }

    //  Split off the tail remainder when the block is larger than needed.
    _479290(block, availData, size);

    //  Remove from the free list and mark in-use (bit 30).
    _478E80(block);
    block[1] |= kUsedBit;

    RecomputeCounters();
    CallMethodAtOffset20();
    return (int)((uint8_t*)block + 8);
}

int* BestFitAllocator::GetMemoryContents() const
{
    return (int32_t*)DataPtr;
}

const int BestFitAllocator::stub27() const
{
    return DataPtr[1] * 4;
}

uint32_t* BestFitAllocator::GetNextDataPtr(int* a1) const
{
    return (uint32_t*)*a1 == DataPtr ? nullptr : (uint32_t*)*a1;
}

const int BestFitAllocator::stub29(int* a1) const
{
    return DataPtr ? NULL : (4 * a1[1]);
}

char BestFitAllocator::OwnsPointer(int* a1) const
{
    return (a1[1] >> 30) & 1;
}

char BestFitAllocator::CanExpandData(uint32_t* ptr, const uint32_t size, const uint32_t alignment) const
{
    //  `ptr` is a block header (Defragmentator passes its free block). The
    //  block can host `size` bytes at `alignment` when its data area plus
    //  any alignment pad (and a minimum remainder) fits.
    if (!ptr)
        return 0;
    const uint32_t dataBlockSize = BlockDataSize(ptr);
    const uint32_t align = alignment ? alignment : 8;
    const uint32_t dataPtrModulo = (uint32_t)((uint8_t*)ptr + 8) % align;

    uint32_t closestAlignedSize = align - dataPtrModulo + 24;
    uint32_t possibleSize = align - dataPtrModulo - 8;
    while (possibleSize < MinimumSize)
    {
        possibleSize += align;
        closestAlignedSize += align;
    }

    if (dataPtrModulo)
        return (char)(dataBlockSize >= closestAlignedSize + size);
    return (char)(dataBlockSize >= size);
}

uint32_t* BestFitAllocator::GetObjectDataPtr(void* ptr) const
{
    return (uint32_t*)((uint8_t*)ptr + 8);
}

uint32_t* BestFitAllocator::GetHeaderDataPtr(void* ptr) const
{
    return (uint32_t*)((uint8_t*)ptr - 8);
}

char BestFitAllocator::TryExpandBy(uint8_t* ptr, uint32_t size)
{
    //  Ensure the block at user pointer `ptr` has at least `size` bytes of
    //  data capacity, expanding in place (merge/split) when possible.
    if ((int)size < 1)
        return true;

    uint32_t target = size < MinimumSize ? MinimumSize : size;
    target = ALIGN_4BYTESUP(target);

    if (!ptr)
    {
        void* testAlloc = Allocate_A(target, nullptr, 0);
        if (!testAlloc)
            return false;
        Free(testAlloc);
        return true;
    }

    uint32_t* blockPtr = (uint32_t*)ptr - 2;

    if (BlockDataSize(blockPtr) >= target)
    {
        _479290(blockPtr, BlockDataSize(blockPtr), target);
        uint32_t* remainder = (uint32_t*)blockPtr[0];
        if (remainder > blockPtr && !IsBlockUsed(remainder))
            _4790C0(remainder, nullptr);
        RecomputeCounters();
        return true;
    }

    _4790C0(blockPtr, nullptr);
    if (BlockDataSize(blockPtr) >= target)
    {
        _479290(blockPtr, BlockDataSize(blockPtr), target);
        uint32_t* remainder = (uint32_t*)blockPtr[0];
        if (remainder > blockPtr && !IsBlockUsed(remainder))
            _4790C0(remainder, nullptr);
        RecomputeCounters();
        return true;
    }

    void* testAlloc = Allocate_A(target, nullptr, 0);
    if (!testAlloc)
        return false;
    Free(testAlloc);
    return true;
}

int BestFitAllocator::GetMemoryReserved()
{
    return BlocksFree + BlocksUsed;
}