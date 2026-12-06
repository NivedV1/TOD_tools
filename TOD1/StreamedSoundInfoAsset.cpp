#include "StreamedSoundInfoAsset.h"
#include "AssetManager.h"
#include "SoundFile.h"

#ifdef PLATFORM_LINUX
#include <algorithm>
#include <cstdint>
#include <cstring>

namespace
{
    size_t StreamedSoundRecordEnd(const StreamedSoundInfoAsset* asset)
    {
        const auto* base = reinterpret_cast<const uint8_t*>(asset);
        size_t end = sizeof(StreamedSoundInfoAsset);

        const auto* path = asset->m_ResourcePath;
        const auto pathAddress = reinterpret_cast<uintptr_t>(path);
        const auto baseAddress = reinterpret_cast<uintptr_t>(base);
        if (path && pathAddress >= baseAddress && pathAddress - baseAddress < kMaxAssetRecordOffset)
            end = std::max(end, static_cast<size_t>(pathAddress - baseAddress) +
                                     strnlen(path, kMaxAssetRecordOffset) + 1);

        int32_t relative = 0;
        std::memcpy(&relative, base + 0x20, sizeof(relative));
        if (relative != 0 && relative != INT32_MIN)
        {
            const int64_t target = 0x20ll + relative;
            if (target >= 0 && target + 0x2c <= kMaxAssetRecordOffset)
            {
                // Source-derived serialized SoundFile layout: the embedded
                // String length is at +0x28 and SoundFile occupies 0x3c bytes.
                uint32_t filenameLength = 0;
                std::memcpy(&filenameLength, base + target + 0x28, sizeof(filenameLength));
                if (filenameLength <= kMaxAssetRecordOffset - 0x3c)
                    end = std::max(end, static_cast<size_t>(target) + 0x3c + filenameLength);
            }
        }
        return end;
    }
}
#endif

AssetInstance* StreamedSoundInfoAsset::Instance;

StreamedSoundInfoAsset::StreamedSoundInfoAsset() : Asset(false)
{
    MESSAGE_CLASS_CREATED(StreamedSoundInfoAsset);

    m_StreamBuffer = new SoundFile;
}

AssetInstance* StreamedSoundInfoAsset::GetInstancePtr() const
{
    return Instance;
}

void StreamedSoundInfoAsset::ApplyAssetData(CompiledAssetInfo* assetInfoPtr)
{
#ifdef PLATFORM_LINUX
    if (assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::ZERO)
    {
        const size_t extent = StreamedSoundRecordEnd(this);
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

void StreamedSoundInfoAsset::CreateInstance()
{
    Instance = new AssetInstance("streamedsoundinfo", (CREATOR)Create);

    Instance->m_FileExtensions.push_back("stream");
    Instance->m_FileExtensions.push_back("ogg");
    Instance->SetAlignment(16, 1);
    Instance->SetAlignment(16, 2);
    Instance->SetAlignment(16, 0);
    Instance->field_2C = 1;
}

StreamedSoundInfoAsset* StreamedSoundInfoAsset::Create()
{
    return new StreamedSoundInfoAsset;
}

StreamedSoundInfoAsset::~StreamedSoundInfoAsset()
{
    MESSAGE_CLASS_DESTROYED(StreamedSoundInfoAsset);
}
