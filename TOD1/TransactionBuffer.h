#pragma once
#include "MemoryManager.h"

class EntityType;
class Entity;

class TransactionBuffer
{
    struct BufferList
    {
        int         DataBufferSize;
        int         _f4;
        int         TransactionBufferSize;
        EntityType *ScriptEntity;
        int         GameTimeMs;
        int         RealTimeMs;
    };

public:
    uint32_t       *BufferData;   //  NOTE: This holds all entities information. Probably, it was a struct or two structs.
    uint32_t        ChunksTotal;
    size_t          Size;
    int32_t         (*ReadCompressedBufferData)(char* outBuffer, int size);
    std::list<BufferList>  List_1;
    std::list<BufferList>::iterator* ListHeadPtr;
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

    static float    _A11C90;    //  @A11C90
};

ASSERT_CLASS_SIZE(TransactionBuffer, 36);