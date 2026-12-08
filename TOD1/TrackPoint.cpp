#include "TrackPoint.h"
#include "Math.h"
#include "NumberType.h"

EntityType* tTrackPoint;

void TrackPoint::Register()
{
    tTrackPoint = new EntityType("TrackPoint");
    tTrackPoint->InheritFrom(tNode);
    tTrackPoint->SetCreator((CREATOR)Create);

    tTrackPoint->RegisterProperty(tNUMBER, "speed", (EntityGetterFunction)&GetSpeed, (EntitySetterFunction)&SetSpeed, "control=string");

    tTrackPoint->PropagateProperties();
}

TrackPoint* TrackPoint::Create(AllocatorIndex)
{
    return new TrackPoint;
}

float TrackPoint::_8F8650(int arg1, int arg2)
{
    //  REA: 0x9240D0 (TrackPoint::_8F8650, annotation in Node.h). Ray/sphere
    //  proximity query: builds a 1000-unit segment along (arg2) from the origin
    //  at (arg1), then tests a sphere of radius 0.5 around this track point's
    //  world position via Math::SegmentSphereDistance (native helper @40A2F0,
    //  observed; see Math.h). Returns the hit distance along the segment, or
    //  -1 on a miss. Note: 0x9240D0 has no procedure in the unpacked EXE
    //  inventory (REA ev_c1acd41c...), so the 1000/0.5 constants rest on the
    //  source annotations @9B3954/@9B3364 rather than a captured body.
    DirectX::XMMATRIX world;
    GetWorldMatrix(world);

    const float* dir = (const float*)arg2;
    const float* origin = (const float*)arg1;
    const float scale = 1000.0f; // @9B3954

    const float start[3] = {origin[0], origin[1], origin[2]};
    const float end[3] = {origin[0] + dir[0] * scale,
                          origin[1] + dir[1] * scale,
                          origin[2] + dir[2] * scale};
    const float center[3] = {XMMatrixComp(world, 3, 0),
                             XMMatrixComp(world, 3, 1),
                             XMMatrixComp(world, 3, 2)};

    return Math::SegmentSphereDistance(start, end, center, 0.5f);
}

const float TrackPoint::GetSpeed() const
{
    return m_Speed;
}

void TrackPoint::SetSpeed(const float speed)
{
    m_Speed = speed;
}