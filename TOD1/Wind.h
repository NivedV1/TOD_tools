#pragma once
#include "Node.h"

class Wind : public Node
{
protected:
    Vector4f        m_Pos[20];
    float           field_190;
    float           field_194;
    float           field_198;
    float           field_19C;
    float           m_WindSpeed;
    float           m_WindFlux;
    float           m_WindFrenzy;
    float           m_FrenzyAngle;
    float           m_VariationSpeed;

public:
    Wind(); // @8D2200
    virtual ~Wind() override;    //  @8D29B0 for scalar, 8D22E0 for unused, but same.
    virtual void    Instantiate() override; //  @8D2310

    //  Q510: the particle sim's wind/turbulence table (20 Vector4f entries).
    //  ParticleSystem::Render @008e9be1-008e9c13 passes Wind::Instance+0x50.
    const Vector4f* GetWindTable() const { return m_Pos; }

    static Wind*    Instance;   //  @A3DFF0
    static int      LastUpdateTime; //  @A0ADC4
    static int      CreationTime;   //  @A0ADC0

    static void     Register(); // @8D2370

private:
    static Wind*    Create(AllocatorIndex); //  @8D2970

    const float     GetWindSpeed() const;   //  @833340
    void            SetWindSpeed(const float speed);    //  @659DE0

    const float     GetWindFlux() const;    //  @8D2180
    void            SetWindFlux(const float flux);  //  @659E00

    const float     GetWindFrenzy() const;  //  @8D2190
    void            SetWindFrenzy(const float frenzy);  //  @907E80

    const float     GetFrenzyAngle() const; //  @8D21C0
    void            SetFrenzyAngle(const float angle);  //  @8D21A0

    const float     GetVariationSpeed() const;  //  @8D21F0
    void            SetVariationSpeed(const float speed);   //  @8D21D0
};

//  Q509 layout proof: the particle sim indexes Wind::Instance+0x50 as a
//  20-entry Vector4f wind table, so m_Pos must sit at +0x50.
struct WindLayoutProof_Q509 : public Wind
{
    static void Check()
    {
        static_assert(offsetof(WindLayoutProof_Q509, m_Pos) == 0x50,
                      "Wind::m_Pos must be at +0x50 -- ParticleSystem::Render passes "
                      "Wind::Instance+0x50 as the 20-entry wind table");
    }
};

extern EntityType* tWind;   //  @A3DFF4

ASSERT_CLASS_SIZE(Wind, 436);