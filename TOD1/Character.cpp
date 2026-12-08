#include "Character.h"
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

namespace
{
    //  Walks an entity-type chain looking for 'base' (same pattern as the one
    //  used in AnimLayer.cpp).
    EntityType* FindBaseType(EntityType* type, EntityType* base)
    {
        while (type && type != base)
            type = type->Parent;

        return type;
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

    if (modelAsset)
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

            //  The original also sets node flag 4 when the name is found in the
            //  script database (@950F60); that table lookup is not ported.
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

    if (!modelAsset)
    {
        //  No model: every attachment index becomes 'invalid'.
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

void Character::AttachNode(const unsigned int index, Node* node, const String& nodeName1, const String& nodeName2)
{
    StoreProperty(16, GetAttachment(), tSTRING);
    if (m_AttachedNodesList.size() < index)
        m_AttachedNodesList.resize(index + 1);

    m_AttachedNodesList[index].m_NodeMain = node;
    m_AttachedNodesList[index].m_NodeSecond = (Node*)node->FindNode(nodeName1.m_Str);
    m_AttachedNodesList[index].m_NodeThird = (Node*)node->FindNode(nodeName2.m_Str);
}

void Character::DetachNode(const unsigned int index)
{
    StoreProperty(16, GetAttachment(), tSTRING);
    if (m_AttachedNodesList.size() < index)
        m_AttachedNodesList.resize(index + 1);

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
    if (m_PhysTrouserRRestLength)
    {
        auto& phyTrouserRRestLength = m_PhysTrouserR->m_RestLength;
        for (unsigned int i = 0; i < phyTrouserRRestLength.size(); ++i)
            phyTrouserRRestLength[i].m_RestLengthSquared = restlength;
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
    //  REA: 0x90FFF0 (Character::ForceAnimationUpdate_Impl). Observed: returns
    //  when bit 24 of the node flags (+0x53) is set; otherwise it builds an
    //  animation command buffer (@904B30, command mask 0x22B07), lets every
    //  AnimLayer child append to it (@902F20), submits it (@90EA50), calls
    //  UpdateAnimation() (@90B3F0), copies the game pivot attachment position
    //  into m_BipPivotPos (+0x208) and finally, when BoneControl is set and the
    //  scene is not rewinding, triggers the 'update_bone_ctrl' global script.
    //  The command-buffer helpers have no ported equivalent, so that part is
    //  omitted.
    (void)lod;

    if (m_Flags._24)
        return;

    UpdateAnimation();

    const int bipPivotIndex = m_Flags_1.BipPivotPhysAttachmentIndex;
    if (bipPivotIndex != 0x7F)
    {
        Vector4f bipPivotPos = BuiltinType::ZeroVector;
        if (bipPivotIndex < (int)m_PhysAttachments.size() && m_PhysAttachments[bipPivotIndex])
            m_PhysAttachments[bipPivotIndex]->GetPos(bipPivotPos);

        m_BipPivotPos = bipPivotPos;
    }

    if (m_Flags_1.BoneControl && Scene::SceneInstance && Scene::SceneInstance->m_PlayMode != Scene::MODE_REWIND)
        TriggerGlobalScript(UpdateBoneCtrlCommand, nullptr);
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
        texsetActual = texsetsTotal - 1;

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

    auto& asModelPivotList = ((ModelAsset*)m_ModelRes.m_AssetPtr)->m_PivotsList;
    if (!asModelPivotList.size())
        return 1;

    size_t size = 0;
    size_t i = 0;
    for (; asModelPivotList[i].m_SkinnedMeshesList.size(); ++i)
        if (++size > asModelPivotList.size())
            return 1;

    return asModelPivotList[size].m_SkinnedMeshesList[i]->m_TextureSets.size();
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

    tCharacter->RegisterScript("attachnode(integer,entity,string,string)", (EntityFunctionMember)&AttachNode);
    tCharacter->RegisterScript("detachnode(integer)", (EntityFunctionMember)&DetachNode);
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