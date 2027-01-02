#include "ListType.h"
#include "IntegerType.h"
#include "NothingType.h"
#include "StringType.h"
#include "TruthType.h"

#include <cstring>
#include <unordered_set>

//  NOTE: list values are stored as a single pointer to a std::vector<char>.
//  Every element occupies m_ListElementSize dwords, mirroring the native
//  inline element storage.

namespace
{
    typedef std::vector<char> ListStorage;

    //  Port-side live-object registry for list handles. Script parameter
    //  words can hold anything (serialized ids, stale or reused heap
    //  pointers) and native dereferences them blindly; the port must not.
    //  Probing the header of an unknown pointer used to read all three
    //  vector words, which overruns short allocations (ASan: heap-buffer-
    //  overflow at IsPlausibleListStorage from a bogus handle in
    //  HUD_power_up_rewind_icon_ctrl Helper_6EF360). Instead every storage
    //  this file allocates is registered here, so the check is a pointer
    //  membership test and never touches foreign memory.
    inline std::unordered_set<const void*>& LiveListStorages()
    {
        static std::unordered_set<const void*> s_LiveListStorages;
        return s_LiveListStorages;
    }

    inline ListStorage* NewListStorage()
    {
        ListStorage* const list = new ListStorage();
        LiveListStorages().insert(list);
        return list;
    }

    inline void FreeListStorage(ListStorage* list)
    {
        if (!list)
            return;
        LiveListStorages().erase(list);
        delete list;
    }

    inline bool IsPlausibleListStorage(const ListStorage* list)
    {
        return list && LiveListStorages().count(list) != 0;
    }

    inline unsigned int StorageElementCount(const ListStorage* list, const unsigned int stride)
    {
        //  Port-side plausibility guard: unresolved param words (small ints
        //  or ids reinterpreted as list handles, e.g. 0x2 from a bogus
        //  nested-list read) must not reach vector::size().
        if (!IsPlausibleListStorage(list))
            return 0;
        return stride ? static_cast<unsigned int>(list->size() / stride) : 0;
    }

    inline char* ElementAt(ListStorage* list, const unsigned int index, const unsigned int stride)
    {
        return list->data() + static_cast<size_t>(index) * stride;
    }

    //  Appends one element to the list, deep-copying it through the element
    //  type. Clone is used rather than CopyAndAllocate because the latter is
    //  the serialized ("flattened") form: for a list or struct element it
    //  reads the source as a count-prefixed word stream, while a live element
    //  holds a handle (list) or inline field words (struct).
    void AppendElement(DataType* elemType, const unsigned int stride, const char* element, ListStorage* list)
    {
        const size_t offset = list->size();
        list->resize(offset + stride);
        elemType->Clone((const int*)element, (int*)(list->data() + offset));
    }

    //  Appends a clone of every element of 'from' to 'to'.
    void AppendClones(DataType* elemType, const unsigned int stride, const ListStorage* from, ListStorage* to)
    {
        if (!stride)
            return;

        //  The element type's Clone writes its own value into the
        //  destination slot: a scalar word, a fresh list handle, or (for
        //  struct types, @87AD80) a fresh block handle. Cloning straight
        //  into the new element used to be done through a byte-for-byte
        //  CopyAndAllocate of a temporary, which duplicated the struct
        //  block handle into the copy and left it dangling once the
        //  temporary was deleted.
        for (size_t i = 0; i < from->size(); i += stride)
        {
            const size_t offset = to->size();
            to->resize(offset + stride);
            elemType->Clone((const int*)(from->data() + i), (int*)(to->data() + offset));
        }
    }
}

ListType::ListType(DataType* elementsType) : DataType(TYPE_LIST, "list", TYPE_LIST_SIZE)
{
    MESSAGE_CLASS_CREATED(ListType);

    m_ListElementsType = elementsType;
    m_ListElementSize = elementsType->Size;

    char str[128] = {};
    sprintf(str, "list(%s)", elementsType->TypeName.m_Str);
    TypeName = str;

    m_ComplexType = (elementsType->TypeId == TYPE_STRING || elementsType->TypeId == TYPE_LIST || elementsType->TypeId == TYPE_DICT || elementsType->TypeId == TYPE_STRUCT);
}

ListType::~ListType()
{
    MESSAGE_CLASS_DESTROYED(ListType);
}

// Append a complete resource record, preserving its field values. Struct
// element types store a block handle (@87AE70) rather than inline field
// words, so the caller's record is treated as the source block and the
// element receives a deep clone of it.
void ListType::AppendElementWords(uint32_t handle, const int* words)
{
    auto* list = reinterpret_cast<ListStorage*>(static_cast<uintptr_t>(handle));
    if (!words || !IsPlausibleListStorage(list))
        return;
    const size_t offset = list->size();
    const unsigned int stride = m_ListElementSize * sizeof(uint32_t);
    if (offset > 0x4000000)
        return;
    list->resize(offset + stride);

    //  Struct elements hold their field words inline (StructType keeps
    //  Size = accumulated field total, see StructType::StructType), so the
    //  caller's record pointer is the source record itself.
    m_ListElementsType->Clone(words, (int*)(list->data() + offset));
}

//  Purpose: membership test for a script param word that is supposed to be
//  a port list handle. See the declaration note: the check is a registry
//  lookup, so an unresolved id, a freed storage address or a pointer into
//  another object answers 0 instead of being read as a list.
bool ListType::IsLiveStorage(uint32_t handle)
{
    return IsPlausibleListStorage(reinterpret_cast<const ListStorage*>(static_cast<uintptr_t>(handle)));
}

// Locate an inline VM record for resource-controller copies. Struct
// elements keep their field words inline, so the returned address is
// directly readable as the element's word array.
const void* ListType::ReadElementAddress(uint32_t handle, int index) const
{
    const auto* list = reinterpret_cast<const ListStorage*>(static_cast<uintptr_t>(handle));
    const unsigned int stride = m_ListElementSize * sizeof(uint32_t);
    if (index < 0 || static_cast<unsigned int>(index) >= StorageElementCount(list, stride))
        return nullptr;
    return list->data() + index * stride;
}

//  Purpose: element count of a port list handle (native [handle+8] /
//  element-size count read). Zero for implausible handles.
int ListType::ElementCount(uint32_t handle) const
{
    const auto* list = reinterpret_cast<const ListStorage*>(static_cast<uintptr_t>(handle));
    const unsigned int stride = m_ListElementSize * sizeof(uint32_t);
    return static_cast<int>(StorageElementCount(list, stride));
}

//  Purpose: total element byte size of a port list handle (native
//  [handle+8] word). Zero for implausible handles.
uint32_t ListType::ElementByteSize(uint32_t handle) const
{
    const auto* list = reinterpret_cast<const ListStorage*>(static_cast<uintptr_t>(handle));
    if (!IsPlausibleListStorage(list))
        return 0;
    return static_cast<uint32_t>(list->size());
}

// Read the first VM word of a live list element without cloning or
// remapping an entity pointer as a serialized node ID.
uint32_t ListType::ReadElementWord(uint32_t handle, int index) const
{
    const auto* list = reinterpret_cast<const ListStorage*>(static_cast<uintptr_t>(handle));
    const unsigned int stride = m_ListElementSize * sizeof(uint32_t);
    if (index < 0 || static_cast<unsigned int>(index) >= StorageElementCount(list, stride))
        return 0;

    uint32_t word;
    std::memcpy(&word, list->data() + index * stride, sizeof(word));
    return word;
}

int ListType::GetSize(int* a1, int* a2) const
{
    int retsize = Size * 4;

    if (a2)
        a2[TypeId] += retsize;

    if (!*a1)
        return retsize;

    //  List header: pointer, begin, count, capacity and flags.
    retsize += 0x14;

    if (a2)
        a2[TypeId] += 0x14;

    const ListStorage* list = *(const ListStorage* const*)a1;
    const unsigned int stride = m_ListElementSize * 4;

    if (stride)
        for (size_t i = 0; i < list->size(); i += stride)
            retsize += m_ListElementsType->GetSize((int*)(list->data() + i), a2);

    return retsize;
}

void* ListType::ReturnNew(void* outdataptr) const
{
    *(ListStorage**)outdataptr = NewListStorage();
    return outdataptr;
}

void ListType::Delete(char* data)
{
    ListStorage* list = *(ListStorage**)data;
    //  Plausibility guard (Clone/op3-clear precedent in this file):
    //  unfilled script slots can hold small ints or stale words that are
    //  not ListStorage pointers, so only registered storages are freed.
    if (!IsPlausibleListStorage(list))
    {
        *(ListStorage**)data = nullptr;
        return;
    }

    const unsigned int stride = m_ListElementSize * 4;
    if (stride)
        for (size_t i = 0; i < list->size(); i += stride)
            m_ListElementsType->Delete(list->data() + i);

    FreeListStorage(list);
    *(ListStorage**)data = nullptr;
}

void ListType::Clone(const int* from, int* to)
{
    const ListStorage* src = *(const ListStorage* const*)from;
    ListStorage* dst = NewListStorage();
    *(ListStorage**)to = dst;

    if (!src || !IsPlausibleListStorage(src))
        return;

    //  Port guard: a plausible-looking but garbage header can report a
    //  multi-gigabyte size, which made reserve() throw length_error and
    //  terminated the process during the scene-init walk.
    const size_t srcSize = src->size();
    if (srcSize > 0x4000000)
        return;
    dst->reserve(srcSize);
    AppendClones(m_ListElementsType, m_ListElementSize * 4, src, dst);
}

String& ListType::PrintFormattedValue(String& outstr, void* data, int format) const
{
    outstr = "[";

    const ListStorage* list = *(const ListStorage* const*)data;
    const unsigned int stride = m_ListElementSize * 4;
    const int elemformat = (m_ListElementsType == (DataType*)tSTRING) ? 1 : format;

    if (list && stride)
    {
        bool first = true;
        for (size_t i = 0; i < list->size(); i += stride, first = false)
        {
            if (!first)
                outstr.Append(", ");

            String tmp;
            m_ListElementsType->PrintFormattedValue(tmp, (void*)(list->data() + i), elemformat);
            outstr.Append(tmp.m_Str);
        }
    }

    outstr.Append("]");
    return outstr;
}

int ListType::MakeFromString(const char* const input, char* const outdata) const
{
    if (input[0] != '[')
        return -1;

    ReturnNew(outdata);

    if (input[1] == ']')
        return 2;

    ListStorage* list = *(ListStorage**)outdata;
    const unsigned int stride = m_ListElementSize * 4;
    if (!stride)
        return -1;

    std::vector<char> tmp(stride);
    int pos = 1;

    while (true)
    {
        const int consumed = m_ListElementsType->MakeFromString(input + pos, tmp.data());
        if (consumed < 0)
            return -1;

        pos += consumed;
        AppendElement(m_ListElementsType, stride, tmp.data(), list);
        m_ListElementsType->Delete(tmp.data());

        if (input[pos] == ']')
            return pos + 1;

        if (input[pos] != ',' || input[pos + 1] != ' ')
            return -1;

        pos += 2;
    }
}

int ListType::CopyNoAllocate(const char* const from, char* to) const
{
    const ListStorage* list = *(const ListStorage* const*)from;
    const unsigned int stride = m_ListElementSize * 4;
    const unsigned int count = StorageElementCount(list, stride);

    *(int*)to = static_cast<int>(count);

    int words = 1;
    for (unsigned int i = 0; i < count; ++i)
        words += m_ListElementsType->CopyNoAllocate(list->data() + i * stride, to + words * 4);

    return words;
}

int ListType::CopyAndAllocate(const char* const from, char* to)
{
    const uint32_t* words = (const uint32_t*)from;
    const unsigned int count = words[0];
    const unsigned int stride = m_ListElementSize * 4;

    ListStorage* list = NewListStorage();
    *(ListStorage**)to = list;

    if (!count || !stride)
        return 1;

    list->resize(static_cast<size_t>(count) * stride);

    int srcwords = 1;
    for (unsigned int i = 0; i < count; ++i)
        srcwords += m_ListElementsType->CopyAndAllocate((const char*)(words + srcwords), ElementAt(list, i, stride));

    return srcwords;
}

int ListType::AsString(const char* const from, String& outString, int format)
{
    outString = "[";

    const ListStorage* list = *(const ListStorage* const*)from;
    const unsigned int stride = m_ListElementSize * 4;
    const unsigned int count = StorageElementCount(list, stride);
    const int elemformat = (m_ListElementsType == (DataType*)tSTRING) ? 1 : format;

    for (unsigned int i = 0; i < count; ++i)
    {
        if (i)
            outString.Append(", ");

        String tmp;
        m_ListElementsType->AsString(list->data() + i * stride, tmp, elemformat);
        outString.Append(tmp.m_Str);
    }

    outString.Append("]");
    return static_cast<int>(count);
}

int ListType::MakeFromString_A(const char* const inputstr, char* outtype, int* const outsize)
{
    if (inputstr[0] != '[')
        return -1;

    *(int*)outtype = 0;
    char* elemptr = outtype + 4;

    if (inputstr[1] == ']')
    {
        *outsize = 1;
        return 2;
    }

    int pos = 1;
    int count = 0;

    while (true)
    {
        int elemsize = 0;
        const int consumed = m_ListElementsType->MakeFromString_A(inputstr + pos, elemptr, &elemsize);
        if (consumed < 0)
            return -1;

        pos += consumed;
        elemptr += elemsize * 4;
        ++count;

        if (inputstr[pos] == ']')
        {
            *(int*)outtype = count;
            *outsize = static_cast<int>((elemptr - outtype) / 4);
            return pos + 1;
        }

        if (inputstr[pos] != ',' || inputstr[pos + 1] != ' ')
            return -1;

        pos += 2;
    }
}

bool ListType::NotEqualTo(const void* const a1, const void* const a2) const
{
    const ListStorage* list1 = *(const ListStorage* const*)a1;
    const ListStorage* list2 = *(const ListStorage* const*)a2;

    if (list1->size() != list2->size())
        return true;

    const unsigned int stride = m_ListElementSize * 4;
    if (!stride)
        return false;

    for (size_t i = 0; i < list1->size(); i += stride)
        if (m_ListElementsType->NotEqualTo(list1->data() + i, list2->data() + i))
            return true;

    return false;
}

void ListType::ParseOperationString(const char* const operation, int* outopid, DataType** outoprestype, char* a4) const
{
    *a4 = 0;

    char operationstr[256] = {};
    sprintf(operationstr, "+(%s)", TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 0;
        *outoprestype = tSTRING;
        return;
    }

    sprintf(operationstr, "==(%s)", TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 1;
        *outoprestype = tTRUTH;
        return;
    }

    sprintf(operationstr, "!=(%s)", TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 2;
        *outoprestype = tTRUTH;
        return;
    }

    if (strcmp(operation, "clear") == NULL)
    {
        *outopid = 3;
        *outoprestype = tNOTHING;
        return;
    }

    if (strcmp(operation, "erase(integer)") == NULL)
    {
        *outopid = 4;
        *outoprestype = tNOTHING;
        return;
    }

    if (strcmp(operation, "size") == NULL)
    {
        *outopid = 5;
        *outoprestype = tINTEGER;
        return;
    }

    sprintf(operationstr, "count(%s)", m_ListElementsType->TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 6;
        *outoprestype = tINTEGER;
        return;
    }

    sprintf(operationstr, "index(%s)", m_ListElementsType->TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 7;
        *outoprestype = tINTEGER;
        return;
    }

    sprintf(operationstr, "rindex(%s)", m_ListElementsType->TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 8;
        *outoprestype = tINTEGER;
        return;
    }

    sprintf(operationstr, "push_back(%s)", m_ListElementsType->TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 9;
        *outoprestype = tNOTHING;
        return;
    }

    if (strcmp(operation, "[](integer)") == NULL)
    {
        *outopid = 10;
        *outoprestype = m_ListElementsType;
        return;
    }

    sprintf(operationstr, "[](integer,%s)", m_ListElementsType->TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 11;
        *outoprestype = tNOTHING;
        return;
    }

    *outopid = -1;
}

void ListType::PerformOperation(int operationId, void* params) const
{
    int** p = (int**)params;
    const unsigned int stride = m_ListElementSize * 4;

    switch (operationId)
    {
    case 0: //  +(list)
    {
        ListStorage* list1 = *(ListStorage**)p[1];
        ListStorage* list2 = *(ListStorage**)p[2];
        ListStorage* result = NewListStorage();

        result->reserve(list1->size() + list2->size());
        AppendClones(m_ListElementsType, stride, list1, result);
        AppendClones(m_ListElementsType, stride, list2, result);

        *(ListStorage**)p[0] = result;
        break;
    }
    case 1: //  ==(list)
        *(int*)p[0] = AreEqual(p[1], p[2]) ? 1 : 0;
        break;
    case 2: //  !=(list)
        *(int*)p[0] = NotEqualTo(p[1], p[2]) ? 1 : 0;
        break;
    case 3: //  clear
    {
        if (!p[0]) //  Port guard: a zero handle word must not dereference address 0.
            break;
        ListStorage* list = *(ListStorage**)p[0];
        if (!IsPlausibleListStorage(list))
            break;
        //  Port guard: an all-zero header passes plausibility (it is the
        //  shape of a real empty vector), but clear() would still write to
        //  a garbage storage word handed in by script params. Nothing to
        //  clear means nothing to write.
        if (list->size() == 0)
            break;
        if (m_ComplexType && stride)
            for (size_t i = 0; i < list->size(); i += stride)
                m_ListElementsType->Delete(list->data() + i);

        list->clear();
        break;
    }
    case 4: //  erase(integer)
    {
        const int index = *(int*)p[0];
        if (!p[1]) //  Port guard: zero handle word.
            break;
        ListStorage* list = *(ListStorage**)p[1];
        const int count = static_cast<int>(StorageElementCount(list, stride));

        if (index >= 0 && index < count)
        {
            char* element = ElementAt(list, index, stride);
            if (m_ComplexType)
                m_ListElementsType->Delete(element);

            memmove(element, element + stride, (count - index - 1) * stride);
            list->resize(list->size() - stride);
        }
        break;
    }
    case 5: //  size
        *(int*)p[0] = static_cast<int>(StorageElementCount(*(ListStorage**)p[1], stride));
        break;
    case 6: //  count(x)
    {
        ListStorage* list = *(ListStorage**)p[2];
        const int count = static_cast<int>(StorageElementCount(list, stride));
        int found = 0;

        for (int i = 0; i < count; ++i)
            if (m_ListElementsType->AreEqual(ElementAt(list, i, stride), p[1]))
                ++found;

        *(int*)p[0] = found;
        break;
    }
    case 7: //  index(x)
    {
        ListStorage* list = *(ListStorage**)p[2];
        const int count = static_cast<int>(StorageElementCount(list, stride));
        int index = -1;

        for (int i = 0; i < count; ++i)
            if (m_ListElementsType->AreEqual(ElementAt(list, i, stride), p[1]))
            {
                index = i;
                break;
            }

        *(int*)p[0] = index;
        break;
    }
    case 8: //  rindex(x)
    {
        ListStorage* list = *(ListStorage**)p[2];
        const int count = static_cast<int>(StorageElementCount(list, stride));
        int index = -1;

        for (int i = count - 1; i >= 0; --i)
            if (m_ListElementsType->AreEqual(ElementAt(list, i, stride), p[1]))
            {
                index = i;
                break;
            }

        *(int*)p[0] = index;
        break;
    }
    case 9: //  push_back(x)
    {
        //  Port convention: the list-handle word pointer is at p[1].
        //  Multi-word call sites pass {element words..., &handleWord at [1]};
        //  reading the handle at p[m_ListElementSize] would walk past their
        //  short buffers and dereference garbage. Kept as p[1] so every
        //  ported op9 site shares one working layout.
        if (!p[1]) //  Port guard: zero handle word.
            break;
        ListStorage* list = *(ListStorage**)p[1];
        if (!IsPlausibleListStorage(list))
            break;
        const size_t offset = list->size();
        //  Port guard: refuse to grow a garbage-sized storage.
        if (offset > 0x4000000)
            break;
        list->resize(offset + stride);

        //  Native passes the params array pointer itself as the Clone
        //  source (params[0] holds the element value inline), not
        //  params[0]'s value dereferenced as an address. Struct element
        //  types differ in the port: every ported op9 site puts a pointer
        //  to the source *record* in p[0] (Local_64F160's award block,
        //  tutorial_ctrl's tut block, target_system_database's structBuf),
        //  so a struct element clones from that record.
        if (m_ComplexType)
        {
            if (m_ListElementsType->TypeId == TYPE_STRUCT)
            {
                if (p[0])
                    m_ListElementsType->Clone((const int*)(intptr_t)p[0], (int*)(list->data() + offset));
            }
            else
                m_ListElementsType->Clone((void*)p, (int*)(list->data() + offset));
        }
        else
            m_ListElementsType->CopyAndAllocate((const char*)p, list->data() + offset);
        break;
    }
    case 10: //  [](integer)
    {
        if (!p[2]) //  Port guard: zero handle word.
            break;
        ListStorage* list = *(ListStorage**)p[2];
        const unsigned int index = *(unsigned int*)p[1];

        if (index < StorageElementCount(list, stride))
        {
            char* element = ElementAt(list, index, stride);
            if (m_ComplexType)
                m_ListElementsType->Clone((const int*)element, p[0]);
            else
                m_ListElementsType->CopyAndAllocate(element, (char*)p[0]);
        }
        break;
    }
    case 11: //  [](integer,x)
    {
        if (!p[2]) //  Port guard: zero handle word.
            break;
        ListStorage* list = *(ListStorage**)p[2];
        const unsigned int index = *(unsigned int*)p[0];

        if (index < StorageElementCount(list, stride))
        {
            char* element = ElementAt(list, index, stride);
            if (m_ComplexType)
            {
                m_ListElementsType->Delete(element);
                //  Same op9 convention: a struct element's replacement value
                //  is given as a pointer to the source record in p[1], while
                //  every other complex element type is handed the word slot
                //  itself.
                if (m_ListElementsType->TypeId == TYPE_STRUCT)
                {
                    if (p[1])
                        m_ListElementsType->Clone((const int*)p[1], (int*)element);
                }
                else
                    m_ListElementsType->Clone(p[1], (int*)element);
            }
            else
                m_ListElementsType->CopyAndAllocate((const char*)p[1], element);
        }
        break;
    }
    default:
        break;
    }
}

char ListType::IsReferenced(int* a1, int a2)
{
    const ListStorage* list = *(const ListStorage* const*)a1;
    const unsigned int stride = m_ListElementSize * 4;
    const unsigned int count = StorageElementCount(list, stride);
    char result = 1;

    for (unsigned int i = 0; i < count; ++i)
    {
        char* element = const_cast<char*>(list->data()) + i * stride;
        if (!m_ListElementsType->IsReferenced((int*)element, a2))
        {
            if (m_ListElementsType == (DataType*)tSTRING && a2)
                *(int*)element = 0;

            result = 0;
        }
    }

    return result;
}
