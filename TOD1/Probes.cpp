#include "Probes.h"

std::vector<Probe*>  Probe::List;

Probe* _A3DE04 = nullptr;
Probe* _A3DE08 = nullptr;
Probe* _A3DFB0 = nullptr;
Probe* _A3DE10 = nullptr;
Probe* _A3DE14 = nullptr;
UnknownProbe2* _A3DE18 = nullptr; //  @A3DE18 query-probe singleton (assigned in CollisionProbe::Register)
IProbe* _A3DE1C = nullptr;       //  @A3DE1C sphere-probe singleton (assigned in CollisionProbe::Register)

IProbe::IProbe()
{
    MESSAGE_CLASS_CREATED(IProbe);

    field_4 = 0.0;
    field_8 = 0.0;
    field_C = 0.0;
    field_10 = -1.0;
    field_14 = 0.0;
    field_18 = 0.0;
    field_1C = 0.0;
    field_20 |= 0xFFFFFFu;
    field_24 = 0x2007C00;
    field_24 |= 0x2003C00u;
    field_20 &= ~0x2000000u;
}

BoxProbe::BoxProbe(const Vector3f& extents)
    : IProbe()
{
    MESSAGE_CLASS_CREATED(BoxProbe);

    field_28 = extents.x;
    field_2C = extents.y;
    field_30 = extents.z;
}

IProbe* BoxProbe::Create()
{
    if (MemoryManager::Released)
        return nullptr;

    return new BoxProbe(Vector3f(0.f, 0.f, 0.f));
}

void* BoxProbe::GetInstance()
{
    return _A3DE04;
}

BoxProbeEx::BoxProbeEx(const Vector3f& extents)
    : BoxProbe(extents)
{
    MESSAGE_CLASS_CREATED(BoxProbeEx);

    field_34 = 0.f;
    field_38 = 0.f;
    field_3C = 0.f;

    //  field_40..field_4C are not touched by the reference constructor.
}

IProbe* BoxProbeEx::Create()
{
    if (MemoryManager::Released)
        return nullptr;

    return new BoxProbeEx(Vector3f(0.f, 0.f, 0.f));
}

void* BoxProbeEx::GetInstance()
{
    return _A3DE08;
}

SphereProbe::SphereProbe(const Vector3f& centre, const float radius)
    : IProbe()
{
    MESSAGE_CLASS_CREATED(SphereProbe);

    field_28 = centre.x;
    field_2C = centre.y;
    field_30 = centre.z;
    m_Radius = radius;
}

IProbe* SphereProbe::Create()
{
    if (MemoryManager::Released)
        return nullptr;

    return new SphereProbe(Vector3f(0.f, 0.f, 0.f), 0.f);
}

void* SphereProbe::GetInstance()
{
    return _A3DFB0;
}

UnknownProbe1::UnknownProbe1()
    : IProbe()
{
    MESSAGE_CLASS_CREATED(UnknownProbe1);

    //  The reference constructor is SecuROM-protected; only the IProbe base
    //  fields and the 0x4C object size are known.
    for (int i = 0; i < 6; i++)
        field_34[i] = 0;
}

IProbe* UnknownProbe1::Create()
{
    if (MemoryManager::Released)
        return nullptr;

    return new UnknownProbe1();
}

void* UnknownProbe1::GetInstance()
{
    return _A3DE10;
}

UnknownProbe2::UnknownProbe2()
    : IProbe()
{
    MESSAGE_CLASS_CREATED(UnknownProbe2);

    field_34 = 0;
    field_38 = 0;
    field_3C = 0;
    field_40 = 0;
    field_44 = 0;
    field_48 = 0x1BB00;
    field_4C = 0;
    field_50 = 0;
}

IProbe* UnknownProbe2::Create()
{
    if (MemoryManager::Released)
        return nullptr;

    return new UnknownProbe2();
}

void* UnknownProbe2::GetInstance()
{
    return _A3DE14;
}

Probe::Probe(ProbeConstructorType constructorPtr)
{
    MESSAGE_CLASS_CREATED(Probe);

    ProbeConstructor = constructorPtr;
    IndexInList = List.size();

    List.push_back(this);

    ProbePtr = constructorPtr();

    delete ProbePtr;
}
//  @8B59C0 (body 0x8B59C0-0x8B5A51, member of IProbe -- ECX receiver offsets
//  +0x14/+0x20 are IProbe::field_14..field_1C/field_20, not CollisionProbe):
//  stores a direction vector into the probe instance and raises its
//  field_20 bit 25 (0x2000000), clearing that bit again when the direction
//  is exactly zero.  Called on the sphere-probe instance from
//  IsLineColliding_Impl (@8B7000 body, ECX = [@A3DE18], not modelled in the
//  port's Probes.h) with the segment direction vec2-vec1, and from @8C44D0
//  on its SphereProbe (vtable @9D04EC) with the vector at owner+0x50; the
//  SphereProbe vtable methods then read field_14..field_1C as the support
//  direction.  Only xyz of the argument is used.
void IProbe::_8B59C0(const Vector4f& dir)
{
	field_14 = dir.x;
	field_18 = dir.y;
	field_1C = dir.z;

	field_20 |= 0x2000000;

	//  Native sums ((y*y + z*z) + x*x) and clears bit 25 on an exact
	//  zero (ucomiss @9B3490 = 0.0; NaN keeps the bit, as here).
	if ((dir.y * dir.y + dir.z * dir.z) + dir.x * dir.x == 0.f)
		field_20 &= ~0x2000000;
}

//  Purpose: seed one 12-byte query shape (three floats: a box/segment
//  endpoint triple) into slot `slot` (0..3) of the tagged shape array
//  held by the UnknownProbe2 singleton descriptor (@A3DE18, ctor
//  @8BDCB0, 0x54 bytes; ECX at every call site in IsLineColliding_Impl
//  @8B7000 and GetClosestNode_Impl @8B8720). The array pointer is the
//  word at +0x30 with its low 2 tag bits stripped (the port's
//  IProbe::field_30 float word, reused as a tagged pointer by this
//  subclass); the copy is followed by resetting the +0x10 sentinel
//  float to -1.0 (native constant @9B3364, also the IProbe ctor
//  default). Called up to four times per line query to stage the
//  shapes the following main-QuadTree walk (@8B3360) consumes.
//  Home TU: Probes.cpp. Proposed declaration (Probes.h, UnknownProbe2):
//  void _8B3300(const int slot, const float* shape); // @8B3300
//  Modelling assumed: IProbe::field_10 (+0x10 float) and the +0x30 word
//  (field_30 bits) exactly as used here; QuadTreeInfo (@A3B57C) is a
//  different global (main-tree word count at its +0x30) and is not
//  this receiver. Body extent @8B3300-@8B335B, ret 8.
void UnknownProbe2::_8B3300(const int slot, const float* shape)
{
	float* const shapes = (float*)(uintptr_t)(reinterpret_cast<uint32_t&>(field_30) & ~3u);

	shapes[slot * 3 + 0] = shape[0];
	shapes[slot * 3 + 1] = shape[1];
	shapes[slot * 3 + 2] = shape[2];
	field_10 = -1.0f;
}

