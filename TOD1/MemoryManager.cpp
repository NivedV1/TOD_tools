#include "MemoryManager.h"

#include "SystemSubAllocator.h"
#include "FrameBasedSubAllocator.h"
#include "FirstFitSubAllocator.h"
#include "BestFitAllocator.h"
#include "StackBasedSubAllocator.h"
#include "PoolSubAllocator.h"
#include "Defragmentator.h"

void* MemoryManager::BufferPtr;
void* MemoryManager::BuffersPtr[TOTAL];
float MemoryManager::_A3B0C8;
int MemoryManager::AllocatorsBuffersTotal;
int MemoryManager::_A3AFB8;
RTL_CRITICAL_SECTION MemoryManager::AllocatorsCriticalSection;
bool MemoryManager::Released;
Allocator* MemoryManager::AllocatorsList[TOTAL];
MemoryManager::AllocatorBufferData MemoryManager::AllocatorsBuffersData[22];
MemoryManager MemoryManager::Instance;

void MemoryManager::CreateAllocators()
{
    static FrameBasedSubAllocator ALLOCATOR_MAIN_ASSETS;
    static FrameBasedSubAllocator ALLOCATOR_MISSION_ASSETS;
    static FrameBasedSubAllocator ALLOCATOR_CUTSCENE_OR_REWIND;
    static FrameBasedSubAllocator ALLOCATOR_PLAYER_DATA;
    static FirstFitSubAllocator ALLOCATOR_TEMP;
    static BestFitAllocator ALLOCATOR_RENDERLIST;
    static StackBasedSubAllocator ALLOCATOR_SCRATCHPAD;
    static PoolSubAllocator ALLOCATOR_COLLISION_CACHE_ENTRIES(48, 4);
    static BestFitAllocator ALLOCATOR_DEFRAGMENTING;
    static Defragmentator DEFRAGMENTATOR(&ALLOCATOR_DEFRAGMENTING, 1, 100000);

    InitAllocator(ALLOCATOR_CUTSCENE_OR_REWIND, CUTSCENE_OR_REWIND, "ALLOCATOR_CUTSCENE_OR_REWIND", 0x200000);
    InitAllocator(ALLOCATOR_PLAYER_DATA, PLAYER_DATA, "ALLOCATOR_PLAYER_DATA", 0x300000);
    InitAllocator(ALLOCATOR_MISSION_ASSETS, MISSION_ASSETS, "ALLOCATOR_MISSION_ASSETS", 0x700000);
    InitAllocator(ALLOCATOR_MAIN_ASSETS, MAIN_ASSETS, "ALLOCATOR_MAIN_ASSETS", 0x5A00000);
    InitAllocator(ALLOCATOR_COLLISION_CACHE_ENTRIES, COLLISION_CACHE_ENTRIES, "ALLOCATOR_COLLISION_CACHE_ENTRIES", 0x3E800);
    InitAllocator(ALLOCATOR_DEFRAGMENTING, DEFRAGMENTING, "ALLOCATOR_DEFRAGMENTING", 0x96000);
    InitAllocator(ALLOCATOR_RENDERLIST, RENDERLIST, "ALLOCATOR_RENDERLIST", 0xA00000);
    InitAllocator(ALLOCATOR_TEMP, TEMP, "ALLOCATOR_TEMP", 0x40000);
    InitAllocator(ALLOCATOR_SCRATCHPAD, SCRATCHPAD, "ALLOCATOR_SCRATCHPAD", 0x3FC0);

    InitAllocatorsBuffers();

    ALLOCATOR_RENDERLIST.field_20 = NULL;
    ALLOCATOR_COLLISION_CACHE_ENTRIES.field_20 = NULL;
    ALLOCATOR_SCRATCHPAD.field_20 = NULL;
}

void MemoryManager::InitAllocator(Allocator& alloc, AllocatorIndex allocind, const char* const allocname, unsigned int allocsize)
{
    const uint32_t alignedSize = ALIGN_64BYTESUP(allocsize);
    alloc.LowLevelAllocators = alloc.GetSystemAllocatorsTable();

    AllocatorsList[allocind] = &alloc;
    alloc.AllocatorIndex = allocind;
    BuffersPtr[allocind] = alloc.LowLevelAllocators._malloc(alignedSize);

#ifdef INCLUDE_FIXES
    memset(BuffersPtr[allocind], NULL, alignedSize);
#endif

    alloc.SetNameAndAllocatedSpaceParams(BuffersPtr[allocind], allocname, allocsize);
}

void MemoryManager::InitAllocatorsBuffers()
{
    bool allocatorChecked[TOTAL] = {};
    uint32_t* spacePtr = nullptr;
    uint32_t allocatorIndex = 9;

    AllocatorsBuffersTotal = 0;

    do
    {
        uint32_t* lowestPtr = (uint32_t*)-1;
        int32_t index = -1;

        for (uint32_t i = 1; i < TOTAL; ++i)
        {
            uint32_t* allocatorBufferPtr = (uint32_t*)AllocatorsList[i]->GetAllocatedSpacePtr();
            if (!allocatorChecked[i] && allocatorBufferPtr < lowestPtr)
            {
                lowestPtr = allocatorBufferPtr;
                index = i;
            }
        }

        if ((uint32_t)lowestPtr > ALIGN_8BYTESUP(spacePtr))
        {
            AllocatorsBuffersData[AllocatorsBuffersTotal].m_AllocatedSpacePtr = spacePtr;
            AllocatorsBuffersData[AllocatorsBuffersTotal].m_Allocator = AllocatorsList[DEFAULT];

            AllocatorsBuffersTotal++;
        }

        AllocatorsBuffersData[AllocatorsBuffersTotal].m_AllocatedSpacePtr = AllocatorsList[index]->GetAllocatedSpacePtr();
        AllocatorsBuffersData[AllocatorsBuffersTotal].m_Allocator = AllocatorsList[index];

        AllocatorsBuffersTotal++;

        spacePtr = (uint32_t*)((uint8_t*)AllocatorsList[index]->GetAllocatedSpacePtr() + AllocatorsList[index]->GetAllocatedSpaceSize());

        allocatorChecked[index] = true;
    } while (allocatorIndex-- != 1);

    AllocatorsBuffersData[AllocatorsBuffersTotal].m_AllocatedSpacePtr = spacePtr;
    AllocatorsBuffersData[AllocatorsBuffersTotal].m_Allocator = AllocatorsList[DEFAULT];

    AllocatorsBuffersTotal++;
}

MemoryManager::MemoryManager()
{
    MESSAGE_CLASS_CREATED(MemoryManager);

    static SystemSubAllocator ALLOCATOR_DEFAULT;

    ALLOCATOR_DEFAULT.AllocatorName = "ALLOCATOR_DEFAULT";
    ALLOCATOR_DEFAULT.field_20 = NULL;
    ALLOCATOR_DEFAULT.AllocatorIndex = DEFAULT;

    AllocatorsList[DEFAULT] = &ALLOCATOR_DEFAULT;
    AllocatorsList[MAIN_ASSETS] = nullptr;
    AllocatorsList[MISSION_ASSETS] = nullptr;
    AllocatorsList[CUTSCENE_OR_REWIND] = nullptr;
    AllocatorsList[PLAYER_DATA] = nullptr;
    AllocatorsList[TEMP] = nullptr;
    AllocatorsList[RENDERLIST] = nullptr;
    AllocatorsList[SCRATCHPAD] = nullptr;
    AllocatorsList[COLLISION_CACHE_ENTRIES] = nullptr;
    AllocatorsList[DEFRAGMENTING] = nullptr;

    BuffersPtr[MAIN_ASSETS] = nullptr;
    BuffersPtr[MISSION_ASSETS] = nullptr;
    BuffersPtr[CUTSCENE_OR_REWIND] = nullptr;
    BuffersPtr[PLAYER_DATA] = nullptr;
    BuffersPtr[TEMP] = nullptr;
    BuffersPtr[RENDERLIST] = nullptr;
    BuffersPtr[SCRATCHPAD] = nullptr;
    BuffersPtr[COLLISION_CACHE_ENTRIES] = nullptr;
    BuffersPtr[DEFRAGMENTING] = nullptr;

    BufferPtr = malloc(1024);

    CreateAllocators();

    _A3AFB8 = 0xABCDEF;

    InitializeCriticalSection(&AllocatorsCriticalSection);
}

MemoryManager::~MemoryManager()
{
    MESSAGE_CLASS_DESTROYED(MemoryManager);

    if (BufferPtr)
        free(BufferPtr);

    for (unsigned int ind = 0; ind < 9; ++ind)
        if (AllocatorsList[ind + 1])
            AllocatorsList[ind + 1]->LowLevelAllocators._free(BuffersPtr[ind + 1]);

    Released = true;
}

char MemoryManager::CheckIfCanExpandMemoryBySize(void* ptr, int a2)
{
    if (a2 <= NULL)
        return 1;

    return GetAllocatorByMemoryPointer(ptr)->TryExpandBy((uint8_t*)ptr, a2);
}

DefragmentatorBase* MemoryManager::GetDefragmentator(AllocatorIndex allocind)
{
    //  NOTE: this is always called with the 'DEFRAGMENTATOR' allocator index.
    return AllocatorsList[allocind]->Defragmentator;
}

    //  Native @4778D0 finds the allocator by walking the sorted
    //  AllocatorsBuffersData space starts (largest start <= ptr);
    //  that is only sound when spaces are disjoint and sorted, which
    //  the native static arenas are but this port's separately
    //  malloc'd arenas are not guaranteed to be (TEMP arena pointers
    //  got routed to the DEFAULT system allocator and freed with
    //  operator delete, trace60). Route by containing range instead,
    //  falling back to DEFAULT for system-heap pointers in the gaps.
Allocator* MemoryManager::FindAllocatorByRange(void* ptr)
{
    for (int i = 0; i < AllocatorsBuffersTotal; ++i)
    {
        Allocator* allocator = AllocatorsBuffersData[i].m_Allocator;
        if (!allocator || allocator == AllocatorsList[DEFAULT])
            continue;

        char* space = (char*)AllocatorsBuffersData[i].m_AllocatedSpacePtr;
        const int size = allocator->GetAllocatedSpaceSize();
        if (space && size > 0 && (char*)ptr >= space && (char*)ptr < space + size)
            return allocator;
    }

    return AllocatorsList[DEFAULT];
}

void MemoryManager::ReleaseMemory(void* ptr, bool aligned)
{
    if (Released)
        return;

#ifdef INCLUDE_FIXES
    if (!ptr)
        return;
#endif

    EnterCriticalSection(&AllocatorsCriticalSection);

    Allocator* allocator = FindAllocatorByRange(ptr);
    if (aligned)
        allocator->FreeAligned(ptr);
    else
        allocator->Free(ptr);

    LeaveCriticalSection(&AllocatorsCriticalSection);
}

Allocator* MemoryManager::GetAllocatorByMemoryPointer(void* ptr)
{
    return FindAllocatorByRange(ptr);
}

void* MemoryManager::Realloc(void* oldptr, size_t newsize, bool a3)
{
    if (Released)
        return nullptr;

    EnterCriticalSection(&AllocatorsCriticalSection);

    Allocator* _allocator = GetAllocatorByMemoryPointer(oldptr);
    void* newptr = _allocator->Realloc(oldptr, newsize, NULL, NULL);
    if (!newptr && newsize && (_allocator->field_20 || !a3))
    {
        if (BufferPtr)
        {
            delete BufferPtr;
            BufferPtr = nullptr;
        }
    }

    LeaveCriticalSection(&AllocatorsCriticalSection);

    return newptr;
}

void* MemoryManager::AllocateByType(AllocatorIndex allocind, size_t size)
{
    if (Released)
        return nullptr;
    else
        return AllocatorsList[allocind]->Allocate_A(size, NULL, NULL);
}//  Purpose: (re)allocate a generic 16-byte array descriptor's buffer to
//  its capacity word (@889F70, no this-class: ECX is the descriptor).
//  Descriptor = {int* data, int count, int capacity, uint flags} at
//  +0x00/+0x04/+0x08/+0x0C (flags low byte = allocator id for @478180).
//  Called ~1.5x-grow style all over the binary (callers preset
//  capacity at +0x08, e.g. capacity + capacity/2) for node/scene/
//  collision lists stored as these descriptors.  Three native arms:
//  flags&0x100 clear (buffer not allocator-owned): set 0x100, allocate
//  capacity*4 via AllocateByType, copy count*4 bytes over, and adopt
//  the new buffer (old buffer is abandoned, never freed -- matches
//  native, whose unallocated buffers are static/inline storage);
//  flags&0x100 set and data non-null: MemoryManager::Realloc
//  (@477D10: Realloc(old, capacity*4, false)), then tail-call @475380
//  which, only when capacity != 0, flags a null result as failed;
//  flags&0x100 set and data null: allocate like the first arm.
//  Any allocation failure zeroes data/count/capacity and sets 0x400.
void _889F70(int* descriptor)
{
	const unsigned int flags = (unsigned int)descriptor[3];

	if ((flags & 0x100) == 0)
	{
		descriptor[3] = (int)(flags | 0x100);
		void* const newData = MemoryManager::AllocateByType(
			static_cast<AllocatorIndex>(flags & 0xFF),
			(size_t)((unsigned int)descriptor[2] << 2));	//  @478180
		if (newData == nullptr)
		{
			descriptor[0] = 0;
			descriptor[2] = 0;
			descriptor[1] = 0;
			descriptor[3] |= 0x400;
			return;
		}

		if (descriptor[1] != 0)
			memcpy(newData, (void*)(uintptr_t)descriptor[0], (size_t)((unsigned int)descriptor[1] << 2));
		descriptor[0] = (int)(uintptr_t)newData;
		return;
	}

	if (descriptor[0] == 0)
	{
		void* const newData = MemoryManager::AllocateByType(
			static_cast<AllocatorIndex>(flags & 0xFF),
			(size_t)((unsigned int)descriptor[2] << 2));	//  @478180
		descriptor[0] = (int)(uintptr_t)newData;
		if (newData == nullptr)
		{
			descriptor[3] |= 0x400;
			descriptor[2] = 0;
			descriptor[1] = 0;
		}
		return;
	}

	void* const newData = MemoryManager::Realloc((void*)(uintptr_t)descriptor[0],
		(size_t)((unsigned int)descriptor[2] << 2), false);	//  @477D10
	descriptor[0] = (int)(uintptr_t)newData;

	//  Native tail-calls @475380 here when capacity != 0: a null result
	//  (realloc failure) is flagged 0x400 with count/capacity zeroed.
	if (descriptor[2] != 0 && newData == nullptr)
	{
		descriptor[3] |= 0x400;
		descriptor[2] = 0;
		descriptor[1] = 0;
	}
}

//  Purpose: mark a defragmentator-backed native list empty when its block
//  carries no data -- zeroes the count/capacity words, sets the alloc-failed
//  flag 0x400 and returns 1; returns 0 when the block has data. Called by
//  _921A90 (batch7) after a realloc when capacity stays nonzero, so the
//  caller drops the list instead of appending into a dead block. Operates
//  on the 5-word defrag header {DefragmentatorBase*, Defragmentator_Space*
//  block, count, capacity, flags}; container[1] is dereferenced unchecked
//  natively ([[ecx+4]+4] == 0 test), preserved as-is.
//  Home: MemoryManager.cpp. Decl (MemoryManager.h):
//  bool _488630(int32_t* container); // @488630
bool _488630(int32_t* container)
{
	DefragmentatorBase::Defragmentator_Space* const block =
		(DefragmentatorBase::Defragmentator_Space*)(uintptr_t)container[1];
	if (!block->m_ScriptThreadPtr) // native: [[container+4]+4] == 0, unchecked
	{
		container[3] = 0;
		container[2] = 0;
		container[4] |= 0x400;
		return true;
	}
	return false;
}

//  Purpose: allocate a fresh defragmentator block of capacity*4 bytes for a
//  5-word defrag list header and store the resulting {defragmentator, block}
//  pair into words [0]/[1] -- the allocation step of _921A90 when a list is
//  unowned or its block has no data yet (the caller then detects failure via
//  block->m_ScriptThreadPtr == null). Native resolves the defragmentator by
//  the low allocator id (stack arg 2, landed in ebx), allocates through
//  vtable slot +4 (DefragmentatorBase::Allocate) with size capacity<<2 and
//  args (allocHi, &DAT_009b3356, 0x88, 0, 1) -- a2/a3/a4 are unused by the
//  port Allocate body -- then re-fetches the defragmentator to read
//  m_AllocatedSpace (+0x10) and stores &m_AllocatedSpace[chunk] (12-byte
//  stride) in [1]. The port fetches the defragmentator once (pure lookup,
//  MemoryManager.cpp GetDefragmentator precedent); on allocation failure
//  Allocate returns chunk 0, so [1] points at space slot 0 exactly as native.
//  Home: MemoryManager.cpp (free function, ECX = container). Decl
//  (MemoryManager.h): void _488660(int32_t* container, int allocHi,
//  int allocId, int capacity); // @488660
void _488660(int32_t* container, const int allocHi, const int allocId, const int capacity)
{
	DefragmentatorBase* const defrag = MemoryManager::GetDefragmentator(
		(AllocatorIndex)allocId); // @4777F0
	const int chunk = defrag->Allocate(capacity << 2, allocHi,
		(int)(uintptr_t)"", 0x88, 0, 1); // native: &DAT_009b3356 (empty string), vtable +4
	container[1] = (int32_t)(uintptr_t)&defrag->m_AllocatedSpace[chunk];
	container[0] = (int32_t)(uintptr_t)defrag;
}
//  Purpose: defragmentator-backed container grow @0x488060 (ECX = container
//  header {defrag*, descriptor*}): first allocation goes through the
//  defragmentator Allocate vslot (+4) with (byteCount, elemSize, file,
//  line, 0, 1); later grows reallocate the existing chunk through the
//  Reallocate vslot (+8) keyed by (descriptor-base)/0xC. Stores the new
//  descriptor pointer back into container[1] and returns the container.
//  Called by _8BB220 (generic buffer grow). Home: MemoryManager.cpp.
//  Decl (MemoryManager.h): int32_t* _488060(int32_t* container, int elemSize,
//  const char* file, int line, int byteCount); // @488060
int32_t* _488060(int32_t* container, const int elemSize, const char* file, const int line, const int byteCount)
{
	DefragmentatorBase* const defrag = (DefragmentatorBase*)(uintptr_t)container[0];
	int chunk;
	if (container[1] == 0)
	{
		chunk = defrag->Allocate(byteCount, elemSize, (int)(uintptr_t)file, line, 0, 1);
	}
	else
	{
		const int oldChunk = (int)(((uintptr_t)container[1] - (uintptr_t)defrag->m_AllocatedSpace) / 0xc);
		chunk = defrag->Reallocate(oldChunk, elemSize, file, line, (unsigned int)byteCount);
	}
	container[1] = (int32_t)(uintptr_t)&defrag->m_AllocatedSpace[chunk];
	return container;
}

