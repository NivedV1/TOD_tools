#pragma once
#include "DataType.h"

class ListType : public DataType
{
protected:
    DataType       *m_ListElementsType;
    unsigned int    m_ListElementSize;
    bool            m_ComplexType;

public:
    ListType(DataType* elementsType); // @870630
    virtual        ~ListType();

    void            AppendElementWords(uint32_t handle, const int* words);
    const void*     ReadElementAddress(uint32_t handle, int index) const;
    uint32_t        ReadElementWord(uint32_t handle, int index) const;
    //  Purpose: dword width of one element (the element type's Size). For a
    //  struct element type this is the inline record width, which is what
    //  script-side word readers index into.
    unsigned int    ElementWords() const { return m_ListElementSize; }
    //  Port-side checked equivalents of the native inline list-header
    //  reads ([handle+8] byte size and [handle+8]/elemSize count): the
    //  port stores lists as ListStorage (std::vector<char>*), so the
    //  native header words do not exist at those offsets.
    int             ElementCount(uint32_t handle) const;
    uint32_t        ElementByteSize(uint32_t handle) const;
    virtual int     GetSize(int*, int*) const; // @870CD0
    virtual void*   ReturnNew(void*) const; // @4C8A50
    virtual void    Delete(char*); // @8718D0
    virtual void    Clone(const int*, int*); // @8717D0
    virtual String& PrintFormattedValue(String&, void*, int) const; // @8707E0
    virtual int     MakeFromString(const char* const, char* const) const; // @871710
    virtual int     CopyNoAllocate(const char* const, char*) const; // @870C60
    virtual int     CopyAndAllocate(const char* const, char*); // @8711A0
    virtual int     AsString(const char* const, String&, int); // @870AE0
    virtual int     MakeFromString_A(const char* const, char*, int* const); // @870560
    virtual bool    NotEqualTo(const void* const, const void* const) const; // @870D50
    virtual void    ParseOperationString(const char* const operation, int* outopid, DataType** outoprestype, char* a4) const; // @870DE0
    virtual void    PerformOperation(int operationId, void* params) const; // @8712F0
    virtual char    IsReferenced(int*, int); // @870730
};
