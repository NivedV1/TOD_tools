#include "DictType.h"
#include "IntegerType.h"
#include "NothingType.h"
#include "StringType.h"
#include "TruthType.h"

#include <cstring>

//  NOTE: dict values are stored as a single pointer to a std::map that maps
//  a String key to the raw element value (m_ElementsType->Size dwords).

namespace
{
    typedef std::vector<char> DictValue;
    typedef std::map<String, DictValue> DictStorage;

    inline DictValue MakeValue(DataType* elemType)
    {
        return DictValue(elemType->Size * 4);
    }
}

DictType::DictType(DataType* elementsType) : DataType(TYPE_DICT, "dict", TYPE_DICT_SIZE)
{
    MESSAGE_CLASS_CREATED(DictType);

    m_ElementsType = elementsType;

    char dtname[64] = {};
    sprintf(dtname, "dict(%s)", elementsType->TypeName.m_Str);
    TypeName = dtname;
}

DictType::~DictType()
{
    MESSAGE_CLASS_DESTROYED(DictType);
}

int DictType::GetSize(int* a1, int* a2) const
{
    int retsize = Size * 4;

    if (a2)
        a2[TypeId] += retsize;

    if (!*a1)
        return retsize;

    //  Map header.
    retsize += 0x10;

    if (a2)
        a2[TypeId] += 0x10;

    const DictStorage* map = *(const DictStorage* const*)a1;
    for (DictStorage::const_iterator it = map->begin(); it != map->end(); ++it)
    {
        const int keysize = sizeof(String) + it->first.m_Length + 1;
        retsize += keysize;

        if (a2)
            a2[TypeId] += keysize;

        retsize += m_ElementsType->GetSize((int*)it->second.data(), a2);
    }

    return retsize;
}

void* DictType::ReturnNew(void* outdataptr) const
{
    DictStorage* map = new DictStorage();
    *(DictStorage**)outdataptr = map;
    return map;
}

void DictType::Delete(char* data)
{
    DictStorage* map = *(DictStorage**)data;
    if (!map)
        return;

    for (DictStorage::iterator it = map->begin(); it != map->end(); ++it)
        m_ElementsType->Delete(it->second.data());

    delete map;
    *(DictStorage**)data = nullptr;
}

void DictType::Clone(const int* from, int* to)
{
    const DictStorage* src = *(const DictStorage* const*)from;
    DictStorage* dst = new DictStorage();
    *(DictStorage**)to = dst;

    if (!src)
        return;

    for (DictStorage::const_iterator it = src->begin(); it != src->end(); ++it)
    {
        DictValue value = MakeValue(m_ElementsType);
        m_ElementsType->Clone((const int*)it->second.data(), (int*)value.data());
        (*dst)[it->first] = value;
    }
}

String& DictType::PrintFormattedValue(String& outstr, void* data, int format) const
{
    const DictStorage* map = *(const DictStorage* const*)data;
    if (!map)
    {
        outstr = {};
        return outstr;
    }

    outstr = "{";

    bool first = true;
    for (DictStorage::const_iterator it = map->begin(); it != map->end(); ++it)
    {
        if (!first)
            outstr.Append(", ");
        first = false;

        outstr.Append(it->first.m_Str);
        outstr.Append(" => ");

        String tmp;
        m_ElementsType->PrintFormattedValue(tmp, (void*)it->second.data(), format);
        outstr.Append(tmp.m_Str);
    }

    outstr.Append("}");
    return outstr;
}

int DictType::MakeFromString(const char* const input, char* const outdata) const
{
    if (input[0] != '{')
        return -1;

    ReturnNew(outdata);

    if (input[1] == '}')
        return 2;

    DictStorage* map = *(DictStorage**)outdata;
    int pos = 1;

    while (true)
    {
        char* key = nullptr;
        int consumed = tSTRING->MakeFromString(input + pos, (char*)&key);
        if (consumed < 0)
            return -1;

        pos += consumed;

        if (input[pos] != ' ' || input[pos + 1] != '=' || input[pos + 2] != '>' || input[pos + 3] != ' ')
            return -1;

        pos += 4;

        DictValue value = MakeValue(m_ElementsType);
        consumed = m_ElementsType->MakeFromString(input + pos, value.data());
        if (consumed < 0)
            return -1;

        pos += consumed;
        (*map)[String(key)] = value;

        if (input[pos] == '}')
            return pos + 1;

        if (input[pos] != ',' || input[pos + 1] != ' ')
            return -1;

        pos += 2;
    }
}

int DictType::CopyNoAllocate(const char* const from, char* to) const
{
    const DictStorage* map = *(const DictStorage* const*)from;

    *(int*)to = static_cast<int>(map->size());

    int words = 1;
    for (DictStorage::const_iterator it = map->begin(); it != map->end(); ++it)
    {
        words += tSTRING->CopyNoAllocate((const char*)&it->first, to + words * 4);
        words += m_ElementsType->CopyNoAllocate(it->second.data(), to + words * 4);
    }

    return words;
}

int DictType::CopyAndAllocate(const char* const from, char* to)
{
    const uint32_t* words = (const uint32_t*)from;
    const int count = words[0];

    DictStorage* map = new DictStorage();
    *(DictStorage**)to = map;

    int srcwords = 1;
    for (int i = 0; i < count; ++i)
    {
        String key;
        srcwords += tSTRING->CopyAndAllocate((const char*)(words + srcwords), (char*)&key);

        DictValue value = MakeValue(m_ElementsType);
        srcwords += m_ElementsType->CopyAndAllocate((const char*)(words + srcwords), value.data());

        (*map)[key] = value;
    }

    return srcwords;
}

bool DictType::NotEqualTo(const void* const a1, const void* const a2) const
{
    const DictStorage* map1 = *(const DictStorage* const*)a1;
    const DictStorage* map2 = *(const DictStorage* const*)a2;

    if (map1->size() != map2->size())
        return true;

    for (DictStorage::const_iterator it = map1->begin(); it != map1->end(); ++it)
    {
        DictStorage::const_iterator other = map2->find(it->first);
        if (other == map2->end())
            return true;

        if (m_ElementsType->NotEqualTo(it->second.data(), other->second.data()))
            return true;
    }

    return false;
}

void DictType::ParseOperationString(const char* const operation, int* outopid, DataType** outoprestype, char* a4) const
{
    *a4 = 1;

    char operationstr[256] = {};
    sprintf(operationstr, "+(%s)", TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 0;
        *outoprestype = this;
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

    if (strcmp(operation, "erase(string)") == NULL)
    {
        *outopid = 3;
        *outoprestype = tNOTHING;
        return;
    }

    if (strcmp(operation, "size") == NULL)
    {
        *outopid = 4;
        *outoprestype = tINTEGER;
        return;
    }

    sprintf(operationstr, "insert(string,%s)", m_ElementsType->TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 5;
        *outoprestype = tNOTHING;
        return;
    }

    if (strcmp(operation, "haskey(string)") == NULL)
    {
        *outopid = 6;
        *outoprestype = tTRUTH;
        return;
    }

    if (strcmp(operation, "[](string)") == NULL)
    {
        *outopid = 7;
        *outoprestype = m_ElementsType;
        return;
    }

    sprintf(operationstr, "[](string,%s)", m_ElementsType->TypeName.m_Str);
    if (strcmp(operation, operationstr) == NULL)
    {
        *outopid = 8;
        *outoprestype = tNOTHING;
        return;
    }

    *outopid = -1;
}

void DictType::PerformOperation(int operationId, void* params) const
{
    int** p = (int**)params;

    switch (operationId)
    {
    case 0: //  +(dict)
    {
        DictStorage* map1 = *(DictStorage**)p[1];
        DictStorage* map2 = *(DictStorage**)p[2];
        DictStorage* result = new DictStorage();

        for (DictStorage::iterator it = map1->begin(); it != map1->end(); ++it)
        {
            DictValue value = MakeValue(m_ElementsType);
            m_ElementsType->Clone((const int*)it->second.data(), (int*)value.data());
            (*result)[it->first] = value;
        }

        for (DictStorage::iterator it = map2->begin(); it != map2->end(); ++it)
        {
            DictValue value = MakeValue(m_ElementsType);
            m_ElementsType->Clone((const int*)it->second.data(), (int*)value.data());
            (*result)[it->first] = value;
        }

        *(DictStorage**)p[0] = result;
        break;
    }
    case 1: //  ==(dict)
        *(int*)p[0] = AreEqual(p[1], p[2]) ? 1 : 0;
        break;
    case 2: //  !=(dict)
        *(int*)p[0] = NotEqualTo(p[1], p[2]) ? 1 : 0;
        break;
    case 3: //  erase(string)
    {
        const char* key = *(const char**)p[0];
        DictStorage* map = *(DictStorage**)p[1];
        DictStorage::iterator it = map->find(String(key));

        if (it != map->end())
        {
            m_ElementsType->Delete(it->second.data());
            map->erase(it);
        }
        break;
    }
    case 4: //  size
        *(int*)p[0] = static_cast<int>((*(DictStorage**)p[1])->size());
        break;
    case 5: //  insert(string, x)
    {
        const char* key = *(const char**)p[0];
        DictStorage* map = *(DictStorage**)p[2];
        DictValue value = MakeValue(m_ElementsType);

        m_ElementsType->Clone(p[1], (int*)value.data());
        (*map)[String(key)] = value;
        break;
    }
    case 6: //  haskey(string)
    {
        const char* key = *(const char**)p[1];
        //  Port guard: an unported VM setup can leave a serialized
        //  scalar where a string-pointer key belongs; reading it as
        //  a char* crashed the mission-load path. Treat it as absent.
        if (!key || (uintptr_t)key < 0x1000000)
        {
            *(int*)p[0] = 0;
            break;
        }
        DictStorage* map = *(DictStorage**)p[2];
        if (!map)
        {
            *(int*)p[0] = 0;
            break;
        }
        *(int*)p[0] = (map->find(String(key)) != map->end()) ? 1 : 0;
        break;
    }
    case 7: //  [](string)
    {
        const char* key = *(const char**)p[1];
        //  Port guard: see case 6. A serialized scalar key word must
        //  not be dereferenced as a string.
        if (!key || (uintptr_t)key < 0x1000000)
            break;
        DictStorage* map = *(DictStorage**)p[2];
        if (!map)
            break;
        DictStorage::iterator it = map->find(String(key));

        if (it != map->end())
        {
            if (m_ElementsType->TypeId == TYPE_STRING || m_ElementsType->TypeId == TYPE_LIST || m_ElementsType->TypeId == TYPE_DICT || m_ElementsType->TypeId == TYPE_STRUCT)
                m_ElementsType->Clone((const int*)it->second.data(), p[0]);
            else
                m_ElementsType->CopyAndAllocate(it->second.data(), (char*)p[0]);
        }
        break;
    }
    case 8: //  [](string, x)
    {
        const char* key = *(const char**)p[0];
        DictStorage* map = *(DictStorage**)p[2];
        DictStorage::iterator it = map->find(String(key));

        if (it != map->end())
        {
            m_ElementsType->Delete(it->second.data());
            m_ElementsType->Clone(p[1], (int*)it->second.data());
        }
        break;
    }
    default:
        break;
    }
}

char DictType::IsReferenced(int* a1, int a2)
{
    const DictStorage* map = *(const DictStorage* const*)a1;
    char result = 1;

    for (DictStorage::const_iterator it = map->begin(); it != map->end(); ++it)
    {
        char* value = const_cast<char*>(it->second.data());
        if (!m_ElementsType->IsReferenced((int*)value, a2))
        {
            if (m_ElementsType == (DataType*)tSTRING && a2)
                *(int*)value = 0;

            result = 0;
        }
    }

    return result;
}
