#include "SystemSubAllocator.h"

SystemSubAllocator::SystemSubAllocator()
{
    MESSAGE_CLASS_CREATED(SystemSubAllocator);

    AllocationsTotal = NULL;
}

void* SystemSubAllocator::Allocate_A(size_t size, const char* const fileName, const unsigned int fileLineNumber)
{
    ++AllocationsTotal;

    if (ProfilerEnabled)
        stub9();

    return malloc(size);
}

void* SystemSubAllocator::AllocateAligned(size_t size, size_t alignment, const char* const fileName, const unsigned int fileLineNumber)
{
    ++AllocationsTotal;

    if (ProfilerEnabled)
        stub9();

    //  Upstream public repo fix: the aligned branch used the debug CRT helper
    //  with mismatched arguments in Release (and the plain aligned allocator in
    //  Debug) -- use _aligned_malloc(size, alignment) in every config.
    if (alignment > 1)
        return _aligned_malloc(size, alignment);
    else
        return malloc(size);
}

void SystemSubAllocator::Free(void* ptr)
{
    if (!ptr)
        return;

    --AllocationsTotal;
    free(ptr);
}

void SystemSubAllocator::FreeAligned(void* ptr)
{
    if (!ptr)
        return;

    --AllocationsTotal;
    _aligned_free(ptr);
}

void* SystemSubAllocator::Realloc(void* oldptr, size_t newsize, const char* const fileName, const unsigned int fileLineNumber)
{
    if (oldptr)
    {
        if (ProfilerEnabled)
            stub9();

        if (newsize)
            return realloc(oldptr, newsize);

        free(oldptr);
        --AllocationsTotal;

        return nullptr;
    }
    else
    {
        ++AllocationsTotal;

        if (ProfilerEnabled)
            stub9();

        return malloc(newsize);
    }
}

uint32_t SystemSubAllocator::GetDataSize(uint32_t* ptr)
{
    return NULL;
}

void SystemSubAllocator::stub9()
{
    return;
}

void SystemSubAllocator::SetNameAndAllocatedSpaceParams(void* bufferptr, const char* const name, int size)
{
    return;
}

const int SystemSubAllocator::GetAllocatedSpaceSize() const
{
    MEMORYSTATUSEX memoryStatus;
    GlobalMemoryStatusEx(&memoryStatus);

    return (int)memoryStatus.ullAvailPhys;
}

const int SystemSubAllocator::GetFreeMemory() const
{
    MEMORYSTATUSEX memoryStatus;
    GlobalMemoryStatusEx(&memoryStatus);

    return memoryStatus.dwMemoryLoad * ((uint32_t)memoryStatus.ullAvailPhys / 100);
}

const char* const SystemSubAllocator::GetAllocatorName() const
{
    return "SystemSubAllocator";
}

const int SystemSubAllocator::GetUsedBlocksTotal() const
{
    return AllocationsTotal;
}

const int SystemSubAllocator::GetFreeBlocksTotal() const
{
    return -1;
}

const int SystemSubAllocator::GetBiggestUsedMemoryBlock() const
{
    return -1;
}

const int SystemSubAllocator::GetAvailableMemory() const
{
    MEMORYSTATUSEX memoryStatus;
    GlobalMemoryStatusEx(&memoryStatus);

    return (int)memoryStatus.ullAvailPhys;
}

int SystemSubAllocator::GetMemoryReserved()
{
    //  REA evidence: ev_a6b34bcc99c11c50d4566110a2603fa67d067ce1872c9d9aada923debc656b61
    //  (@47AE00, observed). The native body has no return and leaves EAX untouched, so
    //  the C++ override keeps its int signature for vtable compatibility and returns 0.
    return 0;
}