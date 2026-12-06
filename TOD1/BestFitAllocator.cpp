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

uint32_t* BestFitAllocator::_479290(uint32_t* ptr, const uint32_t a2, const uint32_t requestedSize)
{
    const uint32_t requestedSizeAligned = ALIGN_16BYTESUP(requestedSize) - 8;
    if (a2 <= requestedSizeAligned - 24)
        return nullptr;

    if ((*(ptr + 1) & 0x40000000) == 0)
        _478E80(ptr);

    uint32_t* dataPtr = ptr + ALIGN_16BYTESUP(requestedSize);
    uint32_t* nextDataPtr = (uint32_t*)*ptr;

    dataPtr[0] = *ptr;

    *(nextDataPtr + 4) ^= ( *(nextDataPtr + 4) ^ ((uint32_t)dataPtr >> 2) ) ^ 0x3FFFFFFF;

    dataPtr[1] = (uint32_t)(ptr + ALIGN_16BYTESUP(requestedSize) + 12) & 0x3FFFFFFF | 0x80000000;
    dataPtr[1] = (dataPtr[1] ^ ((uint32_t)ptr >> 2)) & 0x3FFFFFFF;
    dataPtr[4] = 0;
    dataPtr[5] = 0;

    const bool _b0 = (*(ptr + 1) & 0x40000000) == 0;

    *ptr = (uint32_t)dataPtr;

    if (_b0)
        _478F70(ptr);

    _478F70(dataPtr);

    BlocksFree++;

    return ptr + ALIGN_16BYTESUP(requestedSize);
}

void BestFitAllocator::_478E80(uint32_t* ptr)
{
    uint32_t* nextDataPtr = (uint32_t*)*ptr;
    if (*ptr <= (uint32_t)ptr)
        nextDataPtr = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);

    const uint32_t blockId = FindSuitableBlock(nextDataPtr - ptr - 8);
    uint32_t* dataPtr = (uint32_t*)*(ptr + 5);
    if (dataPtr)
    {
        dataPtr[4] = *(ptr + 4);
        uint32_t* _ptr = (uint32_t*)*(ptr + 4);
        if (_ptr)
            _ptr[5] = *(ptr + 5);

        _478910(blockId);
        return;
    }

    dataPtr = (uint32_t*)*(ptr + 4);
    if (!dataPtr)
    {
        field_24[blockId].field_8--;

        uint32_t* _ptr = (uint32_t*)*(ptr + 2);
        if (_ptr)
            _ptr[3] = *(ptr + 3);

        _ptr = (uint32_t*)*(ptr + 3);
        if (_ptr)
            _ptr[2] = *(ptr + 2);

        uint32_t* blockPtr = field_24[blockId].DataPtr;
        if (ptr == blockPtr)
        {
            blockPtr = (uint32_t*)*(ptr + 2);
            _478910(blockId);

            return;
        }

        _478910(blockId);

        return;
    }

    dataPtr[2] = *(ptr + 2);
    dataPtr[3] = *(ptr + 3);

    uint32_t* _ptr = (uint32_t*)*(ptr + 2);
    if (_ptr)
        _ptr[3] = (uint32_t)dataPtr;

    _ptr = (uint32_t*)*(ptr + 3);
    if (_ptr)
        _ptr[2] = (uint32_t)dataPtr;

    uint32_t* blockPtr = field_24[blockId].DataPtr;
    if (ptr == blockPtr)
        blockPtr = dataPtr;

    dataPtr[5] = 0;

    _478910(blockId);
}

void BestFitAllocator::_478F70(uint32_t* ptr)
{
    //  Insert a free block into the ascending-sorted free-list bucket it belongs to
    //  (native FUN_00478f70).
    uint32_t* nextPhys = (uint32_t*)*ptr;
    if (*ptr <= (uint32_t)ptr)
        nextPhys = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);
    const int32_t dataSize = (int32_t)((uint8_t*)nextPhys - (uint8_t*)ptr) - 8;

    const uint32_t blockIndex = FindSuitableBlock((uint32_t)dataSize);
    uint32_t** headPtr = reinterpret_cast<uint32_t**>(&field_24[blockIndex].DataPtr);
    uint32_t* cur = *headPtr;

    if (!cur) {
        // Empty bucket
        *headPtr = ptr;
        ptr[3] = 0;
    } else {
        // Walk the ascending-sorted bucket list to find the insertion point
        while (true) {
            uint32_t* curNext = (uint32_t*)*cur;
            if (*cur <= (uint32_t)cur)
                curNext = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);
            const int32_t curSize = (int32_t)((uint8_t*)curNext - (uint8_t*)cur) - 8;

            if (dataSize < curSize) {
                // ptr is smaller than cur: insert BEFORE cur (ascending sorted)
                field_24[blockIndex].field_8++;
                if (cur[3] != 0) {
                    // cur has a predecessor: splice ptr between prev and cur
                    reinterpret_cast<uint32_t*>(cur[3])[2] = (uint32_t)ptr;
                    ptr[3] = cur[3];
                    cur[3] = (uint32_t)ptr;
                    ptr[2] = (uint32_t)cur;
                } else {
                    // cur is the bucket head: ptr becomes new head
                    *headPtr = ptr;
                    ptr[3] = 0;
                    cur[3] = (uint32_t)ptr;
                    ptr[2] = (uint32_t)cur;
                }
                ptr[4] = 0;
                ptr[5] = 0;
                _478910(blockIndex);
                return;
            }

            uint32_t* bucketNext = (uint32_t*)cur[2];

            if (dataSize == curSize) {
                // Same size: ptr becomes the new anchor, cur demoted to same-size sub-list
                if (bucketNext)
                    bucketNext[3] = (uint32_t)ptr;
                if (cur[3] != 0)
                    reinterpret_cast<uint32_t*>(cur[3])[2] = (uint32_t)ptr;
                if ((uint32_t*)*headPtr == cur)
                    *headPtr = ptr;
                ptr[2] = cur[2];
                ptr[3] = cur[3];
                cur[2] = 0;
                cur[3] = 0;
                ptr[4] = (uint32_t)cur;
                ptr[5] = 0;
                cur[5] = (uint32_t)ptr;
                _478910(blockIndex);
                return;
            }

            // ptr is larger than cur: keep walking
            if (!bucketNext) break;
            cur = bucketNext;
        }

        // Reached the tail: append ptr as the largest entry in the bucket
        cur[2] = (uint32_t)ptr;
        ptr[3] = (uint32_t)cur;
    }

    // Common tail: new size group appended (or first in an empty bucket)
    ptr[5] = 0;
    ptr[4] = 0;
    ptr[2] = 0;
    field_24[blockIndex].field_8++;
    _478910(blockIndex);
}

#pragma message(TODO_IMPLEMENTATION)
void BestFitAllocator::_478910(const uint32_t blockIndex)
{
    const uint32_t blockSize = field_24[blockIndex].field_8;
    if (blockSize < 8)
        return;
}

void BestFitAllocator::_4790C0(uint32_t* ptr, uint32_t* ptr1)
{
    while (true)
    {
        const bool flagSet = (ptr[1] & 0x40000000) == 0x40000000;
        if ((*(uint32_t*)(*ptr + 4) & 0x40000000) == 0)
        {
            while ((uint32_t)ptr < *ptr)
            {
                if (ptr1 && (uint32_t*)*ptr == ptr1)
                    return;

                if (!flagSet)
                    _478E80(ptr);

                _478E80((uint32_t*)*ptr);

                *(uint32_t*)(*(uint32_t*)*ptr + 4) ^= (*(uint32_t*)(*(uint32_t*)*ptr + 4) ^ ((uint32_t)ptr >> 2)) & 0x3FFFFFFF;
                *ptr = *(uint32_t*)*ptr;

                if (!flagSet)
                    _478F70(ptr);

                --BlocksFree;

                if ((*(uint32_t*)(*ptr + 4) & 0x40000000) != 0)
                    break;
            }
        }

        if (DataPtr != (uint32_t*)*ptr || (ptr[1] & 0x40000000) != 0 || ptr == DataPtr)
            break;

        ptr1 = ptr;
        ptr = DataPtr;
    }
}

void BestFitAllocator::_479180(uint32_t* ptr)
{
    if ((ptr[1] & 0x40000000) == 0 && ptr != DataPtr)
    {
        do
        {
            if (((*(uint32_t*)(4 * ptr[1] + 4)) & 0x40000000) != 0)
                break;

            _478E80(ptr);
            _478E80((uint32_t*)(4 * ptr[1]));

            *(uint32_t*)(4 * ptr[1]) = *ptr;
            *(uint32_t*)(4 * ptr[0]) ^= (*(uint32_t*)(4 + ptr[0]) ^ ((uint32_t)(4 * ptr[1]) >> 2)) & 0x3FFFFFFF;

            ptr = (uint32_t*)(4 * ptr[1]);

            _478F70(ptr);

            --BlocksFree;
        } while (ptr != DataPtr);
    }
}

BestFitAllocator::BestFitAllocator()
{
    MESSAGE_CLASS_CREATED(BestFitAllocator);

    uint32_t k = 32;
    for (uint32_t i = 20; i; i--)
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

    BlockInfo* block = &field_24[suitableBlockIndex];
    uint32_t* dataPtr;
    void* newDataPtr;

    while (true)
    {
        dataPtr = block->DataPtr;
        if (block->DataPtr)
            break;

        suitableBlockIndex++;
        block++;

        if (suitableBlockIndex >= 20)
        {
            stub9();
            return nullptr;
        }

        newDataPtr = (void*)PlacementNewAligned(dataPtr, sizeAligned, fileName, fileLineNumber, alignment);
        if (newDataPtr)
            break;

        dataPtr = (uint32_t*)dataPtr[2];
        if (!dataPtr)
        {
            suitableBlockIndex++;
            block++;

            if (suitableBlockIndex >= 20)
            {
                stub9();
                return nullptr;
            }
        }
    }

    stub9();
    return newDataPtr;
}

void BestFitAllocator::Free(void* ptr)
{
    stub9();

    if (!ptr)
        return;

    uint32_t* dataPtr = (uint32_t*)ptr - 2;
    *((uint32_t*)ptr - 1) &= ~0x40000000;

    _478F70((uint32_t*)ptr - 8);

    uint32_t* dataPtrCopy = (uint32_t*)*dataPtr;
    if (*dataPtr <= (uint32_t)dataPtr)
        dataPtrCopy = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);

    BlocksFree++;
    BytesAvailable += dataPtr - dataPtrCopy;
    BlocksUsed--;

    _4790C0(dataPtr, 0);
    _479180(dataPtr);

    stub9();

}

void BestFitAllocator::FreeAligned(void* ptr)
{
    Free(ptr);
}

void* BestFitAllocator::Realloc(void* oldptr, size_t newsize, const char* const fileName, const unsigned int fileLineNumber)
{
    stub9();

    uint32_t sizeAligned = newsize;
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
    uint32_t* nextPhys = (uint32_t*)*blockPtr;
    if (nextPhys <= blockPtr)
        nextPhys = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);
    const uint32_t dataSize = (uint8_t*)nextPhys - (uint8_t*)blockPtr - 8;

    //  Case 1: shrink or keep in place.
    if (sizeAligned <= dataSize)
    {
        _479290(blockPtr, dataSize, sizeAligned);
        uint32_t* remainder = (uint32_t*)*blockPtr;
        if ((remainder[1] & 0x40000000) == 0)
            _4790C0(remainder, nullptr);
        nextPhys = (uint32_t*)*blockPtr;
        if (nextPhys <= blockPtr)
            nextPhys = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);
        const uint32_t newSize = (uint8_t*)nextPhys - (uint8_t*)blockPtr - 8;
        BytesAvailable = BytesAvailable + newSize - dataSize;
        stub9();
        return oldptr;
    }

    //  Case 2: merge the adjacent free block and try to expand in place.
    _4790C0(blockPtr, nullptr);
    nextPhys = (uint32_t*)*blockPtr;
    if (nextPhys <= blockPtr)
        nextPhys = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);
    const uint32_t expandedSize = (uint8_t*)nextPhys - (uint8_t*)blockPtr - 8;
    BytesAvailable = BytesAvailable + expandedSize - dataSize;

    if (sizeAligned <= expandedSize)
    {
        _479290(blockPtr, expandedSize, sizeAligned);
        uint32_t* remainder = (uint32_t*)*blockPtr;
        if ((remainder[1] & 0x40000000) == 0)
            _4790C0(remainder, nullptr);
        nextPhys = (uint32_t*)*blockPtr;
        if (nextPhys <= blockPtr)
            nextPhys = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);
        const uint32_t newSize = (uint8_t*)nextPhys - (uint8_t*)blockPtr - 8;
        BytesAvailable = BytesAvailable + newSize - expandedSize;
        stub9();
        return oldptr;
    }

    //  Case 3: allocate, copy, free the old block.
    void* newptr = Allocate_A(sizeAligned, fileName, fileLineNumber);
    if (!newptr)
    {
        Free(oldptr);
        return nullptr;
    }
    const uint32_t oldDataSize = (uint8_t*)nextPhys - (uint8_t*)oldptr;
    memcpy(newptr, oldptr, oldDataSize);
    Free(oldptr);
    stub9();
    return newptr;
}

uint32_t BestFitAllocator::GetDataSize(uint32_t* ptr)
{
    if (!ptr)
        return (uint32_t)ptr;

    uint32_t* nextDataPtr = (uint32_t*)(ptr - 2);
    if (nextDataPtr <= (uint32_t*)(ptr - 2))
        nextDataPtr = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);

    return nextDataPtr - ptr;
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

    BytesAvailable = 0;
    BlocksUsed = 0;
    DataPtr = dataBlockPtr;
    BlocksFree = 1;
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
            uint32_t* nextDataPtr = (uint32_t*)*dataPtr;
            if (nextDataPtr <= dataPtr)
                nextDataPtr = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);

            const uint32_t currentBlockSize = (uint32_t)((uint8_t*)nextDataPtr - (uint8_t*)dataPtr - 8);
            if (currentBlockSize > biggestFreeBlock)
                biggestFreeBlock = currentBlockSize;
        }
    }
    return biggestFreeBlock;
}

const int BestFitAllocator::GetAvailableMemory() const
{
    int32_t memoryAvailable = 0;

    for (uint32_t i = 20; i; i--)
    {
        for (uint32_t* dataPtr = field_24[i].DataPtr; dataPtr; dataPtr = (uint32_t*)dataPtr[2])
        {
            uint32_t* nextDataPtr = (uint32_t*)*dataPtr;
            if (*dataPtr <= (uint32_t)dataPtr)
                nextDataPtr = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);

            const uint32_t dataBlockSize = nextDataPtr - dataPtr - 8;
            uint32_t* nextBlockPtr = (uint32_t*)dataPtr[4];

            while (nextBlockPtr)
            {
                memoryAvailable += dataBlockSize;
                nextBlockPtr = (uint32_t*)nextBlockPtr[4];
            }
        }
    }

    return memoryAvailable;
}

void BestFitAllocator::Dump() const
{
    LogDump::LogA("BestFitAllocator contents:\n");
    LogDump::LogA("-----------------------------\n");

    uint32_t* dataPtr = DataPtr;
    for (uint32_t i = 0; i < BlocksFree + BlocksUsed; ++i)
    {
        uint32_t* nextDataPtr = (uint32_t*)*dataPtr;
        if (*dataPtr <= (uint32_t)dataPtr)
            nextDataPtr = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);

        const uint32_t dataSize = nextDataPtr - dataPtr - 8;
        const bool isUsed = dataPtr[1] & 0x40000000;

        LogDump::LogA("%d\t: %x\t : %s\t : %d\n",
            i,
            dataPtr,
            isUsed ? "used" : "free",
            dataSize
        );

        dataPtr = (uint32_t*)*dataPtr;
    }

    LogDump::LogA("-----------------------------\n");
}

int BestFitAllocator::PlacementNew(uint32_t* ptr, const uint32_t size, const char* const fileName, const unsigned int fileLineNumber)
{
    return PlacementNewAligned(ptr, size, fileName, fileLineNumber, 8);
}

int BestFitAllocator::PlacementNewAligned(uint32_t* ptr, const uint32_t size, const char* const fileName, const unsigned int fileLineNumber, int alignment)
{
    //  Native FUN_00479350.
    CallMethodAtOffset20();

    if (!ptr) {
        CallMethodAtOffset20();
        return NULL;
    }

    //  If the data area (ptr + 8 bytes) is not aligned, split off a pad block first.
    const uint32_t dataAddr = (uint32_t)((uint8_t*)ptr + 8);
    const uint32_t modulo = dataAddr % (uint32_t)alignment;
    if (modulo != 0) {
        int padData = (int)(alignment - modulo) - 8;
        while (padData < (int)MinimumSize)
            padData += alignment;

        uint32_t* nextPhysPad = (uint32_t*)*ptr;
        if (*ptr <= (uint32_t)ptr)
            nextPhysPad = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);
        const uint32_t padBlockData = (uint32_t)((uint8_t*)nextPhysPad - (uint8_t*)ptr) - 8;

        //  ptr keeps the pad portion; the returned block is the aligned remainder.
        ptr = _479290(ptr, padBlockData, padData);
        if (!ptr) {
            CallMethodAtOffset20();
            return NULL;
        }
    }

    //  Available data size of the (now aligned) block.
    uint32_t* nextPhys = (uint32_t*)*ptr;
    if (*ptr <= (uint32_t)ptr)
        nextPhys = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);
    const uint32_t availData = (uint32_t)((uint8_t*)nextPhys - (uint8_t*)ptr) - 8;

    //  Split off the tail remainder when the block is larger than needed.
    _479290(ptr, availData, size);

    //  Remove from the free list and mark in-use (bit 30).
    _478E80(ptr);
    ptr[1] |= 0x40000000;

    --BlocksFree;
    ++BlocksUsed;
    BytesAvailable = BytesAvailable + availData + 8;

    CallMethodAtOffset20();
    return (int)((uint8_t*)ptr + 8);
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
    uint32_t* nextDataPtr = (uint32_t*)*ptr;
    if (*ptr <= (uint32_t)ptr)
        nextDataPtr = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);

    const uint32_t dataBlockSize = nextDataPtr - ptr - 8;
    const uint32_t dataPtrModulo = (uint32_t)(ptr + 8) % alignment;
    uint32_t closestAlignedSize = alignment - dataPtrModulo + 24;

    uint32_t possibleSize = alignment - dataPtrModulo - 8;
    while (possibleSize < MinimumSize)
    {
        possibleSize += alignment;
        closestAlignedSize += alignment;
    }

    if (dataPtrModulo)
        return dataBlockSize >= (closestAlignedSize + size);
    else
        return dataBlockSize >= size;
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
    if ((int)size < 1)
        return true;

    if (size < MinimumSize)
        size = MinimumSize;
    const uint32_t sizeAligned = ALIGN_4BYTESUP(size);

    if (ptr)
    {
        uint32_t* blockPtr = (uint32_t*)ptr - 2;
        uint32_t* nextPhys = (uint32_t*)*blockPtr;
        while (true)
        {
            if (nextPhys <= blockPtr)
                nextPhys = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);
            const uint32_t dataSize = (uint8_t*)nextPhys - (uint8_t*)blockPtr - 8;

            if (sizeAligned <= dataSize)
            {
                _479290(blockPtr, dataSize, sizeAligned);
                uint32_t* remainder = (uint32_t*)*blockPtr;
                if ((remainder[1] & 0x40000000) == 0)
                    _4790C0(remainder, nullptr);
                nextPhys = (uint32_t*)*blockPtr;
                if (nextPhys <= blockPtr)
                    nextPhys = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);
                const uint32_t newSize = (uint8_t*)nextPhys - (uint8_t*)blockPtr - 8;
                BytesAvailable = BytesAvailable + newSize - dataSize;
                return true;
            }

            _4790C0(blockPtr, nullptr);
            uint32_t* newNextPhys = (uint32_t*)*blockPtr;
            if (newNextPhys <= blockPtr)
                newNextPhys = (uint32_t*)((uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize);
            const uint32_t expandedSize = (uint8_t*)newNextPhys - (uint8_t*)blockPtr - 8;
            BytesAvailable = BytesAvailable + expandedSize - dataSize;

            if (dataSize == expandedSize)
                break;
            nextPhys = newNextPhys;
        }
    }

    void* testAlloc = Allocate_A(sizeAligned, nullptr, 0);
    if (!testAlloc)
        return false;
    Free(testAlloc);
    return true;
}

int BestFitAllocator::GetMemoryReserved()
{
    return BlocksFree + BlocksUsed;
}