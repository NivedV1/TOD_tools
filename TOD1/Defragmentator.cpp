#include "Defragmentator.h"
#include "MemoryManager.h"
#include "Timer.h"
#include "LogDump.h"
#include "ScriptThread.h"

#include <algorithm>
#include <vector>

void DefragmentatorBase::MarkSpaceAsOccupied(int chunkind)
{
    m_AllocatedSpace[chunkind].m_Flags.Occupied = true;

    if (m_AllocatedSpace[chunkind].field_8 != -1)
        m_AllocatedSpace[m_AllocatedSpace[chunkind].field_8].m_ScriptThreadPtr = m_AllocatedSpace[chunkind].m_ScriptThreadPtr;

    if (m_AllocatedSpace[chunkind].m_ScriptThreadPtr == (ScriptThread*) - 1)
        m_LatestUsedIndex = m_AllocatedSpace[chunkind].field_8;
    else
        m_AllocatedSpace[(int)m_AllocatedSpace[chunkind].m_ScriptThreadPtr].field_8 = m_AllocatedSpace[chunkind].field_8;

    --m_ChunksAvailable;
}

void DefragmentatorBase::MarkSpaceAsUnoccupied(int chunkind)
{
    if (m_LatestUsedIndex == -1)
        m_AllocatedSpace[m_LatestUsedIndex].m_ScriptThreadPtr = (ScriptThread*)chunkind;

    int field_18_old = m_LatestUsedIndex;
    int chunkid = NULL;

    m_LatestUsedIndex = chunkind;
    m_AllocatedSpace[chunkind].m_Flags.Occupied = false;
    m_AllocatedSpace[chunkind].m_ScriptThreadPtr = (ScriptThread*) - 1;
    m_AllocatedSpace[chunkind].field_8 = field_18_old;
    ++m_ChunksAvailable;
}

void DefragmentatorBase::FreeChunk(int chunkind)
{
    if (m_AllocatedSpace[chunkind].m_ScriptThreadPtr)
    {
        //  Native @47BD40: _1 clear -> destructor call (arg 0: no
        //  self-delete) + pool ReleaseMemory; _1 set -> ReleaseMemory
        //  only. The port's ScriptThreads are plain-new heap objects
        //  (registered into chunks by FindScriptThreadSpaceIndex), so
        //  the _1-clear branch must delete WITHOUT also pool-freeing
        //  the same pointer (double free, trace59 teardown crash).
        if (m_AllocatedSpace[chunkind].m_Flags._1 == 0)
            delete m_AllocatedSpace[chunkind].m_ScriptThreadPtr;
        else
            MemoryManager::ReleaseMemory((void*)m_AllocatedSpace[chunkind].m_ScriptThreadPtr, m_AllocatedSpace[chunkind].m_Flags.Alignment != 0);
        m_AllocatedSpace[chunkind].m_ScriptThreadPtr = nullptr;
        m_AllocatedSpace[chunkind].m_Flags.Size = NULL;
    }
}

DefragmentatorBase::DefragmentatorBase(BestFitAllocator* allocator, char a2, int size)
{
    MESSAGE_CLASS_CREATED(DefragmentatorBase);

    m_Size = size;
    m_Allocator = allocator;
    //  Value-initialize the space table: FindScriptThreadSpaceIndex's
    //  free-slot scan looks for nullptr/(ScriptThread*)-1 slots, so the
    //  slots must start zeroed rather than holding whatever the heap
    //  gave back (fresh pages are zero, recycled or MALLOC_PERTURB_
    //  poisoned chunks are not, and scan failure then returns slot 0
    //  with a garbage m_ScriptThreadPtr).
    m_AllocatedSpace = new Defragmentator_Space[size]();
    field_20 = a2;
    allocator->Defragmentator = this;
    m_DefaultSelectedAllocator = allocator;
}

DefragmentatorBase::~DefragmentatorBase()
{
    MESSAGE_CLASS_DESTROYED(DefragmentatorBase);

    unsigned int chunkid = NULL;
    int defrname = NULL;

    m_AllocatedSpace->m_Flags.FlagsDw = 0xC0000003;
    m_AllocatedSpace->m_ScriptThreadPtr = (ScriptThread*) - 1;
    m_AllocatedSpace->field_8 = defrname;

    field_14 = NULL;
    m_LatestUsedIndex = -1;

    if (m_Size > 1)
    {
        for (unsigned int i = 1; i < m_Size; ++i)
        {
            if (m_LatestUsedIndex != -1)
                m_AllocatedSpace[m_LatestUsedIndex].m_ScriptThreadPtr = (ScriptThread*)i;
            m_LatestUsedIndex = i;
            m_AllocatedSpace[i].m_Flags.Occupied = false;
            m_AllocatedSpace[i].m_ScriptThreadPtr = (ScriptThread*) - 1;
            m_AllocatedSpace[i].field_8 = m_LatestUsedIndex;

            ++m_ChunksAvailable;
        }
    }

    m_ChunksAvailable = m_Size - 1;
}

int DefragmentatorBase::Allocate(int size, int a2, int a3, int a4, int alignment, char a6)
{
    if (MemoryManager::Released)
        return NULL;

    void* space = alignment ? MemoryManager::AllocatorsList[m_Allocator->AllocatorIndex]->AllocateAligned(size, alignment, NULL, NULL) : MemoryManager::AllocatorsList[m_Allocator->AllocatorIndex]->Allocate_A(size, NULL, NULL);
    if (!space)
        return NULL;

    MarkSpaceAsOccupied(m_LatestUsedIndex);

    m_AllocatedSpace[m_LatestUsedIndex].m_Flags.Occupied = true;
    m_AllocatedSpace[m_LatestUsedIndex].m_Flags.Alignment = alignment * 4;
    m_AllocatedSpace[m_LatestUsedIndex].m_Flags.Size = size;
    m_AllocatedSpace[m_LatestUsedIndex].m_ScriptThreadPtr = (ScriptThread*)space;
    m_AllocatedSpace[m_LatestUsedIndex].field_8 = NULL;
    field_14 = m_LatestUsedIndex;

    return m_LatestUsedIndex;
}

int DefragmentatorBase::Reallocate(int chunkind, int a2, const char* const a3, int a4, unsigned int size)
{
    void* space;

    if (m_AllocatedSpace[chunkind].m_ScriptThreadPtr)
        space = MemoryManager::Realloc((void*)m_AllocatedSpace[chunkind].m_ScriptThreadPtr, size, true);
    else
        if (MemoryManager::Released)
            space = nullptr;
        else
            space = MemoryManager::AllocatorsList[m_Allocator->AllocatorIndex]->Allocate_A(size, NULL, NULL);

    if (space)
    {
        m_AllocatedSpace[chunkind].m_ScriptThreadPtr = (ScriptThread*)space;
        m_AllocatedSpace[chunkind].m_Flags.Size = size;

        return chunkind;
    }
    else
    {
        MarkSpaceAsUnoccupied(chunkind);
        return NULL;
    }
}

char DefragmentatorBase::CanExpand(const int chunkindex, const int newsize)
{
    return MemoryManager::CheckIfCanExpandMemoryBySize((void*)(m_AllocatedSpace[chunkindex].m_ScriptThreadPtr), newsize);
}

void DefragmentatorBase::Deallocate(int chunkind)
{
    if (chunkind)
    {
        FreeChunk(chunkind);
        MarkSpaceAsUnoccupied(chunkind);
    }
}

int DefragmentatorBase::CheckFlag(int chunkind)
{
    return m_AllocatedSpace[chunkind].m_Flags._1 == 1;
}

void DefragmentatorBase::stub6()
{
    return;
}

void DefragmentatorBase::stub7()
{
    return;
}

void Defragmentator::Defragment()
{
    stub6();
    LogDump::LogA("Defragmenting memory...\n");
    LogDump::LogA("Before: Largest block: %d, Free mem: %d, Spilled allocs: %d\n", m_Allocator->GetBiggestUsedMemoryBlock(), m_Allocator->GetAvailableMemory(), m_SpilledAllocs);

    DefragmentMemory();

    LogDump::LogA("After: Largest block: %d, Free mem: %d, Spilled allocs: %d\n", m_Allocator->GetBiggestUsedMemoryBlock(), m_Allocator->GetAvailableMemory(), m_SpilledAllocs);
    stub6();
}

//  Relocates one occupied space into the given free physical block.
//  Native equivalent of the move performed inline in DefragmentMemory (@47B4C0):
//  it reserves the block for the space (@477AB0 -> allocator PlacementNew), moves
//  the payload (virtual IScriptThread::CopyTo + destructor for object spaces,
//  memcpy for raw ones, see @47B644), releases the old block (@4778D0) and
//  updates the space table.
//  NOTE: native @47B190 additionally tries to grow the free block by relocating
//  the blocks that follow it; that helper calls SecuROM-obfuscated code, so the
//  port only handles the case where the free block is already large enough.
static bool MoveSpaceIntoFreeBlock(Defragmentator* defrag, const int chunkind, uint32_t* freeblock)
{
    DefragmentatorBase::Defragmentator_Space& space = defrag->m_AllocatedSpace[chunkind];
    ScriptThread* const oldptr = space.m_ScriptThreadPtr;

    if (!oldptr || oldptr == (ScriptThread*) - 1)
        return false;

    const uint32_t size = space.m_Flags.Size;
    //  NOTE: native decodes the alignment straight from the flags (bits 2..9) and
    //  treats 0 as the allocator's minimum alignment.
    const uint32_t alignment = space.m_Flags.Alignment ? space.m_Flags.Alignment : 8;

    Allocator* const allocator = defrag->m_Allocator;
    if (!allocator->CanExpandData(freeblock, size, alignment))
        return false;

    void* const newptr = (void*)allocator->PlacementNewAligned(freeblock, size, nullptr, 0, alignment);
    if (!newptr)
        return false;

    if (space.m_Flags._1 == 0)
    {
        //  Space holds a live object: let it copy itself to the new location and
        //  destroy the old instance (native @47B667).
        IScriptThread* const thread = (IScriptThread*)oldptr;
        thread->CopyTo(newptr);
        thread->~IScriptThread();
    }
    else
    {
        memcpy(newptr, oldptr, size);
    }

    if (MemoryManager::GetAllocatorByMemoryPointer(oldptr) != allocator)
        --defrag->m_SpilledAllocs;

    MemoryManager::ReleaseMemory(oldptr, space.m_Flags.Alignment != 0);

    space.m_ScriptThreadPtr = (ScriptThread*)newptr;

    return true;
}

void Defragmentator::DefragmentMemory()
{
    m_LastDefragmentationTime = Timer::GetMilliseconds();
    LogDump::LogA("Phase 1\n");

    int32_t elementsTotal = m_SpilledAllocs + m_Allocator->GetAllocatedElementsTotal();
    if (MemoryManager::GetAllocatorByMemoryPointer(m_AllocatedSpace) == m_Allocator)
        elementsTotal--;

    LogDump::LogA("Phase 1.1\n");

    //  Collect the occupied spaces, ordered by their data pointer. Native code
    //  builds the same list in a helper (@47B3E0) that is SecuROM-obfuscated; the
    //  ordering is confirmed by the comparator at @47AE20, which compares
    //  m_AllocatedSpace[index].m_ScriptThreadPtr.
    std::vector<int> spaceIndices;
    spaceIndices.reserve(elementsTotal > 0 ? (size_t)elementsTotal : 0);
    for (unsigned int i = 0; i < m_Size; ++i)
        if (m_AllocatedSpace[i].m_Flags.Occupied)
            spaceIndices.push_back((int)i);

    std::sort(spaceIndices.begin(), spaceIndices.end(),
        [this](const int lhs, const int rhs)
        {
            return m_AllocatedSpace[lhs].m_ScriptThreadPtr < m_AllocatedSpace[rhs].m_ScriptThreadPtr;
        });

    LogDump::LogA("Phase 1.2\n");

    //  Find the first free physical block of the allocator.
    uint32_t* freeblock = (uint32_t*)m_Allocator->GetMemoryContents();
    while (freeblock && m_Allocator->OwnsPointer((int*)freeblock))
        freeblock = m_Allocator->GetNextDataPtr((int*)freeblock);

    if (!freeblock)
        return;

    LogDump::LogA("Phase 2\n");

    //  Walk the spaces in address order, moving each one that lies after the
    //  current free block into it. Every successful move consumes the block, so
    //  the cursor advances to the next free block.
    for (size_t i = 0; i < spaceIndices.size() && freeblock; )
    {
        const int chunkind = spaceIndices[i++];
        Defragmentator_Space& space = m_AllocatedSpace[chunkind];

        stub6();

        if (!space.m_ScriptThreadPtr || space.m_ScriptThreadPtr == (ScriptThread*) - 1)
            continue;

        if ((uint32_t*)space.m_ScriptThreadPtr <= freeblock)
        {
            stub6();
            continue;
        }

        if (!MoveSpaceIntoFreeBlock(this, chunkind, freeblock))
        {
            stub6();
            continue;
        }

        freeblock = m_Allocator->GetNextDataPtr((int*)freeblock);
        while (freeblock && m_Allocator->OwnsPointer((int*)freeblock))
            freeblock = m_Allocator->GetNextDataPtr((int*)freeblock);

        stub6();
    }
}

int Defragmentator::Allocate(int size, int a2, int a3, int a4, int alignment, char a6)
{
    int chunkind = DefragmentatorBase::Allocate(size, a2, a3, a4, alignment, a6);
    if (!chunkind && size > 0)
    {
        Allocator* selectedAllocator = m_Allocator;
        m_Allocator = MemoryManager::AllocatorsList[DEFAULT];

        chunkind = DefragmentatorBase::Allocate(size, a2, a3, a4, alignment, a6);
        m_SpilledAllocs++;

        m_Allocator = selectedAllocator;
    }

    return chunkind;
}

int Defragmentator::Reallocate(int chunkind, int a2, const char* const a3, int a4, unsigned int newsize)
{
    Allocator* alloc = MemoryManager::GetAllocatorByMemoryPointer((void*)m_AllocatedSpace[chunkind].m_ScriptThreadPtr);
    if (alloc != m_Allocator || CanExpand(chunkind, newsize))
    {
        int newchunkind = DefragmentatorBase::Reallocate(chunkind, a2, a3, a4, newsize);
        if (chunkind && alloc != m_Allocator && newchunkind != chunkind)
            m_SpilledAllocs--;

        return newchunkind;
    }
    else
    {
        Allocator* selectedAllocator = m_Allocator;
        m_Allocator = MemoryManager::AllocatorsList[DEFAULT];

        int newchunkind = DefragmentatorBase::Allocate(newsize, a2, (int)a3, a4, 0, true);
        m_SpilledAllocs++;

        m_Allocator = selectedAllocator;

        if (chunkind)
        {
            memcpy(m_AllocatedSpace[newchunkind].m_ScriptThreadPtr, m_AllocatedSpace[chunkind].m_ScriptThreadPtr, m_AllocatedSpace[chunkind].m_Flags.Size);
            Deallocate(chunkind);
        }

        return newchunkind;
    }
}

void Defragmentator::Deallocate(int chunkind)
{
    if (chunkind <= 0)
        return;

    Allocator* alloc = MemoryManager::GetAllocatorByMemoryPointer((void*)m_AllocatedSpace[chunkind].m_ScriptThreadPtr);
    DefragmentatorBase::Deallocate(chunkind);

    if (alloc != m_Allocator)
        m_SpilledAllocs--;
}

void Defragmentator::stub7()
{
}

void Defragmentator::DefragmentIfNecessary()
{
    if (field_2C || m_SpilledAllocs > 0 &&
        (Timer::GetMilliseconds() - m_LastDefragmentationTime) > 10000)
    {
        Defragment();
        field_2C = NULL;
    }
}

int Defragmentator::FindScriptThreadSpaceIndex(ScriptThread* scriptThread) const
{
    if (m_Size <= 0)
        return 0;

    if (field_14 >= 0 && (unsigned int)field_14 < m_Size &&
        m_AllocatedSpace[field_14].m_ScriptThreadPtr == scriptThread)
        return field_14;

    for (unsigned int spaceIndex = 0; spaceIndex < m_Size; ++spaceIndex)
    {
        if (m_AllocatedSpace[spaceIndex].m_ScriptThreadPtr == scriptThread)
            return (int)spaceIndex;
    }

    //  Not registered: the scan above was unbounded in the previous code
    //  and walked off the array (crash in _48A1B0 thread creation, which
    //  creates threads with plain `new` instead of the native
    //  defragmentator pool allocation). Register into the first free
    //  slot (null or the -1 sentinel written by space initialisation)
    //  so the EntityScriptData overlay at &m_AllocatedSpace[idx] sees
    //  m_ScriptThread == scriptThread at offset +4, matching the native
    //  layout. Port-side registration; the native body allocates the
    //  thread inside the pool so the slot already points at it.
    for (unsigned int spaceIndex = 0; spaceIndex < m_Size; ++spaceIndex)
    {
        ScriptThread** slotPtr = &const_cast<Defragmentator_Space*>(m_AllocatedSpace)[spaceIndex].m_ScriptThreadPtr;
        if (*slotPtr == nullptr || *slotPtr == (ScriptThread*)-1)
        {
            *slotPtr = scriptThread;
            return (int)spaceIndex;
        }
    }

    return 0;
}