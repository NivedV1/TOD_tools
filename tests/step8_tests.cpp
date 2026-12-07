// Step 8 regression tests for TODO fixes in TOD1/.
// Each test covers a function whose decompiled body was corrected against REA evidence.
#include "DataType.h"
#include "DictType.h"
#include "IntegerType.h"
#include "KapowEngineClass.h"
#include "ListType.h"
#include "Math.h"
#include "MemoryCard.h"
#include "ZipArch.h"
#include "StackBasedSubAllocator.h"
#include "SystemSubAllocator.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>

namespace
{
    int failures = 0;

    void check(bool ok, const char* name)
    {
        std::printf("%s: %s\n", ok ? "PASS" : "FAIL", name);
        if (!ok)
            ++failures;
    }

    bool close(float a, float b, float eps = 1e-4f)
    {
        return std::fabs(a - b) <= eps;
    }

    // ParseFloatNumberString is protected in DataType; expose it for testing.
    struct DataTypeProbe : DataType
    {
        DataTypeProbe() : DataType(TYPE_NOTHING, "step8_probe", 0) {}
        using DataType::ParseFloatNumberString;
        using DataType::ParseNumberString;
    };
}

int main()
{
    DataTypeProbe probe;

    float value = -99.f;
    int consumed = probe.ParseFloatNumberString("12.34", &value);
    check(consumed == 5 && close(value, 12.34f), "ParseFloatNumberString(\"12.34\")");

    consumed = probe.ParseFloatNumberString("-0.5", &value);
    check(consumed == 4 && close(value, -0.5f), "ParseFloatNumberString(\"-0.5\")");

    consumed = probe.ParseFloatNumberString(".5", &value);
    check(consumed == 2 && close(value, 0.5f), "ParseFloatNumberString(\".5\")");

    consumed = probe.ParseFloatNumberString("42", &value);
    check(consumed == 2 && close(value, 42.f), "ParseFloatNumberString(\"42\")");

    consumed = probe.ParseFloatNumberString("+7.25", &value);
    check(consumed == 5 && close(value, 7.25f), "ParseFloatNumberString(\"+7.25\")");

    // Math::RoundWeird is a fast natural-log approximation (REA ev_c388e9c6...).
    check(close((float)Math::RoundWeird(1.f), 0.f, 2e-3f), "RoundWeird(1) ~= 0");
    check(close((float)Math::RoundWeird(2.f), std::log(2.f), 2e-3f), "RoundWeird(2) ~= ln(2)");
    check(close((float)Math::RoundWeird(10.f), std::log(10.f), 5e-3f), "RoundWeird(10) ~= ln(10)");

    // REA ev_bb829087...: pan conversion is log10(pan) * 20, rounded to an integer.
    check(Math::PanFromLinearAmplitude(1.f) == 0, "PanFromLinearAmplitude(1) == 0");
    check(Math::PanFromLinearAmplitude(0.1f) == -20, "PanFromLinearAmplitude(0.1) == -20");
    check(Math::PanFromLinearAmplitude(0.5f) == -6, "PanFromLinearAmplitude(0.5) == -6");
    check(Math::PanFromLinearAmplitude(0.f) == std::numeric_limits<int32_t>::min(),
          "PanFromLinearAmplitude(0) == INT32_MIN");

    // REA ev_65892f7c...: DeleteSavePointFile rejects an unformatted card before deletion.
    MemoryCard unformattedCard(SAVE_SLOT_0);
    check(!unformattedCard.DeleteSavePointFile("saves", "0"),
          "MemoryCard::DeleteSavePointFile rejects an unformatted card");

    // REA ev_2882d7ef...: generic_crc32 is the MSB-first CRC-32 with poly 0x4C11DB7.
    int crc = 0;
    Utils::generic_crc32(&crc, "TOD", 3);
    uint32_t crcRef = 0;
    for (const char c : std::string("TOD"))
    {
        for (int bit = 0; bit < 8; ++bit)
        {
            crcRef = (crcRef << 1) | ((uint32_t)(uint8_t)c >> bit & 1u);
            if (crcRef & 0x80000000u)
                crcRef ^= 0x4C11DB7u;
        }
    }
    check((uint32_t)crc == crcRef, "Utils::generic_crc32 matches reference CRC");

    // REA ev_77660841...: typed EOCD parsing preserves the little-endian fields.
    unsigned char eocdBytes[20] = {};
    eocdBytes[0] = 0x50; eocdBytes[1] = 0x4B; eocdBytes[2] = 0x05; eocdBytes[3] = 0x06;
    eocdBytes[10] = 0x07; eocdBytes[11] = 0x00;
    eocdBytes[12] = 0x34; eocdBytes[13] = 0x12;
    eocdBytes[16] = 0x78; eocdBytes[17] = 0x56; eocdBytes[18] = 0x34; eocdBytes[19] = 0x12;
    const ZipEndOfCentralDirectory eocd = ZipEndOfCentralDirectory::Parse(eocdBytes);
    check(eocd.Signature == 0x06054B50u && eocd.FilesInArchive == 7 &&
          eocd.CentralDirectorySize == 0x1234u && eocd.CentralDirectoryStartOffset == 0x12345678u,
          "ZipEndOfCentralDirectory::Parse");

    // Config vector getters used to write one component per token with no limit;
    // six tokens into a Vector4f overflowed the destination. Verify the cap with a canary.
    struct ConfigProbe : ConfigVariables
    {
        ConfigProbe() : ConfigVariables(0) {}
        using ConfigVariables::m_KeyValueMap;
        using ConfigVariables::GetParamValueVector4;
    };
    struct Vector4Guard
    {
        Vector4f value;
        float canary;
    };

    ConfigProbe config;
    config.m_KeyValueMap["vec"] = "1,2,3,4,5,6";
    Vector4Guard guard{};
    guard.canary = 1234.f;
    config.GetParamValueVector4(guard.value, "vec", ',');
    check(close(guard.value.x, 1.f) && close(guard.value.y, 2.f) &&
          close(guard.value.z, 3.f) && close(guard.value.a, 4.f),
          "GetParamValueVector4 parses at most four components");
    check(guard.canary == 1234.f, "GetParamValueVector4 does not overflow its destination");

    // REA ev_afde0301...: mesh bounds center/radius/half-extents from min/max.
    const float meshMin[3] = {0.f, 0.f, 0.f};
    const float meshMax[3] = {2.f, 4.f, 4.f};
    const Math::MeshBounds meshBounds = Math::FinalizeMeshBounds(meshMin, meshMax);
    check(close(meshBounds.center[0], 1.f) && close(meshBounds.center[1], 2.f) &&
          close(meshBounds.center[2], 2.f), "FinalizeMeshBounds center");
    check(close(meshBounds.radius, 3.f), "FinalizeMeshBounds radius");
    check(close(meshBounds.extent[0], -1.f) && close(meshBounds.extent[1], -2.f) &&
          close(meshBounds.extent[2], -2.f), "FinalizeMeshBounds extents");

    // REA ev_df719c66...: CopyValue is dword-wise and overlap-aware, signedness-agnostic.
    uint32_t copySrc[4] = {0x11223344u, 0x55667788u, 0x99AABBCCu, 0xDDEEFF00u};
    uint32_t copyDst[4] = {};
    DataType::CopyValue((int*)copyDst, (const int*)copySrc, 4);
    check(std::memcmp(copySrc, copyDst, sizeof(copySrc)) == 0, "DataType::CopyValue copies dwords");

    // REA ev_a6b34bcc...: native GetMemoryReserved is a void body leaving EAX untouched.
    SystemSubAllocator systemAllocator;
    check(systemAllocator.GetMemoryReserved() == 0, "SystemSubAllocator::GetMemoryReserved() == 0");

    // REA ev_de5e87a0...: native stub9 only walks the Previous chain and returns void.
    StackBasedSubAllocator stackAllocator;
    stackAllocator.stub9();
    check(true, "StackBasedSubAllocator::stub9() runs cleanly on an empty stack");

    //  ListType / DictType: script container operations.
    DataType::InitScriptTypes();

    {
        ListType listInt(tINTEGER);
        void* listValue = nullptr;
        listInt.ReturnNew(&listValue);

        int dummy = 0;
        int emptySizes[12] = {};
        check(listInt.GetSize((int*)&listValue, emptySizes) == 24 && emptySizes[DataType::TYPE_LIST] == 24,
            "ListType::GetSize of an empty list");

        listInt.Delete((char*)&listValue);
        check(listInt.MakeFromString("[1, 2, 3]", (char*)&listValue) == 9,
            "ListType::MakeFromString consumes the whole list");

        int listSizes[12] = {};
        check(listInt.GetSize((int*)&listValue, listSizes) == 36 &&
              listSizes[DataType::TYPE_LIST] == 24 && listSizes[DataType::TYPE_INTEGER] == 12,
            "ListType::GetSize counts elements");

        String listText;
        listInt.PrintFormattedValue(listText, &listValue, 0);
        check(std::strcmp(listText.m_Str, "[1, 2, 3]") == 0, "ListType::PrintFormattedValue");

        int one = 42;
        int* pushParams[2] = { &one, (int*)&listValue };
        listInt.PerformOperation(9, pushParams);

        int sizeOut = 0;
        int* sizeParams[2] = { &sizeOut, (int*)&listValue };
        listInt.PerformOperation(5, sizeParams);
        check(sizeOut == 4, "ListType::PerformOperation push_back/size");

        char serialized[64] = {};
        const int words = listInt.CopyNoAllocate((char*)&listValue, serialized);
        check(words == 5 && *(int*)serialized == 4, "ListType::CopyNoAllocate");

        void* listCopy = nullptr;
        check(listInt.CopyAndAllocate(serialized, (char*)&listCopy) == words,
            "ListType::CopyAndAllocate round-trips");
        check(!listInt.NotEqualTo(&listValue, &listCopy), "ListType::NotEqualTo equal lists");

        listInt.PrintFormattedValue(listText, &listCopy, 0);
        check(std::strcmp(listText.m_Str, "[1, 2, 3, 42]") == 0,
            "ListType copy preserves values");

        listInt.Delete((char*)&listValue);
        listInt.Delete((char*)&listCopy);
    }

    {
        DictType dictInt(tINTEGER);
        void* dictValue = nullptr;
        dictInt.ReturnNew(&dictValue);

        int dummy = 0;
        int emptySizes[12] = {};
        check(dictInt.GetSize((int*)&dictValue, emptySizes) == 20 && emptySizes[DataType::TYPE_DICT] == 20,
            "DictType::GetSize of an empty dict");

        String dictText;
        dictInt.PrintFormattedValue(dictText, &dictValue, 0);
        check(std::strcmp(dictText.m_Str, "{}") == 0, "DictType::PrintFormattedValue empty");

        void* dictOther = nullptr;
        dictInt.ReturnNew(&dictOther);
        check(!dictInt.NotEqualTo(&dictValue, &dictOther), "DictType::NotEqualTo empty dicts");

        const char* key = "a";
        int intval = 7;
        int* insertParams[3] = { (int*)&key, &intval, (int*)&dictValue };
        dictInt.PerformOperation(5, insertParams);
        check(dictInt.NotEqualTo(&dictValue, &dictOther), "DictType::NotEqualTo different dicts");

        int haskeyOut = 0;
        int* haskeyParams[3] = { &haskeyOut, (int*)&key, (int*)&dictValue };
        dictInt.PerformOperation(6, haskeyParams);
        check(haskeyOut == 1, "DictType::PerformOperation haskey");

        int valueOut = 0;
        int* getParams[3] = { &valueOut, (int*)&key, (int*)&dictValue };
        dictInt.PerformOperation(7, getParams);
        check(valueOut == 7, "DictType::PerformOperation lookup");

        dictInt.Delete((char*)&dictValue);
        dictInt.Delete((char*)&dictOther);
    }

    std::printf("step8_tests: %d failure(s)\n", failures);
    return failures ? 1 : 0;
}
