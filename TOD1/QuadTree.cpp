#include "QuadTree.h"
#include "Scene.h"
#include "AuxQuadTree.h"

QuadTreeInfo* QuadTreeInfo::Instance;
uint32_t QuadTree::TreesCreated;

QuadTree::QuadTree(const uint32_t nodes, const uint32_t a2)
{
    if (!QuadTreeInfo::Instance)
    {
        QuadTreeInfo::Instance = new QuadTreeInfo();
        QuadTreeInfo::Instance->field_8 = (uint8_t*)MemoryManager::AllocatorsList[DEFAULT]->AllocateAligned(0x8000, 64, __FILE__, __LINE__);
        QuadTreeInfo::Instance->field_4 = (uint8_t*)MemoryManager::AllocatorsList[SCRATCHPAD]->AllocateAligned(256, 16, __FILE__, __LINE__);
    }

    LeafsTotal = nodes * 2;
    field_8 = a2;
    field_C = (int32_t)(Math::RoundWeird((float)a2) / Math::RoundWeird(2.f));
    field_10 = (int32_t)(Math::RoundWeird((float)(nodes / a2)) / Math::RoundWeird(2.f) + 1.0);

    TreesCreated++;

    field_0 = _89A3E0();

    Scene::QuadTreeNode& kdtreeNode = Scene::MainQuadTreeNodes[field_0];
    kdtreeNode.field_1B &= 252 | 2;
    kdtreeNode.field_18 = -1;
    kdtreeNode.field_1A = 0;

    for (uint32_t i = 0; i < 4; ++i)
    {
        kdtreeNode.field_0[i] = -1;
        kdtreeNode.field_8[i] = 0;
    }

    NoFreeNodes = false;

    QuadTreeInfo::Instance->field_24 = 0;
    QuadTreeInfo::Instance->field_20 = -1;
}

int16_t QuadTree::_89A3E0()
{
    if (Scene::_A120E8 == -1)
    {
        if (!NoFreeNodes)
        {
            LogDump::LogA("\n\n\t*** WARNING: QuadTree ran out of nodes (%d nodes allocated)! ***\n\n\n", Scene::QuadTreeNodesAllocated);
            NoFreeNodes = true;
        }

        return -1;
    }
    else
    {
        const int16_t currentIndex = Scene::_A120E8;
        const int16_t nextIndex = Scene::MainQuadTreeNodes[currentIndex].field_0[0];
        Scene::_A120E8 = nextIndex < 0 ? -1 : static_cast<int16_t>(nextIndex + 1);
        return currentIndex;
    }
}

AuxQuadTree* QuadTree::GetFirstNode() const
{
    const uint32_t depth = clamp(QuadTreeInfo::Instance->field_30, 0, 64);
    if (!depth)
    {
        QuadTreeInfo::Instance->field_0 = 0;
        QuadTreeInfo::Instance->field_20 = -1;
        QuadTreeInfo::Instance->field_24 = 0;

        return nullptr;
    }

    QuadTreeInfo::Instance->field_2C = -1;
    QuadTreeInfo::Instance->field_28++;
    QuadTreeInfo::Instance->field_38 = 1;

    uint8_t* oldRef = QuadTreeInfo::Instance->field_4;
    if (QuadTreeInfo::Instance->field_30 > 64)
        memcpy(QuadTreeInfo::Instance->field_4, QuadTreeInfo::Instance->field_8, 4 * depth);

    QuadTreeInfo::Instance->field_0 = oldRef;

    return GetNextNode(nullptr);
}

AuxQuadTree* QuadTree::GetNextNode(const AuxQuadTree* entry) const
{
    //  @488360 (observed disasm @488360-488436): walks the packed
    //  entry-word buffer in the global QuadTreeInfo (@A3B57C; `this` is
    //  ignored). The walked entries are the 88-byte AuxQuadTree objects
    //  (collector @488A88 / insert @8A69F5: +0x18 traversal stamp,
    //  +0x1C UserType mask, +0x20..2C per-bucket next links), NOT Nodes -
    //  the previous Node* signature applied those offsets to the wrong
    //  object. Packed word: entry = word & ~3, bucket = word & 3
    //  (kept in field_34 for the chain walks). Null argument advances
    //  the packed-word cursor (field_2C), refilling the 256-byte scratch
    //  (field_4) from field_8 in 64-dword chunks (field_38) once the
    //  cursor passes 0x100 bytes; exhaustion (field_2C == field_30)
    //  resets field_0/field_20/field_24 (@48840F). Entries already
    //  stamped with the current traversal stamp (field_28, bumped by
    //  GetFirstNode) or failing the field_20 mask (-1 = accept all) are
    //  skipped via their bucket chain; accepted entries are stamped.
    QuadTreeInfo* info = QuadTreeInfo::Instance;
    const int filterMask = info->field_20;
    AuxQuadTree* current = const_cast<AuxQuadTree*>(entry);

    const auto bucketNext = [info](AuxQuadTree* e) -> AuxQuadTree*
    {
        return ((AuxQuadTree**)&e->field_20)[info->field_34];
    };

    for (;;)
    {
        if (!current)
        {
            if (++info->field_2C == info->field_30)
            {
                info->field_0 = nullptr;
                info->field_20 = -1;
                info->field_24 = 0;
                return nullptr;
            }

            if (info->field_0 - info->field_4 >= 0x100)
            {
                const int chunk = info->field_38;
                int remain = info->field_30 - (chunk << 6);
                const int count = remain < 0x40 ? remain : 0x40;
                memcpy(info->field_4, info->field_8 + (chunk << 8), count * sizeof(uint32_t));
                info->field_0 = info->field_4;
                info->field_38 = chunk + 1;
            }

            const uint32_t* cursor = (const uint32_t*)info->field_0;
            const uint32_t word = *cursor;
            info->field_34 = (int)(word & 3);
            current = (AuxQuadTree*)(uintptr_t)(word & ~3u);
            info->field_0 = (uint8_t*)(cursor + 1);
        }
        else
        {
            current = bucketNext(current);
        }

        if (!current)
            continue;

        for (;;)
        {
            const bool stamped = current->field_18 == info->field_28;
            const bool masked = filterMask == -1 || (current->m_UserType & filterMask);
            if (!stamped && masked)
            {
                current->field_18 = info->field_28;
                return current;
            }

            current = bucketNext(current);
            if (!current)
                break;
        }
    }
}

QuadTreeInfo::QuadTreeInfo()
{
    field_C = 0.f;
    field_10 = 0.f;
    field_14 = 0.f;
    field_0 = 0;
    field_4 = 0;
    field_18 = 0.f;
    field_1C = 0.f;
    field_20 = -1;
    field_24 = 0;
    field_28 = 0;
    field_30 = 0;
    field_34 = 0;
    field_38 = 0;
    field_3C = 0;
    field_40 = 0;
    field_44 = 0;
    field_48 = 0;
    field_4C = 0;
    field_50 = 0;
    field_54 = 0;
    field_58 = 0;
}

const uint8_t QuadTreeNode::SetLodLevel(const Vector4f&, const uint32_t factor)
{
    const double lodDistanceSqrt = sqrt((double)((uint32_t)LodDistance));
    const uint32_t lodThresholdAdjusted = (uint32_t)lodDistanceSqrt * 64 * LodThreshold;
    const uint32_t lodFactorAdjusted = (uint32_t)(float)((float)(factor << 12) * Script::LodFactor);

    Lod = 0;
    if (lodFactorAdjusted < lodThresholdAdjusted)
    {
        Lod = 1;
        if (lodFactorAdjusted < (lodThresholdAdjusted / 4))
            Lod = 2;
    }

    const uint32_t lodFadeAdjusted = 64 * (FadeThreshold & 127) * ((uint32_t)lodDistanceSqrt - Script::MinFadeDist);
    const uint32_t lodFadeFactorAdjusted = (uint32_t)(float)((float)(factor << 11) * Script::LodFactor);
    const uint32_t lodFadeThresholdAdjusted = lodFadeAdjusted - (lodFadeAdjusted >> (2 - (FadeThreshold >> 7)));

    LodFade = -1;
    if (lodFadeFactorAdjusted < lodFadeAdjusted)
    {
        if (lodFadeFactorAdjusted >= lodFadeThresholdAdjusted)
        {
            LodFade = (1.0 - (double)(lodFadeAdjusted - lodFadeFactorAdjusted) / (double)(lodFadeAdjusted - lodFadeThresholdAdjusted)) * 255.0;
            return Lod;
        }

        LodFade = 0;
        Lod = 6;
    }

    return Lod;
}

void QuadTreeNode::UpdateSiblings()
{
    if (Parent->FirstSibling == this)
    {
        Parent->FirstSibling = NextSibling;
        Parent = nullptr;
    }
    else
    {
        auto firstSibling = Parent->FirstSibling;
        auto nextSibling = firstSibling->NextSibling;
        if (nextSibling)
        {
            while (nextSibling != this)
            {
                firstSibling = nextSibling;
                nextSibling = nextSibling->NextSibling;
                if (!nextSibling)
                    return;
            }

            firstSibling->NextSibling = nextSibling->NextSibling;
            Parent = nullptr;
        }
    }
}
