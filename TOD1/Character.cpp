#include "Character.h"
#include "AnimLayer.h"
#include "StringType.h"
#include "TruthType.h"
#include "NumberType.h"
#include "IntegerType.h"
#include "VectorType.h"
#include "BuiltinType.h"
#include "SkinnedMeshBuffer.h"
#include "PhysSystem.h"
#include "Model.h"
#include "Bone.h"
#include "Scene.h"
#include "GfxInternal.h"
#include "LogDump.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>

#ifdef PLATFORM_LINUX
#include "LocomotionClip.h"
#include "MissionMotion.h"
#include "AnimationAsset.h"
#include <unordered_map>

namespace
{
    struct Movement
    {
        float x, z, blend, walk, crouch, air;
        int frame;
    };
    std::unordered_map<const Character*, Movement> movement;

    // Interpolate a looping pair of authored frames at the clip's own rate.
    struct Cycle
    {
        const LocomotionClip::Frame &a, &b;
        float fraction;

        // Sample a local joint, retaining its bind rotation on missing tracks.
        DirectX::XMVECTOR Rotation(int bone, DirectX::FXMVECTOR bind) const
        {
            using namespace DirectX;
            const auto q = XMLoadFloat4(&a.rotation[bone]);
            const auto next = XMLoadFloat4(&b.rotation[bone]);
            if (XMVectorGetX(XMVector4LengthSq(q)) < .9f ||
                XMVectorGetX(XMVector4LengthSq(next)) < .9f)
                return bind;
            return XMQuaternionSlerp(XMQuaternionNormalize(q), XMQuaternionNormalize(next), fraction);
        }

        // Keep the hip motion in sync with the interpolated leg rotations.
        float Height() const { return a.hipHeight + fraction * (b.hipHeight - a.hipHeight); }
    };

    // The final frame repeats the first in the locomotion cycles.
    Cycle SampleCycle(const LocomotionClip& clip)
    {
        const auto& frames = clip.frames;
        const float time = std::fmod(static_cast<unsigned>(Scene::RealTimeMs) * .001f * clip.fps,
                                     float(std::max<size_t>(1, frames.size() - 1)));
        const size_t index = static_cast<size_t>(time);
        return {frames[index], frames[(index + 1) % frames.size()], time - index};
    }

    // Submit the pose sampled by the character's scripted animation layers.
    // The attachment locals contain ForceAnimationUpdate_Impl's results;
    // convert them from the model's bind pose to the skinning palette before
    // drawing. Authored actions such as wire_glide must supersede locomotion.
    bool SubmitLayerPose(Character* actor, const ModelAsset& model,
                         const std::vector<Node*>& attachments, FrameBuffer& fb)
    {
        using namespace DirectX;
        const auto& pivots = model.m_PivotsList;
        if (attachments.size() != pivots.size() || pivots.empty())
            return false;
        bool bound = false;
        for (Node* child = actor->m_FirstChild; child; child = child->m_NextSibling)
        {
            if (!Node::IsLiveRegisteredNode(child))
                return false;
            if (child->m_ScriptEntity && EntityType::IsParentOf(tAnimLayer, child))
            {
                const auto* layer = static_cast<AnimLayer*>(child);
                bound |= layer->GetWeight() > 0.f && layer->GetTargetAnimNode();
            }
        }
        if (!bound)
            return false;

        std::vector<XMMATRIX> bind(pivots.size()), pose(pivots.size());
        for (size_t i = 0; i < pivots.size(); ++i)
        {
            const auto& pivot = pivots[i];
            if (!Node::IsLiveRegisteredNode(attachments[i]) ||
                !attachments[i]->m_Position || pivot.m_ParentIndex >= int(i))
                return false;
            const auto& q = pivot.m_Orientation;
            const auto& p = pivot.m_Position;
            bind[i] = XMMatrixTranspose(XMMatrixRotationQuaternion(XMVectorSet(q.w, q.x, q.y, q.z)));
            bind[i].r[3] = XMVectorSet(p.x, p.y, p.z, 1.f);
            const NodeMatrix& local = *attachments[i]->m_Position;
            const auto& rotation = local.m_Orientation;
            pose[i] = XMMatrixTranspose(XMMatrixRotationQuaternion(
                XMVectorSet(rotation.w, rotation.x, rotation.y, rotation.z)));
            pose[i].r[3] = XMVectorSet(local.m_Position.x, local.m_Position.y, local.m_Position.z, 1.f);
            if (pivot.m_ParentIndex >= 0)
            {
                bind[i] *= bind[pivot.m_ParentIndex];
                pose[i] *= pose[pivot.m_ParentIndex];
            }
        }
        fb.SubmitStartCharacterRenderCommand();
        for (size_t i = 0; i < pivots.size(); ++i)
        {
            XMMATRIX delta = XMMatrixInverse(nullptr, bind[i]) * pose[i];
            fb.SubmitSetBoneMatrixCommand(i, delta);
        }
        return true;
    }

    // Drive compatible bipeds until the script animation layers produce a
    // palette. Scene owns horizontal motion, including teleports at spawn.
    bool SubmitLocomotion(Character* actor, ModelAsset& model, const DirectX::XMMATRIX& world,
                          FrameBuffer& fb)
    {
        using namespace DirectX;
        const auto& pivots = model.m_PivotsList;
        if (pivots.size() < 3 || pivots.size() > 256 || !pivots[1].m_Name ||
            strcmp(pivots[1].m_Name, "Bip") || LocomotionClip::Get(LocomotionClip::Idle).frames.empty() ||
            LocomotionClip::Get(LocomotionClip::Run).frames.empty())
            return false;
        for (size_t i = 0; i < pivots.size(); ++i)
            if (pivots[i].m_ParentIndex >= int(i))
                return false;

        const float x = XMVectorGetX(world.r[3]), z = XMVectorGetZ(world.r[3]);
        const bool player = missionMotion.player && actor->GetParent() == missionMotion.player;
        auto& state = movement.try_emplace(actor, Movement{x, z, 0, 0, 0, 0, Scene::NewFrameNumber}).first->second;
        if (state.frame != Scene::NewFrameNumber)
        {
            const float distance = std::hypot(x - state.x, z - state.z);
            const float dt = Scene::RealTimePassed;
            const float target = distance > dt * .2f && distance < dt * 12.f ? 1.f : 0.f;
            const float t = std::clamp(dt * 12.f, 0.f, 1.f);
            state.blend += (target - state.blend) * t;
            state.walk += (float(player && (missionMotion.walking || missionMotion.crouched)) - state.walk) * t;
            state.crouch += (float(player && missionMotion.crouched) - state.crouch) * t;
            state.air += (float(player && missionMotion.airborne) - state.air) * t;
            state.x = x;
            state.z = z;
            state.frame = Scene::NewFrameNumber;
        }
        using Clip = LocomotionClip;
        const auto idle = SampleCycle(Clip::Get(Clip::Idle));
        const auto run = SampleCycle(Clip::Get(Clip::Run));
        const auto sample = [&](Clip::Action action, Cycle fallback) {
            const auto& clip = Clip::Get(action);
            return clip.frames.empty() ? fallback : SampleCycle(clip);
        };
        const auto walk = sample(Clip::Walk, run);
        const auto crouch = sample(Clip::Crouch, idle);
        const auto jump = sample(state.blend > .5f ? Clip::RunningJump : Clip::Jump, idle);
        const auto mix = [](float a, float b, float t) { return a + t * (b - a); };
        const float stride = mix(run.Height(), walk.Height(), state.walk);
        const float hips = mix(mix(mix(idle.Height(), stride, state.blend), crouch.Height(), state.crouch),
                               jump.Height(), state.air);
        std::vector<XMMATRIX> bind(pivots.size()), pose(pivots.size());
        fb.SubmitStartCharacterRenderCommand();
        for (size_t i = 0; i < pivots.size(); ++i)
        {
            const auto& pivot = pivots[i];
            const auto& q = pivot.m_Orientation;
            const auto rotation = XMVectorSet(q.w, q.x, q.y, q.z);
            const auto& p = pivot.m_Position;
            bind[i] = XMMatrixTranspose(XMMatrixRotationQuaternion(rotation));
            bind[i].r[3] = XMVectorSet(p.x, p.y, p.z, 1.f);
            pose[i] = bind[i];
            const int bone = AnimationAsset::BoneIndexByName(pivot.m_Name);
            if (bone > 0)
            {
                auto gait = run.Rotation(bone, rotation);
                if (state.walk > 0)
                    gait = XMQuaternionSlerp(gait, walk.Rotation(bone, rotation), state.walk);
                auto animated = XMQuaternionSlerp(idle.Rotation(bone, rotation), gait, state.blend);
                if (state.crouch > 0)
                {
                    // Only a stationary crouch is authored. Preserve some
                    // of the walk cycle in the leg joints while moving low.
                    const float weight = bone >= 41 ? state.crouch * (1.f - .3f * state.blend) : state.crouch;
                    animated = XMQuaternionSlerp(animated, crouch.Rotation(bone, rotation), weight);
                }
                if (state.air > 0)
                    animated = XMQuaternionSlerp(animated, jump.Rotation(bone, rotation), state.air);
                pose[i] = XMMatrixTranspose(XMMatrixRotationQuaternion(animated));
                pose[i].r[3] = bind[i].r[3];
                if (bone == 1)
                    pose[i].r[3] = XMVectorSetY(pose[i].r[3], hips);
            }
            const int parent = pivot.m_ParentIndex;
            if (parent >= 0)
            {
                bind[i] *= bind[parent];
                pose[i] *= pose[parent];
            }
            auto delta = XMMatrixInverse(nullptr, bind[i]) * pose[i];
            fb.SubmitSetBoneMatrixCommand(i, delta);
        }
        return true;
    }
}
#endif

namespace
{
    //  Port-side validity check for a ModelAsset side-table pivot
    //  vector. Assets instantiated by record-cast over .main block
    //  buffers have record words where the std::vector fields sit:
    //  size() then yields a huge garbage count and indexing it crashes
    //  (observed in Character::GetTextureSetSize during the
    //  CharacterPlayerControlled fragment apply). Only
    //  placeholder-constructed ModelAssets carry real vectors.
    bool ModelPivotListValid(const std::vector<ModelAsset::Mesh>& pivots)
    {
        return pivots.size() <= 8192;
    }

    //  Walks an entity-type chain looking for 'base' (same pattern as the one
    //  used in AnimLayer.cpp).
    EntityType* FindBaseType(EntityType* type, EntityType* base)
    {
        while (type && type != base)
            type = type->Parent;

        return type;
    }

    //  ---- Helpers shared by InitPhysicsSystems (@908490) and UpdateAnimation
    //  (@90B3F0) ---------------------------------------------------------
    //
    //  Several native helpers these two methods call are SecuROM import
    //  thunks whose bodies cannot be recovered statically. Each substitution
    //  made by the port is called out next to the helper it replaces.

    //  Row-vector point transform, matching the inline SSE of the native
    //  character code: x' = x*m00 + y*m10 + z*m20 + m30 (w is kept as-is).
    Vector4f TransformPoint(const DirectX::XMMATRIX& matrix, const Vector4f& point)
    {
        return Vector4f(
            point.x * XMMatrixComp(matrix, 0, 0) + point.y * XMMatrixComp(matrix, 1, 0) + point.z * XMMatrixComp(matrix, 2, 0) + XMMatrixComp(matrix, 3, 0),
            point.x * XMMatrixComp(matrix, 0, 1) + point.y * XMMatrixComp(matrix, 1, 1) + point.z * XMMatrixComp(matrix, 2, 1) + XMMatrixComp(matrix, 3, 1),
            point.x * XMMatrixComp(matrix, 0, 2) + point.y * XMMatrixComp(matrix, 1, 2) + point.z * XMMatrixComp(matrix, 2, 2) + XMMatrixComp(matrix, 3, 2),
            point.a);
    }

    DirectX::XMMATRIX LoadMatrix(const D3DMATRIX& matrix)
    {
        return DirectX::XMLoadFloat4x4(reinterpret_cast<const DirectX::XMFLOAT4X4*>(&matrix));
    }

    void StoreMatrix(D3DMATRIX& matrix, const DirectX::XMMATRIX& value)
    {
        DirectX::XMStoreFloat4x4(reinterpret_cast<DirectX::XMFLOAT4X4*>(&matrix), value);
    }

    float DistanceBetween(const Vector4f& a, const Vector4f& b)
    {
        const float dx = a.x - b.x;
        const float dy = a.y - b.y;
        const float dz = a.z - b.z;
        return sqrtf(dx * dx + dy * dy + dz * dz);
    }

    int FloatToBits(const float value)
    {
        int bits;
        memcpy(&bits, &value, sizeof(bits));
        return bits;
    }

    //  @46BD70: shortest-arc quaternion rotating 'from' onto 'to'. The native
    //  code keeps quaternions as (x, y, z, w); Orientation stores (w, x, y, z).
    Orientation QuatFromTo(const Vector4f& from, const Vector4f& to)
    {
        const float axisX = from.y * to.z - from.z * to.y;
        const float axisY = from.z * to.x - from.x * to.z;
        const float axisZ = from.x * to.y - from.y * to.x;
        const float axisLength = sqrtf(axisX * axisX + axisY * axisY + axisZ * axisZ);

        if (axisLength <= 0.00001f)
            return Orientation(1.f, 0.f, 0.f, 0.f);

        const float fromLength = sqrtf(from.x * from.x + from.y * from.y + from.z * from.z);
        const float toLength = sqrtf(to.x * to.x + to.y * to.y + to.z * to.z);
        float cosine = (from.x * to.x + from.y * to.y + from.z * to.z) / (fromLength * toLength);
        if (cosine < -1.f)
            cosine = -1.f;
        else if (cosine > 1.f)
            cosine = 1.f;

        const float halfAngle = acosf(cosine) * 0.5f;
        const float sine = sinf(halfAngle) / axisLength;
        return Orientation(cosf(halfAngle), axisX * sine, axisY * sine, axisZ * sine);
    }

    //  Quaternion product in Orientation's (w, x, y, z) layout.
    Orientation QuatMultiply(const Orientation& lhs, const Orientation& rhs)
    {
        return Orientation(
            lhs.w * rhs.w - lhs.x * rhs.x - lhs.y * rhs.y - lhs.z * rhs.z,
            lhs.w * rhs.x + rhs.w * lhs.x + lhs.y * rhs.z - lhs.z * rhs.y,
            lhs.w * rhs.y + rhs.w * lhs.y + lhs.z * rhs.x - lhs.x * rhs.z,
            lhs.w * rhs.z + rhs.w * lhs.z + lhs.x * rhs.y - lhs.y * rhs.x);
    }

    Orientation QuatNormalize(const Orientation& value)
    {
        const float length = sqrtf(value.w * value.w + value.x * value.x + value.y * value.y + value.z * value.z);
        if (length == 0.f)
            return Orientation(1.f, 0.f, 0.f, 0.f);

        const float invLength = 1.f / length;
        return Orientation(value.w * invLength, value.x * invLength, value.y * invLength, value.z * invLength);
    }

    //  @92FFB0: store a vertex position after transforming it with the cloth
    //  node's world matrix, then mirror the untransformed position into every
    //  pinned entry that references the same vertex.
    void SetPhysVertexPos(PhysSystem* const phys, const unsigned int index, const Vector4f& position)
    {
        if (!phys || !phys->m_Cloth)
            return;

        DirectX::XMMATRIX worldMatrix;
        phys->m_Cloth->GetWorldMatrix(worldMatrix);

        if (index < phys->m_List_1.size())
            phys->m_List_1[index] = TransformPoint(worldMatrix, position);

        for (unsigned int i = 0; i < phys->m_List_4.size(); ++i)
        {
            auto& pinned = phys->m_List_4[i];
            if (pinned.field_0 != (int)index)
                continue;

            pinned.field_4 = FloatToBits(position.x);
            pinned.field_8 = FloatToBits(position.y);
            pinned.field_C = FloatToBits(position.z);
            pinned.field_10 = FloatToBits(position.a);
        }
    }

    //  @9314C0: pin a vertex. The native helper is an unresolved SecuROM
    //  import thunk, but @92FFB0 reads the pinned entries as a vertex index
    //  followed by four coordinates (stride 20), so the port appends exactly
    //  that entry.
    void PinPhysVertex(PhysSystem* const phys, const unsigned int index)
    {
        if (!phys)
            return;

        Vector4f position = {};
        if (index < phys->m_List_1.size())
            position = phys->m_List_1[index];

        phys->m_List_4.resize(phys->m_List_4.size() + 1);
        auto& pinned = phys->m_List_4.back();
        pinned.field_0 = (int)index;
        pinned.field_4 = FloatToBits(position.x);
        pinned.field_8 = FloatToBits(position.y);
        pinned.field_C = FloatToBits(position.z);
        pinned.field_10 = FloatToBits(position.a);
    }

    //  @931400: add a rest-length constraint between two vertices unless the
    //  (unordered) pair is already known. The stored length is squared.
    void AddRestLength(PhysSystem* const phys, int indexA, int indexB, const float length)
    {
        if (!phys || std::isnan(length))
            return;

        if (indexA > indexB)
            std::swap(indexA, indexB);

        for (unsigned int i = 0; i < phys->m_RestLength.size(); ++i)
        {
            const unsigned int packed = phys->m_RestLength[i].field_0;
            if ((packed & 0xFFFF) == (unsigned int)indexA && (packed >> 16) == (unsigned int)indexB)
                return;
        }

        phys->m_RestLength.resize(phys->m_RestLength.size() + 1);
        auto& entry = phys->m_RestLength.back();
        entry.field_0 = ((unsigned int)indexB << 16) | ((unsigned int)indexA & 0xFFFF);
        entry.m_RestLengthSquared = length * length;
    }
}

EntityType* tCharacter;
String Character::CurrentAttachedNode;
int Character::UpdateBoneCtrlCommand = -1;

Character::Character() : Node(NODE_MASK_POSITION | NODE_MASK_QUADTREE)
{
    //  REA: 0x914320 (Character::Character). Observed: Node ctor with mask 3,
    //  five orientation slots initialized to BuiltinType::Orient (@9B70D4 area),
    //  tagged-vector words zeroed/capacity-tagged, field_250=-1, m_Opacity=1
    //  (@9B33EC), flag-word fixups, and bip-pivot zero vector (@9B7084 area).
    MESSAGE_CLASS_CREATED(Character);

    field_E4 = BuiltinType::ZeroVector;
    //  Frame buffers start null (Model ctor precedent): Render's
    //  lazy-create null check must not read allocator garbage.
    for (unsigned int i = 0; i < 4; ++i)
        m_FrameBuffers[i] = nullptr;
    m_Orient_1 = BuiltinType::Orient;
    m_Orient_2 = BuiltinType::Orient;
    m_Orient_3 = BuiltinType::Orient;
    m_Orient_4 = BuiltinType::Orient;
    m_Orient_5 = BuiltinType::Orient;
    m_BipPivotPos = BuiltinType::ZeroVector;
    field_248 = 0;
    field_24C = 0;
    field_250 = -1;
    m_Opacity = 1.0f;
}

Character::~Character()
{
#ifdef PLATFORM_LINUX
    movement.erase(this);
#endif
    //  REA: 0x910DA0 (Character::~Character). Observed: delete the PhysSystem
    //  pointers at +0x60 (m_PhysPony) and +0x54 (m_PhysBreastL) via @4361E0+
    //  @4778D0 before the base teardown; remaining owned pointers follow the
    //  same pattern in the full body.
    MESSAGE_CLASS_DESTROYED(Character);

    delete m_PhysPony;
    m_PhysPony = nullptr;
    delete m_PhysBreastL;
    m_PhysBreastL = nullptr;
}

void Character::Instantiate()
{
    //  REA: 0x911070 (Character::Instantiate). Observed:
    //   - Node::Instantiate() first;
    //   - with a model resource the physical-attachment node list is rebuilt
    //     from the model pivot list: each pivot name is looked up (@88EED0),
    //     missing nodes are created as bones (@86C770), named (@88D610) and
    //     pushed into the list, then each attachment is parented according to
    //     its pivot's parent index (@88E9A0);
    //   - children are re-instantiated (@484CC0 with 1), fragment children get
    //     @88D230(1), SetRestPose() runs and the per-attachment list is resized;
    //   - without a model every attachment-index field (+0x64/+0x68/+0x6C/
    //     +0x70/+0x74) is invalidated;
    //   - with a model the indices are refreshed from the model pivot names
    //     (@9083F0) and InitPhysicsSystems() (@908490) runs;
    //   - the pony physics is dropped, the game/bip pivot index fixups are
    //     applied, the model's phys attachment references are registered
    //     (@856640), the animation is forced when frozen (@90FFF0) and the
    //     opacity/render flags are reset.
    //  The large SSE block that computes each attachment's local matrix (from
    //  its world matrix and the character's inverse world matrix) is not
    //  reproduced - the port has no matrix-list member to store its result in.
    Node::Instantiate();

    ModelAsset* const modelAsset = m_ModelRes ? (ModelAsset*)m_ModelRes.m_AssetPtr : nullptr;

    //  Port-side guard: record-cast assets have record words where the
    //  side-table pivot vector fields sit (see ModelPivotListValid);
    //  treat them like the no-model path until a record pivot parse
    //  fills the side table.
    const bool hasPivots = modelAsset && ModelPivotListValid(modelAsset->m_PivotsList);

    if (hasPivots)
    {
        m_PhysAttachments.clear();

        for (unsigned int i = 0; i < modelAsset->m_PivotsList.size(); ++i)
        {
            const char* pivotName = modelAsset->m_PivotsList[i].m_Name;
            if (!pivotName || !pivotName[0])
                pivotName = "Dummy";

            Node* physAttachment = FindNode(pivotName);
            if (!physAttachment || !FindBaseType(physAttachment->m_ScriptEntity, tBone))
                physAttachment = (Node*)tBone->CreateNode();

            physAttachment->SetName(pivotName);
            m_PhysAttachments.push_back(physAttachment);

            //  The original also sets node flag 4 when the pivot name is
            //  found by strstr in the @A131F4 name list. That global is
            //  initialized to the empty string (0x9B3356) and the
            //  executable never writes it (its only code reference is
            //  the read at @91120B), so the lookup cannot match a
            //  non-empty pivot name: a verified native no-op.
        }

        for (unsigned int i = 0; i < m_PhysAttachments.size(); ++i)
        {
            const int parentIndex = modelAsset->m_PivotsList[i].m_ParentIndex;
            m_PhysAttachments[i]->SetParent(parentIndex >= 0 ? m_PhysAttachments[parentIndex] : this);
        }

        _484CC0(1);
        if (m_QuadTree)
            m_QuadTree->_8A3320();

        for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
        {
            child->_484CC0(1);
            child->_88D230(1);
        }

        SetRestPose();
        m_List_3.resize(m_PhysAttachments.size());
    }

    m_TextureSets = 0;

    if (!hasPivots)
    {
        //  No model (or unparsed record-cast model): every attachment index becomes 'invalid'.
        *(unsigned int*)&m_Flags_1 |= 0x7F7F;
        *(unsigned int*)&m_Flags_2 |= 0x3FFF3FFF;
        field_6C |= 0x0FFFFFFF;
        field_70 |= 0x0FFFFFFF;
        *(unsigned int*)&m_Flags_3 |= 0x1FFFFF;
        m_BipPivotPos = BuiltinType::ZeroVector;
    }
    else
    {
        unsigned int& flags1 = *(unsigned int*)&m_Flags_1;

        flags1 = (flags1 & ~0x7Fu) | (GetPhysAttachmentIndex("GamePivot") & 0x7F);
        flags1 = (flags1 & ~0x7F00u) | ((GetPhysAttachmentIndex("Bip") & 0x7F) << 8);

        if (flags1 & 0x8000)
        {
            unsigned int& flags2 = *(unsigned int*)&m_Flags_2;
            unsigned int& flags3 = *(unsigned int*)&m_Flags_3;

            flags1 = (flags1 & ~0x3F800000u) | ((GetPhysAttachmentIndex("Spine1") & 0x7F) << 23);
            flags1 = (flags1 & ~0x7F0000u) | ((GetPhysAttachmentIndex("Spine2") & 0x7F) << 16);

            flags2 = (flags2 & ~0x7F0000u) | ((GetPhysAttachmentIndex("phys_pony_01") & 0x7F) << 16);
            flags2 = (flags2 & ~0x3F800000u) | ((GetPhysAttachmentIndex("phys_pony_02") & 0x7F) << 23);

            field_6C = (field_6C & ~0x7Fu) | (GetPhysAttachmentIndex("phys_pony_03") & 0x7F);
            field_6C = (field_6C & ~0x3F80u) | ((GetPhysAttachmentIndex("phys_breastL_01") & 0x7F) << 7);
            field_6C = (field_6C & ~0x1FC000u) | ((GetPhysAttachmentIndex("phys_breastL_02") & 0x7F) << 14);
            field_6C = (field_6C & ~0xFE00000u) | ((GetPhysAttachmentIndex("phys_breastR_01") & 0x7F) << 21);

            field_70 = (field_70 & ~0x7Fu) | (GetPhysAttachmentIndex("phys_breastR_02") & 0x7F);
            field_70 = (field_70 & ~0x3F80u) | ((GetPhysAttachmentIndex("phys_belly_01") & 0x7F) << 7);
            field_70 = (field_70 & ~0x1FC000u) | ((GetPhysAttachmentIndex("phys_belly_02") & 0x7F) << 14);
            field_70 = (field_70 & ~0xFE00000u) | ((GetPhysAttachmentIndex("phys_trouserLin_01") & 0x7F) << 21);

            flags3 = (flags3 & ~0x7Fu) | (GetPhysAttachmentIndex("phys_trouserLout_01") & 0x7F);
            flags3 = (flags3 & ~0x3F80u) | ((GetPhysAttachmentIndex("phys_trouserRin_01") & 0x7F) << 7);
            flags3 = (flags3 & ~0x1FC000u) | ((GetPhysAttachmentIndex("phys_trouserRout_01") & 0x7F) << 14);

            flags2 = (flags2 & ~0x7Fu) | (GetPhysAttachmentIndex("L Calf") & 0x7F);
            flags2 = (flags2 & ~0x3F80u) | ((GetPhysAttachmentIndex("R Calf") & 0x7F) << 7);
        }

        InitPhysicsSystems();
    }

    delete m_PhysPony;
    m_PhysPony = nullptr;

    if (!m_PhysPony)
    {
        if (m_Flags_1.GamePivotPhysAttachmentIndex == 0x7F)
            m_Flags_1.GamePivotPhysAttachmentIndex = 0;

        if (m_Flags_1.BipPivotPhysAttachmentIndex == 0x7F)
        {
            m_Flags_1.BipPivotPhysAttachmentIndex = 1;
            if (m_PhysAttachments.size() < 2)
                m_Flags_1.BipPivotPhysAttachmentIndex = 0;
        }
    }

    if (m_Flags_1.BipPivotPhysAttachmentIndex != 0x7F)
    {
        Vector4f bipPivotPos = BuiltinType::ZeroVector;
        const int index = m_Flags_1.BipPivotPhysAttachmentIndex;
        if (index < (int)m_PhysAttachments.size() && m_PhysAttachments[index])
            m_PhysAttachments[index]->GetPos(bipPivotPos);

        m_BipPivotPos = bipPivotPos;
    }

    if (modelAsset && modelAsset->m_PhysAttachmentsList)
    {
        //  The original registers these pivot names twice (list indices 0/1)
        //  after sizing the per-attachment render list.
        modelAsset->AddPhysAttachmentRef(0, GetPhysAttachmentIndex("GamePivot"));
        modelAsset->AddPhysAttachmentRef(0, GetPhysAttachmentIndex("R Foot"));
        modelAsset->AddPhysAttachmentRef(0, GetPhysAttachmentIndex("L Foot"));
        modelAsset->AddPhysAttachmentRef(0, GetPhysAttachmentIndex("Neck"));
        modelAsset->AddPhysAttachmentRef(0, GetPhysAttachmentIndex("R Hand"));

        modelAsset->AddPhysAttachmentRef(1, GetPhysAttachmentIndex("GamePivot"));
        modelAsset->AddPhysAttachmentRef(1, GetPhysAttachmentIndex("R Foot"));
        modelAsset->AddPhysAttachmentRef(1, GetPhysAttachmentIndex("L Foot"));
        modelAsset->AddPhysAttachmentRef(1, GetPhysAttachmentIndex("Neck"));
        modelAsset->AddPhysAttachmentRef(1, GetPhysAttachmentIndex("R Hand"));
    }

    if (m_Flags_1.Freeze)
        ForceAnimationUpdate_Impl(0);

    if (m_QuadTree)
        m_QuadTree->Refresh();

    m_Id._3 |= 1;
    m_Opacity = 1.0f;
    field_1AC = 1.0f;
    field_1B0 = (field_1B0 & ~0xFF) | 6;
}

void Character::Render()
{
    //  Purpose: submit this character's body pivots for the
    //  current frame. Called from Node::_88C310's processNode
    //  for every visible node. The port's Character derives
    //  from Node (not Model) and carries its own m_ModelRes,
    //  so bodies never drew; modelled here on Model::Render's
    //  pivot submission (material state, pivot*world matrix,
    //  per-mesh texture, skinned submit, framebuffer finalize)
    //  using this character's model asset and active texture
    //  set. No quad-tree LOD gate: characters are gameplay
    //  actors and must draw at any distance; the native
    //  Character render body is not yet recovered.
    //  One-time-per-node probe (2026-12-13): discriminates the
    //  remaining "bodies do not draw" causes — null modelres
    //  (player thread never assigned it) vs unparsed pivots /
    //  null mesh buffers vs healthy counts (then placement).
    {
        //  Key the one-time probe on the node identity *text* rather than the
        //  raw pointer: pool reuse hands a freed character's address to a new
        //  node, and a pointer-keyed cache then silently skips the new body
        //  (observed for the player's Animation node, which looked unrendered
        //  even though the render walk dispatched Character::Render to it).
        static std::vector<std::string> probed;
        const std::string probeKey =
            std::string(GetName() ? GetName() : "(null)") + "|" +
            (m_ModelRes ? GetModelRes() : "(null)");
        if (std::find(probed.begin(), probed.end(), probeKey) == probed.end())
        {
            probed.push_back(probeKey);
            ModelAsset* const probeAsset = m_ModelRes ? (ModelAsset*)m_ModelRes.m_AssetPtr : nullptr;
            const bool pivotsValid = probeAsset && ModelPivotListValid(probeAsset->m_PivotsList);
            int meshesWithBuffers = 0, meshesWithMesh = 0, meshesNonNull = 0, meshesTotal = 0;
            if (pivotsValid)
            {
                for (const ModelAsset::Mesh& probePivot : probeAsset->m_PivotsList)
                    for (const SkinnedMeshBuffer* probeMesh : probePivot.m_SkinnedMeshesList)
                    {
                        ++meshesTotal;
                        if (!probeMesh)
                            continue;
                        ++meshesNonNull;
                        if (probeMesh->m_Mesh)
                            ++meshesWithMesh;
                        if (probeMesh->m_MeshBuffer)
                            ++meshesWithBuffers;
                    }
            }
            LogDump::LogA((char*)"Character::Render probe: node=%s modelres=%s pivots=%zu meshes=%d nonNull=%d withMesh=%d meshesWithBuffers=%d\n",
                          GetName() ? GetName() : "(null)",
                          m_ModelRes ? GetModelRes() : "(null)",
                          probeAsset ? probeAsset->m_PivotsList.size() : (size_t)0,
                          meshesTotal, meshesNonNull, meshesWithMesh, meshesWithBuffers);
        }
    }
    if (!m_ModelRes)
        return;

    ModelAsset* const modelAsset = (ModelAsset*)m_ModelRes.m_AssetPtr;
    if (!modelAsset || !ModelPivotListValid(modelAsset->m_PivotsList))
        return;

    FrameBuffer*& fb = m_FrameBuffers[0];
    if (!fb)
    {
        fb = new FrameBuffer(0x20, 0x46, 2);
        if (!fb)
        {
            g_GfxInternal->SetRenderBufferIsEmpty(true);
            return;
        }
    }

    fb->Reset();
    fb->SubmitEnableAlphaChannelCommand(false);
    fb->SubmitEnableZTestCommand(true);
    fb->SubmitEnableZWriteCommand(true);

    DirectX::XMMATRIX world;
    GetWorldMatrix(world);

#ifdef PLATFORM_LINUX
    const bool animated = SubmitLayerPose(this, *modelAsset, m_PhysAttachments, *fb) ||
                          SubmitLocomotion(this, *modelAsset, world, *fb);
#endif
    const float opacity = GetOpacity();
    if (opacity < 0.99f)
        fb->SubmitSetOpacityCommand(opacity, nullptr);

    for (unsigned int pivotIndex = 0; pivotIndex < modelAsset->m_PivotsList.size(); ++pivotIndex)
    {
        const ModelAsset::Mesh& pivot = modelAsset->m_PivotsList[pivotIndex];

        // Skin transforms act in model space before the actor's world transform.
        fb->SubmitSetModelMatrixCommand(world);

        for (unsigned int meshIndex = 0; meshIndex < pivot.m_SkinnedMeshesList.size(); ++meshIndex)
        {
            SkinnedMeshBuffer* const skinnedMesh = pivot.m_SkinnedMeshesList[meshIndex];
            if (!skinnedMesh || !skinnedMesh->m_MeshBuffer)
                continue;

            Texture* const texture = modelAsset->GetPivotMeshTexture(pivotIndex, meshIndex, GetActiveTextureSet());
            fb->SubmitSetCurrentTextureCommand(texture ? (Texture*)ALIGN_4BYTES(texture) : nullptr, 0);
            fb->SubmitRenderSkinnedMeshBufferCommand(skinnedMesh);
        }
    }

#ifdef PLATFORM_LINUX
    if (animated)
        fb->SubmitEndCharacterRenderCommand();
#endif
    fb->_436BF0();
    fb->_436040(2, 0.f);
}

Vector4f* Character::GetBounds(Vector4f& outBounds)
{
    outBounds = BuiltinType::ZeroVector;
    return &outBounds;
}

void Character::Animate()
{
    //  REA: 0x910CE0 (Character::Animate). Observed:
    //   - returns immediately when 'm_Id.HasPosition' is set;
    //   - takes the quad tree (@8A0810) and its LOD (@51);
    //   - when the pony physics system exists and the quad tree's LOD distance
    //     (@54) is smaller than the squared traverse distance (@3E), the pony
    //     physics system is destroyed;
    //   - returns when 'm_Flags_1.Freeze' (bit 7 of +0x64) is set;
    //   - for LOD >= 6 it tails into 0x910170 (a low-detail character update
    //     helper that is not declared in this port), so only the animation
    //     path below is reproduced;
    //   - otherwise the LOD is clamped to the model's low-nibble value at
    //     asset +0x5C and passed to ForceAnimationUpdate_Impl.
    if (m_Id.HasPosition)
        return;

    AuxQuadTree* const auxQuadTree = AuxQuadTree::GetForNode(this);
    const int lod = auxQuadTree ? auxQuadTree->m_Lod : 0;

    if (m_PhysPony)
    {
        const float traverseDistance = auxQuadTree ? (float)auxQuadTree->m_TraverseDistance : 0.f;
        const float lodDistance = auxQuadTree ? (float)auxQuadTree->m_LodDistance : 0.f;
        if (lodDistance < traverseDistance * traverseDistance)
        {
            delete m_PhysPony;
            m_PhysPony = nullptr;
        }
    }

    if (m_Flags_1.Freeze)
        return;

    if (lod >= 6)
    {
        //  Original: tail call into @910170 (low LOD update). That helper is
        //  not part of the ported Character interface, so nothing to do here.
        return;
    }

    int maxLod = 0;
    if (m_ModelRes)
        maxLod = ((ModelAsset*)m_ModelRes.m_AssetPtr)->m_PhysAttachmentsListsTotal & 0xF;

    ForceAnimationUpdate_Impl(lod > maxLod ? maxLod : lod);
}

// The render walk uses the current attachment slots to distinguish active
// props from dormant models still parented to the character's origin.
bool Character::IsAttached(const Node* node) const
{
    for (const AttachedNode& slot : m_AttachedNodesList)
        if (slot.m_NodeMain == node)
            return true;
    return false;
}

void Character::AttachNode(const unsigned int index, Node* node, const String& nodeName1, const String& nodeName2)
{
    StoreProperty(16, GetAttachment(), tSTRING);
    if (index >= m_AttachedNodesList.size())
        m_AttachedNodesList.resize(static_cast<size_t>(index) + 1);

    m_AttachedNodesList[index].m_NodeMain = node;
    m_AttachedNodesList[index].m_NodeSecond = (Node*)node->FindNode(nodeName1.m_Str);
    m_AttachedNodesList[index].m_NodeThird = (Node*)node->FindNode(nodeName2.m_Str);
}

//  Script-dispatch wrappers (@0x86A250/_48A7E0 pass an int*
//  args block; registering the raw (unsigned,Node*,String&,...)
//  methods as EntityFunctionMember(void*) forwarded the args
//  pointer value as the index -- DetachNode(2) read a stack
//  address (~0xFFFxxxxx) and resized the attachment list to
//  that length, aborting. SetModelResFromModel pattern.)
void Character::AttachNode_Script(int* args)
{
    AttachNode(static_cast<unsigned int>(args[0]), (Node*)(uintptr_t)args[1],
               String((const char*)(uintptr_t)args[2]), String((const char*)(uintptr_t)args[3]));
}

void Character::DetachNode_Script(int* args)
{
    DetachNode(static_cast<unsigned int>(args[0]));
}

void Character::DetachNode(const unsigned int index)
{
    // Load scripts detach before the first attachment has been installed.
    if (index >= m_AttachedNodesList.size() || !m_AttachedNodesList[index].m_NodeMain)
        return;

    StoreProperty(16, GetAttachment(), tSTRING);
    m_AttachedNodesList[index].m_NodeMain = nullptr;
}

const int Character::GetPhysAttachmentIndex(const char* attachmentName) const
{
    if (m_PhysAttachments.size() <= 0)
        return -1;

    for (unsigned int i = 0; i < m_PhysAttachments.size(); ++i)
        if (strcmp(m_PhysAttachments[i]->m_Name, attachmentName) == NULL)
            return i;

    return -1;
}

const char* const Character::GetAttachment() const
{
    if (!m_AttachedNodesList.size())
        return nullptr;

    char buf[64] = {};
    sprintf(buf, "%02d;", m_AttachedNodesList.size());
    static String AttachedNodes(buf);

    for (unsigned int i = 0; i < m_AttachedNodesList.size(); ++i)
    {
        const AttachedNode& curAttachedNodeElement = m_AttachedNodesList[i];
        if (!curAttachedNodeElement.m_NodeMain)
            break;

        const int node3Id = curAttachedNodeElement.m_NodeThird ? curAttachedNodeElement.m_NodeThird->m_Id.Id : 0;
        const int node1Id = curAttachedNodeElement.m_NodeMain->m_Id.Id;
        const int node2Id = curAttachedNodeElement.m_NodeSecond->m_Id.Id;

        sprintf(buf, "%010d,%010d,%010d;", node1Id, node2Id, node3Id);
        AttachedNodes.Append(buf);
    }

    sprintf(buf, "%010d;", 0);
    AttachedNodes.Append(buf);

    return AttachedNodes.m_Str;
}

void Character::SetAttachment(const char* attachment)
{
    const char* const currentAttachment = GetAttachment();
    StoreProperty(16, &currentAttachment, tSTRING);

    m_AttachedNodesList.clear();

    if (!attachment)
        return;

#ifdef INCLUDE_FIXES
    const int attachmentSize = std::atoi(attachment);
#else
    const int attachmentSize = attachment[1] - 48 + 10 * (attachment[0] - 48);  //  NOTE: it is expected that first 2 'characters' are digits, convert it to actual number.
#endif
    m_AttachedNodesList.resize(attachmentSize);

    if (!m_AttachedNodesList.size())
        return;

    attachment += 3;
    unsigned int index = 0;
    while (true)
    {
#ifdef INCLUDE_FIXES
        const unsigned int node1Id = std::atoi(attachment);
#else
        //  NOTE: original code, STL does same.
        const unsigned int node1Id =
            (1000000000 * (attachment[0] - 48)) +
            (100000000 * (attachment[1] - 48)) +
            (10000000 * (attachment[2] - 48)) +
            (1000000 * (attachment[3] - 48)) +
            (100000 * (attachment[4] - 48)) +
            (10000 * (attachment[5] - 48)) +
            (1000 * (attachment[6] - 48)) +
            (100 * (attachment[7] - 48)) +
            (10 * (attachment[8] - 48)) +
            (1 * (attachment[9] - 48));
#endif
        if (node1Id)
        {
            m_AttachedNodesList[index].m_NodeMain = g_AssetManager->FindEntityById(node1Id);
            attachment += 10;

#ifdef INCLUDE_FIXES
            const unsigned int node2Id = std::atoi(attachment);
#else
            //  NOTE: original code, STL does same.
            const unsigned int node2Id =
                (1000000000 * (attachment[0] - 48)) +
                (100000000 * (attachment[1] - 48)) +
                (10000000 * (attachment[2] - 48)) +
                (1000000 * (attachment[3] - 48)) +
                (100000 * (attachment[4] - 48)) +
                (10000 * (attachment[5] - 48)) +
                (1000 * (attachment[6] - 48)) +
                (100 * (attachment[7] - 48)) +
                (10 * (attachment[8] - 48)) +
                (1 * (attachment[9] - 48));
#endif

            if (node2Id)
            {
                m_AttachedNodesList[index].m_NodeSecond = g_AssetManager->FindEntityById(node2Id);
                attachment += 10;

#ifdef INCLUDE_FIXES
                const unsigned int node3Id = std::atoi(attachment);
#else
                //  NOTE: original code, STL does same.
                const unsigned int node3Id =
                    (1000000000 * (attachment[0] - 48)) +
                    (100000000 * (attachment[1] - 48)) +
                    (10000000 * (attachment[2] - 48)) +
                    (1000000 * (attachment[3] - 48)) +
                    (100000 * (attachment[4] - 48)) +
                    (10000 * (attachment[5] - 48)) +
                    (1000 * (attachment[6] - 48)) +
                    (100 * (attachment[7] - 48)) +
                    (10 * (attachment[8] - 48)) +
                    (1 * (attachment[9] - 48));
#endif

                if (node3Id)
                {
                    m_AttachedNodesList[index].m_NodeThird = g_AssetManager->FindEntityById(node3Id);
                    attachment += 10;
                }
            }
        }

        index++;
        if (index >= m_AttachedNodesList.size())
            break;
    }
}

const bool Character::IsPlayerCharacter() const
{
    return m_Flags.IsPlayerCharacter;
}

void Character::SetIsPlayerCharacter(const bool playerchar)
{
    m_Flags.IsPlayerCharacter = playerchar;
    m_Id._3 = 5;
}

const bool Character::IsPhysicsOn() const
{
    return m_Flags_2.PhysicsOn;
}

void Character::SetPhysicsOn(const bool physicson)
{
    m_Flags_2.PhysicsOn = physicson;
}

void Character::GetPhysWorldGravityVec(Vector4f& outGravityVec) const
{
    outGravityVec = m_PhysWorldGravityVector;
}

void Character::SetPhysWorldGravityVec(const Vector4f& gravityVec)
{
    m_PhysWorldGravityVector = gravityVec;
}

const bool Character::GetCharacterSep1() const
{
    return false;
}

void Character::SetCharacterSep1(const bool)
{
}

const float Character::GetPhysPonyDamping() const
{
    return m_PhysPony ? m_PhysPony->m_Damping * 100.f : 0.f;
}

void Character::SetPhysPonyDamping(const float damping)
{
    if (m_PhysPony)
        m_PhysPony->m_Damping = damping * 0.009f;
}

const float Character::GetPhysPonyWeight() const
{
    return m_PhysPony ? m_PhysPony->m_Weight : 0.f;
}

void Character::SetPhysPonyWeight(const float weight)
{
    if (m_PhysPony)
        m_PhysPony->m_Weight = weight;
}

const float Character::GetPhysPonyRestlength() const
{
    return m_PhysPonyRestlength;
}

void Character::SetPhysPonyRestlength(const float restlength)
{
    m_PhysPonyRestlength = restlength;
    if (m_PhysPony)
    {
        auto& phyPonyList = m_PhysPony->m_RestLength;
        for (unsigned int i = 0; i < phyPonyList.size(); ++i)
            phyPonyList[i].m_RestLengthSquared = restlength * restlength;
    }
}

const int Character::GetPhysPonyNumIterations() const
{
    return m_PhysPony ? m_PhysPony->m_NumIterations : 1;
}

void Character::SetPhysPonyNumIterations(const int iterations)
{
    if (m_PhysPony)
        m_PhysPony->m_NumIterations = iterations;
}

const bool Character::PhysPonyZAxisLimitOn() const
{
    return m_Flags_3.PhysPonyZAxislimit;
}

void Character::SetPhysPonyZAxisLimitOn(const bool on)
{
    m_Flags_3.PhysPonyZAxislimit = on;
}

const float Character::GetPhysPonyZAxisEnd() const
{
    return m_PhysPonyZAxisEnd;
}

void Character::SetPhysPonyZAxisEnd(const float zaxisend)
{
    m_PhysPonyZAxisEnd = zaxisend;
}

const bool Character::GetCharacterSep2() const
{
    return false;
}

void Character::SetCharacterSep2(const bool)
{
}

const float Character::GetPhysBreastLDamping() const
{
    return m_PhysBreastL ? m_PhysBreastL->m_Damping * 100.f : 0.f;
}

void Character::SetPhysBreastLDamping(const float damping)
{
    if (m_PhysBreastL)
        m_PhysBreastL->m_Damping = damping * 0.009f;
}

const float Character::GetPhysBreastLWeight() const
{
    return m_PhysBreastL ? m_PhysBreastL->m_Weight : 0.f;
}

void Character::SetPhysBreastLWeight(const float weight)
{
    if (m_PhysBreastL)
        m_PhysBreastL->m_Weight = weight;
}

const float Character::GetPhysBreastLRestlength() const
{
    return m_PhysBreastLRestLength;
}

void Character::SetPhysBreastLRestlength(const float restlength)
{
    m_PhysBreastLRestLength = restlength;
    if (m_PhysBreastL)
    {
        auto& phyBreastLList = m_PhysBreastL->m_RestLength;
        for (unsigned int i = 0; i < phyBreastLList.size(); ++i)
            phyBreastLList[i].m_RestLengthSquared = restlength * restlength;
    }
}

const short Character::GetPhysBreastLNumIterations() const
{
    return m_PhysBreastL ? m_PhysBreastL->m_NumIterations : 1;
}

void Character::SetPhysBreastLNumIterations(const short iterations)
{
    if (m_PhysBreastL)
        m_PhysBreastL->m_NumIterations = iterations;
}

const bool Character::GetCharacterSep3() const
{
    return false;
}

void Character::SetCharacterSep3(const bool)
{
}

const float Character::GetPhysBreastRDamping() const
{
    return m_PhysBreastR ? m_PhysBreastR->m_Damping : 0.f;
}

void Character::SetPhysBreastRDamping(const float damping)
{
    if (m_PhysBreastR)
        m_PhysBreastR->m_Damping = damping * 0.009f;
}

const float Character::GetPhysBreastRWeight() const
{
    return m_PhysBreastR ? m_PhysBreastR->m_Weight : 0.f;
}

void Character::SetPhysBreastRWeight(const float weight)
{
    if (m_PhysBreastR)
        m_PhysBreastR->m_Weight = weight;
}

const float Character::GetPhysBreastRRestlength() const
{
    return m_PhysBreastLRestLength;
}

void Character::SetPhysBreastRRestlength(const float restlength)
{
    m_PhysBreastRRestLength = restlength;
    if (m_PhysBreastR)
    {
        auto& phyBreastRRestLength = m_PhysBreastR->m_RestLength;
        for (unsigned int i = 0; i < phyBreastRRestLength.size(); ++i)
            phyBreastRRestLength[i].m_RestLengthSquared = restlength * restlength;
    }
}

const short Character::GetPhysBreastRNumIterations() const
{
    return m_PhysBreastR ? m_PhysBreastR->m_NumIterations : 1;
}

void Character::SetPhysBreastRNumIterations(const short iterations)
{
    if (m_PhysBreastR)
        m_PhysBreastR->m_NumIterations = iterations;
}

const bool Character::GetCharacterSep4() const
{
    return false;
}

void Character::SetCharacterSep4(const bool)
{
}

const float Character::GetPhysBellyDamping() const
{
    return m_PhysBelly ? m_PhysBelly->m_Damping : 0.f;
}

void Character::SetPhysBellyDamping(const float damping)
{
    if (m_PhysBelly)
        m_PhysBelly->m_Damping = damping;
}

const float Character::GetPhysBellyWeight() const
{
    return m_PhysBelly ? m_PhysBelly->m_Weight : 0.f;
}

void Character::SetPhysBellyWeight(const float weight)
{
    if (m_PhysBelly)
        m_PhysBelly->m_Weight = weight;
}

const float Character::GetPhysBellyRestlength() const
{
    return m_PhysBellyRestlength;
}

void Character::SetPhysBellyRestlength(const float restlength)
{
    m_PhysBellyRestlength = restlength;
    if (m_PhysBelly)
    {
        auto& phyBellyRestLength = m_PhysBelly->m_RestLength;
        for (unsigned int i = 0; i < phyBellyRestLength.size(); ++i)
            phyBellyRestLength[i].m_RestLengthSquared = restlength * restlength;
    }
}

const short Character::GetPhysBellyNumIterations() const
{
    return m_PhysBelly ? m_PhysBelly->m_NumIterations : 1;
}

void Character::SetPhysBellyNumIterations(const short iterations)
{
    if (m_PhysBelly)
        m_PhysBelly->m_NumIterations = iterations;
}

const bool Character::GetCharacterSep5() const
{
    return false;
}

void Character::SetCharacterSep5(const bool)
{
}

const float Character::GetPhysTrouserLDamping() const
{
    return m_PhysTrouserL ? m_PhysTrouserL->m_Damping * 100.f : 0.f;
}

void Character::SetPhysTrouserLDamping(const float damping)
{
    if (m_PhysTrouserL)
        m_PhysTrouserL->m_Damping = damping * 0.009f;
}

const float Character::GetPhysTrouserLWeight() const
{
    return m_PhysTrouserL ? m_PhysTrouserL->m_Weight : 0.f;
}

void Character::SetPhysTrouserLWeight(const float weight)
{
    if (m_PhysTrouserL)
        m_PhysTrouserL->m_Weight = weight;
}

const float Character::GetPhysTrouserLRestlength() const
{
    return (float)m_PhysTrouserLRestLength;
}

void Character::SetPhysTrouserLRestlength(const float restlength)
{
    m_PhysTrouserLRestLength = (int)restlength;
    if (m_PhysTrouserL)
    {
        auto& phyTrouserLRestLength = m_PhysTrouserL->m_RestLength;
        for (unsigned int i = 0; i < phyTrouserLRestLength.size(); ++i)
            phyTrouserLRestLength[i].m_RestLengthSquared = restlength * restlength;
    }
}

const float Character::GetPhysTrouserLXLimit() const
{
    return m_PhysTrouserLXLimit;
}

void Character::SetPhysTrouserLXLimit(const float xlimit)
{
    m_PhysTrouserLXLimit = xlimit;
}

const short Character::GetPhysTrouserLNumIterations() const
{
    return m_PhysTrouserL ? m_PhysTrouserL->m_NumIterations : 1;
}

void Character::SetPhysTrouserLNumIterations(const short iterations)
{
    if (m_PhysTrouserL)
        m_PhysTrouserL->m_NumIterations = iterations;
}

const bool Character::GetCharacterSep6() const
{
    return false;
}

void Character::SetCharacterSep6(const bool)
{
}

const float Character::GetPhysTrouserRDamping() const
{
    return m_PhysTrouserR ? m_PhysTrouserR->m_Damping * 100.f : 0.f;
}

void Character::SetPhysTrouserRDamping(const float damping)
{
    if (m_PhysTrouserR)
        m_PhysTrouserR->m_Damping = damping * 0.009f;
}

const float Character::GetPhysTrouserRWeight() const
{
    return m_PhysTrouserR ? m_PhysTrouserR->m_Weight : 0.f;
}

void Character::SetPhysTrouserRWeight(const float weight)
{
    if (m_PhysTrouserR)
        m_PhysTrouserR->m_Weight = weight;
}

const float Character::GetPhysTrouserRRestlength() const
{
    return m_PhysTrouserRRestLength;
}

void Character::SetPhysTrouserRRestlength(const float restlength)
{
    m_PhysTrouserRRestLength = restlength;
    if (m_PhysTrouserR)
    {
        auto& phyTrouserRRestLength = m_PhysTrouserR->m_RestLength;
        for (unsigned int i = 0; i < phyTrouserRRestLength.size(); ++i)
            phyTrouserRRestLength[i].m_RestLengthSquared = restlength * restlength;
    }
}

const float Character::GetPhysTrouserRXLimit() const
{
    return m_PhysTrouserRXLimit;
}

void Character::SetPhysTrouserRXLimit(const float xlimit)
{
    m_PhysTrouserRXLimit = xlimit;
}

const short Character::GetPhysTrouserRNumIterations() const
{
    return m_PhysTrouserR ? m_PhysTrouserR->m_NumIterations : 1;
}

void Character::SetPhysTrouserRNumIterations(const short iterations)
{
    if (m_PhysTrouserR)
        m_PhysTrouserR->m_NumIterations = iterations;
}

const bool Character::GetCharacterSep7() const
{
    return false;
}

void Character::SetCharacterSep7(const bool)
{
}

const float Character::GetPhysTrouserSideWayTolerance() const
{
    return m_PhysTrouserSidewayTolerance;
}

void Character::SetPhysTrouserSideWayTolerance(const float tolerance)
{
    m_PhysTrouserSidewayTolerance = tolerance;
}

const float Character::GetPhysTrouserWideness() const
{
    return m_PhysTrouserWideness;
}

void Character::SetPhysTrouserWideness(const float wideness)
{
    m_PhysTrouserWideness = wideness;
}

void Character::SetModelResFromModel(int* args)
{
    SetModelResFromModel_Impl((Node*)args[0]);
}

void Character::ForceAnimationUpdate(int* args)
{
    ForceAnimationUpdate_Impl(0);
}

void Character::SetModelResFromModel_Impl(Node* model)
{
    //  REA: 0x914880 (Character::SetModelResFromModel_Impl). Observed: store the
    //  current model name as property 17, then:
    //   - if the argument is a Character (type chain reaches tCharacter @A3E128),
    //     copy its model resource loader;
    //   - else if it is a Model (type chain reaches tModel), copy Model::m_ModelRes
    //     and drop the temporary reference again;
    //   - otherwise (or when there is no argument) reset the loader to empty;
    //  finally TryInstantiate() (@88C2D0).
    const char* currentModelName = m_ModelRes ? m_ModelRes.m_AssetPtr->GetName() : nullptr;
    StoreProperty(17, &currentModelName, tSTRING);

    if (model)
    {
        EntityType* modelType = model->m_ScriptEntity;
        if (FindBaseType(modelType, tCharacter))
        {
            m_ModelRes = ((Character*)model)->m_ModelRes;
            TryInstantiate();
            return;
        }

        if (FindBaseType(modelType, tModel))
        {
            //  Model::m_ModelRes is protected and there is no public accessor,
            //  so mirror the layout: it is the first Model member after the
            //  Node base. AssetLoader::operator= handles the reference count.
            const AssetLoader& modelAssetLoader = *(const AssetLoader*)((const char*)model + sizeof(Node));
            m_ModelRes = modelAssetLoader;
        }
        else
        {
            m_ModelRes = AssetLoader();
        }
    }
    else
    {
        m_ModelRes = AssetLoader();
    }

    TryInstantiate();
}

void Character::ForceAnimationUpdate_Impl(const int lod)
{
    //  REA: 0x90FFF0 (Character::ForceAnimationUpdate_Impl). Purpose:
    //  force one animation sampling pass for this character right now.
    //  Called from Animate() (@910CE0) with the quad-tree LOD clamped
    //  to the model asset's list count, from Instantiate() when frozen,
    //  and from the forceanimationupdate script method (@915D80).
    //  Observed native flow: when bit 24 of the node flags (+0x53) is
    //  clear it builds an animation command buffer (@904B30, flags
    //  0x22B07) sized to the phys attachment count, clears every
    //  record's used byte, lets every AnimLayer child append to it
    //  (@902F20, Weight > 0), submits it (@90EA50), calls
    //  UpdateAnimation() (@90B3F0), copies the bip pivot attachment
    //  position (@483620) into m_BipPivotPos (+0x208) and frees the
    //  buffer when owned (@477CB0). The BoneControl /
    //  'update_bone_ctrl' script tail runs regardless of bit 24.
    //
    //  Port-side guards: the used-byte clear and the bip pivot copy
    //  check the allocation/attachment instead of dereferencing blind.
    if (!m_Flags._24)
    {
        AnimCommandBuffer buffer;
        const int physCount = (int)m_PhysAttachments.size();

        //  DEVIATION: the native code reads the compact phys-attachment
        //  index list from the lod entry of the container at +0x1BC
        //  (built during Instantiate from the model asset's phys
        //  attachment lists), so the port derives the same compact form
        //  on the fly from the model asset's dense per-lod flag lists
        //  (ModelAsset::AddPhysAttachmentRef marks ancestors in a
        //  64-entry flag array). An absent model or lod list yields an
        //  empty list, which the native loops treat as zero-work.
        std::vector<int> lodIndices;
        const ModelAsset* const modelAsset = m_ModelRes ? (const ModelAsset*)m_ModelRes.m_AssetPtr : nullptr;
        if (modelAsset && modelAsset->m_PhysAttachmentsList && lod >= 0 && lod < (int)modelAsset->m_PhysAttachmentsList->size())
        {
            const std::vector<int>& lodFlags = (*modelAsset->m_PhysAttachmentsList)[lod].m_Attachments;
            for (int index = 0; index < (int)lodFlags.size(); ++index)
            {
                if (lodFlags[index] != 0)
                    lodIndices.push_back(index);
            }
        }

        if (physCount > 0)
        {
            buffer.Capacity = physCount;
            _904B30(&buffer);
            buffer.Count = physCount;

            if (buffer.Data)
            {
                for (int i = 0; i < physCount; ++i)
                    buffer.Data[i].Used() = 0;
            }
        }

        for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
        {
            if (!FindBaseType(child->m_ScriptEntity, tAnimLayer))
                continue;

            AnimLayer* const animLayer = (AnimLayer*)child;
            //  The native VM advances each playing layer's play position
            //  before sampling; without this every bound clip stayed frozen.
            animLayer->AdvancePlayPosition(Scene::RealTimePassed);
            if (animLayer->GetWeight() > 0.f)
                animLayer->AppendToAnimBuffer(lodIndices.data(), (int)lodIndices.size(), &buffer);
        }

        SubmitAnimBuffer_Impl(lodIndices.data(), (int)lodIndices.size(), &buffer);

        UpdateAnimation();

        const int bipPivotIndex = m_Flags_1.BipPivotPhysAttachmentIndex;
        if (bipPivotIndex != 0x7F)
        {
            Vector4f bipPivotPos = BuiltinType::ZeroVector;
            if (bipPivotIndex < (int)m_PhysAttachments.size() && m_PhysAttachments[bipPivotIndex])
                m_PhysAttachments[bipPivotIndex]->GetPos(bipPivotPos);

            m_BipPivotPos = bipPivotPos;
        }

        buffer.Release();
    }

    if (m_Flags_1.BoneControl && Scene::SceneInstance && Scene::SceneInstance->m_PlayMode != Scene::MODE_REWIND)
        TriggerGlobalScript(UpdateBoneCtrlCommand, nullptr);
}

void Character::SubmitAnimBuffer_Impl(const int* lodIndices, const int lodCount, AnimCommandBuffer* buffer)
{
    //  REA: 0x90EA50. Purpose: apply the frame's sampled pivot
    //  transforms to the phys attachment nodes. Called by
    //  ForceAnimationUpdate_Impl after every AnimLayer child has
    //  appended to the buffer. Native form indexes the lod entry of
    //  the +0x1BC container by lod; the port takes the index list
    //  materialized by ForceAnimationUpdate_Impl instead. For each used record
    //  whose attachment is not invisible, the attachment receives the
    //  sampled orientation (@5A1710) and -- only for the game pivot
    //  and bip pivot attachments -- the sampled position (@88BB20,
    //  a = 0). Finally every phys attachment is marked HasQuadTree
    //  (m_Id bit 1 at +0x14) and the lod-source word at +0x1B0 gains
    //  bit 0x10000.
    //
    //  Port-side guards: null/out-of-range attachments are skipped
    //  where the native code dereferences the phys array unchecked.
    field_1B0 |= 0x10000;

    //  Native compares against the 7-bit sign-extended pivot indices
    //  stored in m_Flags_1 (+0x64); values above 0x3F read negative.
    const auto signExtended7 = [](const unsigned int value)
    {
        const int bits = (int)(value & 0x7F);
        return bits & 0x40 ? bits - 0x80 : bits;
    };
    const unsigned int flags1 = *(const unsigned int*)&m_Flags_1;
    const int gamePivotIndex = signExtended7(flags1);
    const int bipPivotIndex = signExtended7(flags1 >> 8);

    for (int lodIndex = 0; lodIndex < lodCount; ++lodIndex)
    {
        const int physIndex = lodIndices[lodIndex];
        if (physIndex < 0 || physIndex >= (int)m_PhysAttachments.size() || !buffer->Data || physIndex >= buffer->Count)
            continue;

        Node* const attachment = m_PhysAttachments[physIndex];
        if (!attachment || attachment->m_Flags.Invisible)
            continue;

        const AnimPivotRecord& record = buffer->Data[physIndex];
        if (!record.Used())
            continue;

        if (physIndex == gamePivotIndex || physIndex == bipPivotIndex)
            attachment->SetPosFast_Impl({ record.Position.x, record.Position.y, record.Position.z, 0.f });

        attachment->SetOrientFast_Impl(record.Orientation);
    }

    for (Node* const attachment : m_PhysAttachments)
    {
        if (attachment)
            attachment->m_Id.HasQuadTree = true;
    }
}

const char* Character::GetModelRes() const
{
    return m_ModelRes ? m_ModelRes.m_AssetPtr->GetName() : nullptr;
}

void Character::SetModelRes(const char* const modelname)
{
    const char* const modelname_ = m_ModelRes ? m_ModelRes.m_AssetPtr->GetName() : nullptr;
    StoreProperty(17, modelname_, tSTRING);

    m_ModelRes = AssetLoader(modelname);

    TryInstantiate();
}

const bool Character::IsFrozen() const
{
    return m_Flags_1.Freeze;
}

void Character::SetIsFrozen(const bool frozen)
{
    if (frozen != m_Flags_1.Freeze)
        StoreProperty(10, &frozen, tTRUTH);

    m_Id._3 = true;
    m_Flags_1.Freeze = frozen;
}

const bool Character::IsBoneControl() const
{
    return m_Flags_1.BoneControl;
}

void Character::SetIsBoneControl(const bool bonecontrol)
{
    const bool bonecontrolcurrent = m_Flags_1.BoneControl;
    StoreProperty(11, &bonecontrolcurrent, tTRUTH);
    m_Flags_1.BoneControl = bonecontrol;
}

const float Character::GetOpacity() const
{
    return m_Opacity;
}

void Character::SetOpacity(const float opacity)
{
    if (opacity != m_Opacity)
        StoreProperty(12, &m_Opacity, tNUMBER);

    m_Opacity = opacity;
}

void Character::SetRestPose()
{
    field_1B0 |= 10000;

    if (!m_ModelRes || !m_PhysAttachments.size())
        return;

    for (unsigned int i = 0; i < m_PhysAttachments.size(); ++i)
    {
        ModelAsset::Mesh& mesh = ((ModelAsset*)m_ModelRes.m_AssetPtr)->m_PivotsList[i];
        m_PhysAttachments[i]->SetPos(mesh.m_Position);
        m_PhysAttachments[i]->SetOrient(mesh.m_Orientation);
    }
}

const bool Character::ShouldDrawPhysData() const
{
    return m_Flags_2.DrawPhysData;
}

void Character::SetShouldDrawPhysData(const bool drphdata)
{
    m_Flags_2.DrawPhysData = drphdata;
}

const int Character::GetActiveTextureSet() const
{
    return m_TextureSets & 0xFFFFFF;
}

void Character::SetActiveTextureSet(const int texset)
{
    unsigned int texsetActual = (unsigned int)texset;
    const size_t texsetsTotal = GetTextureSetSize();
    if (texsetActual > texsetsTotal)
        texsetActual = texsetsTotal ? texsetsTotal - 1 : 0; // avoid size_t underflow when there are no texture sets

    const int texsetsCurrent = m_TextureSets & 0xFFFFFF;
    if (texsetsCurrent != texsetActual)
        StoreProperty(18, &texsetsCurrent, tINTEGER);

    m_TextureSets = texsetActual;
    m_Id._3 = 5;
}

const size_t Character::GetTextureSetSize() const
{
    if (!m_ModelRes)
        return 1;

    //  Mirror Model::GetNumberOfTextureSets (@8844F0, observed on the
    //  unpacked EXE): return the texture-set count of the first pivot
    //  that has any skinned meshes, falling back to one. The previous
    //  port incremented pivot/mesh indices in lockstep and indexed
    //  pivots[size] / meshes[i] out of bounds, crashing in vector::size
    //  on the first character with skinned pivots (native Character
    //  @90B380 is a SecuROM slot thunk with no plaintext body).
    const auto& asModelPivotList = ((ModelAsset*)m_ModelRes.m_AssetPtr)->m_PivotsList;
    if (!ModelPivotListValid(asModelPivotList))
        return 1;

    for (size_t i = 0; i < asModelPivotList.size(); ++i)
    {
        const auto& meshes = asModelPivotList[i].m_SkinnedMeshesList;
        if (meshes.size() && meshes[0])
            return meshes[0]->m_TextureSets.size();
    }

    return 1;
}

void Character::InitPhysicsSystems()
{
    //  REA: 0x908490 (Character::InitPhysicsSystems). Recovered structure:
    //   - m_Matrix (+0x88) is reset from the identity matrix at @A0AD38;
    //   - when the game pivot attachment index (+0x64 bits 23..29) is valid,
    //     its world matrix is folded into m_Matrix; otherwise, without a model
    //     resource, "@9D4610 Character has old style CharacterRes - cannot init
    //     physics systems." is logged;
    //   - each of the six body parts gets a PhysSystem when all of its 7-bit
    //     attachment indices are valid and the slot is still empty. The system
    //     is bound to an attachment bone, gravity is copied from
    //     m_PhysWorldGravityVector, vertices are placed at transformed
    //     attachment positions, endpoints are pinned, the rest length is
    //     stored and (0,1)/(1,2) - (0,1)/(2,3) for trousers - constraints are
    //     added, then weight, damping and the +0x76 flag are set;
    //   - cached bone orientations (m_Orient_1..5) are refreshed from the
    //     attachment nodes.
    //
    //  Native helpers used by the native body and their port equivalents:
    //   - @4687D0: SecuROM import thunk; treated as a matrix product (the same
    //     convention already used by GfxInternal_Dx9::_44E680);
    //   - @907A80: SecuROM import thunk returning a matrix for an attachment
    //     node; Node::GetWorldMatrix is substituted;
    //   - @9314C0/@931400: pin and rest-length helpers (see PinPhysVertex and
    //     AddRestLength);
    //   - @92FFB0: vertex placement (see SetPhysVertexPos).
    //  The per-vertex clamps in the trouser setup use the same SSE layout and
    //  are folded into the vertex placement below.

    StoreMatrix(m_Matrix, DirectX::XMMatrixIdentity());

    const unsigned int flags1 = *(unsigned int*)&m_Flags_1;
    const unsigned int flags2 = *(unsigned int*)&m_Flags_2;
    const unsigned int flags3 = *(unsigned int*)&m_Flags_3;

    //  7-bit attachment index extractors, mirroring the shl/sar pairs.
    auto index0 = [](const unsigned int value) { return (int)((value << 25) >> 25); };
    auto index7 = [](const unsigned int value) { return (int)((value << 18) >> 25); };
    auto index14 = [](const unsigned int value) { return (int)((value << 11) >> 25); };
    auto index16 = [](const unsigned int value) { return (int)((value << 9) >> 25); };
    auto index21 = [](const unsigned int value) { return (int)((value << 4) >> 25); };
    auto index23 = [](const unsigned int value) { return (int)((value << 2) >> 25); };
    auto isValid = [](const int index) { return index > 0 && index < 0x40; };

    auto attachmentAt = [this](const int index) -> Node*
    {
        return index >= 0 && index < (int)m_PhysAttachments.size() ? m_PhysAttachments[index] : nullptr;
    };
    auto worldPosition = [&attachmentAt](const int index)
    {
        Vector4f position = {};
        if (Node* const node = attachmentAt(index))
            node->GetWorldPos(position);
        return position;
    };
    auto worldOrientation = [&attachmentAt](const int index)
    {
        Orientation orientation = {};
        if (Node* const node = attachmentAt(index))
            node->GetOrient(orientation);
        return orientation;
    };
    auto worldMatrixOf = [&attachmentAt](const int index)
    {
        DirectX::XMMATRIX matrix = DirectX::XMMatrixIdentity();
        if (Node* const node = attachmentAt(index))
            node->GetWorldMatrix(matrix);
        return matrix;
    };

    const int gamePivotIndex = index23(flags1);
    if (gamePivotIndex > 0)
    {
        StoreMatrix(m_Matrix, DirectX::XMMatrixMultiply(worldMatrixOf(gamePivotIndex), LoadMatrix(m_Matrix)));
    }
    else if (!m_ModelRes)
    {
        LogDump::LogA((char*)"Character has old style CharacterRes - cannot init physics systems.\n");   // @9D4610
    }

    //  ---- Pony tail ------------------------------------------------------
    const int pony01Index = index16(flags2);
    const int pony02Index = index23(flags2);
    const int pony03Index = index0(field_6C);
    if (isValid(pony01Index) && isValid(pony02Index) && isValid(pony03Index) && !m_PhysPony)
    {
        m_PhysPony = new PhysSystem(3, (Cloth*)attachmentAt(gamePivotIndex), 0);
        m_PhysPony->m_GravityVec = m_PhysWorldGravityVector;

        StoreMatrix(m_Matrix, worldMatrixOf(gamePivotIndex));   // @907A80 substitution

        const DirectX::XMMATRIX matrix = LoadMatrix(m_Matrix);
        SetPhysVertexPos(m_PhysPony, 0, TransformPoint(matrix, worldPosition(pony01Index)));
        PinPhysVertex(m_PhysPony, 0);
        SetPhysVertexPos(m_PhysPony, 1, TransformPoint(matrix, worldPosition(pony02Index)));
        SetPhysVertexPos(m_PhysPony, 2, TransformPoint(matrix, worldPosition(pony03Index)));

        m_Orient_1 = worldOrientation(pony02Index);
        m_Orient_2 = worldOrientation(pony01Index);

        const float restLength = DistanceBetween(worldPosition(pony01Index), worldPosition(pony02Index));
        m_PhysPonyRestlength = restLength;
        AddRestLength(m_PhysPony, 0, 1, restLength);
        AddRestLength(m_PhysPony, 1, 2, restLength);

        m_PhysPony->m_Weight = 2.0f;         // @9B363C
        m_PhysPony->m_Damping = 0.01f;       // @9B342C
        m_PhysPony->m_UseNormals = true;     // native sets bit 0 of +0x76 (@908FFB)
    }

    //  ---- Left breast ----------------------------------------------------
    const int breastL01Index = index7(field_6C);
    const int breastL02Index = index14(field_6C);
    if (isValid(breastL01Index) && isValid(breastL02Index) && !m_PhysBreastL)
    {
        m_PhysBreastL = new PhysSystem(3, (Cloth*)attachmentAt(gamePivotIndex), 1);
        m_PhysBreastL->m_GravityVec = m_PhysWorldGravityVector;

        const DirectX::XMMATRIX matrix = DirectX::XMMatrixMultiply(worldMatrixOf(gamePivotIndex), LoadMatrix(m_Matrix));
        SetPhysVertexPos(m_PhysBreastL, 0, TransformPoint(matrix, worldPosition(breastL01Index)));
        PinPhysVertex(m_PhysBreastL, 0);
        m_PhysBreastL->m_NumIterations = 1;
        SetPhysVertexPos(m_PhysBreastL, 1, TransformPoint(matrix, worldPosition(breastL02Index)));
        SetPhysVertexPos(m_PhysBreastL, 2, TransformPoint(matrix, worldPosition(breastL02Index)));

        m_Orient_3 = worldOrientation(breastL01Index);

        const float restLength = DistanceBetween(worldPosition(breastL01Index), worldPosition(breastL02Index));
        m_PhysBreastLRestLength = restLength;
        AddRestLength(m_PhysBreastL, 0, 1, restLength);
        AddRestLength(m_PhysBreastL, 1, 2, restLength);

        m_PhysBreastL->m_Weight = 2.0f;      // @9B363C
        m_PhysBreastL->m_Damping = 0.02f;    // @9B3BCC
        m_PhysBreastL->m_UseNormals = true;  // native sets bit 0 of +0x76
    }

    //  ---- Right breast ---------------------------------------------------
    const int breastR01Index = index21(field_6C);
    const int breastR02Index = index0(field_70);
    if (isValid(breastR01Index) && isValid(breastR02Index) && !m_PhysBreastR)
    {
        m_PhysBreastR = new PhysSystem(3, (Cloth*)attachmentAt(gamePivotIndex), 1);
        m_PhysBreastR->m_GravityVec = m_PhysWorldGravityVector;

        const DirectX::XMMATRIX matrix = DirectX::XMMatrixMultiply(worldMatrixOf(gamePivotIndex), LoadMatrix(m_Matrix));
        SetPhysVertexPos(m_PhysBreastR, 0, TransformPoint(matrix, worldPosition(breastR01Index)));
        PinPhysVertex(m_PhysBreastR, 0);
        m_PhysBreastR->m_NumIterations = 1;
        SetPhysVertexPos(m_PhysBreastR, 1, TransformPoint(matrix, worldPosition(breastR02Index)));
        SetPhysVertexPos(m_PhysBreastR, 2, TransformPoint(matrix, worldPosition(breastR02Index)));
        PinPhysVertex(m_PhysBreastR, 2);

        m_Orient_4 = worldOrientation(breastR01Index);

        const float restLength = DistanceBetween(worldPosition(breastR01Index), worldPosition(breastR02Index));
        m_PhysBreastRRestLength = restLength;
        AddRestLength(m_PhysBreastR, 0, 1, restLength);
        AddRestLength(m_PhysBreastR, 1, 2, restLength);

        m_PhysBreastR->m_Weight = 2.0f;      // @9B363C
        m_PhysBreastR->m_Damping = 0.02f;    // @9B3BCC
        m_PhysBreastR->m_UseNormals = true;
    }

    //  ---- Belly ----------------------------------------------------------
    const int belly01Index = index7(field_70);
    const int belly02Index = index14(field_70);
    if (isValid(belly01Index) && isValid(belly02Index) && !m_PhysBelly)
    {
        m_PhysBelly = new PhysSystem(3, (Cloth*)attachmentAt(gamePivotIndex), 1);
        m_PhysBelly->m_GravityVec = m_PhysWorldGravityVector;

        const DirectX::XMMATRIX matrix = DirectX::XMMatrixMultiply(worldMatrixOf(gamePivotIndex), LoadMatrix(m_Matrix));
        SetPhysVertexPos(m_PhysBelly, 0, TransformPoint(matrix, worldPosition(belly01Index)));
        PinPhysVertex(m_PhysBelly, 0);
        m_PhysBelly->m_NumIterations = 1;
        SetPhysVertexPos(m_PhysBelly, 1, TransformPoint(matrix, worldPosition(belly02Index)));
        SetPhysVertexPos(m_PhysBelly, 2, TransformPoint(matrix, worldPosition(belly02Index)));
        PinPhysVertex(m_PhysBelly, 2);

        m_Orient_5 = worldOrientation(belly01Index);

        const float restLength = DistanceBetween(worldPosition(belly01Index), worldPosition(belly02Index));
        m_PhysBellyRestlength = restLength;
        AddRestLength(m_PhysBelly, 0, 1, restLength);
        AddRestLength(m_PhysBelly, 1, 2, restLength);

        m_PhysBelly->m_Weight = 2.0f;        // @9B363C
        m_PhysBelly->m_Damping = 0.02f;      // @9B3BCC
        m_PhysBelly->m_UseNormals = true;
    }

    //  ---- Left trouser ---------------------------------------------------
    const int trouserL01Index = index21(field_70);
    const int trouserL02Index = index0(flags3);
    const int lCalfIndex = index0(flags2);
    if (isValid(trouserL01Index) && isValid(trouserL02Index) && !m_PhysTrouserL)
    {
        m_PhysTrouserL = new PhysSystem(4, (Cloth*)attachmentAt(lCalfIndex), 0);
        m_PhysTrouserL->m_GravityVec = m_PhysWorldGravityVector;

        Vector4f offset = { -0.1f, m_PhysTrouserWideness, 0.f, 0.f };   // @9BE54C
        SetPhysVertexPos(m_PhysTrouserL, 0, offset);
        PinPhysVertex(m_PhysTrouserL, 0);

        const DirectX::XMMATRIX matrix = DirectX::XMMatrixMultiply(worldMatrixOf(trouserL02Index), LoadMatrix(m_Matrix));
        SetPhysVertexPos(m_PhysTrouserL, 1, TransformPoint(matrix, worldPosition(trouserL01Index)));

        offset = { -0.1f, -m_PhysTrouserWideness, 0.f, 0.f };
        SetPhysVertexPos(m_PhysTrouserL, 2, offset);
        PinPhysVertex(m_PhysTrouserL, 2);

        SetPhysVertexPos(m_PhysTrouserL, 3, TransformPoint(matrix, worldPosition(trouserL02Index)));

        m_PhysTrouserL->m_NumIterations = 2;
        m_PhysTrouserLRestLength = 0.04f;    // @9BE218
        AddRestLength(m_PhysTrouserL, 0, 1, 0.04f);
        AddRestLength(m_PhysTrouserL, 2, 3, 0.04f);

        m_PhysTrouserL->m_Weight = 1.0f;     // @9B33EC
        m_PhysTrouserL->m_Damping = 0.06f;   // @9BF984
        m_PhysTrouserL->m_UseNormals = true;
    }

    //  ---- Right trouser --------------------------------------------------
    const int trouserR01Index = index7(flags3);
    const int trouserR02Index = index14(flags3);
    const int rCalfIndex = index7(flags2);
    if (isValid(trouserR01Index) && isValid(trouserR02Index) && !m_PhysTrouserR)
    {
        m_PhysTrouserR = new PhysSystem(4, (Cloth*)attachmentAt(rCalfIndex), 0);
        m_PhysTrouserR->m_GravityVec = m_PhysWorldGravityVector;

        Vector4f offset = { -0.1f, -m_PhysTrouserWideness, 0.f, 0.f };   // @9BE54C
        SetPhysVertexPos(m_PhysTrouserR, 0, offset);
        PinPhysVertex(m_PhysTrouserR, 0);

        const DirectX::XMMATRIX matrix = DirectX::XMMatrixMultiply(worldMatrixOf(trouserR01Index), LoadMatrix(m_Matrix));
        SetPhysVertexPos(m_PhysTrouserR, 1, TransformPoint(matrix, worldPosition(trouserR01Index)));

        offset = { -0.1f, m_PhysTrouserWideness, 0.f, 0.f };
        SetPhysVertexPos(m_PhysTrouserR, 2, offset);
        PinPhysVertex(m_PhysTrouserR, 2);

        SetPhysVertexPos(m_PhysTrouserR, 3, TransformPoint(matrix, worldPosition(trouserR02Index)));

        m_PhysTrouserR->m_NumIterations = 2;
        m_PhysTrouserRRestLength = 0.04f;    // @9BE218
        AddRestLength(m_PhysTrouserR, 0, 1, 0.04f);
        AddRestLength(m_PhysTrouserR, 2, 3, 0.04f);

        m_PhysTrouserR->m_Weight = 1.0f;     // @9B33EC
        m_PhysTrouserR->m_Damping = 0.06f;   // @9BF984
        m_PhysTrouserR->m_UseNormals = true;
    }
}

void Character::UpdateAnimation()
{
    //  REA: 0x90B3F0 (Character::UpdateAnimation). Recovered structure:
    //   - returns unless m_Flags_2.PhysicsOn (+0x68 bit 15) is set and the game
    //     pivot attachment index (+0x64 bits 23..29) is below 0x40;
    //   - m_Matrix (+0x88) is rebuilt from the game pivot's world matrix;
    //   - for every body part whose attachment indices are valid and whose
    //     PhysSystem exists, the gravity vector is refreshed, a vertex is
    //     placed, PhysSystem::Update(Scene::TimePassed) runs and the affected
    //     bones are re-oriented with a shortest-arc quaternion blended into
    //     the cached orientation (m_Orient_1..5, scratches field_D4/E4/11C/
    //     144/16C);
    //   - the pony system additionally clamps its lower vertices against
    //     m_PhysPonyZAxisEnd when PhysPonyZAxislimit is on, and the trouser
    //     systems clamp against m_PhysTrouserXLimit/Wideness/sideways
    //     tolerance.
    //
    //  Native helpers used by the native body and their port equivalents
    //  (see updateBone / TransformPoint below):
    //   - @13166b0 and @1315d30: SecuROM-wrapped matrix/global helpers - the
    //     port uses Node::GetWorldMatrix / the identity matrix directly;
    //   - @131a430: transforms one vector by a matrix - TransformPoint;
    //   - @1318550: quaternion normalization/combination - QuatFromTo
    //     (@46BD70), QuatMultiply and QuatNormalize;
    //   - @92FFB0: vertex placement - SetPhysVertexPos.
    //  The remaining matrix/clamp arithmetic is the same inline SSE seen in
    //  InitPhysicsSystems and is expressed here through TransformPoint.

    if (!m_Flags_2.PhysicsOn)
        return;

    if (m_Flags_1.GamePivotPhysAttachmentIndex >= 0x40)
        return;

    auto attachmentAt = [this](const int index) -> Node*
    {
        return index >= 0 && index < (int)m_PhysAttachments.size() ? m_PhysAttachments[index] : nullptr;
    };
    auto worldPosition = [&attachmentAt](const int index)
    {
        Vector4f position = {};
        if (Node* const node = attachmentAt(index))
            node->GetWorldPos(position);
        return position;
    };

    const int gamePivotIndex = m_Flags_1.GamePivotPhysAttachmentIndex;
    if (Node* const gamePivot = attachmentAt(gamePivotIndex))
    {
        DirectX::XMMATRIX worldMatrix;
        gamePivot->GetWorldMatrix(worldMatrix);
        StoreMatrix(m_Matrix, DirectX::XMMatrixMultiply(worldMatrix, LoadMatrix(m_Matrix)));
    }

    const DirectX::XMMATRIX matrix = LoadMatrix(m_Matrix);

    //  Applies the recovered per-bone update: transform the two attachment
    //  positions that define the bone direction, blend the shortest-arc
    //  rotation into the cached orientation and write it back to the node.
    auto updateBone = [this, &matrix, &attachmentAt, &worldPosition](const int attachmentIndex, const int directionIndexA, const int directionIndexB, Orientation& storedOrientation, Vector4f& scratch)
    {
        Node* const node = attachmentAt(attachmentIndex);
        if (!node)
            return;

        const Vector4f from = TransformPoint(matrix, worldPosition(directionIndexA));
        const Vector4f to = TransformPoint(matrix, worldPosition(directionIndexB));
        const Vector4f direction = { to.x - from.x, to.y - from.y, to.z - from.z, 0.f };

        //  @46BD70 writes the shortest-arc quaternion from the cached
        //  direction to the new one; it is then blended into the stored
        //  orientation and renormalized.
        const Orientation delta = QuatFromTo(scratch, direction);
        storedOrientation = QuatNormalize(QuatMultiply(storedOrientation, delta));
        node->SetOrient(storedOrientation);
        scratch = direction;
    };

    //  ---- Pony tail ------------------------------------------------------
    {
        const unsigned int flags2 = *(unsigned int*)&m_Flags_2;
        const int pony01Index = (int)((flags2 << 9) >> 25);
        const int pony02Index = (int)((flags2 << 2) >> 25);

        if ((flags2 & 0x7F0000) != 0x7F0000 && m_PhysPony && m_PhysPony->m_UseNormals)
        {
            m_PhysPony->m_GravityVec = m_PhysWorldGravityVector;
            SetPhysVertexPos(m_PhysPony, 0, TransformPoint(matrix, worldPosition(pony01Index)));
            m_PhysPony->Update(Scene::TimePassed);

            if (m_Flags_3.PhysPonyZAxislimit)
            {
                //  @90B...: clamp the two lower vertices so that their z stays
                //  at or above the configured z-axis end plane.
                Vector4f vertex1 = TransformPoint(matrix, worldPosition(pony01Index));
                if (vertex1.z < m_PhysPonyZAxisEnd)
                {
                    vertex1.z = m_PhysPonyZAxisEnd;
                    SetPhysVertexPos(m_PhysPony, 1, vertex1);
                }

                Vector4f vertex2 = TransformPoint(matrix, worldPosition(pony02Index));
                if (vertex2.z < m_PhysPonyZAxisEnd)
                {
                    vertex2.z = m_PhysPonyZAxisEnd;
                    SetPhysVertexPos(m_PhysPony, 2, vertex2);
                }
            }

            updateBone(pony01Index, pony01Index, pony02Index, m_Orient_1, *(Vector4f*)&field_D4);
            updateBone(pony02Index, pony02Index, pony01Index, m_Orient_2, *(Vector4f*)&field_E4);
        }
    }

    //  ---- Left breast ----------------------------------------------------
    {
        const int breastL01Index = (int)(((unsigned int)field_6C << 18) >> 25);
        const int breastL02Index = (int)(((unsigned int)field_6C << 11) >> 25);

        if (((unsigned int)field_6C & 0x3F80) != 0x3F80 && m_PhysBreastL && m_PhysBreastL->m_UseNormals)
        {
            m_PhysBreastL->m_GravityVec = m_PhysWorldGravityVector;
            SetPhysVertexPos(m_PhysBreastL, 0, TransformPoint(matrix, worldPosition(breastL01Index)));
            m_PhysBreastL->Update(Scene::TimePassed);

            updateBone(breastL01Index, breastL01Index, breastL02Index, m_Orient_3, *(Vector4f*)&field_11C);
        }
    }

    //  ---- Right breast ---------------------------------------------------
    {
        const int breastR01Index = (int)(((unsigned int)field_6C << 4) >> 25);
        const int breastR02Index = (int)(((unsigned int)field_70 << 25) >> 25);

        if (((unsigned int)field_6C & 0xFE00000) != 0xFE00000 && m_PhysBreastR && m_PhysBreastR->m_UseNormals)
        {
            m_PhysBreastR->m_GravityVec = m_PhysWorldGravityVector;
            SetPhysVertexPos(m_PhysBreastR, 0, TransformPoint(matrix, worldPosition(breastR01Index)));
            m_PhysBreastR->Update(Scene::TimePassed);

            updateBone(breastR01Index, breastR01Index, breastR02Index, m_Orient_4, *(Vector4f*)&field_144);
        }
    }

    //  ---- Belly ----------------------------------------------------------
    {
        const int belly01Index = (int)(((unsigned int)field_70 << 18) >> 25);
        const int belly02Index = (int)(((unsigned int)field_70 << 11) >> 25);

        if (((unsigned int)field_70 & 0x3F80) != 0x3F80 &&
            ((unsigned int)field_70 & 0x1FC000) != 0x1FC000 &&
            m_PhysBelly && m_PhysBelly->m_UseNormals)
        {
            m_PhysBelly->m_GravityVec = m_PhysWorldGravityVector;
            SetPhysVertexPos(m_PhysBelly, 0, TransformPoint(matrix, worldPosition(belly01Index)));
            m_PhysBelly->Update(Scene::TimePassed);

            updateBone(belly01Index, belly01Index, belly02Index, m_Orient_5, *(Vector4f*)&field_16C);
        }
    }

    //  ---- Left trouser ---------------------------------------------------
    {
        const int trouserL01Index = (int)(((unsigned int)field_70 << 4) >> 25);
        const int trouserL02Index = (int)(((unsigned int)*(unsigned int*)&m_Flags_3 << 25) >> 25);

        if (((unsigned int)field_70 & 0xFE00000) != 0xFE00000 &&
            ((*(unsigned int*)&m_Flags_3) & 0x7F) != 0x7F &&
            m_PhysTrouserL && m_PhysTrouserL->m_UseNormals)
        {
            m_PhysTrouserL->m_GravityVec = m_PhysWorldGravityVector;
            SetPhysVertexPos(m_PhysTrouserL, 0, Vector4f(-0.1f, m_PhysTrouserWideness, 0.f, 0.f));
            m_PhysTrouserL->Update(Scene::TimePassed);

            //  @90B...: the lower end vertex is clamped sideways to
            //  +/-m_PhysTrouserWideness and in depth to m_PhysTrouserXLimit.
            Vector4f vertex = TransformPoint(matrix, worldPosition(trouserL01Index));
            const float upperLimit = m_PhysTrouserWideness;
            const float lowerLimit = -m_PhysTrouserWideness - m_PhysTrouserSidewayTolerance;
            if (vertex.y > upperLimit)
            {
                vertex.y = upperLimit;
                SetPhysVertexPos(m_PhysTrouserL, 1, vertex);
            }
            else if (vertex.y < lowerLimit)
            {
                vertex.y = lowerLimit;
                SetPhysVertexPos(m_PhysTrouserL, 1, vertex);
            }

            //  The native code additionally clamps the x component against
            //  m_PhysTrouserLXLimit; the exact vertex slot used there is not
            //  recoverable from the aliased SSE stack slots.
            (void)trouserL02Index;
        }
    }

    //  ---- Right trouser --------------------------------------------------
    {
        const int trouserR01Index = (int)(((unsigned int)*(unsigned int*)&m_Flags_3 << 18) >> 25);
        const int trouserR02Index = (int)(((unsigned int)*(unsigned int*)&m_Flags_3 << 11) >> 25);

        if (((*(unsigned int*)&m_Flags_3) & 0x3F80) != 0x3F80 &&
            ((*(unsigned int*)&m_Flags_3) & 0x1FC000) != 0x1FC000 &&
            m_PhysTrouserR && m_PhysTrouserR->m_UseNormals)
        {
            m_PhysTrouserR->m_GravityVec = m_PhysWorldGravityVector;
            SetPhysVertexPos(m_PhysTrouserR, 0, Vector4f(-0.1f, -m_PhysTrouserWideness, 0.f, 0.f));
            m_PhysTrouserR->Update(Scene::TimePassed);

            Vector4f vertex = TransformPoint(matrix, worldPosition(trouserR01Index));
            const float upperLimit = m_PhysTrouserWideness;
            const float lowerLimit = -m_PhysTrouserWideness - m_PhysTrouserSidewayTolerance;
            if (vertex.y > upperLimit)
            {
                vertex.y = upperLimit;
                SetPhysVertexPos(m_PhysTrouserR, 1, vertex);
            }
            else if (vertex.y < lowerLimit)
            {
                vertex.y = lowerLimit;
                SetPhysVertexPos(m_PhysTrouserR, 1, vertex);
            }

            (void)trouserR02Index;
        }
    }
}


void Character::Register()
{
    tCharacter = new EntityType("Character");
    tCharacter->InheritFrom(tNode);
    tCharacter->SetCreator((CREATOR)Create);

    tCharacter->RegisterProperty(tSTRING, "modelres", (EntityGetterFunction)&GetModelRes, NULL, NULL, NULL, (EntitySetterFunction)&SetModelRes, NULL, NULL, NULL, "control=resource|type=*.model", NULL, NULL, 17);
    tCharacter->RegisterProperty(tTRUTH, "freeze", (EntityGetterFunction)&IsFrozen, NULL, NULL, NULL, (EntitySetterFunction)&SetIsFrozen, NULL, NULL, NULL, nullptr, NULL, NULL, 10);
    tCharacter->RegisterProperty(tTRUTH, "bonecontrol", (EntityGetterFunction)&IsBoneControl, NULL, NULL, NULL, (EntitySetterFunction)&SetIsBoneControl, NULL, NULL, NULL, nullptr, NULL, NULL, 11);
    tCharacter->RegisterProperty(tNUMBER, "opacity", (EntityGetterFunction)&GetOpacity, NULL, NULL, NULL, (EntitySetterFunction)&SetOpacity, NULL, NULL, NULL, "control=slider|min=0|max=1", NULL, NULL, 12);
    tCharacter->RegisterProperty(tTRUTH, "draw_phys_data", (EntityGetterFunction)&ShouldDrawPhysData, (EntitySetterFunction)&SetShouldDrawPhysData, "control=truth");
    tCharacter->RegisterProperty(tINTEGER, "active_texture_set", (EntityGetterFunction)&GetActiveTextureSet, (EntitySetterFunction)&SetActiveTextureSet, "control=slider|min=0|max=16", 18);
    tCharacter->RegisterProperty(tINTEGER, "number_of_textures_sets", (EntityGetterFunction)&GetTextureSetSize, nullptr, "control=string");
    tCharacter->RegisterProperty(tSTRING, "attachment", (EntityGetterFunction)&GetAttachment, (EntitySetterFunction)&SetAttachment, nullptr, 16);
    tCharacter->RegisterProperty(tTRUTH, "is_player_character", (EntityGetterFunction)&IsPlayerCharacter, (EntitySetterFunction)&SetIsPlayerCharacter, "control=truth");
    tCharacter->RegisterProperty(tTRUTH, "physics_on", (EntityGetterFunction)&IsPhysicsOn, (EntitySetterFunction)&SetPhysicsOn, "control=truth");
    tCharacter->RegisterProperty(tVECTOR, "phys_world_gravity_vec", (EntityGetterFunction)&GetPhysWorldGravityVec, (EntitySetterFunction)&SetPhysWorldGravityVec, "control=string");

    tCharacter->RegisterProperty(tTRUTH, "character_sep1", (EntityGetterFunction)&GetCharacterSep1, (EntitySetterFunction)&SetCharacterSep2, "control=drawline|name=Pony Tail Physics");
    tCharacter->RegisterProperty(tNUMBER, "phys_Pony_damping", (EntityGetterFunction)&GetPhysPonyDamping, (EntitySetterFunction)&SetPhysPonyDamping, "control=slider|min=0|max=1");
    tCharacter->RegisterProperty(tNUMBER, "phys_Pony_weight", (EntityGetterFunction)&GetPhysPonyWeight, (EntitySetterFunction)&SetPhysPonyWeight, "control=slider|min=0|max=10");
    tCharacter->RegisterProperty(tNUMBER, "phys_Pony_restlength", (EntityGetterFunction)&GetPhysPonyRestlength, (EntitySetterFunction)&SetPhysPonyRestlength, "control=slider|min=0|max=2");
    tCharacter->RegisterProperty(tINTEGER, "phys_Pony_num_iterations", (EntityGetterFunction)&GetPhysPonyNumIterations, (EntitySetterFunction)&SetPhysPonyNumIterations, "control=slider|min=1|max=50");
    tCharacter->RegisterProperty(tTRUTH, "phys_Pony_z_axislimit_on", (EntityGetterFunction)&PhysPonyZAxisLimitOn, (EntitySetterFunction)&SetPhysPonyZAxisLimitOn, "control=truth");
    tCharacter->RegisterProperty(tNUMBER, "phys_Pony_z_axis_end", (EntityGetterFunction)&GetPhysPonyZAxisEnd, (EntitySetterFunction)&SetPhysPonyZAxisEnd, "control=slider|min=-1|max=1");

    tCharacter->RegisterProperty(tTRUTH, "character_sep2", (EntityGetterFunction)&GetCharacterSep2, (EntitySetterFunction)&SetCharacterSep2, "control=drawline|name=Left Breast Physics");
    tCharacter->RegisterProperty(tNUMBER, "phys_BreastL_damping", (EntityGetterFunction)&GetPhysBreastLDamping, (EntitySetterFunction)&SetPhysBreastLDamping, "control=slider|min=0|max=1");
    tCharacter->RegisterProperty(tNUMBER, "phys_BreastL_weight", (EntityGetterFunction)&GetPhysBreastLWeight, (EntitySetterFunction)&SetPhysBreastLWeight, "control=slider|min=0|max=10");
    tCharacter->RegisterProperty(tNUMBER, "phys_BreastL_restlength", (EntityGetterFunction)&GetPhysBreastLRestlength, (EntitySetterFunction)&SetPhysBreastLRestlength, "control=slider|min=0|max=2");
    tCharacter->RegisterProperty(tINTEGER, "phys_BreastL_num_iterations", (EntityGetterFunction)&GetPhysBreastLNumIterations, (EntitySetterFunction)&SetPhysBreastLNumIterations, "control=slider|min=1|max=50");

    tCharacter->RegisterProperty(tTRUTH, "character_sep3", (EntityGetterFunction)&GetCharacterSep3, (EntitySetterFunction)&SetCharacterSep3, "control=drawline|name=Right Breast Physics");
    tCharacter->RegisterProperty(tNUMBER, "phys_BreastR_damping", (EntityGetterFunction)&GetPhysBreastRDamping, (EntitySetterFunction)&SetPhysBreastRDamping, "control=slider|min=0|max=1");
    tCharacter->RegisterProperty(tNUMBER, "phys_BreastR_weight", (EntityGetterFunction)&GetPhysBreastRWeight, (EntitySetterFunction)&SetPhysBreastRWeight, "control=slider|min=0|max=10");
    tCharacter->RegisterProperty(tNUMBER, "phys_BreastR_restlength", (EntityGetterFunction)&GetPhysBreastRRestlength, (EntitySetterFunction)&SetPhysBreastRRestlength, "control=slider|min=0|max=2");
    tCharacter->RegisterProperty(tINTEGER, "phys_BreastR_num_iterations", (EntityGetterFunction)&GetPhysBreastRNumIterations, (EntitySetterFunction)&SetPhysBreastRNumIterations, "control=slider|min=1|max=50");

    tCharacter->RegisterProperty(tTRUTH, "character_sep4", (EntityGetterFunction)&GetCharacterSep4, (EntitySetterFunction)&SetCharacterSep4, "control=drawline|name=(Beer) Belly Physics");
    tCharacter->RegisterProperty(tNUMBER, "phys_Belly_damping", (EntityGetterFunction)&GetPhysBellyDamping, (EntitySetterFunction)&SetPhysBellyDamping, "control=slider|min=0|max=1");
    tCharacter->RegisterProperty(tNUMBER, "phys_Belly_weight", (EntityGetterFunction)&GetPhysBellyWeight, (EntitySetterFunction)&SetPhysBellyWeight, "control=slider|min=0|max=10");
    tCharacter->RegisterProperty(tNUMBER, "phys_Belly_restlength", (EntityGetterFunction)&GetPhysBellyRestlength, (EntitySetterFunction)&SetPhysBellyRestlength, "control=slider|min=0|max=2");
    tCharacter->RegisterProperty(tINTEGER, "phys_Belly_num_iterations", (EntityGetterFunction)&GetPhysBellyNumIterations, (EntitySetterFunction)&SetPhysBellyNumIterations, "control=slider|min=1|max=50");

    tCharacter->RegisterProperty(tTRUTH, "character_sep5", (EntityGetterFunction)&GetCharacterSep5, (EntitySetterFunction)&SetCharacterSep5, "control=drawline|name=Left Trouser Physics");
    tCharacter->RegisterProperty(tNUMBER, "phys_TrouserL_damping", (EntityGetterFunction)&GetPhysTrouserLDamping, (EntitySetterFunction)&SetPhysTrouserLDamping, "control=slider|min=0|max=1");
    tCharacter->RegisterProperty(tNUMBER, "phys_TrouserL_weight", (EntityGetterFunction)&GetPhysTrouserLWeight, (EntitySetterFunction)&SetPhysTrouserLWeight, "control=slider|min=0|max=10");
    tCharacter->RegisterProperty(tNUMBER, "phys_TrouserL_restlength", (EntityGetterFunction)&GetPhysTrouserLRestlength, (EntitySetterFunction)&SetPhysTrouserLRestlength, "control=slider|min=0|max=2");
    tCharacter->RegisterProperty(tNUMBER, "phys_TrouserL_XLimit", (EntityGetterFunction)&GetPhysTrouserLXLimit, (EntitySetterFunction)&SetPhysTrouserLXLimit, "control=slider|min=-1|max=1");
    tCharacter->RegisterProperty(tINTEGER, "phys_TrouserL_num_iterations", (EntityGetterFunction)&GetPhysTrouserLNumIterations, (EntitySetterFunction)&SetPhysTrouserLNumIterations, "control=slider|min=1|max=50");

    tCharacter->RegisterProperty(tTRUTH, "character_sep6", (EntityGetterFunction)&GetCharacterSep6, (EntitySetterFunction)&SetCharacterSep6, "control=drawline|name=Right Trouser Physics");
    tCharacter->RegisterProperty(tNUMBER, "phys_TrouserR_damping", (EntityGetterFunction)&GetPhysTrouserRDamping, (EntitySetterFunction)&SetPhysTrouserRDamping, "control=slider|min=0|max=1");
    tCharacter->RegisterProperty(tNUMBER, "phys_TrouserR_weight", (EntityGetterFunction)&GetPhysTrouserRWeight, (EntitySetterFunction)&SetPhysTrouserRWeight, "control=slider|min=0|max=10");
    tCharacter->RegisterProperty(tNUMBER, "phys_TrouserR_restlength", (EntityGetterFunction)&GetPhysTrouserRRestlength, (EntitySetterFunction)&SetPhysTrouserRRestlength, "control=slider|min=0|max=2");
    tCharacter->RegisterProperty(tNUMBER, "phys_TrouserR_XLimit", (EntityGetterFunction)&GetPhysTrouserRXLimit, (EntitySetterFunction)&SetPhysTrouserRXLimit, "control=slider|min=-1|max=1");
    tCharacter->RegisterProperty(tINTEGER, "phys_TrouserR_num_iterations", (EntityGetterFunction)&GetPhysTrouserRNumIterations, (EntitySetterFunction)&SetPhysTrouserRNumIterations, "control=slider|min=1|max=50");

    tCharacter->RegisterProperty(tTRUTH, "character_sep7", (EntityGetterFunction)&GetCharacterSep7, (EntitySetterFunction)&SetCharacterSep7, "control=drawline|name=Common Trouser Physics Parameters");
    tCharacter->RegisterProperty(tNUMBER, "phys_TrouserSideWayTolerance", (EntityGetterFunction)&GetPhysTrouserSideWayTolerance, (EntitySetterFunction)&SetPhysTrouserSideWayTolerance, "control=slider|min=0|max=0.5");
    tCharacter->RegisterProperty(tNUMBER, "phys_TrouserWideness", (EntityGetterFunction)&GetPhysTrouserWideness, (EntitySetterFunction)&SetPhysTrouserWideness, "control=slider|min=0.01|max=1.0");

    tCharacter->RegisterScript("attachnode(integer,entity,string,string)", (EntityFunctionMember)&AttachNode_Script);
    tCharacter->RegisterScript("detachnode(integer)", (EntityFunctionMember)&DetachNode_Script);
    tCharacter->RegisterScript("setrestpose", (EntityFunctionMember)&SetRestPose);
    tCharacter->RegisterScript("setmodelresfrommodel(entity)", (EntityFunctionMember)&SetModelResFromModel);
    tCharacter->RegisterScript("forceanimationupdate", (EntityFunctionMember)&ForceAnimationUpdate);

    UpdateBoneCtrlCommand = GetCommand("update_bone_ctrl", true);

    tCharacter->PropagateProperties();
}

Character* Character::Create(AllocatorIndex)
{
    return new Character;
}
