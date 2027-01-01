#include "StructType.h"

#include <cstdint>
#include <cstring>

StructType::StructType(const String& name, const ScriptFieldsList& fields) : DataType(TYPE_STRUCT, name.m_Str, TYPE_STRUCT_SIZE)
{
    MESSAGE_CLASS_CREATED(StructType);

    m_Name = name;
    m_Fields = fields;
    m_Fields.m_TotalSizeBytes = fields.m_TotalSizeBytes;
    m_Fields.m_TotalSize = fields.m_TotalSize;

    //  REPRESENTATION NOTE (deliberate port deviation):
    //  Native StructType (@0x7A1E90) keeps Size = 1 and its ReturnNew
    //  @0x87AE70 allocates a block of m_TotalSize dwords whose handle the
    //  caller stores in one word, so native struct *values* are
    //  pointer-to-block.
    //  The port stores struct records INLINE instead, and this Size is what
    //  ListType derives its element stride from (@870630). Keeping the
    //  accumulated field total here is what makes the port's script-side
    //  readers agree with each other: Local_64F160 fills four award words
    //  and pushes that record pointer, and HUD_Pause_Statistics
    //  Helper_6E0230 reads those same words back as element[0]/[1] through
    //  ListType::ReadElementAddress. Every ReturnNew/Delete/Clone/Copy
    //  override below therefore operates on an inline record at the field
    //  offsets instead of on a dereferenced block handle.
    if (fields.m_TotalSize > 0)
        Size = fields.m_TotalSize;
}

StructType::~StructType()
{
    MESSAGE_CLASS_DESTROYED(StructType);
}

//  Purpose: dword width of a struct record. DataType::Size is the
//  accumulated field total and is normally the widest of the three; the
//  fallbacks cover a struct whose fields were registered before GetTypeSize
//  or the offset accumulator ran.
unsigned int StructType::GetRecordWords() const
{
    unsigned int words = m_Fields.m_TotalSize;
    if (m_Fields.m_TotalSizeBytes > words)
        words = m_Fields.m_TotalSizeBytes;
    if (Size > words)
        words = Size;
    return words;
}

void* StructType::ReturnNew(void* outdataptr) const
{
    char* const record = static_cast<char*>(outdataptr);
    if (!record)
        return outdataptr;

    //  Zero the whole record first: this is the caller's storage (a script
    //  parameter slot, a thread stack slot or a list element), so nothing
    //  may be assumed about its previous contents.
    std::memset(record, 0, GetRecordWords() * sizeof(uint32_t));

    for (size_t i = 0; i < m_Fields.m_List.size(); ++i)
    {
        const StructField& field = m_Fields.m_List[i];
        if (field.m_Type)
            field.m_Type->ReturnNew(record + field.m_FieldOffset * sizeof(uint32_t));
    }

    return outdataptr;
}

void StructType::Delete(char* dataptr)
{
    if (!dataptr)
        return;

    for (size_t i = 0; i < m_Fields.m_List.size(); ++i)
    {
        const StructField& field = m_Fields.m_List[i];
        if (!field.m_Type)
            continue;

        //  String fields inside records are BORROWED in the port: script-side
        //  record builders store literals ("English", "fr") and _strdup'd
        //  buffers in the same field (IntroMain s_Language entries), and the
        //  records reach lists through op9/Clone, whose shallow string copy
        //  keeps the original owner. Freeing here would delete[] a string
        //  literal; nulling the word instead matches the pre-Delete-override
        //  behaviour for this field kind.
        if (field.m_Type->TypeId == DataType::TYPE_STRING)
        {
            *reinterpret_cast<uint32_t*>(dataptr + field.m_FieldOffset * sizeof(uint32_t)) = 0;
            continue;
        }

        field.m_Type->Delete(dataptr + field.m_FieldOffset * sizeof(uint32_t));
    }

    //  Record storage belongs to the caller (see the class comment), so only
    //  the field payloads are released. Zeroing makes a repeated Delete and a
    //  Delete after Clone a no-op rather than a double free.
    std::memset(dataptr, 0, GetRecordWords() * sizeof(uint32_t));
}

void StructType::Clone(const int* from, int* to)
{
    if (!from || !to)
        return;

    if (from == to)
        return;

    int* const dst = to;
    std::memset(dst, 0, GetRecordWords() * sizeof(uint32_t));

    for (size_t i = 0; i < m_Fields.m_List.size(); ++i)
    {
        const StructField& field = m_Fields.m_List[i];
        if (!field.m_Type)
            continue;

        char* const srcField = (char*)from + field.m_FieldOffset * sizeof(uint32_t);
        char* const dstField = (char*)dst + field.m_FieldOffset * sizeof(uint32_t);

        //  Same borrowed-string convention as Delete: copy the pointer
        //  instead of StringType::Clone's strlen+allocation, so a struct
        //  record whose string field holds a non-owned buffer (or a word
        //  that is not even a string) cannot walk off the end of it.
        if (field.m_Type->TypeId == DataType::TYPE_STRING)
        {
            std::memcpy(dstField, srcField, sizeof(uint32_t));
            continue;
        }

        field.m_Type->Clone((const int*)srcField, (int*)dstField);
    }
}

int StructType::CopyAndAllocate(const char* const from, char* to)
{
    Clone((const int*)from, (int*)to);
    return (int)(GetRecordWords() * sizeof(uint32_t));
}

int StructType::CopyNoAllocate(const char* const from, char* to) const
{
    //  Destination storage already exists (it is the caller's record), which
    //  is exactly what the inline Clone path needs.
    const_cast<StructType*>(this)->Clone((const int*)from, (int*)to);
    return (int)(GetRecordWords() * sizeof(uint32_t));
}

int StructType::GetSize(int* dummy, int* list) const
{
    if (!m_Fields.m_List.size())
        return 0;

    int counter = 0;
    for (unsigned int i = 0; i < m_Fields.m_List.size(); ++i)
        counter += m_Fields.m_List[i].m_Type->GetSize((int*)(*dummy + m_Fields.m_List[i].m_FieldOffset * 4), list);

    return counter;
}

uint32_t* StructType::NewRecordHandle(int& slot) const
{
    uint32_t* const record = new uint32_t[GetRecordWords()]();
    ReturnNew(record);
    slot = (int)(uintptr_t)record;
    return record;
}

void StructType::DeleteRecordHandle(int& slot) const
{
    uint32_t* const record = (uint32_t*)(uintptr_t)(uint32_t)slot;
    if (!record)
        return;

    for (size_t i = 0; i < m_Fields.m_List.size(); ++i)
    {
        const StructField& field = m_Fields.m_List[i];
        if (!field.m_Type)
            continue;
        if (field.m_Type->TypeId == DataType::TYPE_STRING)
            continue; // borrowed by convention, see Delete
        field.m_Type->Delete((char*)record + field.m_FieldOffset * sizeof(uint32_t));
    }

    delete[] record;
    slot = 0;
}

uint32_t* StructType::CloneRecordHandle(int& slot, const uint32_t* src) const
{
    uint32_t* const record = new uint32_t[GetRecordWords()]();
    if (src)
        Clone((const int*)src, (int*)record);
    else
        ReturnNew(record);
    slot = (int)(uintptr_t)record;
    return record;
}

void StructType::ScriptFieldsList::Add(const char* const fieldname, DataType* fieldtype, unsigned int)
{
    m_List.push_back({ fieldname, fieldtype, m_TotalSizeBytes });
    m_TotalSizeBytes += fieldtype->Size;
    m_TotalSize += fieldtype->GetTypeSize();
}

void StructType::ScriptFieldsList::Clear()
{
    m_List.clear();
    m_TotalSizeBytes = 0;
    m_TotalSize = 0;
}
