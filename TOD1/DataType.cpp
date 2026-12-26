#include "DataType.h"
#include "NothingType.h"
#include "NumberType.h"
#include "IntegerType.h"
#include "TruthType.h"
#include "VectorType.h"
#include "QuaternionType.h"
#include "ColorType.h"
#include "StringType.h"
#include "DictType.h"
#include "ListType.h"
#include "ScriptDatabase.h"

#include "LogDump.h"
#include "Globals.h"

class NothingType* tNOTHING; // @A3CE94
class NumberType* tNUMBER; // @A3CEC0
class IntegerType* tINTEGER; // @A3CEB8
class TruthType* tTRUTH; // @A3CEC4
class VectorType* tVECTOR; // @A3CEB4
class QuaternionType* tQUATERNION; // @A3CE98
class ColorType* tCOLOR; // @A3CEA4
class StringType* tSTRING; // @A3CEB0

bool     TypesListCRCCalculated;
std::vector<DataType*> TypesList;
unsigned int   TypesListCRC;
float     _A3A064;

DataType::~DataType()
{
    MESSAGE_CLASS_DESTROYED(DataType);

    //  Remove this exact entry from TypesList. The former
    //  pop_back() assumed LIFO destruction; deleting any non-back
    //  type left this dangling pointer in the list (and dropped
    //  the live back entry), crashing GetTypeByName walks far
    //  enough to reach it (observed: stale index 891 during the
    //  Map09/MM092 fragment applies).
    for (size_t i = 0; i < TypesList.size(); ++i)
    {
        if (TypesList[i] == this)
        {
            TypesList.erase(TypesList.begin() + (ptrdiff_t)i);
            break;
        }
    }
    TypesListCRCCalculated = false;
}

int DataType::GetSize(int* dummy, int* list) const
{
    if (list)
        list[TypeId] += Size * 4;

    return Size * 4;
}

void* DataType::ReturnNew(void* outdataptr) const
{
    //  Purpose: default-initialize a script property/member slot.
    //  Native CopyScriptParameters @489BE0 allocates the parameter
    //  buffer uninitialized, calls MakeFromString (default given) or
    //  ReturnNew per property, then memsets only the first
    //  m_PropertiesBlocksTotal dwords — so ReturnNew is the sole
    //  initialization for slots beyond that block. Every overriding
    //  type writes its default (0 for scalars, zero vector for
    //  vector/quaternion, fresh storage for list/dict); the types
    //  without an override (entity, struct, color, nothing) take
    //  this base, whose slot default is zeroed storage: a null
    //  entity pointer (TYPE_ENTITY stores one dword), zeroed
    //  struct/color, and nothing for TYPE_NOTHING (Size 0). The
    //  previous no-op left entity member slots holding stale heap
    //  words (e.g. MasterControl params[0x64] read as 0x333A3233 by
    //  camera_move_ctrl before master_control's init stored the
    //  RumbleCtrl node there), crashing the send path.
    memset(outdataptr, 0, Size * sizeof(uint32_t));
    return outdataptr;
}

void DataType::Delete(char*)
{
    return;
}

void DataType::Clone(const int* from, int* to)
{
    CopyValue(to, from, Size);
}

String& DataType::PrintFormattedValue(String& outstr, void*, int) const
{
    outstr = {};
    return outstr;
}

int DataType::MakeFromString(const char* const input, char* const outdata) const
{
    return -1;
}

int DataType::MakeCopy(char* a1)
{
    char str[16] = {};

    int result = CopyAndAllocate(a1, str);
    Delete(str);

    return result;
}

int DataType::CopyNoAllocate(const char* const from, char* to) const
{
    //  Q491c (Fable): faithful to the native @0x863760 -- an overlap-safe copy of
    //  Size DWORDS from `from` into `to`, returning Size. memmove (not memcpy) is
    //  required because property scratch buffers can overlap the source range.
    if (to != from && Size > 0)
        memmove(to, from, static_cast<size_t>(Size) * 4);

    return Size;
}

int DataType::CopyAndAllocate(const char* const from, char* to)
{
    return CopyNoAllocate(from, to);
}

int DataType::AsString(const char* const from, String& outString, int format)
{
    char str[16] = {};
    String str1;

    int result = CopyAndAllocate(from, str);
    outString = PrintFormattedValue(str1, str, format);
    Delete(str);

    return result;
}

int DataType::MakeFromString_A(const char* const inputstr, char* outtype, int* const outsize)
{
    char str[16] = {};

    int result = MakeFromString(inputstr, str);
    *outsize = CopyNoAllocate(str, outtype);
    Delete(str);

    return result;
}

void DataType::CallGetterFunction(const Node* callerNode, EntityGetterFunction getterPtr, int a3, int virtualMethodIndex, int a5, uint8_t* const outResult) const
{
    return;
}

void DataType::CallSetterFunction(const void* data, Node* callerNode, EntitySetterFunction setterPtr, int a4, int virtualMethodIndex, int a6) const
{
    return;
}

bool DataType::AreEqual(const void* const a1, const void* const a2) const
{
    return NotEqualTo(a1, a2) == false;
}

bool DataType::NotEqualTo(const void* const a1, const void* const a2) const
{
    return true;
}

void DataType::ParseOperationString(const char* const operation, int* outopid, DataType** outoprestype, char*) const
{
    *outopid = -1;
}

void DataType::PerformOperation(int operationId, void* params) const
{
    return;
}

char DataType::IsReferenced(int* a1, int a2)
{
    return true;
}

bool DataType::IsValidValueForType(const void*) const
{
    return true;
}

//  REA evidence: ev_df719c665d492bcc65c092a10765abd15b8788f3c7e059677c1f6391edc91fda
//  (@4893C0, observed). The native routine copies `size` DWORDs, walking backwards
//  when the destination is at a higher address. The old decompiled body cast the
//  pointers to char* but still looped `size` times, copying only a quarter of the data.
void DataType::CopyValue(int* to, const int* from, const size_t size)
{
    if (to == from)
        return;

    if (to > from)
    {
        for (size_t i = size; i > 0; --i)
            to[i - 1] = from[i - 1];
    }
    else
    {
        for (size_t i = 0; i < size; ++i)
            to[i] = from[i];
    }
}

void DataType::RemoveTypeFromList(const char* const name)
{
    //  Search by name and erase the match (the former pop_back()
    //  removed the wrong entry whenever the named type was not
    //  the list back; see ~DataType).
    if (name)
    {
        for (size_t i = 0; i < TypesList.size(); ++i)
        {
            if (TypesList[i] && TypesList[i]->TypeName.m_Str &&
                std::strcmp(TypesList[i]->TypeName.m_Str, name) == 0)
            {
                TypesList.erase(TypesList.begin() + (ptrdiff_t)i);
                break;
            }
        }
    }
    TypesListCRCCalculated = false;
}

unsigned int DataType::GetTypeSize_Impl(const DataType* type)
{
    switch (type->TypeId)
    {
    case TYPE_NOTHING:
        return 0;
        break;
    case TYPE_NUMBER:
    case TYPE_INTEGER:
    case TYPE_STRING:
    case TYPE_TRUTH:
    case TYPE_LIST:
    case TYPE_DICT:
    case TYPE_ENTITY:
    case TYPE_STRUCT:
        return 1;
        break;
    case TYPE_VECTOR:
        return 3;
        break;
    case TYPE_QUATERNION:
        return 4;
        break;
    default:
        return -1;
        break;
    }
}

DataType* DataType::GetByIndex(const size_t index)
{
    return TypesList[index];
}

//  REA evidence: ev_ce7d4eea928e1f08795c2610167d8cc3bdda4a5c2dd85bc8f67878d1299608cd
//  (@8628C0, observed). The native body returns the number of consumed characters and
//  writes the parsed float through the second argument. The old decompiled body
//  overwrote the character count with the parsed integer value, so callers received a
//  bogus count for every input with a non-zero integer part.
int DataType::ParseFloatNumberString(const char* const numberstr, float* const outval)
{
    const char* currchar = numberstr;
    bool negativenum = false;

    if (*currchar == '-')
    {
        negativenum = true;
        ++currchar;
    }
    else if (*currchar == '+')
    {
        ++currchar;
    }

    int intpart = 0;
    const int intdigits = ParseNumberString(currchar, &intpart);
    if (intdigits < 0)
        return -1;

    const char* lastcharpos = currchar + intdigits;
    if (*lastcharpos != '.')
    {
        *outval = negativenum ? (float)-intpart : (float)intpart;
        return (int)(lastcharpos - numberstr);
    }

    ++lastcharpos;
    int fractpart = 0;
    const int fractdigits = ParseNumberString(lastcharpos, &fractpart);
    if (fractdigits < 0)
        return -1;

    const float value = (float)fractpart / powf(10.f, (float)fractdigits) + (float)intpart;
    *outval = negativenum ? -value : value;
    return (int)(lastcharpos + fractdigits - numberstr);
}

int DataType::ParseNumberString(const char* const numberstr, int* const outnumber)
{
    bool negativenum = false;
    char* currchar = (char*)numberstr;

    if (*numberstr == '-')
    {
        negativenum = true;
        currchar++;
    }
    else
        if (*numberstr != '+')
            negativenum = false;
        else
            currchar++;

    int digit = NULL;
    if (isdigit(*currchar))
    {
        do
        {
            digit = *currchar + 10 * digit - 48;
        } while (isdigit(*++currchar));
    }

    if (negativenum)
        digit = -digit;

    *outnumber = digit;

    // NOTE: returns how many digits this number has.
    return currchar - numberstr;
}

DataType::DataType(ScriptTypeId typeId, const char* const typeName, ScriptTypeSize typeSize)
{
    MESSAGE_CLASS_CREATED(DataType);

    TypeName = typeName;
    TypeId = typeId;
    Size = typeSize;

    GlobalId = TypesList.size();
    TypesList.push_back(this);
    TypesListCRCCalculated = false;
}

unsigned int DataType::GetTypeSize() const
{
    return GetTypeSize_Impl(this);
}

//  NOTE: simple in terms of 'has no pointers inside it'.
const bool DataType::IsSimpleType(const DataType* t)
{
    return
        t->TypeId != TYPE_STRING &&
        t->TypeId != TYPE_LIST &&
        t->TypeId != TYPE_DICT &&
        t->TypeId != TYPE_STRUCT;
}

//  Plausibility guard for TypesList walks (port precedent for
//  unchecked native indexing): a live DataType always carries a
//  vtable and a name buffer. Observed stale entry during the
//  Map09/MM092 fragment applies: TypesList[891] pointed into a
//  reused heap allocation (null vtable word, garbage TypeName),
//  crashing the name walk. Skip such entries.
static bool IsUsableTypeEntry(const DataType* const entry)
{
    return entry && *(void* const*)entry != nullptr && entry->TypeName.m_Str != nullptr;
}

DataType* DataType::GetTypeByName(const char* name)
{
    if (!TypesList.size() || !name)
        return nullptr;

    const size_t nameLen = strlen(name);
    for (size_t i = 0; i < TypesList.size(); ++i)
    {
        if (!IsUsableTypeEntry(TypesList[i]))
            continue;
        //  Port guard: a stale TypesList entry can keep a vtable and
        //  a non-null but reused TypeName.m_Str pointer; a sane
        //  authored type name is short. Reject implausible lengths
        //  before walking the name bytes.
        if (TypesList[i]->TypeName.m_Length <= 0 || TypesList[i]->TypeName.m_Length > 256)
            continue;
        int j = 0;
        while (true)
        {
            if (j == TypesList[i]->TypeName.m_Length)
                break;

            if (tolower(TypesList[i]->TypeName.m_Str[j]) == tolower(name[j]))
                j++;
            else
                break;
        }

        //  NOTE: the reference requires a full, exact (case-insensitive) name
        //  match. Accepting a prefix made e.g. "s_ComboAward" resolve to the
        //  earlier "s_ComboAwardString", so "list(s_ComboAward)" was never
        //  registered under the name the property lookup asked for.
        if (j == nameLen && j == TypesList[i]->TypeName.m_Length)
            return TypesList[i];
    }

#if defined(INCLUDE_FIXES) && defined(VERBOSELOG)
    debug("GetTypeByName(\"%s\") FAILED!", name);
#endif
    return nullptr;
}

DataType* DataType::LoadScript(const char* script)
{
    DataType* type_ = GetTypeByName(script);
    if (type_)
        return type_;

    const char* parenthopenpos = strchr(script, '(');
    const char* parenthclospos = strrchr(script, ')');

    if (!parenthopenpos)
        return nullptr;

    if (strncmp(script, "list", parenthopenpos - script))
    {
        if (strncmp(script, "dict", parenthopenpos - script) == NULL)
        {
            char dict_element_type[50] = {};
            strncpy(dict_element_type, parenthopenpos + 1, parenthclospos - parenthopenpos - 1);

            DataType* dictelscript = LoadScript(dict_element_type);
            if (dictelscript)
                new DictType(dictelscript);
        }

        String script_name, script_type;
        if (!ParseVariableString(script, script_name, script_type))
            return nullptr;

        String script_complete_name = script_name;
        script_complete_name.Append("(");
        script_complete_name.Append(script_type.m_Str);
        script_complete_name.Append(")");

        DataType* rettype = GetTypeByName(script_complete_name.m_Str);
        if (!rettype)
        {
            rettype = (DataType*)GetScriptEntityByName(script_type.m_Str);
            if (!rettype)
                return nullptr;

            Scriptbaked* glob_script = Scriptbaked::GetGlobalScriptByName(script_name.m_Str);
            if (!glob_script)
            {
                LogDump::LogA("Unable to load script '%s'\n", script_name.m_Str);
                return nullptr;
            }

            rettype = (DataType*)glob_script->AssignScriptToEntity((EntityType*)rettype);
        }

        return rettype;
    }

    char list_element_type[128] = {};
    strncpy(list_element_type, parenthopenpos + 1, parenthclospos - parenthopenpos - 1);
    DataType* listelscript = LoadScript(list_element_type);

    if (listelscript)
        return new ListType(listelscript);
    else
        return nullptr;
}

EntityType* DataType::GetScriptEntityByName(const char* name)
{
    if (!name)
        return nullptr;

    // Resolve the complete entity type name for node creation and script inheritance.
    // Native @862C70 compares both terminators, so Control cannot select ControlSetup.
    const size_t nameLength = strlen(name);
    for (DataType* type : TypesList)
        if (IsUsableTypeEntry(type) && type->TypeId == TYPE_ENTITY &&
            type->TypeName.m_Length == nameLength &&
            String::EqualIgnoreCase(type->TypeName.m_Str, name, nameLength))
            return (EntityType*)type;

    return nullptr;
}

bool DataType::ParseVariableString(const char* variable, String& variableName, String& variableType)
{
    const char* parenth_open_pos = strchr(variable, '(');
    const char* parenth_close_pos = strrchr(variable, ')');

    if (!parenth_open_pos || !parenth_close_pos)
        return false;

    char buf[64] = {};
    strncpy(buf, variable, parenth_open_pos - variable);
    variableName = buf;

    memset(buf, NULL, sizeof(buf));
    strncpy(buf, parenth_open_pos + 1, parenth_close_pos - parenth_open_pos - 1);
    variableType = buf;

    return true;
}

void DataType::InitScriptTypes()
{
    static NothingType* tyNothing = new NothingType(ScriptTypeId::TYPE_NOTHING, "nothing", ScriptTypeSize::TYPE_NOTHING_SIZE);
    static NumberType* tyNumber = new NumberType(ScriptTypeId::TYPE_NUMBER, "number", ScriptTypeSize::TYPE_NUMBER_SIZE);
    static IntegerType* tyInteger = new IntegerType(ScriptTypeId::TYPE_INTEGER, "integer", ScriptTypeSize::TYPE_INTEGER_SIZE);
    static TruthType* tyBoolean = new TruthType(ScriptTypeId::TYPE_TRUTH, "truth", ScriptTypeSize::TYPE_TRUTH_SIZE);
    static VectorType* tyVector = new VectorType(ScriptTypeId::TYPE_VECTOR, "vector", ScriptTypeSize::TYPE_VECTOR_SIZE);
    static QuaternionType* tyQuaternion = new QuaternionType(ScriptTypeId::TYPE_QUATERNION, "quaternion", ScriptTypeSize::TYPE_QUATERNION_SIZE);
    static ColorType* tyColor = new ColorType(ScriptTypeId::TYPE_COLOR, "color", ScriptTypeSize::TYPE_COLOR_SIZE);
    static StringType* tyString = new StringType(ScriptTypeId::TYPE_STRING, "string", ScriptTypeSize::TYPE_STRING_SIZE);

    tNOTHING = tyNothing;
    tNUMBER = tyNumber;
    tINTEGER = tyInteger;
    tTRUTH = tyBoolean;
    tVECTOR = tyVector;
    tQUATERNION = tyQuaternion;
    tCOLOR = tyColor;
    tSTRING = tyString;
}

void DataType::ClearScriptLists()
{
    ClearGlobalScriptList();
    GlobalCommand::ClearGlobalCommands();
    GlobalProperty::ClearGlobalProperties();

    //  Native @863380 tail-jumps to @863320, which deletes TypesList entries
    //  from the back while size > 8, keeping the first 8 fundamental types
    //  (their statics in InitScriptTypes are not re-pushed by the DataType
    //  ctor on a second call). ~DataType removes itself from the list, so
    //  deletion alone shrinks it; no explicit erase.
    while (TypesList.size() > 8)
        delete TypesList.back();

    TypesListCRCCalculated = false;
}

void DataType::ClearGlobalScriptList()
{
    //  Native @48CAA0 deletes each Scriptbaked (dtor thunk @48CAF0, freed
    //  via @4778D0) before zeroing the count. Pairs with fresh allocation
    //  in every Create() (no static instance).
    for (Scriptbaked* script : Scriptbaked::ScriptsList)
        delete script;

    Scriptbaked::ScriptsList.clear();
}

unsigned int DataType::GetTypesListChecksum()
{
    if (TypesListCRCCalculated)
        return TypesListCRC;

#ifdef INCLUDE_FIXES
    char checksum_str[16366] = {};
#else
    char checksum_str[102400] = {};
#endif
    unsigned int checksum_str_len = NULL;

    if (TypesList.size() > 0)
    {
        for (std::vector<DataType*>::iterator it = TypesList.begin(); it != TypesList.end(); ++it)
        {
            if (!IsUsableTypeEntry(*it) || (*it)->TypeId != DataType::ScriptTypeId::TYPE_ENTITY)
                continue;

            if (checksum_str_len + strlen((*it)->TypeName.m_Str) > sizeof(checksum_str))
                break;
            else
                checksum_str_len += strlen((*it)->TypeName.m_Str);

            if (*checksum_str == NULL)
                strcpy(checksum_str, (*it)->TypeName.m_Str);
            else
                strcat(checksum_str, (*it)->TypeName.m_Str);
        }
    }

    TypesListCRC = Utils::CalcCRC32(checksum_str, checksum_str_len);
    TypesListCRCCalculated = true;
    return TypesListCRC;
}

unsigned int DataType::GetTypesListSize()
{
    return TypesList.size();
}