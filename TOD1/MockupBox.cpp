#include "MockupBox.h"
#include "BuiltinType.h"
#include "Mesh.h"
#include "IntegerType.h"
#include "NumberType.h"
#include "StringType.h"
#include "TruthType.h"
#include "Light.h"
#include "GfxInternal.h"
#include "MeshBuffer_Dx9.h"
#include "CollisionList.h"
#include "CollisionBox.h"
#include "CollisionProbe.h"
#include "Probes.h"
#include <cstring>

unsigned int MockupBox::TotalCreated;
MeshBuffer* MockupBox::MeshBufferPtr;
EntityType* tMockupBox;

MockupBox::MockupBox() : Node(NODE_MASK_POSITION | NODE_MASK_QUADTREE)
{
    MESSAGE_CLASS_CREATED(MockupBox);

    m_FrameBuffer = nullptr;
    m_RenderLights = RenderLightsList();
    m_Left = -1.5;
    m_Front = -1.5;
    m_Height = 3;
    m_Right = 1.5;
    m_Back = 1.5;
    m_Opacity = 1;

    TotalCreated++;

    if (!MeshBufferPtr)
    {
        Mesh m(1, 0, 1);

        m.AddVertex(0, { -1, -1, -1 }, (Vector3f)BuiltinType::OutVector, { 0, 0 });
        m.AddVertex(1, { 1, -1, -1 }, (Vector3f)BuiltinType::OutVector, { 1, 0 });
        m.AddVertex(2, { 1, 1, -1 }, (Vector3f)BuiltinType::OutVector, { 1, 1 });
        m.AddVertex(3, { -1, 1, -1 }, (Vector3f)BuiltinType::OutVector, { 0, 1 });
        m.AddVertex(4, { 1, -1, 1 }, (Vector3f)BuiltinType::InVector, { 0, 0 });
        m.AddVertex(5, { -1, -1, 1 }, (Vector3f)BuiltinType::InVector, { 1, 0 });
        m.AddVertex(6, { -1, 1, 1 }, (Vector3f)BuiltinType::InVector, { 1, 1 });
        m.AddVertex(7, { 1, 1, 1 }, (Vector3f)BuiltinType::InVector, { 0, 1 });
        m.AddVertex(8, { -1, -1, 1 }, (Vector3f)BuiltinType::LeftVector, { 0, 0 });
        m.AddVertex(9, { -1, -1, -1 }, (Vector3f)BuiltinType::LeftVector, { 1, 0 });
        m.AddVertex(10, { -1, 1, -1 }, (Vector3f)BuiltinType::LeftVector, { 1, 1 });
        m.AddVertex(11, { -1, 1, 1 }, (Vector3f)BuiltinType::LeftVector, { 0, 1 });
        m.AddVertex(12, { 1, -1, -1 }, (Vector3f)BuiltinType::RightVector, { 0, 0 });
        m.AddVertex(13, { 1, -1, 1 }, (Vector3f)BuiltinType::RightVector, { 1, 0 });
        m.AddVertex(14, { 1, 1, 1 }, (Vector3f)BuiltinType::RightVector, { 1, 1 });
        m.AddVertex(15, { 1, 1, -1 }, (Vector3f)BuiltinType::RightVector, { 0, 1 });
        m.AddVertex(16, { -1, 1, -1 }, (Vector3f)BuiltinType::UpVector, { 0, 0 });
        m.AddVertex(17, { 1, 1, -1 }, (Vector3f)BuiltinType::UpVector, { 1, 0 });
        m.AddVertex(18, { 1, 1, 1 }, (Vector3f)BuiltinType::UpVector, { 1, 1 });
        m.AddVertex(19, { -1, 1, 1 }, (Vector3f)BuiltinType::UpVector, { 0, 1 });
        m.AddVertex(20, { 1, -1, -1 }, (Vector3f)BuiltinType::DownVector, { 0, 0 });
        m.AddVertex(21, { -1, -1, -1 }, (Vector3f)BuiltinType::DownVector, { 1, 0 });
        m.AddVertex(22, { -1, -1, 1 }, (Vector3f)BuiltinType::DownVector, { 1, 1 });
        m.AddVertex(23, { 1, -1, 1 }, (Vector3f)BuiltinType::DownVector, { 0, 1 });

        m.SetVertexIndex(0, 0);
        m.SetVertexIndex(1, 1);
        m.SetVertexIndex(2, 2);
        m.SetVertexIndex(3, 0);
        m.SetVertexIndex(4, 2);
        m.SetVertexIndex(5, 3);
        m.SetVertexIndex(6, 4);
        m.SetVertexIndex(7, 5);
        m.SetVertexIndex(8, 6);
        m.SetVertexIndex(9, 4);
        m.SetVertexIndex(10, 6);
        m.SetVertexIndex(11, 7);
        m.SetVertexIndex(12, 8);
        m.SetVertexIndex(13, 9);
        m.SetVertexIndex(14, 10);
        m.SetVertexIndex(15, 8);
        m.SetVertexIndex(16, 10);
        m.SetVertexIndex(17, 11);
        m.SetVertexIndex(18, 12);
        m.SetVertexIndex(19, 13);
        m.SetVertexIndex(20, 14);
        m.SetVertexIndex(21, 12);
        m.SetVertexIndex(22, 14);
        m.SetVertexIndex(23, 15);
        m.SetVertexIndex(24, 16);
        m.SetVertexIndex(25, 17);
        m.SetVertexIndex(26, 18);
        m.SetVertexIndex(27, 16);
        m.SetVertexIndex(28, 18);
        m.SetVertexIndex(29, 19);
        m.SetVertexIndex(30, 20);
        m.SetVertexIndex(31, 21);
        m.SetVertexIndex(32, 22);
        m.SetVertexIndex(33, 20);
        m.SetVertexIndex(34, 22);
        m.SetVertexIndex(35, 23);

        MeshBufferPtr = new MeshBuffer(&m, 0);
    }

    CalculateDimensions();

    m_Flags.Solid = true;
    m_Flags.BulletProof = true;
    m_Flags.Opaque = true;
    m_Flags.CameraBlock = true;
    m_Flags.Physics = true;

    //  Native @8D0327 allocates the same 20-byte contact-list object as
    //  CollisionBox (@8AEC30): CollBoxList's ctor zeroes the container
    //  and applies the attributable 0x10 flags half.
    field_80 = new CollBoxList;
    m_QuadTree->_8A3810(field_80);

    m_Flags.DynamicallyLit = true;
    m_Flags.StaticallyLit = true;
    m_MetricTextureMode = 0;
    m_MeshBuffer = nullptr;
    m_MetricTextureMultiplier = 1;
}

MockupBox::~MockupBox()
{
    MESSAGE_CLASS_DESTROYED(MockupBox);

    TotalCreated--;

    delete m_FrameBuffer;

    if (!TotalCreated)
        delete MeshBufferPtr;

    delete m_MeshBuffer;
    delete field_80;
}

//  REA: 0x8D0420 (MockupBox::Instantiate). Observed: Node::Instantiate() then a
//  script-subsystem registration. The registration helper has no ported
//  equivalent, so only the base call is reproduced here.
void MockupBox::Instantiate()
{
    // Authored extents are applied after construction. Refresh the bound
    // before Node::Instantiate updates the spatial tree; the MM010 cable
    // otherwise keeps the default three-unit cube's culling sphere.
    CalculateDimensions();
    Node::Instantiate();
}

Vector4f* MockupBox::GetBounds(Vector4f& bounds)
{
    bounds = MeshBufferPtr ? m_Dimensions : Vector4f();
    return &bounds;
}

void MockupBox::Render()
{
    //  @8CE939..@8CE975: skip rendering when the quad tree is gone, its LOD is
    //  past the threshold or the LOD fade (0..255 scaled by 1/255 @9B38E8) is 0.
    if (!m_QuadTree || m_QuadTree->m_Lod >= 6 ||
        ((float)(unsigned char)m_QuadTree->m_LodFade * (1.f / 255.f)) == 0.f)
    {
        //  @8CF65E: release the frame buffer and flag the entity for a refresh.
        delete m_FrameBuffer;
        m_FrameBuffer = nullptr;

        m_Id._3 |= 1u;
        return;
    }

    //  @8CE9AC..@8CEA13: gather the lights for this node. The native code calls
    //  Light::GetGlobalList()->_881CE0(this, m_Dimensions, flags, nullptr); the
    //  lights-list methods are not part of the port yet, so no lights are
    //  gathered and the native return value is assumed to be false.
    const bool hasLights = false;

    //  Bit 3 of the entity id dword (first bit of m_Id._3) marks a dirty box.
    const bool dirty = (m_Id._3 & 1u) != 0;

    TextureAsset* const textureAsset = m_TextureAsset.GetAsset<TextureAsset>();
    Texture* const texture = textureAsset ? (Texture*)ALIGN_4BYTES(textureAsset->m_Texture_1) : nullptr;

    if (m_MetricTextureMode)
    {
        //  @8CE9B7: nothing to do without a pending update or lights.
        if (!dirty && !hasLights)
        {
            if (m_FrameBuffer)
                m_FrameBuffer->_436040(2, 0.f);

            return;
        }

        if (!m_FrameBuffer)
        {
            m_FrameBuffer = new FrameBuffer(0x20, 0x46, 2);
            if (!m_FrameBuffer)
            {
                g_GfxInternal->SetRenderBufferIsEmpty(true);
                return;
            }
        }

        m_FrameBuffer->Reset();

        Light::GetGlobalList()->_880E70(&m_RenderLights, m_FrameBuffer);

        DirectX::XMMATRIX world;
        GetWorldMatrix(world);
        m_FrameBuffer->SubmitSetModelMatrixCommand(world);
        m_FrameBuffer->SubmitSetCurrentTextureCommand(texture, 0);

        //  @8CEA46: submit opacity below the 0.99 threshold (@9B3BE4).
        if (m_Opacity < 0.99f)
            m_FrameBuffer->SubmitSetOpacityCommand(m_Opacity, nullptr);

        m_FrameBuffer->SubmitRenderMeshBufferCommand_1((const MeshBuffer_Dx9*)m_MeshBuffer);

        Light::GetGlobalList()->_880EE0(&m_RenderLights, m_FrameBuffer);

        m_FrameBuffer->_436BF0();
        m_Id._3 &= ~1u;
        m_FrameBuffer->_436040(2, 0.f);
        return;
    }

    //  @8CEAA0: the plain mockup uses the shared unit-cube mesh buffer.
    if (!MeshBufferPtr)
        return;

    if (!dirty && !hasLights)
    {
        if (m_FrameBuffer)
            m_FrameBuffer->_436040(2, 0.f);

        return;
    }

    if (!m_FrameBuffer)
    {
        m_FrameBuffer = new FrameBuffer(0x20, 0x46, 2);
        if (!m_FrameBuffer)
        {
            g_GfxInternal->SetRenderBufferIsEmpty(true);
            return;
        }
    }

    m_FrameBuffer->Reset();

    Light::GetGlobalList()->_880E70(&m_RenderLights, m_FrameBuffer);

    {
        // Scale the shared [-1,1] cube to the authored box extents, then
        // place it in the scene. A static cable has no CollisionInfo owner
        // but still needs its own matrix; inheriting a previous draw's
        // matrix rendered neither its thickness nor its 198-unit length.
        using namespace DirectX;
        DirectX::XMMATRIX world;
        GetWorldMatrix(world);
        XMMATRIX box = XMMatrixScaling((m_Right - m_Left) * .5f, m_Height * .5f,
                                      (m_Back - m_Front) * .5f) *
                       XMMatrixTranslation((m_Left + m_Right) * .5f, m_Height * .5f,
                                           (m_Front + m_Back) * .5f) * world;
        m_FrameBuffer->SubmitSetModelMatrixCommand(box);
    }

    //  @8CF617: bind the texture and opacity for the shared mesh.
    m_FrameBuffer->SubmitSetCurrentTextureCommand(texture, 0);

    if (m_Opacity < 0.99f)
        m_FrameBuffer->SubmitSetOpacityCommand(m_Opacity, nullptr);

    //  @8CF647 tail-jumps to @834F99 (outside the dumped range). The known
    //  continuation flushes the light list (@880EE0), commits the frame buffer
    //  and selects the final layer; the shared mesh is submitted before it.
    m_FrameBuffer->SubmitRenderMeshBufferCommand(MeshBufferPtr, m_Opacity);
    // Balance the lighting setup just like the metric-texture branch;
    // otherwise later models and the player inherit this box's light state.
    Light::GetGlobalList()->_880EE0(&m_RenderLights, m_FrameBuffer);
    m_FrameBuffer->_436BF0();
    m_Id._3 &= ~1u;
    m_FrameBuffer->_436040(2, 0.f);
}

namespace
{
    //  ---------------------------------------------------------------------
    //  Collision-shape world bounds query, native @883400 (@883400-@883C7C,
    //  ret 0x10, no branches). It is the shared core of the four
    //  ProcessCollision bodies (MockupBox @8CF6A0, CollisionBox @8AEA60,
    //  CollisionSphere @8C4600 and the node form at @888890) through
    //  @88AA00 -> @88A3C0.
    //
    //  ECX is one tagged collision shape (the tag is stripped by @88AA00;
    //  the object's vtable slot 3, +0x0C, is the hull support function --
    //  confirmed by SphereProbe's slot 3 @8C8C40 reading the IProbe fields
    //  +0x14 direction, +0x28 centre and +0x34 radius). Stack arguments are
    //  the world matrix, the transposed world matrix and two Vector4f
    //  outputs.
    //
    //  The body issues six support queries along the +/- of each column of
    //  the transposed matrix plus its row 3, transforms every support point
    //  through the world matrix and keeps, per axis, the negative-direction
    //  result as the minimum corner component and the positive-direction
    //  result as the maximum corner component. Reconstructed from the
    //  instruction stream (the Ghidra pseudocode loses the six calls'
    //  argument/result pairing).
    //  ---------------------------------------------------------------------
    Vector4f TransformPoint(const Vector4f& point, const float* matrix)
    {
        //  Row-vector form used natively: out = point * matrix.
        return Vector4f(
            matrix[0] * point.x + matrix[4] * point.y + matrix[8] * point.z + matrix[12],
            matrix[1] * point.x + matrix[5] * point.y + matrix[9] * point.z + matrix[13],
            matrix[2] * point.x + matrix[6] * point.y + matrix[10] * point.z + matrix[14],
            point.a);
    }

    float GetComponent(const Vector4f& vec, const int index)
    {
        return index == 0 ? vec.x : (index == 1 ? vec.y : vec.z);
    }

    void SetComponent(Vector4f& vec, const int index, const float value)
    {
        if (index == 0)
            vec.x = value;
        else if (index == 1)
            vec.y = value;
        else
            vec.z = value;
    }

    void QueryShapeWorldBounds(IProbe* shape, const float* worldMatrix, const float* transposedMatrix,
                               Vector4f& outMinCorner, Vector4f& outMaxCorner)
    {
        outMinCorner = Vector4f();
        outMaxCorner = Vector4f();

        for (int axis = 0; axis < 3; ++axis)
        {
            //  Direction = transposed column `axis` + transposed row 3.
            Vector4f direction;
            direction.x = transposedMatrix[axis * 4 + 0] + transposedMatrix[12];
            direction.y = transposedMatrix[axis * 4 + 1] + transposedMatrix[13];
            direction.z = transposedMatrix[axis * 4 + 2] + transposedMatrix[14];
            direction.a = 0.f;

            //  +axis: maximum corner. The out buffer is seeded with the
            //  direction because the port's IProbe support overrides are
            //  still base stubs (a stub returns its out buffer untouched).
            Vector4f support = direction;
            if (shape) //  port guard: the native dispatch would fault on a null entry
                shape->stub4(&support, &direction);
            SetComponent(outMaxCorner, axis, GetComponent(TransformPoint(support, worldMatrix), axis));

            //  -axis: minimum corner.
            direction.x = -direction.x;
            direction.y = -direction.y;
            direction.z = -direction.z;
            support = direction;
            if (shape)
                shape->stub4(&support, &direction);
            SetComponent(outMinCorner, axis, GetComponent(TransformPoint(support, worldMatrix), axis));
        }
    }

    //  ---------------------------------------------------------------------
    //  Per-shape corner expansion, native @88A3C0 (@88A3C0-@88AA37, ret 0xC).
    //  Calls @883400 for the shape's two opposite world-space AABB corners,
    //  derives the centre and half extents and appends all eight corners to
    //  the output descriptor.
    //
    //  The output descriptor is the native {data, count, capacity, flags}
    //  container. The port uses std::vector<Vector4f>; the native growth
    //  (@8FC8C0, capacity = newCount + newCount/2, allocator id from the
    //  flags low byte) only affects allocation, not the stored contents, so
    //  the observable result is identical.
    //
    //  Corner order and w: the native order below is reproduced exactly.
    //  Every corner copies w from the minimum corner, which @883400 never
    //  writes -- natively it is indeterminate stack content. The port
    //  zero-initialises both corners, so w is 0 here; ProcessCollision only
    //  reads xyz.
    //  ---------------------------------------------------------------------
    void AppendShapeCorners(IProbe* shape, const float* worldMatrix, const float* transposedMatrix,
                            std::vector<Vector4f>& out)
    {
        Vector4f minCorner;
        Vector4f maxCorner;
        QueryShapeWorldBounds(shape, worldMatrix, transposedMatrix, minCorner, maxCorner);

        const float w = minCorner.a;

        const float centreX = (maxCorner.x + minCorner.x) * 0.5f;
        const float centreY = (minCorner.y + maxCorner.y) * 0.5f;
        const float centreZ = (maxCorner.z + minCorner.z) * 0.5f;

        const float halfX = (maxCorner.x - minCorner.x) * 0.5f;
        const float halfY = (maxCorner.y - minCorner.y) * 0.5f;
        const float halfZ = (maxCorner.z - minCorner.z) * 0.5f;

        out.push_back(Vector4f(centreX + halfX, centreY + halfY, centreZ + halfZ, w));
        out.push_back(Vector4f(centreX - halfX, centreY - halfY, centreZ - halfZ, w));
        out.push_back(Vector4f(centreX + halfX, centreY + halfY, centreZ - halfZ, w));
        out.push_back(Vector4f(centreX - halfX, centreY - halfY, centreZ + halfZ, w));
        out.push_back(Vector4f(centreX - halfX, centreY + halfY, centreZ + halfZ, w));
        out.push_back(Vector4f(centreX + halfX, centreY - halfY, centreZ - halfZ, w));
        out.push_back(Vector4f(centreX - halfX, centreY + halfY, centreZ - halfZ, w));
        out.push_back(Vector4f(centreX + halfX, centreY - halfY, centreZ + halfZ, w));
    }
}

char MockupBox::ProcessCollision(int minBoundsPtr, int maxBoundsPtr)
{
    //  REA: 0x8CF6A0 (MockupBox::ProcessCollision). The node's aux quad tree
    //  owns a shape list at +0x38 (CollBoxList, installed by the ctor through
    //  @8A3810). The world matrix is built (@4842C0), a transposed copy with
    //  row 3 xyz cleared is made (@4687D0 + the @9B7084 zero vector), and the
    //  shape list is queried (@88AA00) into an eight-entry output buffer.
    //  Every produced corner expands the first accumulator with the
    //  component-wise minimum and the second with the maximum (xyz only,
    //  native comiss/ternary order preserved below). Returns 1 when the query
    //  produced at least one entry, 0 otherwise.
    if (!m_QuadTree)
        return 0;

    DirectX::XMMATRIX worldMatrix;
    GetWorldMatrix(worldMatrix);

    float world[16];
    memcpy(world, &worldMatrix, sizeof(world));

    //  @4687D0: transpose the world matrix (@4684E0) into a local basis
    //  matrix, then overwrite row 3 xyz with BuiltinType::ZeroVector (@9B7084)
    //  while keeping the transposed w = 1.
    BasisMatrix34 transposed;
    memcpy(&transposed, world, sizeof(world));
    TransposeBasisMatrix34(transposed);
    transposed.m_Rows[3].x = 0.f;
    transposed.m_Rows[3].y = 0.f;
    transposed.m_Rows[3].z = 0.f;

    float* const minBounds = (float*)minBoundsPtr;
    float* const maxBounds = (float*)maxBoundsPtr;
    if (!minBounds || !maxBounds)
        return 0;

    //  @88AA00: walk the tagged shape entries of CollBoxList::field_0 and
    //  append each shape's eight world-space corners.
    std::vector<Vector4f> entries;
    entries.reserve(8); //  the native caller's stack buffer holds eight vec4s

    CollBoxList* const shapeList = (CollBoxList*)m_QuadTree->field_38;
    if (!shapeList)
        return 0; //  port guard: the native body dereferences the list unchecked

    for (size_t i = 0; i < shapeList->field_0.size(); ++i)
    {
        IProbe* const shape = (IProbe*)(shapeList->field_0[i] & ~3);
        AppendShapeCorners(shape, world, &transposed.m_Rows[0].x, entries);
    }

    if (entries.empty())
        return 0;

    for (size_t i = 0; i < entries.size(); ++i)
    {
        const Vector4f& corner = entries[i];

        minBounds[0] = (corner.x > minBounds[0]) ? minBounds[0] : corner.x;
        minBounds[1] = (corner.y > minBounds[1]) ? minBounds[1] : corner.y;
        minBounds[2] = (corner.z > minBounds[2]) ? minBounds[2] : corner.z;

        maxBounds[0] = (maxBounds[0] > corner.x) ? maxBounds[0] : corner.x;
        maxBounds[1] = (maxBounds[1] > corner.y) ? maxBounds[1] : corner.y;
        maxBounds[2] = (maxBounds[2] > corner.z) ? maxBounds[2] : corner.z;
    }

    return 1;
}

namespace
{
    //  @40BD00: ray/triangle intersection. Edges are taken from v0, the
    //  determinant is only accepted when non-positive (the native `<= 0`
    //  test, i.e. back-facing/degenerate cases), and barycentrics are
    //  bounded to the triangle. Returns the ray parameter of the hit, or
    //  -1 when the ray misses.
    float IntersectRayTriangle(const float* point, const float* dir,
                               const float* v0, const float* v1, const float* v2)
    {
        const float e1x = v1[0] - v0[0], e1y = v1[1] - v0[1], e1z = v1[2] - v0[2];
        const float e2x = v2[0] - v0[0], e2y = v2[1] - v0[1], e2z = v2[2] - v0[2];

        const float pvx = e2z * dir[1] - dir[2] * e2y;
        const float pvy = dir[2] * e2x - dir[0] * e2z;
        const float pvz = dir[0] * e2y - e2x * dir[1];

        float det = pvz * e1z + pvy * e1y + pvx * e1x;
        if (!(det <= 0.f))
            return -1.f;
        det = 1.f / det;

        const float tx = point[0] - v0[0], ty = point[1] - v0[1], tz = point[2] - v0[2];
        const float u = (tz * pvz + ty * pvy + tx * pvx) * det;
        if (!(u >= 0.f && u <= 1.f))
            return -1.f;

        const float qx = ty * e1z - tz * e1y;
        const float qy = tz * e1x - e1z * tx;
        const float qz = e1y * tx - ty * e1x;

        const float v = (dir[0] * qx + dir[2] * qz + qy * dir[1]) * det;
        if (!(v >= 0.f && u + v <= 1.f))
            return -1.f;

        return (float)(((double)qx * e2x + (double)qz * e2z + (double)qy * e2y) * det);
    }
}

float MockupBox::_8F8650(int pointPtr, int directionPtr)
{
    //  REA: 0x8CE380 (MockupBox::_8F8650). Purpose: ray-casts against the
    //  box, building its eight corners from the extents at +0x50..+0x60
    //  (x: m_Left/m_Right, y: 0/m_Height, z: m_Front/m_Back), converting
    //  each through ConvertToWorldSpace (@88BDE0) and keeping the nearest
    //  ray/triangle hit (@40BD00) over the twelve box triangles. Returns
    //  -1 (the @9B3364 seed) when nothing is hit.
    const float* const point = (const float*)pointPtr;
    const float* const dir = (const float*)directionPtr;

    const float xs[2] = { m_Left, m_Right };
    const float ys[2] = { 0.f, m_Height };
    const float zs[2] = { m_Front, m_Back };

    Vector4f corner[8];
    for (int i = 0; i < 8; ++i)
    {
        const Vector4f local = { xs[i & 1], ys[(i >> 1) & 1], zs[(i >> 2) & 1], 0.f };
        ConvertToWorldSpace(corner[i], local);
    }

    //  Corner indices: 0=(L,0,F) 1=(R,0,F) 2=(L,H,F) 3=(R,H,F)
    //                  4=(L,0,B) 5=(R,0,B) 6=(L,H,B) 7=(R,H,B)
    static const int triangles[12][3] =
    {
        { 0, 1, 3 }, { 0, 3, 2 },     //  front (z = m_Front)
        { 1, 5, 7 }, { 1, 7, 3 },     //  right
        { 5, 4, 6 }, { 5, 6, 7 },     //  back
        { 4, 0, 2 }, { 4, 2, 6 },     //  left
        { 4, 5, 1 }, { 4, 1, 0 },     //  bottom
        { 2, 3, 7 }, { 2, 7, 6 },     //  top
    };

    float nearest = -1.f;
    for (int i = 0; i < 12; ++i)
    {
        const float t = IntersectRayTriangle(point, dir,
            &corner[triangles[i][0]].x, &corner[triangles[i][1]].x, &corner[triangles[i][2]].x);
        if (t >= 0.f && (t < nearest || nearest < 0.f))
            nearest = t;
    }
    return nearest;
}

void MockupBox::DestroyFrameBuffers()
{
    delete m_FrameBuffer;

    m_Id._3 = 1;
}

void MockupBox::nullsub_3(int)
{
    //  REA: 0x8D1670 (MockupBox::nullsub_3). Observed: linear scan comparing the
    //  pointed-at count/entries against +0x64; the scan has no side effects in
    //  the ported layout (no +0x64 member), so this remains a no-op.
}

const float MockupBox::GetLeft() const
{
    return m_Left;
}

void MockupBox::SetLeft(const float left)
{
    m_Left = left;

    TryInstantiate();
}

const float MockupBox::GetRight() const
{
    return m_Right;
}

void MockupBox::SetRight(const float right)
{
    m_Right = right;

    TryInstantiate();
}

const float MockupBox::GetFront() const
{
    return m_Front;
}

void MockupBox::SetFront(const float front)
{
    m_Front = front;

    TryInstantiate();
}

const float MockupBox::GetBack() const
{
    return m_Back;
}

void MockupBox::SetBack(const float back)
{
    m_Back = back;

    TryInstantiate();
}

const float MockupBox::GetHeight() const
{
    return m_Height;
}

void MockupBox::SetHeight(const float height)
{
    m_Height = height;

    TryInstantiate();
}

const char* MockupBox::GetTexture() const
{
    return m_TextureAsset.m_AssetPtr ? m_TextureAsset.m_AssetPtr->GetName() : nullptr;
}

void MockupBox::SetTexture(const char* const texturename)
{
    m_TextureAsset = AssetLoader(texturename);

    TryInstantiate();
}

const float MockupBox::GetOpacity() const
{
    return m_Opacity;
}

void MockupBox::SetOpacity(const float opacity)
{
    m_Opacity = opacity;

    m_Id._3 = true;
}

const int MockupBox::GetCollisionFlags() const
{
    return *(int*)&m_Flags;
}

void MockupBox::SetCollisionFlags(const int flags)
{
    *(char*)&m_Flags = (char)flags;

    Instantiate();
}

const bool MockupBox::GetMetricTextureMode() const
{
    return m_MetricTextureMode;
}

void MockupBox::SetMetricTextureMode(const bool enabled)
{
    m_MetricTextureMode;

    TryInstantiate();
}

const float MockupBox::GetMetricTextureMultiplier() const
{
    return m_MetricTextureMultiplier;
}

void MockupBox::SetMetricTextureMultiplier(const float mult)
{
    m_MetricTextureMultiplier = mult;

    TryInstantiate();
}

const bool MockupBox::IsDynamicallyLit() const
{
    return m_Flags.DynamicallyLit;
}

void MockupBox::SetDynamicallyLit(const bool lit)
{
    if (m_Flags.DynamicallyLit != lit)
        m_Id._3 = true;

    m_Id._3 = 8;

    m_Flags.DynamicallyLit = lit;
    Light::GetGlobalList()->m_StaticLightsTotal++;
}

const bool MockupBox::IsStaticallyLit() const
{
    return m_Flags.StaticallyLit;
}

void MockupBox::SetStaticallyLit(const bool lit)
{
    if (m_Flags.StaticallyLit != lit)
        m_Id._3 = true;

    m_Id._3 = 8;

    m_Flags.StaticallyLit = lit;
    Light::GetGlobalList()->m_StaticLightsTotal++;
}

void MockupBox::Register()
{
    tMockupBox = new EntityType("MockupBox");
    tMockupBox->InheritFrom(tNode);
    tMockupBox->SetCreator((CREATOR)Create);

    tMockupBox->RegisterProperty(tNUMBER, "left", (EntityGetterFunction)&GetLeft, (EntitySetterFunction)&SetLeft, "control=slider|min=-10|max=0|step=0.1");
    tMockupBox->RegisterProperty(tNUMBER, "right", (EntityGetterFunction)&GetRight, (EntitySetterFunction)&SetRight, "control=slider|min=0|max=10|step=0.1");
    tMockupBox->RegisterProperty(tNUMBER, "front", (EntityGetterFunction)&GetFront, (EntitySetterFunction)&SetFront, "control=slider|min=-10|max=0|step=0.1");
    tMockupBox->RegisterProperty(tNUMBER, "back", (EntityGetterFunction)&GetBack, (EntitySetterFunction)&SetBack, "control=slider|min=0|max=10|step=0.1");
    tMockupBox->RegisterProperty(tNUMBER, "height", (EntityGetterFunction)&GetHeight, (EntitySetterFunction)&SetHeight, "control=slider|min=0|max=10|step=0.1");
    tMockupBox->RegisterProperty(tSTRING, "texture", (EntityGetterFunction)&GetTexture, (EntitySetterFunction)&SetTexture, "control=resource|type=*.bmp;*.tga");
    tMockupBox->RegisterProperty(tNUMBER, "opacity", (EntityGetterFunction)&GetOpacity, (EntitySetterFunction)&SetOpacity, "control=slider|min=0|max=1");
    tMockupBox->RegisterProperty(tINTEGER, "CollisionFlags", (EntityGetterFunction)&GetCollisionFlags, (EntitySetterFunction)&SetCollisionFlags, "control=flags|flag0=Solid|flag1=BulletProof|flag2=Opaque|flag3=CameraBlock|flag4=Trigger|flag5=NavigationBlock|flag6=Physics|flag7=Activate triggers");
    tMockupBox->RegisterProperty(tTRUTH, "metrictexturemode", (EntityGetterFunction)&GetMetricTextureMode, (EntitySetterFunction)&SetMetricTextureMode, "control=truth");
    tMockupBox->RegisterProperty(tNUMBER, "metrictexturemultiplier", (EntityGetterFunction)&GetMetricTextureMultiplier, (EntitySetterFunction)&SetMetricTextureMultiplier, "control=slider|min=0|max=10|step=0.1");
    tMockupBox->RegisterProperty(tTRUTH, "dynamically_lit", (EntityGetterFunction)&IsDynamicallyLit, (EntitySetterFunction)&SetDynamicallyLit, "control=truth|name=");
    tMockupBox->RegisterProperty(tTRUTH, "statically_lit", (EntityGetterFunction)&IsStaticallyLit, (EntitySetterFunction)&SetStaticallyLit, "control=truth|name=");

    tMockupBox->PropagateProperties();
}

void MockupBox::CalculateDimensions()
{
    const float hfrbk = (m_Front + m_Back) * 0.5f;
    const float hheig = m_Height * 0.5f;
    const float hlfrt = (m_Right + m_Left) * 0.5f;
    const float sq = sqrtf(
        (m_Back - hfrbk) * (m_Back - hfrbk) +
        (m_Height - hheig) * (m_Height - hheig) +
        (m_Left - hlfrt) * (m_Left - hlfrt)
    );

    m_Dimensions = { hlfrt, hheig, hfrbk, sq };
}

MockupBox* MockupBox::Create(AllocatorIndex)
{
    return new MockupBox;
}
