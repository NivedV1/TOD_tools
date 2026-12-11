#include "TextAsset.h"

#ifdef PLATFORM_LINUX
#include "AssetManager.h"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <set>

namespace
{
    size_t TextRecordEnd(const TextAsset* asset)
    {
        const auto* base = reinterpret_cast<const uint8_t*>(asset);
        size_t end = sizeof(TextAsset);

        const auto* path = asset->m_ResourcePath;
        const auto pathAddress = reinterpret_cast<uintptr_t>(path);
        const auto baseAddress = reinterpret_cast<uintptr_t>(base);
        if (path && pathAddress >= baseAddress && pathAddress - baseAddress < kMaxAssetRecordOffset)
            end = std::max(end, static_cast<size_t>(pathAddress - baseAddress) +
                                     strnlen(path, kMaxAssetRecordOffset) + 1);

        // Source-derived serialized arrays from AssetBlockReader: the three
        // lists can appear in any order, and only the one with the largest
        // target address determines the end of the record. Taking the max of
        // all (target + size) values overcounts when an early list has a huge
        // element count.
        struct ListRef
        {
            int64_t target;
            uint32_t count;
            size_t stride;
        };
        ListRef lists[3] = {};
        const size_t pointerOffsets[3] = { 0x20, 0x30, 0x40 };
        const size_t countOffsets[3] = { 0x24, 0x34, 0x44 };
        const size_t strides[3] = { sizeof(uint32_t), sizeof(uint16_t), sizeof(uint32_t) };

        int64_t largestTarget = -1;
        for (size_t i = 0; i < 3; ++i)
        {
            int32_t relative = 0;
            std::memcpy(&relative, base + pointerOffsets[i], sizeof(relative));
            if (relative == 0 || relative == INT32_MIN)
            {
                lists[i].target = -1;
                continue;
            }
            lists[i].target = static_cast<int64_t>(pointerOffsets[i]) + relative;
            std::memcpy(&lists[i].count, base + countOffsets[i], sizeof(uint32_t));
            lists[i].stride = strides[i];
            if (lists[i].target < kMaxAssetRecordOffset && lists[i].target > largestTarget)
                largestTarget = lists[i].target;
        }

        for (size_t i = 0; i < 3; ++i)
        {
            if (lists[i].target == largestTarget &&
                lists[i].count <= kMaxAssetRecordOffset / lists[i].stride)
            {
                end = std::max(end, static_cast<size_t>(lists[i].target) +
                                        static_cast<size_t>(lists[i].count) * lists[i].stride);
                break;
            }
        }
        return end;
    }
}
#endif

char* TextAsset::_A3CE80;
int TextAsset::_A3CE84;
AssetInstance* TextAsset::Instance;

AssetInstance* TextAsset::GetInstancePtr() const
{
    return Instance;
}

void TextAsset::ApplyAssetData(CompiledAssetInfo* assetInfoPtr)
{
#ifdef PLATFORM_LINUX
    //  Purpose (Linux): materialise the runtime lists/tree from the
    //  compiled record at THREE time (native @861800-family loaders
    //  do the equivalent through CompiledAssetInfo): the three
    //  record lists live in any order after the name, reached by the
    //  self-relative pointers at +0x20/+0x30/+0x40 with counts at
    //  +0x24/+0x34/+0x44 (strides 4/2/4 per restools
    //  CompiledTextAsset), and the character dictionary tree root is
    //  the self-relative pointer at +0x50 whose nodes store
    //  self-relative Next/Previous offsets. All record values are
    //  read before the port vectors are assigned (their storage
    //  overlaps the record slots). The ZERO call only advances the
    //  record walk by the cached extent.
    if (!assetInfoPtr)
        return;

    static std::map<const TextAsset*, size_t> s_extentCache;
    static std::set<const TextAsset*> s_loaded;

    if (assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::THREE)
    {
        s_extentCache[this] = TextRecordEnd(this);

        //  Record-cast vectors hold garbage sizes, so "already
        //  loaded" cannot be tested via m_TextIndicies.empty().
        const bool alreadyLoaded = s_loaded.count(this) != 0;
        const auto* base = reinterpret_cast<const uint8_t*>(this);
        auto relTarget = [&](size_t fieldOffset) -> int64_t {
            int32_t relative = 0;
            std::memcpy(&relative, base + fieldOffset, sizeof(relative));
            if (relative == 0 || relative == INT32_MIN)
                return -1;
            return static_cast<int64_t>(fieldOffset) + relative;
        };
        auto countAt = [&](size_t off) -> uint32_t {
            uint32_t v = 0;
            std::memcpy(&v, base + off, sizeof(v));
            return v;
        };

        const int64_t list1Target = relTarget(0x20);
        const int64_t list2Target = relTarget(0x30);
        const int64_t list3Target = relTarget(0x40);
        const int64_t dictTarget = relTarget(0x50);
        const uint32_t list1Count = countAt(0x24);
        const uint32_t list2Count = countAt(0x34);
        const uint32_t list3Count = countAt(0x44);
        const uint32_t field54 = countAt(0x54);

        const bool sane = list1Count <= 0x100000 && list2Count <= 0x100000 &&
                          list3Count <= 0x100000;
        if (sane && !alreadyLoaded)
        {
            s_loaded.insert(this);
            //  Record-cast vector objects contain serialized list
            //  slots, not valid vector state -- placement-new them
            //  before assigning (record assets are never destructed,
            //  so no double-free of the repurposed storage).
            new (&m_List_1) std::vector<int>();
            new (&m_TextIndicies) std::vector<unsigned short>();
            new (&m_List_3) std::vector<char>();
            if (list1Target > 0 && list1Count > 0)
            {
                const auto* src = reinterpret_cast<const int32_t*>(
                    base + static_cast<size_t>(list1Target));
                m_List_1.assign(src, src + list1Count);
            }
            if (list2Target > 0 && list2Count > 0)
            {
                const auto* src = reinterpret_cast<const unsigned short*>(
                    base + static_cast<size_t>(list2Target));
                m_TextIndicies.assign(src, src + list2Count);
            }
            if (list3Target > 0 && list3Count > 0)
            {
                const auto* src = base + static_cast<size_t>(list3Target);
                m_List_3.assign(src, src + static_cast<size_t>(list3Count) * 4);
            }
            field_54 = static_cast<int>(field54);

            if (dictTarget > 0)
            {
                //  Build the runtime dictionary tree by walking the
                //  record nodes (relative Next/Previous offsets
                //  converted to heap pointers, memoised by offset).
                std::map<int64_t, Dictionary*> built;
                std::function<Dictionary*(int64_t)> build =
                    [&](int64_t nodeOff) -> Dictionary* {
                    auto it = built.find(nodeOff);
                    if (it != built.end())
                        return it->second;
                    const uint8_t* rec = base + static_cast<size_t>(nodeOff);
                    Dictionary* node = new Dictionary();
                    built[nodeOff] = node;
                    int32_t nextRel = 0, prevRel = 0;
                    std::memcpy(&nextRel, rec + 0, sizeof(nextRel));
                    std::memcpy(&prevRel, rec + 4, sizeof(prevRel));
                    short contents = 0;
                    std::memcpy(&contents, rec + 8, sizeof(contents));
                    node->m_Contents = contents;
                    node->m_Next = nextRel != 0
                        ? build(nodeOff + nextRel)
                        : nullptr;
                    node->m_Prev = prevRel != 0
                        ? build(nodeOff + 4 + prevRel)
                        : nullptr;
                    return node;
                };
                field_50 = build(dictTarget);
            }
        }
    }
    if (assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::ZERO)
    {
        const auto cached = s_extentCache.find(this);
        const size_t extent = cached != s_extentCache.end()
                                  ? cached->second
                                  : TextRecordEnd(this);
        const unsigned int alignment = AssetInstance::AssetAlignment[0]
                                           ? AssetInstance::AssetAlignment[0]
                                           : 16;
        const size_t alignedExtent = (extent + alignment - 1) & ~(alignment - 1);
        assetInfoPtr->InstanceDataSize = std::max(assetInfoPtr->InstanceDataSize,
                                                  static_cast<int>(alignedExtent));
    }
#else
    (void)assetInfoPtr;
#endif
}

void TextAsset::CreateInstance()
{
    Instance = new AssetInstance("textres", (CREATOR)Create);

    Instance->m_FileExtensions.push_back("txt");
    Instance->SetAlignment(16, 1);
    Instance->SetAlignment(16, 2);
    Instance->SetAlignment(16, 0);
    Instance->field_2C = true;
}

TextAsset* TextAsset::Create()
{
    return new TextAsset;
}

TextAsset::TextAsset() : Asset(false)
{
    MESSAGE_CLASS_CREATED(TextAsset);
}

void TextAsset::GetIdentifierByIndex(String& outString, const unsigned int ind) const
{
    if (ind >= m_TextIndicies.size())
        return;

    unsigned short gamestring[1024] = {};
    GetGameString(m_TextIndicies[ind], gamestring, 1024, 0);
    const int slen = GetGameStringLength(gamestring);

    if (slen)
    {
        char convstring[1024] = {};
        int i = 0;
        for (; i < slen; ++i)
            convstring[i] = (char)gamestring[i];
        convstring[i] = NULL;

        outString = convstring;
    }
}

void TextAsset::GetTextContents(String& outString, const unsigned int ind) const
{
    if (ind >= m_TextIndicies.size())
        return;

    unsigned short gamestring[1024] = {};
    GetGameString(m_TextIndicies[ind], gamestring, 1024, true);
    const int slen = GetGameStringLength(gamestring);

    if (slen)
    {
        char convstring[1024] = {};
        int i = 0;
        for (; i < slen; ++i)
            convstring[i] = (char)gamestring[i];
        convstring[i] = NULL;

        outString = convstring;
    }
}

void TextAsset::GetGameString(const unsigned short indicieslistindex, unsigned short* outString, const unsigned int maxlength, const bool contents) const
{
    //  NOTE: argument 'contents' decides what information should be in the output - only text identifier OR actual contents.
    _A3CE80 = (char*)&m_List_3[indicieslistindex];
    _A3CE84 = 0;

    unsigned int i = 0;
    for (Dictionary* charinfo = GetCharacterInfo(field_50); (char)charinfo->m_Contents; charinfo = GetCharacterInfo(field_50))
        if (!contents)
            outString[i++] = charinfo->m_Contents;

    if (contents)
        for (Dictionary* charinfo = GetCharacterInfo(field_50); (char)charinfo->m_Contents; charinfo = GetCharacterInfo(field_50))
            outString[i++] = charinfo->m_Contents;
}

int TextAsset::GetGameStringLength(const unsigned short* str)
{
    int len = 0;
    unsigned short* strLocal = (unsigned short*)str;

    while (*strLocal)
        len++;

    return len;
}

TextAsset::Dictionary* TextAsset::GetCharacterInfo(Dictionary* dict)
{
    if (dict->m_Contents != 0xA74)
        return dict;

    do
    {
        if (_A3CE84 >= 8)
        {
            _A3CE80++;
            _A3CE84 -= 8;
        }

        const unsigned char currchar = *_A3CE80 >> _A3CE84++;
        if ( (currchar & 1) != 0)
            dict = (Dictionary*)ALIGN_4BYTES(dict->m_Prev);
        else
            dict = (Dictionary*)ALIGN_4BYTES(dict->m_Next);
    } while (dict->m_Contents == 0xA74);

    return dict;
}

void TextAsset::EncodeGameString(short* outString, short* inString)
{
    unsigned int inputStringLength = 0;
    for (short* i = inString; *i; ++inputStringLength)
        ++i;

    unsigned int inputStringLengthPastEnd = inputStringLength + 1;
    if (inputStringLengthPastEnd > 0)
    {
        for (short* outStringPtr = outString; inputStringLengthPastEnd; --inputStringLengthPastEnd, ++outStringPtr)
            *outStringPtr = *(short*)(*(char*)&outStringPtr + *(char*)&inString - *(char*)&outString);
    }
}

void TextAsset::CopyCharArrayToGameString(unsigned short* gamestring, char* instring)
{
    const size_t stringLength = strlen(instring) + 1;
    for (unsigned int i = 0; i < stringLength; ++i)
    {
        if (instring[i] == 255 || ((instring[i] & 128) != 0))
            gamestring[i] = -1;
        else
            gamestring[i] = (unsigned short)instring[i];
    }
}
