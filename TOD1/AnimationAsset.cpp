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

#ifdef PLATFORM_LINUX
// The three compiled list headers are each four bytes larger than libstdc++
// vectors. Read track metadata at the file offsets during playback.
static uint32_t AnimationWord(const AnimationAsset* asset, size_t offset)
{
    uint32_t word;
    std::memcpy(&word, reinterpret_cast<const uint8_t*>(asset) + offset, sizeof(word));
    return word;
}
#endif

// Resolve the track table for attachment binding. Linux keeps compiled
// offsets relative to their own fields, including the event list below.
const uint32_t* AnimationAsset::TrackData() const
{
#ifdef PLATFORM_LINUX
    const auto* base = reinterpret_cast<const uint8_t*>(this);
    int32_t relative;
    std::memcpy(&relative, base + 0x5C, 4);
    const uint32_t trackWords = AnimationWord(this, 0x60);
    const int64_t start = 0x5Cll + relative;
    if (start < 0x68 || start % 4 || trackWords == 0 ||
        start + 4ll * trackWords > kMaxAssetRecordOffset)
        return nullptr;
    const auto* data = reinterpret_cast<const uint32_t*>(base + start);
    return data[0] <= (trackWords - 1u) / 3 ? data : nullptr;
#else
    return reinterpret_cast<const uint32_t*>(ALIGN_4BYTES(field_5C));
#endif
}

// Rearm each event when a clip starts, without treating serialized list
// offsets and counts as a live std::vector.
void AnimationAsset::ResetPlaybackEvents()
{
#ifdef PLATFORM_LINUX
    auto* base = reinterpret_cast<uint8_t*>(this);
    int32_t relative;
    uint32_t count;
    std::memcpy(&relative, base + 0x2C, 4);
    std::memcpy(&count, base + 0x30, 4);
    const int64_t start = 0x2Cll + relative;
    if (start < 0x68 || start + 0x18ll * count > kMaxAssetRecordOffset)
        return;
    const uint32_t enabled = 1;
    for (uint32_t i = 0; i < count; ++i)
        std::memcpy(base + start + 0x18 * i + 0x14, &enabled, 4);
#else
    for (auto& event : m_List_1)
        event.field_14 = 1;
#endif
}

const char* AnimationAsset::GetBoneName(const uint32_t boneIndex) const
{
    const uint32_t* tracks = TrackData();
    if (!tracks || boneIndex >= tracks[0])
        return nullptr;
    const uint32_t flags = tracks[3 * boneIndex + 3];
    const uint32_t id = flags & 0xfff;
    if (flags & 0x4000)
        return id < sizeof(Bones) / sizeof(Bones[0]) ? Bones[id] : nullptr;

#ifdef PLATFORM_LINUX
    const uint32_t trackWords = AnimationWord(this, 0x60);
#else
    const uint32_t trackWords = field_60;
#endif
    const size_t bytes = trackWords * sizeof(uint32_t);
    if (id >= bytes)
        return nullptr;
    const char* name = reinterpret_cast<const char*>(tracks) + id;
    return memchr(name, 0, bytes - id) ? name : nullptr;
}

void AnimationAsset::GetPivotOrient(Orientation& orient, const uint32_t pivotIndex, const uint32_t frameNumber) const
{
    orient = BuiltinType::Orient;
    const auto* tracks = TrackData();
    if (!tracks || pivotIndex >= tracks[0] || FramesTotal <= 0)
        return;
    const auto* track = tracks + 1 + 3 * pivotIndex;
    uint64_t offset = track[1] & 0xffffff;
    if (offset < 1 + 3 * tracks[0])
        return;
#ifdef PLATFORM_LINUX
    const uint32_t trackWords = AnimationWord(this, 0x60), rotationStride = AnimationWord(this, 0x64) >> 16;
#else
    const uint32_t trackWords = field_60, rotationStride = field_66;
#endif
    if (!(track[2] & 0x2000))
    {
        const uint32_t frame = frameNumber < (uint32_t)FramesTotal ? frameNumber : FramesTotal - 1;
        offset += 2ull * frame * rotationStride;
    }
    if (offset + 2 > trackWords)
        return;
    int16_t q[4];
    memcpy(q, tracks + offset, sizeof(q));
    orient.x = q[1] / 32767.f;
    orient.y = q[2] / 32767.f;
    orient.z = q[3] / 32767.f;
    orient.w = q[0] / 32767.f;
}

const uint32_t AnimationAsset::GetPivotEndFrame(const uint32_t pivotIndex) const
{
    const auto* tracks = TrackData();
    if (!tracks || pivotIndex >= tracks[0] || FramesTotal <= 0)
        return 0;
    const auto* track = tracks + 1 + 3 * pivotIndex;
    return ((track[0] | track[1]) & 0xffffff) ? FramesTotal : 0;
}

void AnimationAsset::GetPivotPos(Vector4f& pos, const uint32_t pivotIndex, const uint32_t frameNumber) const
{
    pos = BuiltinType::ZeroVector;
    const auto* tracks = TrackData();
    if (!tracks || pivotIndex >= tracks[0] || FramesTotal <= 0)
        return;
    const auto* track = tracks + 1 + 3 * pivotIndex;
    uint64_t offset = track[0] & 0xffffff;
    if (offset < 1 + 3 * tracks[0])
        return;
#ifdef PLATFORM_LINUX
    const uint32_t trackWords = AnimationWord(this, 0x60), positionStride = AnimationWord(this, 0x64) & 0xffff;
#else
    const uint32_t trackWords = field_60, positionStride = field_64;
#endif
    if (!(track[2] & 0x1000))
    {
        const uint32_t frame = frameNumber < (uint32_t)FramesTotal ? frameNumber : FramesTotal - 1;
        offset += 3ull * frame * positionStride;
    }
    if (offset + 3 > trackWords)
        return;
    float xyz[3];
    memcpy(xyz, tracks + offset, sizeof(xyz));
    pos = {xyz[0], xyz[1], xyz[2], 0.f};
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

void AnimationAsset::MarkList1Entries()
{
    //  Native @900B60: for each of the m_List_1 records (stride 0x18),
    //  store 1 at +0x14.
    //
    //  Port guard: a slot can hold a dangling AnimationAsset pointer after a
    //  scene reload, leaving a garbage vector header (observed crash in this
    //  walk). Read the three header words as raw data and reject anything
    //  that is not a plausible heap vector before touching its elements.
    uintptr_t header[3];
    std::memcpy(header, &m_List_1, sizeof(header));
    const uintptr_t begin = header[0];
    const uintptr_t end = header[1];
    const uintptr_t capacity = header[2];
    if (begin < 0x1000000 || end < begin || capacity < end ||
        end - begin > 0x1000000 || ((end - begin) % sizeof(List1Struct)) != 0)
        return;

    const size_t count = (end - begin) / sizeof(List1Struct);
    List1Struct* const entries = reinterpret_cast<List1Struct*>(begin);
    for (size_t i = 0; i < count; ++i)
        entries[i].field_14 = 1;
}

void AnimationAsset::GetPivotInformation(const uint32_t pivotIndex, const float playPos, Orientation& pivotOrientation, const bool looped, const uint32_t a5, const uint32_t a6) const
{
    const uint32_t endFrame = GetPivotEndFrame(pivotIndex);
    if (!endFrame)
    {
        pivotOrientation = BuiltinType::Orient;
        return;
    }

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
