#pragma once
#include "MemoryManager.h"
#include <vector>
#include "Types.h"

class Node;
struct CameraMatrix;
struct ProbeContactNode;

//  The collision volume referenced by a contact record.  Only the fields the native
//  accessors touch are described: the packed flags word at +0x24 (@8A0CA0 reads it as
//  ((x >> 23) & 0xf) << 4 | ((x >> 10) & 0xf), the same packing as
//  CollisionProbe::GetCollisionFlags @8B5A80) and the material table at +0x3c/+0x40
//  (@8A2BE0).
struct CollisionVolumeInfo
{
    uint8_t             _pad00[0x04];       //  native vptr word (slot 4 = sphere compute, @854130)
    Vector4f            m_CachedSphere;     //  +0x04 (center xyz, radius in a; a < 0 = no valid cache)
    uint8_t             _pad14[0x10];
    uint32_t            m_TypeMask;         //  +0x24
    uint8_t             _pad28[0x04];
    uint32_t            m_TriangleFlags;    //  +0x2c (@8B11E0: bits 20+ = packed index count, bits 16-19 = index width nibble)
    const Vector3f*     m_Vertices;         //  +0x30 (tagged, untag & ~3; 12-byte vertex stride, @8B11E0)
    uint8_t             _pad34[0x04];
    uint32_t            m_MaterialHolder;   //  +0x38 (tagged; see @8AFBF0)
    const char*         m_MaterialTable;     //  +0x3c
    const void*         m_Materials;         //  +0x40
    uint8_t             _pad44[0x08];
    const uint32_t*     m_IndexStream;      //  +0x4c (tagged, untag & ~3; packed LSB-first strip indices, @8B11E0)

    //  Purpose: fetch one dword from this surface's material table
    //  into *out (@8AFBF0). The holder word at +0x38 is a tagged
    //  pointer (low 2 bits stripped) to {table, count}: when both
    //  are present, *out = table[index]; otherwise *out is the
    //  default surface prop fields (@A11090). Called by the contact
    //  accessors (@8A2AF0) after @8B11E0 resolves the table index.
    void                GetMaterialPropField(const int index, int* out) const; //  @8AFBF0

    //  Purpose: resolve the material/surface index of the triangle
    //  strip containing a point in surface-local space (@8B11E0).
    //  Walks the packed index stream at +0x4c (width from the +0x2c
    //  flags nibble, all-ones index = strip sentinel) over the vertex
    //  array at +0x30 as triangle strips; each fan triangle is tested
    //  with the @40B6F0 perpendicular-rejection edge tests and a
    //  plane-distance tolerance of 0.01, and the first hit's strip
    //  index is returned (its face normal goes to outNormal when
    //  non-null). Returns -1 when the stream is missing or no
    //  triangle contains the point. Called by the contact accessors
    //  (@8A2AF0/@8A2BE0) with the contact point converted into the
    //  surface node's local space.
    int                 FindSurfaceIndex(const Vector4f& point, Vector4f* outNormal) const; //  @8B11E0

    //  Purpose: return this surface's bounding sphere (@854130):
    //  the cached vec4 at +0x04 when its radius (.a) is valid
    //  (>= 0); on a miss, compute it through virtual slot 4, store
    //  it into the cache, and copy it out. The port struct is a
    //  native-layout record without a C++ vtable, so the slot-4
    //  call goes through the preserved vptr word at +0x00 when
    //  present; port-built surfaces (zero vptr word) keep the
    //  invalid cache unchanged (documented deviation: no port
    //  slot-4 implementation exists yet).
    void                GetBoundingSphere(Vector4f& out); //  @854130
};

static_assert(offsetof(CollisionVolumeInfo, m_CachedSphere) == 0x04, "surface sphere cache offset");
static_assert(offsetof(CollisionVolumeInfo, m_TypeMask) == 0x24, "surface type mask offset");
static_assert(offsetof(CollisionVolumeInfo, m_TriangleFlags) == 0x2c, "surface triangle flags offset");
static_assert(offsetof(CollisionVolumeInfo, m_Vertices) == 0x30, "surface vertex array offset");
static_assert(offsetof(CollisionVolumeInfo, m_MaterialHolder) == 0x38, "surface material holder offset");
static_assert(offsetof(CollisionVolumeInfo, m_Materials) == 0x40, "surface materials offset");
static_assert(offsetof(CollisionVolumeInfo, m_IndexStream) == 0x4c, "surface index stream offset");
static_assert(sizeof(CollisionVolumeInfo) == 0x50, "surface size");

//  A single probe-contact record (0x4C bytes), linked from ProbeContactNode::_f10.
//  Its layout is recovered from the native walkers AuxQuadTree::Contacts (@8A0CA0),
//  AuxQuadTree::GetRealNode (@8A0F40), the shared record finder @8A1210 and the
//  record builder @8C6170 (which allocates 0x4C records, stores the normalized
//  delta at +0x20, the sentinel float @9CAB78 at +0x30, clears the valid byte at
//  +0x34, then copies the record onto the @A3DF9C free list).  The +0x38 link is
//  shared: it chains records on a contact list and on the free list.
struct ProbeContactRecord
{
    Vector4f            m_ContactPoint;     //  0x00 -- point on m_NodeA
    Vector4f            m_PeerContactPoint; //  0x10 -- point on m_NodeB
    Vector4f            m_Normal;           //  0x20 -- normal, stored towards m_NodeA
    uint32_t            field_30;           //  0x30
    uint8_t             m_Flags;            //  0x34 -- record is valid when non-zero
    uint8_t             _pad35[3];          //  0x35
    ProbeContactRecord* m_Next;             //  0x38
    CollisionVolumeInfo* m_SurfaceA;        //  0x3c
    CollisionVolumeInfo* m_SurfaceB;        //  0x40
    Node*               m_NodeA;            //  0x44
    Node*               m_NodeB;            //  0x48
};

static_assert(offsetof(ProbeContactRecord, m_Flags) == 0x34, "contact record layout");
static_assert(offsetof(ProbeContactRecord, m_Next) == 0x38, "contact record layout");
static_assert(offsetof(ProbeContactRecord, m_SurfaceA) == 0x3c, "contact record layout");
static_assert(offsetof(ProbeContactRecord, m_SurfaceB) == 0x40, "contact record layout");
static_assert(offsetof(ProbeContactRecord, m_NodeA) == 0x44, "contact record layout");
static_assert(offsetof(ProbeContactRecord, m_NodeB) == 0x48, "contact record layout");
static_assert(sizeof(ProbeContactRecord) == 0x4c, "contact record size");
static_assert(offsetof(CollisionVolumeInfo, m_TypeMask) == 0x24, "contact surface layout");
static_assert(offsetof(CollisionVolumeInfo, m_MaterialHolder) == 0x38, "contact surface layout");
static_assert(offsetof(CollisionVolumeInfo, m_MaterialTable) == 0x3c, "contact surface layout");
static_assert(offsetof(CollisionVolumeInfo, m_Materials) == 0x40, "contact surface layout");

//  NOTE: intentionally NOT merged with QuadTree (QuadTree.h). AuxQuadTree
//  (per-node contact tree, ctor @89F430) and QuadTree (main scene spatial
//  tree, Scene::MainQuadTree @A3DCE8) are distinct native classes with
//  separate layouts/vtables; the port mirrors that split and both carry
//  ASSERT_CLASS_SIZE layout checks. Merging would lose native fidelity.
class AuxQuadTree
{
public:
    Node           *m_Owner;
    AuxQuadTree    *field_4;
    AuxQuadTree    *m_NextSibling;
    AuxQuadTree    *m_FirstSibling;
    short           field_10[4];
    int             field_18;
    int             m_UserType;
    AuxQuadTree    *field_20;
    AuxQuadTree    *field_24;
    AuxQuadTree    *field_28;
    AuxQuadTree    *field_2C;
    int             field_30;
    int            *m_ContactNode;
    int            *field_38;
    char            m_LodThreshold;
    struct
    {
        char        m_FadeThreshold : 7;
        char        m_SlowFade : 1;
    };
    short           m_TraverseDistance;
    Vector4f        m_Bounds;
    union
    {
        struct
        {
            char    _0 : 1;
            char    _1 : 1;
            char    _2 : 1;
            char    _3 : 1;
            char    _4 : 1;
            char    _5 : 1;
            char    Enabled : 1;
            char    _7 : 1;
        };
        uint8_t     field_4D;
    };
    char            m_Lod;
    char            m_LodFade;
    char            m_ContactFilter;
    int             m_LodDistance;

public:
    AuxQuadTree(Node* owner); // @89F430
    ~AuxQuadTree(); // @8A2470

    void        CalculateLodForAllChildren(); // @8A3820
    void        UpdateLodDistance();  // @8A24F0
    void        _8A3810(void* ptr); // @8A3810
    void        _8A6000(AuxQuadTree* qdtree); // @8A6000
    void        Refresh(); // @8A2EE0;
    void        UnlinkSpatialTree(); // teardown helper: unlink from Main/Aux spatial tree
    //  Purpose: tell a live aux quad-tree entry from one that was already
    //  destroyed, for callers holding a raw pointer they must not dereference
    //  first -- the spatial tree's bucket chains keep AuxQuadTree* links after
    //  an entry is freed, so QuadTree::UnlinkEntry has to test a link before
    //  following it. Registry lookup only: never reads through `tree`.
    static bool IsLiveTree(const AuxQuadTree* tree);
    void        SetLodLevel(const Vector4f& pos);   //  @8A0B80
    const uint8_t _8A1310(const CameraMatrix* cammat, const int factor); //  @8A1310 (body @8A131C)
    void        CopyOwnerBounds(); //  @89F4D0
    void        SetIsUsed(const bool use);    //  @8A36A0
    void        _8A3320();  //  @8A3320
    const int   GetContactMaterialID(const int a1) const; //  @8A2BE0
    const int   GetContactSurfacePropFields(const int a1) const;    //  @8A2AF0
    const int   GetContactFlags(const int index) const; //  @8A2A80
    Node*       GetRealNode(const int index) const; //  @8A0F40
    Node*       GetContactNode(const int index) const;  //  @8A2A60
    Vector4f*   GetPeerContactPoint(const int index) const; //  @8A2A10
    Vector4f*   GetContactPoint(const int index) const; //  @8A29C0
    Vector4f*   GetContactNormal(Vector4f& outNormal, const int index) const;   //  @8A2840
    int         Contacts() const;   //  @8A0CA0

    //  Contact-record pool.  Records recycle through the @A3DF9C free list
    //  (linked via ProbeContactRecord::m_Next); dead ProbeContactNode shells
    //  recycle through @A3DF98 (linked via ProbeContactNode::_f8).  Both lists
    //  are (re)built over their pool descriptor arrays by
    //  SeedContactRecordPool_8610F0 below.
    static ProbeContactRecord* ContactRecordFreeList;   //  @A3DF9C
    static ProbeContactNode*   DeadContactNodeList;     //  @A3DF98

    //  Pool descriptors (@A12650 dead shells, @A3DFA0 records): base pointer
    //  (+0), live count (+4) and requested count (+8).  The native +0xC flag
    //  word (allocator id in the low byte, 0x100 allocated bit; the record
    //  pool's is initialised to 0x1C300 at static init @9B1810) only drives
    //  the native grow helpers and the atexit frees @9B21A0/@9B21C0, so it is
    //  not reproduced here.
    static ProbeContactNode*   DeadContactNodePoolBase;      //  @A12650
    static int                 DeadContactNodePoolCount;     //  @A12654
    static int                 DeadContactNodePoolRequested; //  @A12658
    static ProbeContactRecord* ContactRecordPoolBase;        //  @A3DFA0
    static int                 ContactRecordPoolCount;       //  @A3DFA4
    static int                 ContactRecordPoolRequested;   //  @A3DFA8

    static void                SeedContactRecordPool_8610F0(int deadCount, int recordCount); //  @8610F0 (thunk @8610E0)

    static ProbeContactRecord* PopContactRecord();                        //  @8C5F00
    static void                PushContactRecord(ProbeContactRecord*);    //  @8C5F20
    static void                SpliceContactRecords(ProbeContactRecord*); //  @8C5F40
    static int                 CountFreeContactRecords();                 //  @8C5520
    void                       ReleaseContactRecords();                   //  @8C5F70
    static void                ReleaseContactNode(ProbeContactNode*);     //  @8C6000
    static ProbeContactNode*   PopDeadContactNode();                      //  @8C54C0
    static void                PushDeadContactNode(ProbeContactNode*);    //  @8C54E0
    static int                 CountDeadContactNodes();                   //  @8C5500
    static bool                IsUnrelatedCandidate(AuxQuadTree* selfTree, AuxQuadTree* candidateTree,
                                                    Node* const* nodes, const int count);    //  @8C5E70
    void                       _8A6360(std::vector<int>& nodes); //  @8A6360 (expanded index append)
    int                        _8A6470(); //  @8A6470 (expanded index count)
    AuxQuadTree*               _8A64B0(int index); //  @8A64B0 (expanded index entry tree)
    static void                _8C5540(ProbeContactNode* node, AuxQuadTree* tree); //  @8C5540
    ProbeContactNode*          _8C55E0(AuxQuadTree* other); //  @8C55E0
    static void                _8C60C0(AuxQuadTree* tree); //  @8C60C0 (clear contact records)

    static AuxQuadTree*    GetForNode(Node* node);    //  @8A0810
};

ASSERT_CLASS_SIZE(AuxQuadTree, 88);

//  Native container-descriptor helpers (words {buffer,count,capacity,flags})
//  and contact-record builders ported with the collision query subsystem.
void                        _8C4DE0(int32_t* container); //  @8C4DE0 (4-byte element grow)
void                        _8C8830(void* dest, const void* src); //  @8C8830 (0xA0 record copy)
void                        _8C8AD0(int32_t* container); //  @8C8AD0 (0xA0 element grow)
void                        _8C8BA0(int32_t* container, int newCount); //  @8C8BA0 (container resize)
void                        _921A90(int32_t* container); //  @921A90 (defrag list grow to capacity)
void                        _892080(int32_t* pairList, const int32_t* pair); //  @892080 (pair append)
void                        _859900(int32_t* container); //  @859900 (container teardown)
void                        _8C5190(uint32_t* holder, CollisionVolumeInfo* surface, bool tagged, int index); //  @8C5190 (slot fill)
void                        _8C5660(ProbeContactRecord* record, const uint8_t* candidate, const uint8_t* other); //  @8C5660 (contact fixup)
void                        _8C6170(const uint8_t* other, const uint32_t* list); //  @8C6170 (record builder)

//  Segment/volume trace (@8C0A80) shared types.
struct TraceLineResult //  @8C0A80 arg3, >= 0x40 bytes
{
    Vector4f            m_ContactPoint;     //  +0x00 (written by @8BF670)
    Vector4f            m_NegNormal;        //  +0x10 (caller-supplied, negated here)
    Vector4f            m_Normal;           //  +0x20 (out: contact-aux, then @8C05E0)
    float               m_TraceDist;        //  +0x30 (t along the segment)
    uint8_t             m_Hit;              //  +0x34
    uint8_t             _pad35[7];          //  +0x35
    void*               m_Volume;           //  +0x3C (native polymorphic volume, vcall slot 3)
};

struct TraceLineMatrixVolume //  @8C0A80 arg4 holder, >= 0x44 bytes
{
    float               m_Matrix[16];       //  +0x00
    void*               m_Volume;           //  +0x40
};

bool                        _8C0A80(const Vector4f* start, const Vector4f* end,
                                    TraceLineResult* result, const TraceLineMatrixVolume* matrixVolumeA,
                                    const float* matrixB); //  @8C0A80 (volume segment test)
void                        _8BE3A0(int slotIndex); //  @8BE3A0 (simplex slot update)
void                        _8BFB70(ProbeContactRecord* record, const float* matrixAFromLocal, const float* matrixAToLocal, const float* matrixBFromLocal, const float* matrixBToLocal); //  @8BFB70 (contact fixup)

//  Shared hull/trace scratch workspace (@A3DE4C); fields beyond the
//  combo weights are owned by @8BE240/@8BE3A0 via byte offsets.
struct CollisionTraceScratch
{
    Vector4f            m_Slots[12];        //  +0x00: 0-3 volA points, 4-7 volB points, 8-11 edges
    uint8_t             _padC0[0x10];       //  +0xC0
    float               m_EdgeLen2[4];      //  +0xD0
    uint8_t             _padDC[4];          //  +0xDC
    uint32_t            m_Mask;             //  +0xE0 active corners (bits 0-3)
    uint8_t             _padE4[0x100];      //  +0xE4..0x1E3
    float               m_ComboWeights[16][4]; //  +0x1E4 indexed by mask
    uint8_t             _pad2E4[0x150];     //  +0x2E4.. (faceValid/facePoints via offsets)
};

extern CollisionTraceScratch* _A3DE4C; //  @A3DE4C