#pragma once
#include "MemoryManager.h"

class EntityType;
class Entity;

class TransactionBuffer
{
    //  Native list payload (verified against the TOD-GOG.exe plaintext bodies
    //  @8AAE20/@8AAB10/@8AA770): {Size at seal time, segment start index,
    //  second _8AAE20 argument, _f20 at seal time, start time, end time}.
    //  The names below predate that verification; GameTimeMs/RealTimeMs are
    //  the segment's start/end clocks.
    struct BufferList
    {
        int         DataBufferSize;        //  Size (+0x08) when the segment was sealed.
        int         _f4;                    //  Segment start index into BufferData.
        int         TransactionBufferSize;  //  Second _8AAE20 argument (0 for rewind seals).
        EntityType *ScriptEntity;           //  _f20 when sealed, stored as a pointer-sized word.
        int         GameTimeMs;             //  Start time passed to _8AAE20.
        int         RealTimeMs;             //  End time passed to _8AAE20.
    };

public:
    uint32_t       *BufferData;   //  NOTE: This holds all entities information. Probably, it was a struct or two structs.
    uint32_t        ChunksTotal;
    size_t          Size;
    int32_t         (*ReadCompressedBufferData)(char* outBuffer, int size);
    std::list<BufferList>  List_1;
    //  Current rewind node (native +0x1C). Held by value: the native keeps
    //  the node pointer in the object itself, so storing the address of a
    //  local iterator here would dangle after the seek returns.
    std::list<BufferList>::iterator ListHeadPtr;
    int             _f20;

public:
    TransactionBuffer(const uint32_t bufferSize); // @8AADA0
    ~TransactionBuffer(); // @875210

    void* operator new(size_t size)
    {
        return MemoryManager::AllocatorsList[DEFAULT]->Allocate(size, __FILE__, __LINE__);
    }
    void operator delete(void* ptr)
    {
        if (ptr)
            MemoryManager::ReleaseMemory(ptr, false);
        ptr = nullptr;
    }

    //  Purpose: empty the transaction list and restore the
    //  freshly-constructed state (sentinel element, head pointer,
    //  Size/_f20 zeroed). Called per buffer by Scene's rewind
    //  flush (@894BF0), where native @8751D0 clears the list at
    //  this+0x10 and the flush then zeroes +0x08/+0x20.
    void            FlushList();
    void            _8AA1F0(int** a1); // @8AA1F0
    //  Purpose: truncate the segment list at the current node
    //  (@0x8AAD20; called by Scene::ResetRewindBuffer(false)).
    void            _8AAD20();
    //  Purpose: seal a recorded segment [index, index+size) into
    //  List_1 (@0x8AAE20; called by Scene::ResetRewindBuffer(true)
    //  and the save/load path).
    void            _8AAE20(int index, int arg2, int startTime, int now);
    int             DeleteChangesInBlocks(const int index, const int oldSize, const int blockMask); //  @8AA350

    //  Purpose: replay the serialized entity records in
    //  BufferData[index, index+count) (@0x8AA770). Reads more compressed
    //  data through ReadCompressedBufferData when the buffer wraps or the
    //  unread tail gets short, applies script-thread and property records
    //  for the blocks selected by blockMask, and returns false (after
    //  flushing the list) when a refill fails.
    bool            _8AA770(int index, int count, uint32_t blockMask);
    //  Purpose: drain every sealed segment in List_1 (@0x8AAB10), replaying
    //  each through _8AA770 and advancing Size. Used by the save load path
    //  after the inflate stream is wired up.
    bool            _8AAB10();
    //  Purpose: rewind to the sealed state (@874DC3..@874E62): seal the
    //  pending tail, replay the just-sealed entry with blockMask, then
    //  flush the list.
    bool            Rewind(int tailLength, uint32_t blockMask);

    static float    _A11C90;    //  @A11C90
};

ASSERT_CLASS_SIZE(TransactionBuffer, 36);