#include "Track.h"
#include "TrackPoint.h"
#include "NumberType.h"
#include "TruthType.h"
#include <math.h>
#include <cstring>
#include <cstdint>

EntityType* tTrack;

void Track::Register()
{
    tTrack = new EntityType("Track");
    tTrack->InheritFrom(tNode);
    tTrack->SetCreator((CREATOR)Create);

    tTrack->RegisterProperty(tNUMBER, "framerate", (EntityGetterFunction)&GetFramerate, NULL, NULL, NULL, (EntitySetterFunction)&SetFramerate, NULL, NULL, NULL, "control=slider|min=0|max=10", NULL, NULL, -1);
    tTrack->RegisterProperty(tTRUTH, "looping", (EntityGetterFunction)&GetIsLooping, NULL, NULL, NULL, (EntitySetterFunction)&SetIsLooping, NULL, NULL, NULL, "control=truth", NULL, NULL, -1);
    tTrack->RegisterProperty(tTRUTH, "pingpong", (EntityGetterFunction)&GetIsPingpong, NULL, NULL, NULL, (EntitySetterFunction)&SetIsPingpong, NULL, NULL, NULL, "control=truth", NULL, NULL, -1);
    tTrack->RegisterProperty(tTRUTH, "reverse", (EntityGetterFunction)&GetIsReverse, NULL, NULL, NULL, (EntitySetterFunction)&SetIsReverse, NULL, NULL, NULL, "control=truth", NULL, NULL, -1);
    tTrack->RegisterProperty(tTRUTH, "connectends", (EntityGetterFunction)&GetIsConnectEnds, NULL, NULL, NULL, (EntitySetterFunction)&SetIsConnectEnds, NULL, NULL, NULL, "control=truth", NULL, NULL, -1);
    tTrack->RegisterProperty(tTRUTH, "spline", (EntityGetterFunction)&GetIsSpline, NULL, NULL, NULL, (EntitySetterFunction)&SetIsSpline, NULL, NULL, NULL, "control=truth", NULL, NULL, -1);
    tTrack->RegisterProperty(tTRUTH, "customspeed", (EntityGetterFunction)&GetIsCustomSpeed, NULL, NULL, NULL, (EntitySetterFunction)&SetIsCustomSpeed, NULL, NULL, NULL, "control=truth", NULL, NULL, -1);
    tTrack->RegisterProperty(tTRUTH, "showexample", (EntityGetterFunction)&GetIsShowExample, NULL, NULL, NULL, (EntitySetterFunction)&SetIsShowExample, NULL, NULL, NULL, "control=truth", NULL, NULL, -1);

    tTrack->RegisterScript("updatetracking(entity,number,integer,number):number", (EntityFunctionMember)&UpdateTracking, NULL, NULL, NULL, nullptr, nullptr);
    tTrack->RegisterScript("getlatestpos:vector", (EntityFunctionMember)&GetLatestPos, NULL, NULL, NULL, nullptr, nullptr);
    tTrack->RegisterScript("getlatestorient:quaternion", (EntityFunctionMember)&GetLatestOrient, NULL, NULL, NULL, nullptr, nullptr);
    tTrack->RegisterScript("getlatesttrackpoint:entity", (EntityFunctionMember)&GetLatestTrackPoint, NULL, NULL, NULL, nullptr, nullptr);
    tTrack->RegisterScript("getlatesttime:number", (EntityFunctionMember)&GetLatestTime, NULL, NULL, NULL, nullptr, nullptr);
    tTrack->RegisterScript("getnextframenode(entity,integer,truth):entity", (EntityFunctionMember)&GetNextFrameNode, NULL, NULL, NULL, nullptr, nullptr);
    tTrack->RegisterScript("getlatesttangent:vector", (EntityFunctionMember)&GetLatestTangent, NULL, NULL, NULL, nullptr, nullptr);

    tTrack->PropagateProperties();
}

const float Track::GetFramerate() const
{
    return m_Framerate;
}

void Track::SetFramerate(const float fr)
{
    m_Framerate = fr;
}

const bool Track::GetIsLooping() const
{
    return m_TrackFlags.m_FlagBits.Looping;
}

void Track::SetIsLooping(const bool looping)
{
    m_TrackFlags.m_FlagBits.Looping = looping;
}

const bool Track::GetIsPingpong() const
{
    return m_TrackFlags.m_FlagBits.PingPong;
}

void Track::SetIsPingpong(const bool pingpong)
{
    m_TrackFlags.m_FlagBits.PingPong = pingpong;
}

const bool Track::GetIsReverse() const
{
    return m_TrackFlags.m_FlagBits.Reverse;
}

void Track::SetIsReverse(const bool reverse)
{
    m_TrackFlags.m_FlagBits.Reverse = reverse;
}

const bool Track::GetIsConnectEnds() const
{
    return m_TrackFlags.m_FlagBits.ConnectEnds;
}

void Track::SetIsConnectEnds(const bool connectends)
{
    m_TrackFlags.m_FlagBits.ConnectEnds = connectends;
}

const bool Track::GetIsSpline() const
{
    return m_TrackFlags.m_FlagBits.Spline;
}

void Track::SetIsSpline(const bool spline)
{
    m_TrackFlags.m_FlagBits.Spline = spline;
}

const bool Track::GetIsCustomSpeed() const
{
    return m_TrackFlags.m_FlagBits.CustomSpeed;
}

void Track::SetIsCustomSpeed(const bool customspeed)
{
    m_TrackFlags.m_FlagBits.CustomSpeed;
}

const bool Track::GetIsShowExample() const
{
    return m_TrackFlags.m_FlagBits.ShowExample;
}

void Track::SetIsShowExample(const bool showexample)
{
    m_TrackFlags.m_FlagBits.ShowExample;
}

void Track::UpdateTracking(float* args)
{
    // Script calls pack entity/integer words beside floats. Preserve those
    // words when decoding the track point and branch index; numeric float
    // conversion corrupts entity pointers (notably to 0x80000000).
    uint32_t pointWord;
    int startIndex;
    std::memcpy(&pointWord, args + 1, sizeof(pointWord));
    std::memcpy(&startIndex, args + 3, sizeof(startIndex));
    *args = UpdateTracking_Impl(reinterpret_cast<Node*>(static_cast<uintptr_t>(pointWord)),
                               args[2], startIndex, args[4]);
}

const float Track::UpdateTracking_Impl(Node* trackPoint, const float time, const int startIndex, const float timeScale)
{
    TrackingData data;

    data.StartIndex = startIndex;
    data.LatestTime = time;
    data.TrackPointPtr = (TrackPoint*)trackPoint;
    data.LatestOrient = BuiltinType::Orient;

    const auto updateResult = UpdateTracking_Internal(&data, timeScale);

    m_LatestPos = data.LatestPos;
    m_LatestOrient = data.LatestOrient;
    m_TrackPoint = (Node*)data.TrackPointPtr;
    m_LatestTime = data.LatestTime;

    return updateResult;
}

//  @9238E0: sample the track, then keep walking the frame chain while the
//  sample reports time overflowing past the end of the current segment.
const float Track::UpdateTracking_Internal(TrackingData* outData, const float timeScale)
{
    float remaining = UpdateTracking_Sample(outData, timeScale);

    while (remaining > 0.0f)
    {
        const int startIndex = outData->StartIndex;
        outData->LatestTime = 0.0f;

        Node* next = GetNextFrameNode_Impl((Node*)outData->TrackPointPtr, startIndex, false);
        if (!next)
            return remaining;

        outData->TrackPointPtr = (TrackPoint*)next;

        //  The second lookup only validates that a next-next frame exists;
        //  its result is not stored (matches the native code).
        if (!GetNextFrameNode_Impl(next, startIndex, true))
            return remaining;

        remaining = UpdateTracking_Sample(outData, remaining);
    }

    return 0.0f;
}

//  @922260 (unnamed in the reference exe): sampling helper driven by
//  UpdateTracking_Internal. Samples the segment that starts at
//  outData->TrackPointPtr at outData->LatestTime, writes the interpolated
//  position/orientation into outData and returns the time that overflowed
//  past the end of the segment.
//
//  NOTE: the native body also calls two SecuROM-wrapped helpers (@4691A0,
//  matrix -> quaternion, and @87CA00, world orientation) whose bodies are not
//  present in the reference image. They are expressed here with the port's
//  DirectXMath equivalents, the same way NodePosition::GetWorldRotation does.
const float Track::UpdateTracking_Sample(TrackingData* outData, const float timeScale)
{
    if (timeScale == 0.0f)
        return 0.0f;

    if (!outData->TrackPointPtr)
    {
        Node* child = m_FirstChild;
        while (child && child->m_ScriptEntity != tTrackPoint)
            child = child->m_NextSibling;

        outData->TrackPointPtr = (TrackPoint*)child;
    }

    TrackPoint* const currentPoint = outData->TrackPointPtr;
    if (!currentPoint)
        return 0.0f;

    Vector4f currentPos;
    currentPoint->GetWorldPos(currentPos);

    DirectX::XMMATRIX currentMatrix;
    currentPoint->GetWorldMatrix(currentMatrix);
    const DirectX::XMVECTOR currentOrient = DirectX::XMQuaternionRotationMatrix(currentMatrix);

    Node* const nextNode = GetNextFrameNode_Impl(currentPoint, outData->StartIndex, true);
    if (!nextNode || nextNode == currentPoint)
    {
        outData->LatestPos = currentPos;
        outData->LatestOrient = currentOrient;
        return 0.0f;
    }

    Vector4f nextPos;
    nextNode->GetWorldPos(nextPos);

    DirectX::XMMATRIX nextMatrix;
    nextNode->GetWorldMatrix(nextMatrix);
    const DirectX::XMVECTOR nextOrient = DirectX::XMQuaternionRotationMatrix(nextMatrix);

    if (m_TrackFlags.m_FlagBits.Spline
        && currentPos.x == nextPos.x && currentPos.y == nextPos.y && currentPos.z == nextPos.z)
    {
        outData->LatestPos = nextPos;
        outData->LatestOrient = nextOrient;
        return 0.0f;
    }

    Vector4f delta;
    delta.x = nextPos.x - currentPos.x;
    delta.y = nextPos.y - currentPos.y;
    delta.z = nextPos.z - currentPos.z;
    delta.a = 0.0f;

    //  Segment tangents: the plain segment delta, refined with the
    //  neighbouring track points when spline interpolation is enabled.
    Vector4f inTangent = delta;
    Vector4f outTangent = delta;
    if (m_TrackFlags.m_FlagBits.Spline)
    {
        Node* const prevNode = GetNextFrameNode_Impl(currentPoint, -outData->StartIndex, true);
        if (prevNode)
        {
            Vector4f prevPos;
            prevNode->GetWorldPos(prevPos);
            inTangent.x = (currentPos.x - prevPos.x) * 0.5f;
            inTangent.y = (currentPos.y - prevPos.y) * 0.5f;
            inTangent.z = (currentPos.z - prevPos.z) * 0.5f;
        }

        Node* const nextNextNode = GetNextFrameNode_Impl(nextNode, outData->StartIndex, true);
        if (nextNextNode)
        {
            Vector4f nextNextPos;
            nextNextNode->GetWorldPos(nextNextPos);
            outTangent.x = (nextNextPos.x - currentPos.x) * 0.5f;
            outTangent.y = (nextNextPos.y - currentPos.y) * 0.5f;
            outTangent.z = (nextNextPos.z - currentPos.z) * 0.5f;
        }
    }

    float speed = m_Framerate;
    if (m_TrackFlags.m_FlagBits.CustomSpeed)
    {
        const float segmentLength = sqrtf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
        if (segmentLength > 0.001f)
            speed /= segmentLength;

        const float currentSpeed = currentPoint->GetSpeed();
        const float nextSpeed = ((TrackPoint*)nextNode)->GetSpeed();
        speed *= currentSpeed + (nextSpeed - currentSpeed) * outData->LatestTime;
    }

    float latestTime = outData->LatestTime + timeScale * speed;
    float overflow = 0.0f;
    if (latestTime >= 1.0f)
    {
        overflow = (latestTime - 1.0f) / speed;
        latestTime = 1.0f;
    }
    outData->LatestTime = latestTime;

    if (!m_TrackFlags.m_FlagBits.Spline)
    {
        outData->LatestPos.x = currentPos.x + delta.x * latestTime;
        outData->LatestPos.y = currentPos.y + delta.y * latestTime;
        outData->LatestPos.z = currentPos.z + delta.z * latestTime;
        outData->LatestPos.a = currentPos.a + (nextPos.a - currentPos.a) * latestTime;
        outData->LatestOrient = DirectX::XMQuaternionSlerp(currentOrient, nextOrient, latestTime);
        return overflow;
    }

    //  Hermite (Catmull-Rom style) interpolation for the spline path.
    const float t2 = latestTime * latestTime;
    const float t3 = t2 * latestTime;
    const float h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
    const float h10 = t3 - 2.0f * t2 + latestTime;
    const float h01 = -2.0f * t3 + 3.0f * t2;
    const float h11 = t3 - t2;

    outData->LatestPos.x = h00 * currentPos.x + h10 * inTangent.x + h01 * nextPos.x + h11 * outTangent.x;
    outData->LatestPos.y = h00 * currentPos.y + h10 * inTangent.y + h01 * nextPos.y + h11 * outTangent.y;
    outData->LatestPos.z = h00 * currentPos.z + h10 * inTangent.z + h01 * nextPos.z + h11 * outTangent.z;
    outData->LatestPos.a = currentPos.a + (nextPos.a - currentPos.a) * latestTime;

    const float d00 = 6.0f * t2 - 6.0f * latestTime;
    const float d10 = 3.0f * t2 - 4.0f * latestTime + 1.0f;
    const float d01 = -6.0f * t2 + 6.0f * latestTime;
    const float d11 = 3.0f * t2 - 2.0f * latestTime;

    Vector4f tangent;
    tangent.x = d00 * currentPos.x + d10 * inTangent.x + d01 * nextPos.x + d11 * outTangent.x;
    tangent.y = d00 * currentPos.y + d10 * inTangent.y + d01 * nextPos.y + d11 * outTangent.y;
    tangent.z = d00 * currentPos.z + d10 * inTangent.z + d01 * nextPos.z + d11 * outTangent.z;
    tangent.a = 0.0f;

    const float tangentLength = sqrtf(tangent.x * tangent.x + tangent.y * tangent.y + tangent.z * tangent.z);
    if (tangentLength > 0.0f)
    {
        m_LatestTangent.x = tangent.x / tangentLength;
        m_LatestTangent.y = tangent.y / tangentLength;
        m_LatestTangent.z = tangent.z / tangentLength;
        m_LatestTangent.a = 0.0f;
    }

    outData->LatestOrient = DirectX::XMQuaternionSlerp(currentOrient, nextOrient, latestTime);
    return overflow;
}

void Track::GetLatestPos(float* args) const
{
    *(Vector4f*)args = m_LatestPos;
}

void Track::GetLatestOrient(float* args) const
{
    *(Orientation*)args = m_LatestOrient;
}

void Track::GetLatestTrackPoint(int* args) const
{
    *args = (int)m_TrackPoint;
}

void Track::GetLatestTime(float* args) const
{
    *args = m_LatestTime;
}

void Track::GetNextFrameNode(int* args) const
{
    *args = (int)GetNextFrameNode_Impl((Node*)args[1], args[2], args[3] != NULL);
}

//  @922200 is a SecuROM-wrapped jump thunk (`jmp *0x12AF374`): the pointer
//  resolves to code in the runtime-decrypted SecuROM region (0x1318F20),
//  which is not present in the reference image, so the real body cannot be
//  recovered from the dump.
Node* Track::GetNextFrameNode_Impl(Node* trackpoint, const int, const bool) const
{
    return nullptr;
}

void Track::GetLatestTangent(float* args) const
{
    *(Vector4f*)args = m_LatestTangent;
}

Track* Track::Create()
{
    return new Track;
}
