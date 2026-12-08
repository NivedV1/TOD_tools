#pragma once
#include "Node.h"
#include <vector>

struct CollBoxList
{
    std::vector<int>        field_0;
    int                     field_10;

    //  Native @8AEC30 allocates a 20-byte (0x14) bookkeeping object for the
    //  contact list: a 12-byte vector-like container at 0x0, a flags dword at
    //  0xC and another dword at 0x10. After zeroing the container pointers the
    //  native constructor leaves:
    //      0xC  = (old & 0xFFF9BBFF) | 0x1BB00
    //      0x10 = (old & 0xFFFEFFFF) | 0xFF00
    //  (the 'old' bits come from uninitialized allocator memory and are not
    //  attributable). This port models the container as std::vector and keeps
    //  only the 0x10 slot, here initialized with the attributable low half
    //  (0xFF00, bit 16 known clear); the 0xC flags word is not represented
    //  because std::vector already handles the storage it describes.
    inline CollBoxList() : field_10(0xFF00)
    {
        MESSAGE_CLASS_CREATED(CollBoxList);
    }

    inline ~CollBoxList()
    {
        MESSAGE_CLASS_DESTROYED(CollBoxList);
    }
};

class CollisionBox : public Node
{
protected:
    CollBoxList            *m_List;
    float                   m_Width;
    float                   m_Height;
    float                   m_Length;
    union
    {
        struct
        {
            unsigned Solid : 1;
            unsigned BulletProof : 1;
            unsigned Opaque : 1;
            unsigned CameraBlock : 1;
            unsigned Trigger : 1;
            unsigned NavigationBlock : 1;
            unsigned Physics : 1;
            unsigned ActivateTriggers : 1;
        };
        unsigned char       m_Flags;
    }                       m_CollisionFlags;

public:
    CollisionBox(); // @8AEC30
    ~CollisionBox();    //  @8AF0A0

    const float             GetWidth() const;   //  @89A890
    void                    SetWidth(const float width);    //  @8AE710
    const float             GetHeight() const;  //  @89A8A0
    void                    SetHeight(const float height);  //  @8AE730
    const float             GetLength() const;  //  @905800
    void                    SetLength(const float length);  //  @8AE750
    const char              GetCollisionFlags() const;  //  @8AE7B0
    void                    SetCollisionFlags(const char flags);    //  @8AE770

    static void             Register(); //  @8AED20
    static CollisionBox*    Create(AllocatorIndex); //  @8AF070
};

extern EntityType* tCollisionBox;

ASSERT_CLASS_SIZE(CollisionBox, 100);
ASSERT_CLASS_SIZE(CollBoxList, 20);