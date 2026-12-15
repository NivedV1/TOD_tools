#include "AnimationAsset.h"
#include "AssetManager.h"
#include "BuiltinType.h"

#ifdef PLATFORM_LINUX
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cmath>
#include "LocomotionClip.h"

// Retain one decoded cycle per action across compiled block relocation.
LocomotionClip& LocomotionClip::Get(Action action)
{
    static LocomotionClip clips[Count];
    return clips[action];
}

// Decode the compact WXYZ tracks while offsets still refer to the compiled
// record. GamePivot movement belongs to Scene, so keep only Bip's vertical bob.
bool LocomotionClip::Decode(const uint8_t* base, size_t extent)
{
    if (!base || extent < 0x68)
        return false;
    const auto word = [base](size_t offset) {
        uint32_t value;
        std::memcpy(&value, base + offset, 4);
        return value;
    };
    const unsigned frameCount = word(0x28), words = word(0x60);
    const int64_t start = 0x5Cll + static_cast<int32_t>(word(0x5C));
    float fps;
    std::memcpy(&fps, base + 0x20, 4);
    if (start < 0x68 || static_cast<size_t>(start) >= extent || words > (extent - start) / 4 ||
        !words || !frameCount || frameCount > 512 || !(fps > 0 && fps <= 120))
        return false;
    const unsigned tracks = word(start);
    if (!tracks || tracks > (words - 1) / 3)
        return false;

    // Offsets and strides are in 32-bit words. Each track has a position
    // offset, a rotation offset and a packed name/constant-channel word.
    constexpr unsigned fixedPosition = 0x1000, fixedRotation = 0x2000, indexedName = 0x4000;
    const unsigned posStride = 3 * (word(0x64) & 0xffff);
    const unsigned rotStride = 2 * (word(0x64) >> 16);
    LocomotionClip decoded;
    decoded.fps = fps;
    decoded.frames.resize(frameCount);
    bool hasRotation = false;
    for (unsigned t = 0; t < tracks; ++t)
    {
        const size_t entry = start + 4 + 12 * t;
        const unsigned flags = word(entry + 8), bone = flags & 0xfff;
        if (!(flags & indexedName) || bone >= 49)
            continue;
        const unsigned pos = word(entry) & 0xffffff;
        const unsigned rot = word(entry + 4) & 0xffffff;
        for (unsigned f = 0; f < frameCount; ++f)
        {
            auto& frame = decoded.frames[f];
            if (rot)
            {
                const unsigned at = rot + ((flags & fixedRotation) ? 0 : f * rotStride);
                if (at < 1 + 3 * tracks || at + 2 > words)
                    return false;
                int16_t q[4];
                std::memcpy(q, base + start + 4 * at, sizeof(q));
                hasRotation = true;
                frame.rotation[bone] = {q[1]/32767.f, q[2]/32767.f, q[3]/32767.f, q[0]/32767.f};
            }
            if (bone == 1 && pos)
            {
                const unsigned at = pos + ((flags & fixedPosition) ? 0 : f * posStride);
                if (at < 1 + 3 * tracks || at + 3 > words)
                    return false;
                std::memcpy(&frame.hipHeight, base + start + 4 * at + 4, 4);
                if (!(std::abs(frame.hipHeight) < 1.f))
                    return false;
            }
        }
    }
    if (!hasRotation)
        return false;
    *this = std::move(decoded);
    return true;
}

namespace
{
    size_t AnimationRecordEnd(const AnimationAsset* asset)
    {
        const auto* base = reinterpret_cast<const uint8_t*>(asset);
        size_t end = sizeof(AnimationAsset);

        const auto* path = asset->m_ResourcePath;
        const uintptr_t pathAddress = reinterpret_cast<uintptr_t>(path);
        const uintptr_t baseAddress = reinterpret_cast<uintptr_t>(base);
        if (path && pathAddress >= baseAddress && pathAddress - baseAddress < kMaxAssetRecordOffset)
            end = std::max(end, static_cast<size_t>(pathAddress - baseAddress) +
                                     strnlen(path, kMaxAssetRecordOffset) + 1);

        int32_t relative = 0;
        uint32_t dataWords = 0;
        std::memcpy(&relative, base + 0x5C, sizeof(relative));
        std::memcpy(&dataWords, base + 0x60, sizeof(dataWords));
        if (relative && relative != INT32_MIN && dataWords <= kMaxAssetRecordOffset / sizeof(uint32_t))
        {
            const int64_t target = 0x5Cll + relative;
            const size_t dataBytes = static_cast<size_t>(dataWords) * sizeof(uint32_t);
            if (target > 0 && target + dataBytes <= kMaxAssetRecordOffset)
                end = std::max(end, static_cast<size_t>(target) + dataBytes);
        }

        // The compiled record also carries three lists ahead of the pivot data.
        // Normally the pivot array ends at or past them, but some animations put
        // List_1 data after the pivot array, so include every region in the extent.
        const auto listExtent = [base](size_t ptrField, size_t sizeField, size_t elementSize) -> size_t
        {
            int32_t listRelative = 0;
            uint32_t listCount = 0;
            std::memcpy(&listRelative, base + ptrField, sizeof(listRelative));
            std::memcpy(&listCount, base + sizeField, sizeof(listCount));
            if (!listRelative || listRelative == INT32_MIN || !listCount ||
                listCount > kMaxAssetRecordOffset / elementSize)
                return 0;
            const int64_t target = static_cast<int64_t>(ptrField) + listRelative;
            const uint64_t listEnd = static_cast<uint64_t>(target) +
                                     static_cast<uint64_t>(listCount) * elementSize;
            if (target <= 0 || listEnd > kMaxAssetRecordOffset)
                return 0;
            return static_cast<size_t>(listEnd);
        };
        end = std::max(end, listExtent(0x2C, 0x30, 0x18)); // List_1: List1Data (6 dwords)
        end = std::max(end, listExtent(0x3C, 0x40, 0x38)); // List_2: List2Data (14 dwords)
        end = std::max(end, listExtent(0x4C, 0x50, 0x01)); // List_3: byte buffer

        return end;
    }
}
#endif

AssetInstance* AnimationAsset::Instance;
const char* const AnimationAsset::Bones[] =
{
    "GamePivot", "Bip", "Pelvis", "Spine", "Spine1",
    "Spine2", "Spine3", "Neck", "Head", "Chin", "ChinR",
    "ChinL", "Eyelid", "EyeBR", "EyeBL", "EyeR",
    "EyeL", "L Clavicle", "L UpperArm", "L Forearm",
    "L Hand", "L Finger0", "L Finger01", "L Finger1",
    "L Finger11", "L Finger2", "L Finger21", "L ForeTwist",
    "L ForeTwist1", "R Clavicle", "R UpperArm", "R Forearm",
    "R Hand", "R Finger0", "R Finger01", "R Finger1", "R Finger11",
    "R Finger2", "R Finger21", "R ForeTwist", "R ForeTwist1",
    "L Thigh", "L Calf", "L Foot", "L Toe0", "R Thigh", "R Calf",
    "R Foot", "R Toe0"
};

AnimationAsset::AnimationAsset() : Asset(false)
{
    MESSAGE_CLASS_CREATED(AnimationAsset);
}

void AnimationAsset::GetPivotInformation_Impl(const uint32_t pivotIndex, const uint32_t startFrame, const uint32_t startNextFrame, const float frameDelta, Orientation& orientation) const
{
    //  The native function fills a 32-byte pivot-info record: the interpolated
    //  pivot position (Vector4f) followed by the interpolated pivot orientation
    //  (Orientation). The port's Orientation is only 16 bytes, so this returns
    //  the orientation half; the position is available through GetPivotPos.
    if (frameDelta == 0.f)
    {
        GetPivotOrient(orientation, pivotIndex, startFrame);
        return;
    }

    Orientation currentOrient;
    Orientation nextOrient;
    GetPivotOrient(currentOrient, pivotIndex, startFrame);
    GetPivotOrient(nextOrient, pivotIndex, startNextFrame);

    //  Slerp is invariant under component permutation, so the port's field
    //  order does not matter as long as loading and storing are symmetric.
    const DirectX::XMVECTOR currentVec = DirectX::XMVectorSet(currentOrient.w, currentOrient.x, currentOrient.y, currentOrient.z);
    const DirectX::XMVECTOR nextVec = DirectX::XMVectorSet(nextOrient.w, nextOrient.x, nextOrient.y, nextOrient.z);

    orientation = Orientation(DirectX::XMQuaternionSlerp(currentVec, nextVec, frameDelta));
}

AnimationAsset::~AnimationAsset()
{
    MESSAGE_CLASS_DESTROYED(AnimationAsset);
}

AssetInstance* AnimationAsset::GetInstancePtr() const
{
    return Instance;
}

void AnimationAsset::ApplyAssetData(CompiledAssetInfo* assetInfoPtr)
{
#ifdef PLATFORM_LINUX
    if (assetInfoPtr && assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::ZERO)
    {
        const size_t extent = AnimationRecordEnd(this);
        const auto* record = reinterpret_cast<const uint8_t*>(this);
        static constexpr const char* paths[] = {
            "/data/characters/ram/ram_idle_breathe_aware.animation",
            "/data/characters/ram/ram_walk.animation",
            "/data/characters/ram/ram_run.animation",
            "/data/characters/ram/ram_crouch_idle_breathe.animation",
            "/data/characters/ram/ram_jump_standing_midair_idle.animation",
            "/data/characters/ram/ram_jump_running_midair.animation"
        };
        static_assert(ARRAYSIZE(paths) == LocomotionClip::Count);
        for (unsigned i = 0; m_ResourcePath && i < ARRAYSIZE(paths); ++i)
            if (!strcmp(m_ResourcePath, paths[i]))
            {
                LocomotionClip::Get(static_cast<LocomotionClip::Action>(i)).Decode(record, extent);
                break;
            }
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

void AnimationAsset::DestroyResource()
{
    FramesTotal = 0;
}

const char* AnimationAsset::GetBoneName(const uint32_t boneIndex) const
{
    const PivotData* pivotData = (PivotData*)ALIGN_4BYTES(field_5C);
    const uint32_t boneNameIndex = pivotData[boneIndex + 1].Data.BoneIndexOrOffset;
    const bool isBoneIndex = pivotData[boneIndex + 1].Data.IsBoneIndex;
    if (isBoneIndex)
        return Bones[boneNameIndex];
    else
        return (const char* const)(((uint32_t*)&pivotData) + 1) + boneNameIndex;
}

void AnimationAsset::GetPivotOrient(Orientation& orient, const uint32_t pivotIndex, const uint32_t frameNumber) const
{
    orient = BuiltinType::Orient;
    const PivotData* pivotData = (PivotData*)ALIGN_4BYTES(field_5C);
    uint32_t pivotOrientOffset = pivotData[pivotIndex].field_8 & 0xFFFFFF;

    if (!pivotOrientOffset)
        return;

    if (!pivotData[pivotIndex + 1].Data._13)
        pivotOrientOffset += 2 * frameNumber * field_66;

    pivotOrientOffset <<= 1;

    orient.x = (float)(*((uint16_t*)pivotData + pivotOrientOffset + 1)) * 0.000030518509f;
    orient.y = (float)(*((uint16_t*)pivotData + pivotOrientOffset + 3)) * 0.000030518509f;
    orient.z = (float)(*((uint16_t*)pivotData + pivotOrientOffset + 4)) * 0.000030518509f;
    orient.w = (float)(*((uint16_t*)pivotData + pivotOrientOffset + 2)) * 0.000030518509f;
}

const uint32_t AnimationAsset::GetPivotEndFrame(const uint32_t pivotIndex) const
{
    uint32_t frame1 = field_5C[pivotIndex].field_4 & 0xFFFFFF;
    frame1 = frame1 != 0 ? FramesTotal : 0;

    uint32_t frame2 = field_5C[pivotIndex].field_8 & 0xFFFFFF;
    frame2 = frame2 != 0 ? FramesTotal : 0;

    return frame1 <= frame2 ? frame2 : frame1;
}

void AnimationAsset::GetPivotPos(Vector4f& pos, const uint32_t pivotIndex, const uint32_t frameNumber) const
{
    pos = BuiltinType::ZeroVector;
    const PivotData* pivotData = (PivotData*)ALIGN_4BYTES(field_5C);
    uint32_t pivotDataOffset = pivotData[pivotIndex].field_4 & 0xFFFFFF;

    if (!pivotDataOffset)
        return;

    if (!pivotData[pivotIndex + 1].Data._12)
        pivotDataOffset += (frameNumber * field_64 * 2) + (frameNumber * field_64);

    pos.x = *((float*)pivotData + pivotDataOffset);
    pos.y = *((float*)pivotData + pivotDataOffset);
    pos.z = *((float*)pivotData + pivotDataOffset);
    pos.a = 0.f;
}

const float AnimationAsset::GetFOVForFrame(const float frame) const
{
    if (!FOVList.size())
        return 0.f;

    const uint32_t frameNumber = (int32_t)(((float)FramesTotal - 1.f) * frame);
    if (frameNumber < FOVList.size())
        return FOVList[frameNumber];

    char errorMessage[32];
    sprintf(errorMessage, "No FOV found for frame (%d)\n", frameNumber);

    return 0.f;
}

void AnimationAsset::GetPivotInformation(const uint32_t pivotIndex, const float playPos, Orientation& pivotOrientation, const bool looped, const uint32_t a5, const uint32_t a6) const
{
    uint32_t endFrame, endFrame_1;
    if ((field_5C[pivotIndex].field_4 & 0xFFFFFF) != 0)
        endFrame = FramesTotal;
    else
        endFrame = 0;

    if ((field_5C[pivotIndex].field_8 & 0xFFFFFF) != 0)
        endFrame_1 = FramesTotal;
    else
        endFrame_1 = 0;

    if (endFrame <= endFrame_1)
        endFrame = endFrame_1;

    const float startFramePos = ((float)endFrame - 1.f) * playPos;
    const uint32_t startFramePosInt = (uint32_t)startFramePos;
    float frameDelta = 0.f;

    if ((a6 & (a5 != startFramePosInt)) != 0)
        frameDelta = startFramePos - startFramePosInt;

    uint32_t startFrameNumber, startNextFrameNumber;
    if (looped)
    {
        startFrameNumber = startFramePosInt % endFrame;
        startNextFrameNumber = (startFramePosInt + 1) % endFrame;
    }
    else
    {
        startFrameNumber = startFramePosInt;
        if (startFramePosInt >= endFrame)
            startFrameNumber = endFrame - 1;
        startNextFrameNumber = startFramePosInt + 1;
        if (startNextFrameNumber >= endFrame)
            startNextFrameNumber = endFrame - 1;
    }

    GetPivotInformation_Impl(pivotIndex, startFrameNumber, startNextFrameNumber, frameDelta, pivotOrientation);
}

void AnimationAsset::CreateInstance()
{
    Instance = new AssetInstance("animation", (CREATOR)Create);

    Instance->m_FileExtensions.push_back("animation");
    Instance->m_VerifyChecksum = true;

    Instance->SetAlignment(16, 1);
    Instance->SetAlignment(16, 2);
    Instance->SetAlignment(16, 0);
}

AnimationAsset* AnimationAsset::Create()
{
    return new AnimationAsset;
}

int32_t AnimationAsset::BoneIndexByName(const char* const boneName)
{
    if (boneName)
        for (unsigned i = 0; i < ARRAYSIZE(Bones); ++i)
            if (!strcmp(Bones[i], boneName))
                return i;
    return -1;
}
