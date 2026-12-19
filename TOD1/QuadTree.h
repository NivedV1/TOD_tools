#pragma once
#include "MemoryManager.h"
#include "Math.h"
#include "Types.h"

class AuxQuadTree;
class Node;
class QuadTreeNode;

class QuadTreeInfo
{
    friend class QuadTree;
    friend class CollisionProbe; // Update_Impl seeds field_20 (user mask)

protected:
    uint8_t*    field_0;
    uint8_t*    field_4;
    uint8_t*    field_8;
    float       field_C;
    float       field_10;
    float       field_14;
    float       field_18;
    float       field_1C;
    int         field_20;
    int         field_24;
    int         field_28;
    int         field_2C;
    int         field_30;
    int         field_34;
    int         field_38;
    int         field_3C;
    int         field_40;
    int         field_44;
    int         field_48;
    int         field_4C;
    int         field_50;
    int         field_54;
    int         field_58;

public:
    QuadTreeInfo(); //  @470DE0

    //  Native callers write the traversal mask word at +0x20 directly
    //  (SeedBox @488D30, CollisionProbe::Update_Impl, DynamicSurroundGeometry
    //  @8FA5DF which clears it to -1 before @8FCBE0).
    void SetTraversalMask(const int mask) { field_20 = mask; }

    static QuadTreeInfo* Instance;  //  @A3B57C
};

//  Aux (per-node) quad-tree query descriptor singleton (@A3BE40, aux
//  analogue of QuadTreeInfo; allocated 0x54 by the @858600 init).
struct AuxQuadTreeInfo
{
    uint32_t*   field_0;
    uint32_t*   field_4;
    uint32_t*   field_8;
    float       field_C;
    float       field_10;
    float       field_14;
    float       field_18;
    float       field_1C;
    uint32_t    field_20;
    uint32_t    field_24;
    int         field_28;
    uint32_t    field_2C;
    uint32_t    field_30;
    int         field_34;
    int         field_38;
    int         field_3C;
    int         field_40;
    int         field_44;
    int         field_48;
    int         field_4C;
    int         field_50;

    static AuxQuadTreeInfo* Instance; //  @A3BE40
};

//  One aux quad-tree cell (0x20 bytes, pool @A3BE38): four tagged bucket
//  heads, four child indices, entry count, parent index, depth/flags.
struct AuxQuadTreeCell
{
    uint32_t    m_Buckets[4];   //  +0x00
    int16_t     m_Children[4];  //  +0x10
    int         m_Count;        //  +0x18
    int16_t     m_Parent;       //  +0x1C
    uint8_t     m_Depth;        //  +0x1E
    uint8_t     m_Flags;        //  +0x1F
};

//  Aux quad-tree header object (ECX of the aux collectors; reached via
//  *(*(entry+0x54)+0x10) in Update_Impl/resolvers). Only the fields the
//  aux helpers read are modelled; width/depth words share QuadTree offsets.
class AuxQuadTreeHeader
{
public:
    uint16_t    field_0;
    uint16_t    field_2;
    float       field_4;
    float       field_8;
    float       field_C;
    int         field_10;

    void        _8BC9C0(const uint16_t cellIndex, const struct AuxQuadTreeQueryShape* shape); //  @8BC9C0 (aux capsule collector)
};

//  48-byte aux query shape built by _8BB320: four swept edges.
struct AuxQuadTreeQueryShape
{
    struct Edge
    {
        uint32_t    m_Valid;
        float       m_T;
        float       m_Offset;
    };
    Edge        m_Edges[4];
};

void _8BB220(void* bufferObj, const int elemSize, const int count); //  @8BB220 (generic buffer grow)

class QuadTree
{
private:
    int16_t     field_0;
    int32_t     LeafsTotal;
    int32_t     field_8;
    int32_t     field_C;
    int32_t     field_10;
    bool        NoFreeNodes;

    static void CollectNodes(QuadTreeInfo* info, int16_t cellIndex); //  @488A88
    void         CollectNodesWithinDepth(QuadTreeInfo* info, int16_t cellIndex) const; //  @8FC980
    void         InsertDescend(AuxQuadTree* entry, int16_t cellIndex, int bucket, int budget); //  @8A67F0
    void         GetCellCenter(int16_t cellIndex, float* centerXY) const; //  @8A6500

public:
    QuadTree(const uint32_t nodes, const uint32_t a2);  //  @89A610
    int16_t     _89A3E0();  //  @89A3E0
    AuxQuadTree* GetFirstNode() const; //  @488880
    AuxQuadTree* GetNextNode(const AuxQuadTree* entry) const; //  @488360
    void         SeedBox(const Vector4f& center, const Vector4f& extents, const int mask); //  @488D30
    void         _8FCBE0(const Vector4f& center, const float extent, const float depthSpan); //  @8FCBE0 (main-tree radius-box collect)
    void         _8F1B10(const Vector4f& center, const float extent); //  @8F1B10 (aux-tree radius-box collect)
    void         InsertEntryChecked(AuxQuadTree* entry, const Vector4f& minBounds, const Vector4f& maxBounds); //  @8A6B20
    void         InsertEntry(AuxQuadTree* entry, const Vector4f& minBounds, const Vector4f& maxBounds); //  @8A6A30
    void         UnlinkEntry(AuxQuadTree* entry); //  thunk @13188B0 equivalent
    void         _8BB120(float* centerXY, const uint16_t cellIndex) const; //  @8BB120 (aux cell centre)
    AuxQuadTree* _8BB260(AuxQuadTree* entry); //  @8BB260 (aux next-entry cursor)
    void         _8BB320(void* outSlabs) const; //  @8BB320 (aux slab builder)
    void         _8BB4D0(void* outSlabs) const; //  @8BB4D0 (capsule slab builder)
    AuxQuadTree* _8BC640(); //  @8BC640 (aux first-entry prime)
    void         _8BC7F0(const uint16_t cellIndex); //  @8BC7F0 (aux sphere collector)
    void         _8BC6C0(const Vector4f& vec1, const Vector4f& vec2, const float thickness); //  @8BC6C0 (capsule seed)
    void         _8BD890(const Vector4f& vec1, const Vector4f& vec2); //  @8BD890 (aux sphere seed)
    void         _8BD9C0(const Vector4f& vec1, const Vector4f& vec2, const float thickness); //  @8BD9C0 (aux line seed)
    void         _8BB670(int16_t cellIndex, int* descriptor); //  @8BB670 (capsule collector)

    static uint32_t     TreesCreated;   //  @A3DD74
};

struct ProbeContactNode
{
    QuadTreeNode*       _f0;
    QuadTreeNode*       _f4;
    ProbeContactNode*   _f8;    //  NOTE: might be 'NextContact', or 'PreviousContact'.
    ProbeContactNode*   _fC;
    uint32_t*           _f10;
    uint8_t             _f14;
};

class QuadTreeNode
{
private:
    Node*               Owner;
    QuadTreeNode*       Parent;
    QuadTreeNode*       NextSibling;
    QuadTreeNode*       FirstSibling;
    int16_t             _f10[4];
    uint32_t            _f18;
    uint32_t            UserType;
    uint32_t            _f20;
    uint32_t            _f24;
    uint32_t            _f28;
    uint32_t            _f2C;
    uint32_t            _f30;
    ProbeContactNode*   ContactNode;
    uint32_t*           _f38;
    uint8_t             LodThreshold;
    uint8_t             FadeThreshold;
    int16_t             TraverseDistance;
    Vector4f            Bounds;
    uint8_t             field_4D;
    uint8_t             Lod;
    int8_t              LodFade;
    uint8_t             ContactFilter;
    int32_t             LodDistance;

private:
    const uint8_t       SetLodLevel(const Vector4f&, const uint32_t factor);   //  @89FAE0
    void                UpdateSiblings();   //  @89F540
};

ASSERT_CLASS_SIZE(QuadTreeNode, 88);
ASSERT_CLASS_SIZE(QuadTree, 24);
ASSERT_CLASS_SIZE(QuadTreeInfo, 92);