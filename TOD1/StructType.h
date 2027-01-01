#pragma once
#include "DataType.h"

class StructType : public DataType
{
public:
    struct StructField
    {
        String   m_Name;
        DataType* m_Type = nullptr;
        unsigned int m_FieldOffset = NULL;

        StructField(const char* name, DataType* stype, unsigned int fldoffset)
            : m_Name(name), m_Type(stype), m_FieldOffset(fldoffset)
        {};
        StructField(const StructField& rhs) // @7A1D40
            : m_Name(rhs.m_Name), m_Type(rhs.m_Type), m_FieldOffset(rhs.m_FieldOffset)
        {};
    };

    struct ScriptFieldsList
    {
        std::vector<StructField> m_List;

        unsigned int m_TotalSizeBytes = NULL;
        unsigned int m_TotalSize = NULL;

        void            Add(const char* const fieldname, DataType* fieldtype, unsigned int); // @862550
        void            Clear(); // @862540
    };

protected:
    String    m_Name;
    ScriptFieldsList m_Fields;

public:
    StructType(const String& name, const ScriptFieldsList& fields); // @7A1E90

    //  Purpose: number of dwords a struct value occupies. DataType::Size is
    //  the accumulated field total (see the constructor), which is also the
    //  stride ListType uses for struct elements; the offset accumulator
    //  m_TotalSizeBytes and the type-size accumulator m_TotalSize agree for
    //  every struct the script database declares (no struct has a nested
    //  struct field). The largest of the three is the safe record width.
    unsigned int GetRecordWords() const;

    //  Purpose: default-initialize a struct record. Native @0x87AE70
    //  allocates a block and stores its handle in the caller's slot; the
    //  port instead keeps struct records INLINE (see the constructor note)
    //  and hands the caller's record storage to each field type's
    //  ReturnNew at the field's own offset, so a `list(...)`/`dict` field
    //  starts out as a constructed container while scalar fields stay
    //  zeroed. Callers must pass a record of GetRecordWords() dwords (the
    //  same width ListType reserves per struct element).
    //  The one place that keeps the native handle-in-slot form is an
    //  entity's parameter block: Scriptbaked::CopyScriptParameters
    //  allocates the record itself and stores its address in the slot, so
    //  the script ports can index it as native does.
    virtual void* ReturnNew(void* outdataptr) const override;   //  @87AE70

    //  Purpose: destroy a struct record in place. Runs every field type's
    //  Delete at its field offset so nested container fields release their
    //  storage, then zeroes the record (a second Delete, or a Delete after
    //  a Clone overwrote a container field, is then a no-op instead of a
    //  double free). Native @0x87AE10 additionally frees the heap block it
    //  allocated in ReturnNew; the port does not own the record storage,
    //  so it must not free it -- the parameter-block teardown in
    //  Scriptbaked frees the record it allocated after calling this.
    virtual void Delete(char* dataptr) override;   //  @87AE10

    //  Purpose: deep-copy a struct record. Native @0x87AD80 clones every
    //  field into a fresh block at the same offsets; inline, the copy is
    //  written straight into the destination record, so a copied record
    //  owns its container fields and does not alias the source's.
    virtual void Clone(const int* from, int* to) override;   //  @87AD80

    //  Purpose: deep-copy a struct record into destination storage (native
    //  @0x87AFA0 allocates the destination itself; inline, the storage is
    //  the caller's record).
    virtual int CopyAndAllocate(const char* const from, char* to) override;   //  @87AFA0

    //  Purpose: copy a struct record field by field into already allocated
    //  destination storage, deep-copying container fields. Native @0x87B030
    //  behaves the same way on the destination block.
    virtual int CopyNoAllocate(const char* const from, char* to) const override;   //  @87B030

    //  The three helpers below are the native HANDLE-IN-SLOT form that
    //  ReturnNew/Delete/Clone above deliberately do not implement: the
    //  caller's slot word receives the address of a freshly allocated
    //  record (native heap block), which is what script locals and entity
    //  parameter slots hold when they index the record with params offsets.
    //  They exist so the per-script-header allocators (BlockLoad*,
    //  TrafficSection*, PedPoints*, PendingStruct*, GenericRes*,
    //  AIPassenger*, MissionData*) can stop hand-rolling
    //  `new uint32_t[type->Size]()` and hand-rolling the field teardown.

    //  Purpose: allocate a record of GetRecordWords() dwords, default-init
    //  every field at its own offset (native @0x87AE70) and store the handle
    //  in `slot`. The record is released by DeleteRecordHandle, not by
    //  Delete (which operates in place).
    uint32_t* NewRecordHandle(int& slot) const;

    //  Purpose: reverse of NewRecordHandle (@0x87AE10): run every field's
    //  Delete on the record behind `slot`, free the record and clear the
    //  slot. String fields are left to the caller because the port treats
    //  record strings as borrowed by default (see Delete); callers that own
    //  a `new char[]` copy free it before calling this.
    void DeleteRecordHandle(int& slot) const;

    //  Purpose: allocate a fresh record, deep-copy every field from `src`
    //  (native @0x87AD80) and store the new handle in `slot`; returns the
    //  new record. `src` may be null, which leaves the record default.
    uint32_t* CloneRecordHandle(int& slot, const uint32_t* src) const;

    virtual ~StructType() override; // @7A1F20
    virtual int GetSize(int* dummy, int* list) const override;   //  @87AAD0
};

ASSERT_CLASS_SIZE(StructType, 72);
