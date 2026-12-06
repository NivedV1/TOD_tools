#include "StackBasedSubAllocator.h"

StackBasedSubAllocator::StackBasedSubAllocator()
{
    MESSAGE_CLASS_CREATED(StackBasedSubAllocator);

    StackCurrentPtr = nullptr;
    StackBeginPtr = nullptr;
    StackDataEndPtr = nullptr;
    ElementsInStack = NULL;
    DataSize = 8;
}

void* StackBasedSubAllocator::Allocate_A(size_t size, const char* const fileName, const unsigned int fileLineNumber)
{
    return AllocateAligned(size, 8, fileName, fileLineNumber);
}

void* StackBasedSubAllocator::AllocateAligned(size_t size, size_t alignment, const char* const fileName, const unsigned int fileLineNumber)
{
    if (!StackCurrentPtr || alignment == 0 || (alignment & (alignment - 1)) != 0)
        return nullptr;

    const size_t alignedSize = ALIGN_4BYTESUP(size);
    const uintptr_t cursor = reinterpret_cast<uintptr_t>(StackCurrentPtr->Next);
    const uintptr_t payloadAddress = (cursor + sizeof(StackElement) + alignment - 1) &
                                    ~(static_cast<uintptr_t>(alignment) - 1);
    const uintptr_t headerAddress = payloadAddress - sizeof(StackElement);
    if (payloadAddress > reinterpret_cast<uintptr_t>(StackDataEndPtr) ||
        alignedSize > reinterpret_cast<uintptr_t>(StackDataEndPtr) - payloadAddress)
        return nullptr;

    auto* allocation = reinterpret_cast<StackElement*>(headerAddress);
    allocation->Previous = StackCurrentPtr;
    allocation->DataPtr = reinterpret_cast<uint8_t*>(payloadAddress);
    allocation->Next = reinterpret_cast<StackElement*>(payloadAddress + alignedSize);
    StackCurrentPtr->Next = allocation;
    StackCurrentPtr = allocation;

    ElementsInStack++;
    return allocation->DataPtr;
}

void StackBasedSubAllocator::Free(void* ptr)
{
    if (!ptr)
        return;

    if (!StackCurrentPtr || StackCurrentPtr == StackBeginPtr || StackCurrentPtr->DataPtr != ptr)
        return;

    StackElement* released = StackCurrentPtr;
    StackCurrentPtr = released->Previous;
    StackCurrentPtr->Next = released;
    if (ElementsInStack)
        --ElementsInStack;
}

void StackBasedSubAllocator::FreeAligned(void* ptr)
{
    Free(ptr);
}

void* StackBasedSubAllocator::Realloc(void* oldptr, size_t newsize, const char* const fileName, const unsigned int fileLineNumber)
{
    if (!oldptr)
        return Allocate_A(newsize, fileName, fileLineNumber);

    if (!newsize)
    {
        Free(oldptr);
        return nullptr;
    }

    if (!StackCurrentPtr || StackCurrentPtr == StackBeginPtr || StackCurrentPtr->DataPtr != oldptr)
        return nullptr;

    const size_t alignedSize = ALIGN_4BYTESUP(newsize);
    const uintptr_t payloadAddress = reinterpret_cast<uintptr_t>(oldptr);
    if (payloadAddress > reinterpret_cast<uintptr_t>(StackDataEndPtr) ||
        alignedSize > reinterpret_cast<uintptr_t>(StackDataEndPtr) - payloadAddress)
        return nullptr;

    StackCurrentPtr->Next = reinterpret_cast<StackElement*>(payloadAddress + alignedSize);
    return oldptr;
}

uint32_t StackBasedSubAllocator::GetDataSize(uint32_t* ptr)
{
    return (ptr - DataSize + 4) - (ptr - DataSize) - 12;
}

void StackBasedSubAllocator::stub9()
{
    if (!StackBeginPtr)
        return;

    //  REA evidence: ev_de5e87a0215d1cfa60125f81fb067883da96342602690a78a795f7494f5aeabd
    //  (@47AAC0, observed). The native body only walks the Previous chain and returns
    //  nothing, so the void signature is correct.
    StackElement* prevelement = StackBeginPtr;
    for (prevelement = prevelement->Previous; prevelement; prevelement = prevelement->Previous);
}

void StackBasedSubAllocator::SetNameAndAllocatedSpaceParams(void* bufferptr, const char* const name, int size)
{
    Allocator::SetNameAndAllocatedSpaceParams(bufferptr, name, size);

    StackCurrentPtr = (StackElement*)AllocatedSpacePtr;
    StackBeginPtr = StackCurrentPtr;
    StackDataEndPtr = (uint8_t*)AllocatedSpacePtr + AllocatedSpaceSize;
    StackCurrentPtr->Previous = nullptr;
    StackCurrentPtr->DataPtr = (uint8_t*)AllocatedSpacePtr + sizeof(StackElement);
    StackCurrentPtr->Next = reinterpret_cast<StackElement*>(StackCurrentPtr->DataPtr);
}

const int StackBasedSubAllocator::GetFreeMemory() const
{
    return static_cast<int>(StackDataEndPtr - reinterpret_cast<uint8_t*>(StackCurrentPtr->Next));
}

const char* const StackBasedSubAllocator::GetAllocatorName() const
{
    return "StackBasedSubAllocator";
}

const int StackBasedSubAllocator::GetUsedBlocksTotal() const
{
    return ElementsInStack;
}

const int StackBasedSubAllocator::GetFreeBlocksTotal() const
{
    return 1;
}

const int StackBasedSubAllocator::GetBiggestUsedMemoryBlock() const
{
    return GetAvailableMemory();
}

const int StackBasedSubAllocator::GetAvailableMemory() const
{
    return static_cast<int>(StackDataEndPtr - reinterpret_cast<uint8_t*>(StackCurrentPtr->Next));
}
