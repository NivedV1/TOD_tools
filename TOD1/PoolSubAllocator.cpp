#include "PoolSubAllocator.h"

PoolSubAllocator::PoolSubAllocator(int objectsize, int alignment)
{
    MESSAGE_CLASS_CREATED(PoolSubAllocator);

    ObjectSize = objectsize;
    SizeAlignment = ALIGN_8BYTESUP(alignment);
    ObjectSpace = nullptr;
    OccupiedSpaceSize = ObjectsCount = BlocksCount = ObjectSizeAligned = 0;
}

PoolSubAllocator::~PoolSubAllocator()
{
    MESSAGE_CLASS_DESTROYED(PoolSubAllocator);
}

void* PoolSubAllocator::Allocate_A(size_t size, const char* const fileName, const unsigned int fileLineNumber)
{
    stub9();

    if (!ObjectSpace || size > ObjectSizeAligned)
        return nullptr;

    void* spacePtr = ObjectSpace;

    ObjectSpace = *(uint8_t**)ObjectSpace;
    ObjectsCount++;
    OccupiedSpaceSize = ObjectSizeAligned + OccupiedSpaceSize;

    stub9();

    return spacePtr;
}

void* PoolSubAllocator::AllocateAligned(size_t size, size_t alignment, const char* const fileName, const unsigned int fileLineNumber)
{
    return alignment == SizeAlignment ? Allocate_A(size, fileName, fileLineNumber) : nullptr;
}

void PoolSubAllocator::Free(void* ptr)
{
    stub9();

    OccupiedSpaceSize -= ObjectSizeAligned;
    ObjectsCount--;
    *(uint8_t**)ptr = (uint8_t*)ObjectSpace;
    ObjectSpace = (uint8_t*)ptr;

    if (ProfilerEnabled)
        memset((uint32_t*)ptr + 1, 0xAB, (ObjectSizeAligned - 4) / sizeof(uint32_t));

    stub9();
}

void PoolSubAllocator::FreeAligned(void* ptr)
{
    Free(ptr);
}

void* PoolSubAllocator::Realloc(void* oldptr, size_t newsize, const char* const fileName, const unsigned int fileLineNumber)
{
    stub9();

    if (!newsize)
    {
        Free(oldptr);
        return nullptr;
    }

    return oldptr;
}

uint32_t PoolSubAllocator::GetDataSize(uint32_t* ptr)
{
    return ObjectSizeAligned;
}

void PoolSubAllocator::stub9()
{
    return;
}

void PoolSubAllocator::SetNameAndAllocatedSpaceParams(void* bufferptr, const char* const name, int size)
{
    Allocator::SetNameAndAllocatedSpaceParams(bufferptr, name, size);

    const uintptr_t start = (reinterpret_cast<uintptr_t>(bufferptr) + SizeAlignment - 1) & ~(uintptr_t)(SizeAlignment - 1);
    const uintptr_t end = reinterpret_cast<uintptr_t>(bufferptr) + AllocatedSpaceSize;
    ObjectSizeAligned = (ObjectSize + SizeAlignment - 1) & ~(SizeAlignment - 1);
    OccupiedSpaceSize = ObjectsCount = BlocksCount = 0;
    ObjectSpace = nullptr;
    if (!bufferptr || !ObjectSizeAligned || start > end)
        return;

    // Link only complete slots and terminate the last one. Allocate_A must
    // consume this pointer-sized link, rather than its first byte.
    BlocksCount = (end - start) / ObjectSizeAligned;
    if (BlocksCount)
        ObjectSpace = reinterpret_cast<uint8_t*>(start);
    for (uint32_t index = 0; index < BlocksCount; ++index)
    {
        uint8_t* const slot = reinterpret_cast<uint8_t*>(start + index * ObjectSizeAligned);
        *reinterpret_cast<uint8_t**>(slot) = index + 1 < BlocksCount ? slot + ObjectSizeAligned : nullptr;
        if (ProfilerEnabled)
            memset(slot + sizeof(void*), 0xAB, ObjectSizeAligned - sizeof(void*));
    }

    stub9();
}

const int PoolSubAllocator::GetFreeMemory() const
{
    return OccupiedSpaceSize;
}

const int PoolSubAllocator::GetAllocatedElementsTotal() const
{
    return ObjectsCount;
}

const char* const PoolSubAllocator::GetAllocatorName() const
{
    return "PoolSubAllocator";
}

const int PoolSubAllocator::GetUsedBlocksTotal() const
{
    return ObjectsCount;
}