#pragma once
#include "DataType.h"

class StringType : public DataType
{
public:
    StringType(ScriptTypeId typeId, const char* const typeName, ScriptTypeSize typeSize); // @879EB0
    virtual ~StringType();

    virtual int  GetSize(int*, int*); // @87A9E0
    virtual void* ReturnNew(void*) const; // @87AA10
    virtual void Delete(char*); // @87AA20
    virtual int   MakeFromString(const char* const input, char* const outdata) const;
    virtual void Clone(const int* from, int* to) override; // @5145F0 (must match DataType::Clone signature or it never overrides)
    virtual int  CopyAndAllocate(const char* const from, char* to) override;
    virtual bool NotEqualTo(const void* const arg1, const void* const arg2) const override; // @879FD0
    virtual void PerformOperation(int operationId, void* params) const override; // @87A380 (jump table @87A7D4)
#ifdef PLATFORM_LINUX
    void CallSetterFunction(const void* data, Node* callerNode,
        EntitySetterFunction setter, int thisOffset, int methodOffset,
        int virtualAdjustment) const override;
#endif

    void* operator new (size_t size)
    {
        return MemoryManager::AllocatorsList[DEFAULT]->Allocate(size, __FILE__, __LINE__);
    }
    void operator delete (void* ptr)
    {
        if (ptr)
            MemoryManager::ReleaseMemory(ptr, 0);
        ptr = nullptr;
    }
};
