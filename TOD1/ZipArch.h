#pragma once
#include "StringsPool.h"
#include <cstdint>
#include <map>

#define ZIP_MAX_SLOTS 8

//  REA evidence: ev_776608419a7f74ebd7514c20d34845c42be098be7df682b0af599becce75a138
//  (@419100, observed). FileBuffer::OpenZip reads the 20-byte end-of-central-directory
//  record and extracts exactly these little-endian fields.
struct ZipEndOfCentralDirectory
{
    uint32_t Signature;
    uint16_t FilesInArchive;
    uint32_t CentralDirectorySize;
    uint32_t CentralDirectoryStartOffset;

    static ZipEndOfCentralDirectory Parse(const unsigned char* const data)
    {
        ZipEndOfCentralDirectory record;
        record.Signature = (uint32_t)data[0] |
                           ((uint32_t)data[1] << 8) |
                           ((uint32_t)data[2] << 16) |
                           ((uint32_t)data[3] << 24);
        record.FilesInArchive = (uint16_t)(data[10] | (data[11] << 8));
        record.CentralDirectorySize = (uint32_t)data[12] |
                                      ((uint32_t)data[13] << 8) |
                                      ((uint32_t)data[14] << 16) |
                                      ((uint32_t)data[15] << 24);
        record.CentralDirectoryStartOffset = (uint32_t)data[16] |
                                             ((uint32_t)data[17] << 8) |
                                             ((uint32_t)data[18] << 16) |
                                             ((uint32_t)data[19] << 24);
        return record;
    }
};

class ZipArch
{
public:
    struct FileInfo
    {
        unsigned int    m_OffsetInArch;
        unsigned int    m_FileSize;

        FileInfo(unsigned int offset, unsigned int filesize)
            : m_OffsetInArch(offset), m_FileSize(filesize)
        {};

        FileInfo()
            : m_OffsetInArch(0), m_FileSize(0)
        {};
    };

    static bool         FindFile(const char* inPathStr, FileInfo& outFileInfo, int* outZipSlotIndex); // @41A500
 
    static String       ZipNames[]; // @A085A8
    static std::map<unsigned int, FileInfo> SlotInfo[]; // @A08628
    static unsigned int SlotId; // @A35DDC
};