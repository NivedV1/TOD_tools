#pragma once
#include "stdafx.h"
#include "MemoryManager.h"
#include "Types.h"
#include <vector>

class Probe;

class IProbe
{
protected:
    float field_4;
    float field_8;
    float field_C;
    float field_10;
    float field_14;
    float field_18;
    float field_1C;
    int field_20;
    int field_24;
    float field_28;
    float field_2C;
    float field_30;

public:
    IProbe();   //  @8C4CD0

    void* operator new (size_t size)
    {
        return MemoryManager::Released ? nullptr : MemoryManager::AllocatorsList[DEFAULT]->Allocate(size, __FILE__, __LINE__);
    }
    void operator delete(void* ptr)
    {
        if (ptr)
            MemoryManager::ReleaseMemory(ptr, 0);
        ptr = nullptr;
    }

    void    _8B59C0(const Vector4f& dir); //  @8B59C0 (store direction, raise field_20 bit)

    //  VMT@0x9D0A08
    virtual ~IProbe() = default;
    virtual void    stub2() {};
    virtual void    stub3() {};
    virtual Vector4f* stub4(Vector4f* out, const Vector4f* in) { return out; }; //  slot 3 (+0x0C), hull support point
    virtual void    stub5() {};
    virtual void    stub6() {};
    virtual void    stub7() {};
    virtual void    stub8() {};
    virtual void    stub9() {};
    virtual void*   GetInstance() { return nullptr; };

    virtual void    InstantiateAsset() {};
};

typedef IProbe* (* ProbeConstructorType)();

//  The five IProbe singletons registered by KapowEngineClass::CreateProbes()
//  (@93D360). The original class names are not present in the reference image,
//  so they are named after what their vtables operate on; every vtable address
//  and factory address is documented next to the class.

//  Vtable @0x9D02A0, factory @0x93F4B0. Vtable methods build the eight corners
//  of a box from field_28..field_30 (half extents).
class BoxProbe : public IProbe
{
public:
    BoxProbe(const Vector3f& extents);   //  inlined @93F4B0
    static IProbe* Create();            //  @93F4B0
    void* GetInstance() override;       //  @8AE7C0
};

//  Vtable @0x9D02CC, factory @0x93F510, constructor @0x8AE7D0. Derives from
//  BoxProbe and adds three floats at 0x34..0x3C (initialised to zero) plus four
//  more at 0x40..0x4C that its vtable methods read but this constructor does not
//  initialise.
class BoxProbeEx : public BoxProbe
{
public:
    BoxProbeEx(const Vector3f& extents); //  @8AE7D0
    static IProbe* Create();           //  @93F510
    void* GetInstance() override;      //  @8AE830

protected:
    float field_34;
    float field_38;
    float field_3C;
    int   field_40;
    int   field_44;
    int   field_48;
    int   field_4C;
};

//  Vtable @0x9D04EC, factory @0x93F5A0. Radius @0x34; its vtable methods compute
//  support points from field_14..field_1C (direction), field_28..field_30
//  (centre) and the radius.
class SphereProbe : public IProbe
{
public:
    SphereProbe(const Vector3f& centre, const float radius); //  inlined @93F5A0
    static IProbe* Create();           //  @93F5A0
    void* GetInstance() override;      //  @8B5B00

protected:
    float m_Radius;
};

//  Factory @0x93F610. The constructor is routed through a SecuROM-protected
//  import (@93F410 -> IAT 0x12B06E0, .securom @0x1316870), so only the 0x4C
//  allocation size and the three float references passed to it are known.
class UnknownProbe1 : public IProbe
{
public:
    UnknownProbe1();                  //  SecuROM-protected @93F410
    static IProbe* Create();          //  @93F610
    void* GetInstance() override;     //  @93F470

protected:
    int field_34[6];
};

//  Vtable @0x9D05A0, factory @0x93F650, constructor @0x8BDCB0. 0x34/0x38 are
//  tagged-pointer ownership slots for an optional 0x10-byte helper block
//  (release @8B5120, reset @8B3590). The port never allocates that helper, so
//  both slots stay null and no release path is needed; 0x48 is a flags word
//  set to 0x1BB00.
class UnknownProbe2 : public IProbe
{
public:
    UnknownProbe2();                  //  @8BDCB0
    static IProbe* Create();          //  @93F650
    void* GetInstance() override;     //  @8BDD90
    void _8B3300(const int slot, const float* shape); //  @8B3300 (seed query shape slot)

protected:
    int field_34;
    int field_38;
    int field_3C;
    int field_40;
    int field_44;
    int field_48;
    int field_4C;
    int field_50;
};

class Probe
{
private:
    ProbeConstructorType    ProbeConstructor;
    IProbe*                 ProbePtr;
    size_t                  IndexInList;

public:
    Probe(ProbeConstructorType constructorPtr); //  @8C4D70

    void* operator new (size_t size)
    {
        return MemoryManager::Released ? nullptr : MemoryManager::AllocatorsList[DEFAULT]->Allocate(size, __FILE__, __LINE__);
    }
    void operator delete(void* ptr)
    {
        if (ptr)
            MemoryManager::ReleaseMemory(ptr, 0);
        ptr = nullptr;
    }

    static std::vector<Probe*>  List;   //  @A12580
};

//  Probe handles filled by KapowEngineClass::CreateProbes().
extern Probe* _A3DE04;   //  BoxProbe        @A3DE04
extern Probe* _A3DE08;   //  BoxProbeEx      @A3DE08
extern Probe* _A3DFB0;   //  SphereProbe     @A3DFB0
extern Probe* _A3DE10;   //  UnknownProbe1   @A3DE10
extern Probe* _A3DE14;   //  UnknownProbe2   @A3DE14
extern UnknownProbe2* _A3DE18; //  @A3DE18 query-probe singleton (UnknownProbe2 instance)
extern IProbe* _A3DE1C;       //  @A3DE1C sphere-probe singleton (line-mode query probe)

ASSERT_CLASS_SIZE(IProbe, 52);
ASSERT_CLASS_SIZE(BoxProbe, 52);
ASSERT_CLASS_SIZE(BoxProbeEx, 80);
ASSERT_CLASS_SIZE(SphereProbe, 56);
ASSERT_CLASS_SIZE(UnknownProbe1, 76);
ASSERT_CLASS_SIZE(UnknownProbe2, 84);
ASSERT_CLASS_SIZE(Probe, 12);
