#include "Probes.h"

std::vector<Probe*>  Probe::List;

Probe* _A3DE04 = nullptr;
Probe* _A3DE08 = nullptr;
Probe* _A3DFB0 = nullptr;
Probe* _A3DE10 = nullptr;
Probe* _A3DE14 = nullptr;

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
