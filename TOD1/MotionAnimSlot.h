#pragma once
#include "AnimSlot.h"

//  NOTE: these four enums are opaque 2-bit selectors (valid values
//  0..3; -1 = unset, returned by the ActionAnimInfoList getters when
//  no current entry is selected). The native setters (@917DF0+ store
//  the integer argument into the 2-bit field at +0xB0 with no
//  translation, getters @630280+ extract `& 3`, and the values arrive
//  from character fragment data as plain integers via the
//  M_/G_/AL_/D_/HG_/SH_/MG_PassiveAnimType:integer (etc.) script
//  properties -- the binary contains no symbolic names for the four
//  values, so none are invented here. Each field selects which
//  ActionAnim entity/dictionary the character script picks for that
//  weapon class and action (passive/aim/shoot/default-dict).
enum class ePassiveActionAnimType
{
    UNKNOWN = -1
};

enum class eAimActionAnimType
{
    UNKNOWN = -1
};

enum class eShootActionAnimType
{
    UNKNOWN = -1
};

enum class eDefaultAnimDictType
{
    UNKNOWN = -1
};

struct ActionAnimInfo
{
    union
    {
        struct
        {
            ePassiveActionAnimType       PassiveActionAnimType : 2;
            eAimActionAnimType           AimActionAnimType : 2;
            eShootActionAnimType         ShootActionAnimType : 2;
            eDefaultAnimDictType              DefaultAnimDict : 2;
            eDefaultAnimDictType              ShootAndAimDict : 2;

            unsigned                        AimAllowed : 1;
            unsigned                        AimHighLow : 1;
        };
    }               m_Flags;
};

struct ActionAnim
{
    char* m_WeaponClass;
    Entity* m_PassiveEntity;
    Entity* m_AimLowEntity;
    Entity* m_AimHighEntity;
    Entity* m_ShootLowEntity;
    Entity* m_ShootHighEntity;

    inline ActionAnim()
    {
        m_PassiveEntity = nullptr;
        m_AimLowEntity = nullptr;
        m_AimHighEntity = nullptr;
        m_ShootLowEntity = nullptr;
        m_ShootHighEntity = nullptr;
        m_WeaponClass = nullptr;
    }
};

class MotionAnimSlot : public AnimSlot
{
protected:
    char                        m_CurrAnimInfoListIndex;
    char                        m_CurrAnimListIndex;
    std::vector<ActionAnimInfo> m_ActionAnimInfoList;
    std::vector<ActionAnim>     m_ActionAnimList;

    union
    {
        struct
        {
            //  Melee
            ePassiveActionAnimType  MeleePassiveActionAnimType : 2;
            eAimActionAnimType      MeleeAimActionAnimType : 2;
            eShootActionAnimType    MeleeShootActionAnimType : 2;
            eDefaultAnimDictType    MeleeDefaultAnimDict : 2;
            eDefaultAnimDictType    MeleeShootAndAimDict : 2;

            unsigned        MeleeAimAllowed : 1;
            unsigned        MeleeAimHighLow : 1;

            //  Gun
            ePassiveActionAnimType  GunPassiveActionAnimType : 2;
            eAimActionAnimType      GunAimActionAnimType : 2;
            eShootActionAnimType    GunShootActionAnimType : 2;
            eDefaultAnimDictType    GunDefaultAnimDict : 2;
            eDefaultAnimDictType    GunShootAndAimDict : 2;

            unsigned        GunAimAllowed : 1;
            unsigned        GunAimHighLow : 1;

            //  AutoLong Action
            ePassiveActionAnimType  AutoLongPassiveActionAnimType : 2;
            eAimActionAnimType      AutoLongAimActionAnimType : 2;
            eShootActionAnimType    AutoLongShootActionAnimType : 2;
            eDefaultAnimDictType    AutoLongDefaultAnimDict : 2;
        };
    }                   m_Flags;
    union
    {
        struct
        {
            //  AutoLong Action ct-ed
            eDefaultAnimDictType    AutoLongShootAndAimDict : 2;

            unsigned        AutoLongAimAllowed : 1;
            unsigned        AutoLongAimHighLow : 1;

            //  Dual Action
            ePassiveActionAnimType  DualActionPassiveActionAnimType : 2;
            eAimActionAnimType      DualActionAimActionAnimType : 2;
            eShootActionAnimType    DualActionShootActionAnimType : 2;
            eDefaultAnimDictType    DualActionDefaultAnimDict : 2;
            eDefaultAnimDictType    DualActionShootAndAimDict : 2;

            unsigned        DualActionAimAllowed : 1;
            unsigned        DualActionAimHighLow : 1;

            //  Throwable
            ePassiveActionAnimType  ThrowablePassiveActionAnimType : 2;
            eAimActionAnimType      ThrowableAimActionAnimType : 2;
            eShootActionAnimType    ThrowableShootActionAnimType : 2;
            eDefaultAnimDictType    ThrowableDefaultAnimDict : 2;
            eDefaultAnimDictType    ThrowableShootAndAimDict : 2;

            unsigned        ThrowableAimAllowed : 1;
            unsigned        ThrowableAimHighLow : 1;

            //  Shields
            ePassiveActionAnimType  ShieldPassiveActionAnimType : 2;
            eAimActionAnimType      ShieldAimActionAnimType : 2;
        };
    }                   m_Flags_1;
    union
    {
        struct
        {
            //  Shields ct-ed
            eShootActionAnimType    ShieldShootActionAnimType : 2;
            eDefaultAnimDictType    ShieldDefaultAnimDict : 2;
            eDefaultAnimDictType    ShieldShootAndAimDict : 2;

            unsigned        ShieldAimAllowed : 1;
            unsigned        ShieldAimHighLow : 1;

            //  Guitar
            ePassiveActionAnimType  GuitarPassiveActionAnimType : 2;
            eAimActionAnimType      GuitarAimActionAnimType : 2;
            eShootActionAnimType    GuitarShootActionAnimType : 2;
            eDefaultAnimDictType    GuitarDefaultAnimDict : 2;
            eDefaultAnimDictType    GuitarShootAndAimDict : 2;

            unsigned        GuitarAimAllowed : 1;
            unsigned        GuitarAimHighLow : 1;
        };
    }                   m_Flags_2;

public:
    inline MotionAnimSlot() : AnimSlot()
    {
        MESSAGE_CLASS_CREATED(MotionAnimSlot);

        m_CurrAnimInfoListIndex = m_CurrAnimListIndex = -1;
    }

    virtual ~MotionAnimSlot();  //  @918600

    void* operator new (size_t size)
    {
        return MemoryManager::AllocatorsList[DEFAULT]->Allocate(size, __FILE__, __LINE__);
    }
    void operator delete(void* ptr)
    {
        if (ptr)
            MemoryManager::ReleaseMemory(ptr, false);
        ptr = nullptr;
    }

    void                    ActionAnimListPushBackElement(int* args);    //  @918540
    void                    ActionAnimInfoListPushBackElement(int* args);   //  @918580

    const bool              GetDummy0() const;  //  @42F4F0
    void                    SetDummy0(const bool);  //  @883EC0
    const ePassiveActionAnimType    GetMeleePassiveAnimType() const;    //  @630280
    void                    SetMeleePassiveAnimType(const ePassiveActionAnimType animtype); //  @917DF0
    const eAimActionAnimType    GetMeleeAimAnimType() const;    //  @630290
    void                    SetMeleeAimAnimType(const eAimActionAnimType animtype); //  @917E10
    const eShootActionAnimType  GetMeleeShootAnimType() const;  //  @6302A0
    void                    SetMeleeShootAnimType(const eShootActionAnimType animtype); //  @917E40
    const eDefaultAnimDictType  GetMeleeDefaultAnimDict() const;    //  @6302B0
    void                    SetMeleeDefaultAnimDict(const eDefaultAnimDictType animtype);   //  @917E60
    const eDefaultAnimDictType  GetMeleeShootAndAimDict() const;    //  @6302C0
    void                    SetMeleeShootAndAimDict(const eDefaultAnimDictType animtype);   //  @917E80
    const bool              MeleeAimAllowed() const;    //  @6302D0
    void                    SetMeleeAimAllowed(const bool allowed); //  @917EA0
    const bool              MeleeAimHighLow() const;    //  @6302E0
    void                    SetMeleeAimHighLow(const bool allowed); //  @917EC0

    const bool              GetDummy1() const;  //  @42F4F0
    void                    SetDummy1(const bool);  //  @883EC0
    const ePassiveActionAnimType    GetGunPassiveAnimType() const;  //  @6302F0
    void                    SetGunPassiveAnimType(const ePassiveActionAnimType animtype);   //  @917EE0
    const eAimActionAnimType    GetGunAimAnimType() const;  //  @630300
    void                    SetGunAimAnimType(const eAimActionAnimType animtype);   //  @917F00
    const eShootActionAnimType  GetGunShootAnimType() const;    //  @630310
    void                    SetGunShootAnimType(const eShootActionAnimType animtype);   //  @917F20
    const eDefaultAnimDictType  GetGunDefaultAnimDict() const;  //  @630320
    void                    SetGunDefaultAnimDict(const eDefaultAnimDictType animtype); //  @917F40
    const eDefaultAnimDictType  GetGunShootAndAimDict() const;  //  @630330
    void                    SetGunShootAndAimDict(const eDefaultAnimDictType animtype); //  @917F60
    const bool              GunAimAllowed() const;  //  @630340
    void                    SetGunAimAllowed(const bool allowed);   //  @917F80
    const bool              GunAimHighLow() const;  //  @630350
    void                    SetGunAimHighLow(const bool allowed);   //  @917FA0

    //  Auto-long / dual / throwable / shield getters used by the shared
    //  animslot VmCall_6306D0; bit positions verified against the native
    //  shift/mask at each address.
    const ePassiveActionAnimType GetAutoLongPassiveAnimType() const;    //  @630360
    const eAimActionAnimType GetAutoLongAimAnimType() const;    //  @630370
    const eShootActionAnimType GetAutoLongShootAnimType() const;    //  @630380
    const eDefaultAnimDictType GetAutoLongDefaultAnimDict() const;    //  @630390
    const eDefaultAnimDictType GetAutoLongShootAndAimDict() const;    //  @6303A0
    const bool              AutoLongAimAllowed() const;    //  @6303B0
    const bool              AutoLongAimHighLow() const;    //  @6303C0
    const ePassiveActionAnimType GetDualPassiveAnimType() const;    //  @6303D0
    const eAimActionAnimType GetDualAimAnimType() const;    //  @6303E0
    const eShootActionAnimType GetDualShootAnimType() const;    //  @6303F0
    const eDefaultAnimDictType GetDualDefaultAnimDict() const;    //  @630400
    const eDefaultAnimDictType GetDualShootAndAimDict() const;    //  @630410
    const bool              DualAimAllowed() const;    //  @630420
    const bool              DualAimHighLow() const;    //  @630430
    const ePassiveActionAnimType GetThrowablePassiveAnimType() const;    //  @630440
    const eAimActionAnimType GetThrowableAimAnimType() const;    //  @630450
    const eShootActionAnimType GetThrowableShootAnimType() const;    //  @630460
    const eDefaultAnimDictType GetThrowableDefaultAnimDict() const;    //  @630470
    const eDefaultAnimDictType GetThrowableShootAndAimDict() const;    //  @630480
    const bool              ThrowableAimAllowed() const;    //  @630490
    const bool              ThrowableAimHighLow() const;    //  @6304A0
    const ePassiveActionAnimType GetShieldPassiveAnimType() const;    //  @6304B0
    const eAimActionAnimType GetShieldAimAnimType() const;    //  @6304C0
    const eShootActionAnimType GetShieldShootAnimType() const;    //  @6304D0
    const eDefaultAnimDictType GetShieldDefaultAnimDict() const;    //  @6304E0
    const eDefaultAnimDictType GetShieldShootAndAimDict() const;    //  @6304F0
    const bool              ShieldAimAllowed() const;    //  @630500
    const bool              ShieldAimHighLow() const;    //  @630510
    const ePassiveActionAnimType GetGuitarPassiveAnimType() const;    //  @630520
    const eAimActionAnimType GetGuitarAimAnimType() const;    //  @630530
    const eShootActionAnimType GetGuitarShootAnimType() const;    //  @630540
    const eDefaultAnimDictType GetGuitarDefaultAnimDict() const;    //  @630550
    const eDefaultAnimDictType GetGuitarShootAndAimDict() const;    //  @630560
    const bool              GuitarAimAllowed() const;    //  @630570
    const bool              GuitarAimHighLow() const;    //  @630580

    //  Port-side bound for the animslot VmCall loops over the info list.
    const int               GetActionAnimInfoListCount() const;

    const int               GetCurrAnimInfoListIndex() const;   //  @918430
    void                    SetCurrAnimInfoListIndex(const char index);  //  @5011D0
    const int               GetCurrAnimListIndex() const;   //  @918440
    void                    SetCurrAnimListIndex(const char index); //  @50B4D0
    const ePassiveActionAnimType    GetActionAnimInfoListPassiveAnimType() const;   //  @631540
    void                    SetActionAnimInfoListPassiveAnimType(const ePassiveActionAnimType animtype);    //  @631560
    const eAimActionAnimType    GetActionAnimInfoListAimAnimType() const;   //  @631590
    void                    SetActionAnimInfoListAimAnimType(const eAimActionAnimType animtype);    //  @6315C0
    const eShootActionAnimType  GetActionAnimInfoListShootAnimType() const; //  @6315F0
    void                    SetActionAnimInfoListShootAnimType(const eShootActionAnimType animtype);    //  @631620
    const eDefaultAnimDictType  GetActionAnimInfoListDefaultAnimDict() const;   //  @631650
    void                    SetActionAnimInfoListDefaultAnimDict(const eDefaultAnimDictType animtype);  //  @631680
    const eShootActionAnimType  GetActionAnimInfoListShootAndAimDict() const;   //  @6316B0
    void                    SetActionAnimInfoListShootAndAimDict(const eShootActionAnimType animtype);  //  @6316E0
    const bool              ActionAnimInfoListAimAllowed() const;    //  @50B3D0
    void                    SetActionAnimInfoListAimAllowed(const bool allowed); //  @631710
    const bool              ActionAnimInfoListAimHighLow() const;   //  @50B3F0
    void                    SetActionAnimInfoListAimHighLow(const bool allowed);    //  @631740

    //  ActionAnimList entry accessors (entry stride 0x18; native reads
    //  m_CurrAnimListIndex as a signed byte at +0x8D and the list data at
    //  +0xA0). GetWeaponClass returns "" for an unset/negative index.
    const char*             GetActionAnimListWeaponClass() const;   //  @631770
    void                    SetActionAnimListWeaponClass(const char* name); //  @6317A0
    void                    SetActionAnimListPassive(Entity* entity);   //  @631850
    void                    SetActionAnimListAimLow(Entity* entity);    //  @631880
    void                    SetActionAnimListAimHigh(Entity* entity);   //  @6318B0
    void                    SetActionAnimListShootLow(Entity* entity);  //  @6318E0
    void                    SetActionAnimListShootHigh(Entity* entity); //  @631910

private:

public:
    static void             Register(); //  @918700
    static MotionAnimSlot*  Create(AllocatorIndex); //  @9186C0
};

extern EntityType* tMotionAnimSlot; //  @A3E134

ASSERT_CLASS_SIZE(MotionAnimSlot, 188);