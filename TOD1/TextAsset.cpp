#include "TextAsset.h"

#ifdef PLATFORM_LINUX
#include "AssetManager.h"
#include <algorithm>
#include <cstdint>
#include <cstring>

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
    if (assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::ZERO)
    {
        const size_t extent = TextRecordEnd(this);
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
