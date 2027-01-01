#include "QuadTree.h"
#include "Scene.h"
#include "AuxQuadTree.h"
#include <cstdlib>

QuadTreeInfo* QuadTreeInfo::Instance;
static AuxQuadTreeInfo _auxQuadTreeInfoStorage;
AuxQuadTreeInfo* AuxQuadTreeInfo::Instance = &_auxQuadTreeInfoStorage; //  @A3BE40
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
        //  Free-list link holds the next free cell index (-1 terminates);
        //  the pool is seeded as 0 -> 1 -> ... -> -1 by
        //  Scene::AllocateMainQuadTreeNodes, and frees (@89A4B0) push a
        //  cell back with its old head.
        const int16_t nextIndex = Scene::MainQuadTreeNodes[currentIndex].field_0[0];
        Scene::_A120E8 = nextIndex;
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

    //  @488A88 collector (observed): recursively walks the main quad
    //  tree cells overlapping the seeded query box (QuadTreeInfo
    //  fields +0x3C..0x48 cell-space bounds), emitting bucket-head
    //  entry pointers tagged with their bucket index (low 2 bits)
    //  into the scratch word buffer (field_4/field_0 cursor),
    //  flushing full 64-word chunks to the big buffer (field_8,
    //  counted by field_30) as the scratch fills. Depth field_50
    //  starts at the tree depth (field_10) and the field_54/58
    //  quadrant origins accumulate one bit per level.
    void QuadTree::CollectNodes(QuadTreeInfo* info, const int16_t cellIndex)
    {
        Scene::QuadTreeNode& cell = Scene::MainQuadTreeNodes[cellIndex];
        info->field_50--;

        const int midX = info->field_58 + (1 << info->field_50);
        const int midY = info->field_54 + (1 << info->field_50);

        int quadrantBits = 0;
        if (info->field_48 < midX) quadrantBits |= 8;
        if (info->field_44 >= midX) quadrantBits |= 4;
        if (info->field_40 >= midY) quadrantBits |= 2;
        if (info->field_3C < midY) quadrantBits |= 1;

        const int scratchUsed = (int)(info->field_0 - info->field_4) & ~3;
        if (scratchUsed < 0xF0)
        {
            for (int bucket = 0; bucket < 4; ++bucket)
            {
                const uint32_t head = (uint32_t)cell.field_8[bucket];
                if (!head)
                    continue;
                *(uint32_t*)info->field_0 = head | (uint32_t)bucket;
                info->field_0 += 4;
            }
        }
        else
        {
            for (int bucket = 0; bucket < 4; ++bucket)
            {
                uint32_t head = (uint32_t)cell.field_8[bucket];
                if (!head)
                    continue;
                head |= (uint32_t)bucket;
                if ((int)(info->field_0 - info->field_4) >= 0x100)
                {
                    memcpy(info->field_8 + info->field_30 * 4, info->field_4, 0x100);
                    info->field_0 = info->field_4;
                    info->field_30 += 0x40;
                }
                *(uint32_t*)info->field_0 = head;
                info->field_0 += 4;
            }
        }

        const int16_t childMask = cell.field_0[3] & cell.field_0[2] & cell.field_0[1] & cell.field_0[0];
        if (childMask != -1)
        {
            for (int childSlot = 0; childSlot < 4; ++childSlot)
            {
                const int16_t childIndex = cell.field_0[childSlot];
                if (childIndex == -1)
                    continue;

                const int required = (0xA965 >> (childSlot * 4)) & 0xF;
                if ((quadrantBits & required) != required)
                    continue;

                const int savedOriginY = info->field_54;
                const int savedOriginX = info->field_58;
                info->field_54 |= (childSlot & 1) << info->field_50;
                info->field_58 |= (1 - (childSlot >> 1)) << info->field_50;
                CollectNodes(info, childIndex);
                info->field_54 = savedOriginY;
                info->field_58 = savedOriginX;
            }
        }

        info->field_50++;
    }

    //  @8FC980 (body 0x8FC980-0x8FCBE0): CollectNodes @488A88 with a
    //  depth cutoff. Identical cell walk/emission, but a cell only
    //  descends into its children while the query depth span
    //  (QuadTreeInfo::field_24, set to 10 by @8FCBE0) still fits in
    //  the cell's world size (LeafsTotal >> (depth + 1)). Used only by
    //  the dynamic-surround radius query @8FCBE0.
    void QuadTree::CollectNodesWithinDepth(QuadTreeInfo* info, const int16_t cellIndex) const
    {
        Scene::QuadTreeNode& cell = Scene::MainQuadTreeNodes[cellIndex];
        info->field_50--;

        const int midX = info->field_58 + (1 << info->field_50);
        const int midY = info->field_54 + (1 << info->field_50);

        int quadrantBits = 0;
        if (info->field_48 < midX) quadrantBits |= 8;
        if (info->field_44 >= midX) quadrantBits |= 4;
        if (info->field_40 >= midY) quadrantBits |= 2;
        if (info->field_3C < midY) quadrantBits |= 1;

        const int scratchUsed = (int)(info->field_0 - info->field_4) & ~3;
        if (scratchUsed < 0xF0)
        {
            for (int bucket = 0; bucket < 4; ++bucket)
            {
                const uint32_t head = (uint32_t)cell.field_8[bucket];
                if (!head)
                    continue;
                *(uint32_t*)info->field_0 = head | (uint32_t)bucket;
                info->field_0 += 4;
            }
        }
        else
        {
            for (int bucket = 0; bucket < 4; ++bucket)
            {
                uint32_t head = (uint32_t)cell.field_8[bucket];
                if (!head)
                    continue;
                head |= (uint32_t)bucket;
                if ((int)(info->field_0 - info->field_4) >= 0x100)
                {
                    memcpy(info->field_8 + info->field_30 * 4, info->field_4, 0x100);
                    info->field_0 = info->field_4;
                    info->field_30 += 0x40;
                }
                *(uint32_t*)info->field_0 = head;
                info->field_0 += 4;
            }
        }

        const int16_t childMask = cell.field_0[3] & cell.field_0[2] & cell.field_0[1] & cell.field_0[0];
        if (childMask != -1 && info->field_24 <= (LeafsTotal >> ((cell.field_1A + 1) & 0x1F)))
        {
            for (int childSlot = 0; childSlot < 4; ++childSlot)
            {
                const int16_t childIndex = cell.field_0[childSlot];
                if (childIndex == -1)
                    continue;

                const int required = (0xA965 >> (childSlot * 4)) & 0xF;
                if ((quadrantBits & required) != required)
                    continue;

                const int savedOriginY = info->field_54;
                const int savedOriginX = info->field_58;
                info->field_54 |= (childSlot & 1) << info->field_50;
                info->field_58 |= (1 - (childSlot >> 1)) << info->field_50;
                CollectNodesWithinDepth(info, childIndex);
                info->field_54 = savedOriginY;
                info->field_58 = savedOriginX;
            }
        }

        info->field_50++;
    }

void QuadTree::SeedBox(const Vector4f& center, const Vector4f& extents, const int mask)
{
    //  @488D30 (observed): quantize the query box (center +/- extents,
    //  X/Z plane) into cell-space bounds in QuadTreeInfo
    //  (+0x3C minX, +0x40 maxX, +0x48 minZ, +0x44 maxZ), reset the
    //  traversal state, collect overlapping bucket heads from the
    //  root cell, and publish the total packed-word count in
    //  field_30 (words live in the scratch buffer until the first
    //  flush, then in field_8 with scratch holding the tail chunk;
    //  GetFirstNode restores the first chunk into scratch).
    QuadTreeInfo* info = QuadTreeInfo::Instance;
    info->field_20 = mask;

    const float halfTree = (float)(LeafsTotal >> 1);
    info->field_3C = (int)(halfTree + (center.x - extents.x)) >> field_C;
    info->field_40 = (int)(halfTree + (center.x + extents.x)) >> field_C;
    info->field_48 = (int)(halfTree + (center.z - extents.z)) >> field_C;
    info->field_44 = (int)(halfTree + (center.z + extents.z)) >> field_C;
    info->field_50 = field_10;
    info->field_54 = 0;
    info->field_58 = 0;
    info->field_0 = info->field_4;
    info->field_30 = 0;

    CollectNodes(info, field_0);

    const int collected = (int)(info->field_0 - info->field_4) >> 2;
    if (!info->field_30)
    {
        info->field_30 = collected;
        return;
    }

    if (collected)
    {
        memcpy(info->field_8 + info->field_30 * sizeof(uint32_t), info->field_4, collected * sizeof(uint32_t));
        info->field_30 += collected;
    }
}

//  @8FCBE0 (body 0x8FCBE0-0x8FCD0A, home TU QuadTree.cpp): radius-box
//  query seed used by DynamicSurroundGeometry::_8FA270. `this` is
//  Scene::MainQuadTree and the descriptor is QuadTreeInfo::Instance
//  (@A3B57C). Same quantization as SeedBox @488D30 (centre +/- extent
//  on the X/Z plane, shifted by half the tree and divided by the cell
//  size) but it stores the requested depth span (third argument) in
//  field_24 for the depth-limited collector @8FC980, and does not
//  touch the traversal mask (the caller pre-sets field_20 = -1). The
//  tail flush is the SeedBox one at the same descriptor offsets.
void QuadTree::_8FCBE0(const Vector4f& center, const float extent, const float depthSpan)
{
    QuadTreeInfo* const info = QuadTreeInfo::Instance;

    info->field_24 = (int)(depthSpan + 0.5f);

    const float halfTree = (float)(LeafsTotal >> 1);
    info->field_3C = (int)(halfTree + (center.x - extent)) >> field_C;
    info->field_40 = (int)(halfTree + (center.x + extent)) >> field_C;
    info->field_48 = (int)(halfTree + (center.z - extent)) >> field_C;
    info->field_44 = (int)(halfTree + (center.z + extent)) >> field_C;
    info->field_50 = field_10;
    info->field_54 = 0;
    info->field_58 = 0;
    info->field_0 = info->field_4;
    info->field_30 = 0;

    CollectNodesWithinDepth(info, field_0);

    const int collected = (int)(info->field_0 - info->field_4) >> 2;
    if (!info->field_30)
    {
        info->field_30 = collected;
        return;
    }

    if (collected)
    {
        memcpy(info->field_8 + info->field_30 * sizeof(uint32_t), info->field_4, collected * sizeof(uint32_t));
        info->field_30 += collected;
    }
}

namespace
{
    AuxQuadTree*& BucketLink(AuxQuadTree* entry, const int bucket)
    {
        return ((AuxQuadTree**)&entry->field_20)[bucket];
    }

    //  @89A440 (observed): initialize a freshly allocated cell.
    void InitQuadTreeCell(Scene::QuadTreeNode& cell, const int16_t parentIndex, const int slot)
    {
        cell.field_18 = parentIndex;
        cell.field_1A = (parentIndex == -1) ? 0 : (char)(Scene::MainQuadTreeNodes[parentIndex].field_1A + 1);
        cell.field_1B = (char)(((slot < 2) ? 2 : 0) | (cell.field_1B & 0xFC) | (slot & 1));
        for (int i = 0; i < 4; ++i)
        {
            cell.field_0[i] = -1;
            cell.field_8[i] = 0;
        }
    }
}

namespace
{
    //  Purpose: diagnostic for the static quad-tree pool (TOD_QUAD_TRACE).
    //  The pool (Scene::MainQuadTreeNodes), the tree object (Scene::MainQuadTree)
    //  and the cell count are process-wide, while every Scene instance releases
    //  them from its own destructor/release path. A teardown that still walks
    //  nodes after another Scene freed the pool indexes memory that has since
    //  been handed to other allocations (observed: heap-buffer-overflow reading
    //  QuadTreeNode::field_18 in GetCellCenter during Scene::Destroy). Print
    //  the pool state once per hit so the owning transition can be identified.
    void TraceQuadPool(const char* where, const int cellIndex)
    {
        if (!std::getenv("TOD_QUAD_TRACE"))
            return;
        LogDump::LogA("QUADPOOL %s cell=%d pool=%p count=%u tree=%p created=%u\n",
                      where, cellIndex, (void*)Scene::MainQuadTreeNodes,
                      (unsigned)Scene::QuadTreeNodesAllocated,
                      (void*)Scene::MainQuadTree, (unsigned)QuadTree::TreesCreated);
    }

    //  Purpose: true when a cached cell index can be dereferenced in the pool.
    bool IsPoolCellUsable(const int cellIndex)
    {
        return Scene::MainQuadTreeNodes && Scene::QuadTreeNodesAllocated &&
               cellIndex >= 0 && (uint32_t)cellIndex < Scene::QuadTreeNodesAllocated;
    }
}

void QuadTree::GetCellCenter(const int16_t cellIndex, float* centerXY) const
{
    //  @8A6500 (observed): walk the parent chain accumulating quadrant
    //  bits, then map cell-space origin to world center.
    //  Port guard: a cell index cached by a released tree (or a pool that a
    //  sibling Scene already freed) must not be dereferenced; callers treat the
    //  zeroed center as "not placed" and re-insert, which is a no-op once the
    //  pool is gone.
    if (!centerXY)
        return;
    if (!IsPoolCellUsable(cellIndex))
    {
        TraceQuadPool("GetCellCenter", cellIndex);
        centerXY[0] = 0.0f;
        centerXY[1] = 0.0f;
        return;
    }
    const Scene::QuadTreeNode* cell = &Scene::MainQuadTreeNodes[cellIndex];
    const Scene::QuadTreeNode* topCell = cell;
    uint32_t originX = 0;
    uint32_t originY = 0;
    int16_t parent = cell->field_18;
    if (parent != -1)
    {
        //  Port guard: cap the parent walk so a malformed/recycled pool cell
        //  cannot form an infinite loop (native trees are acyclic).
        int steps = 0;
        do
        {
            const uint8_t bits = (uint8_t)cell->field_1B;
            const int shift = (int)(char)field_10 - (int)(char)cell->field_1A;
            originY |= ((bits >> 1) & 1) << (shift & 0x1F);
            originX |= (bits & 1) << (shift & 0x1F);
            topCell = cell;
            if (!IsPoolCellUsable(parent))
                break;
            cell = &Scene::MainQuadTreeNodes[parent];
            parent = cell->field_18;
        } while (parent != -1 && ++steps < 64);
        topCell = cell;
    }

    const int halfLeafs = LeafsTotal / 2;
    const int halfCell = LeafsTotal >> (((int)(char)topCell->field_1A + 1) & 0x1F);
    centerXY[0] = (float)(int)((field_8 * (int)originX - halfLeafs) + halfCell);
    centerXY[1] = (float)(int)((field_8 * (int)originY - halfLeafs) + halfCell);
}

void QuadTree::InsertDescend(AuxQuadTree* entry, const int16_t cellIndex, int bucket, int budget)
{
    //  @8A67F0 (observed): recursive insert. Links the entry into the
    //  current cell when at leaf depth, when the bucket budget is
    //  exhausted by the overlap count, or when cell allocation fails;
    //  otherwise descends into overlapping quadrant children
    //  (allocating them on demand), advancing the bucket index by
    //  the budget after each visited child.
    QuadTreeInfo* info = QuadTreeInfo::Instance;
    Scene::QuadTreeNode& cell = Scene::MainQuadTreeNodes[cellIndex];

    const auto linkLeaf = [&]()
    {
        BucketLink(entry, bucket) = (AuxQuadTree*)(uintptr_t)(uint32_t)cell.field_8[bucket];
        entry->field_10[bucket] = cellIndex;
        entry->field_30 = 0;
        cell.field_8[bucket] = (int)(uintptr_t)entry;
    };

    if (info->field_50 < 1)
    {
        linkLeaf();
        return;
    }

    const int half = 1 << (info->field_50 - 1);
    const int midY = info->field_54 + half;
    const int midX = info->field_58 + half;
    const bool overlap[4] = {
        (info->field_3C < midY) && (midX <= info->field_44),
        (midY <= info->field_40) && (midX <= info->field_44),
        (info->field_48 < midX) && (info->field_3C < midY),
        (info->field_48 < midX) && (midY <= info->field_40),
    };
    const int count = (overlap[0] ? 1 : 0) + (overlap[1] ? 1 : 0) + (overlap[2] ? 1 : 0) + (overlap[3] ? 1 : 0);

    if (budget < count)
    {
        linkLeaf();
        return;
    }

    if (count != 1)
        budget = (count == 2) ? budget / 2 : 1;

    info->field_50--;
    for (int slot = 0; slot < 4; ++slot)
    {
        if (!overlap[slot])
            continue;

        if (cell.field_0[slot] == -1)
        {
            const int16_t newIndex = _89A3E0();
            cell.field_0[slot] = newIndex;
            if (newIndex == -1)
            {
                linkLeaf();
                return;
            }
            InitQuadTreeCell(Scene::MainQuadTreeNodes[newIndex], cellIndex, slot);
        }

        const int savedOriginY = info->field_54;
        const int savedOriginX = info->field_58;
        info->field_54 |= (slot & 1) << info->field_50;
        info->field_58 |= (1 - (slot >> 1)) << info->field_50;
        InsertDescend(entry, cell.field_0[slot], bucket, budget);
        info->field_54 = savedOriginY;
        info->field_58 = savedOriginX;
        bucket += budget;
    }
    info->field_50++;
}

void QuadTree::InsertEntry(AuxQuadTree* entry, const Vector4f& minBounds, const Vector4f& maxBounds)
{
    //  @8A6A30: reset the four bucket cell slots to the -1 sentinel (the
    //  descend links each one), quantize the bounds into cell space, then
    //  descend-insert.
    entry->field_10[0] = entry->field_10[1] = entry->field_10[2] = entry->field_10[3] = -1;

    //  Port guard: with the pool released there is no cell to link into; the
    //  entry simply stays unlinked (the next CreateQuadTrees re-inserts it).
    if (!Scene::MainQuadTreeNodes || !Scene::QuadTreeNodesAllocated)
        return;

    QuadTreeInfo* info = QuadTreeInfo::Instance;
    const float halfTree = (float)(LeafsTotal >> 1);
    info->field_3C = (int)(halfTree + minBounds.x) >> field_C;
    info->field_40 = (int)(halfTree + maxBounds.x) >> field_C;
    info->field_48 = (int)(halfTree + minBounds.z) >> field_C;
    info->field_44 = (int)(halfTree + maxBounds.z) >> field_C;
    info->field_50 = field_10;
    info->field_54 = 0;
    info->field_58 = 0;

    InsertDescend(entry, field_0, 0, 4);
}

void QuadTree::UnlinkEntry(AuxQuadTree* entry)
{
    //  @8A66A0 (plaintext in TOD-GOG.exe): unlink `entry` from the bucket
    //  chains recorded in its field_10 slots, then collapse cells that
    //  become empty. For each slot the entry is spliced out of the chain
    //  headed by cell->field_8[slot] (chain links are the per-slot
    //  field_20..field_2C words). When that bucket is then empty the cell is
    //  tested: a cell with no bucket heads and no children is detached from
    //  its parent's child slot, pushed on the free list (@89A4B0: link into
    //  Scene::_A120E8, clear the tree root when it was the root) and the
    //  test repeats on the parent while the parent's slot bucket is empty
    //  too. A non-root cell keeps its children, so only fully empty leaves
    //  are reclaimed.
    const auto bucketLink = [](AuxQuadTree* e, const int slot) -> AuxQuadTree*& {
        return ((AuxQuadTree**)&e->field_20)[slot];
    };

    for (int slot = 0; slot < 4; ++slot)
    {
        const int16_t cellIndex = entry->field_10[slot];
        if (cellIndex == -1)
            continue;

        //  Port guard: a slot recorded against a pool that has since been
        //  released (or never placed at all) cannot locate its bucket chain.
        //  Dropping the stale index leaves the entry for the re-insert that
        //  InsertEntryChecked always performs after UnlinkEntry.
        if (!IsPoolCellUsable(cellIndex))
        {
            TraceQuadPool("UnlinkEntry", cellIndex);
            entry->field_10[slot] = -1;
            continue;
        }

        Scene::QuadTreeNode* cell = &Scene::MainQuadTreeNodes[cellIndex];

        //  Purpose: splice `entry` out of the cell's bucket chain for `slot`.
        //  The chain stores raw AuxQuadTree* neighbours, and an entry leaves it
        //  only through this walk, which the scene's teardown reaches via
        //  Scene::_895F50 while the node tree is still intact. A node destroyed
        //  by any other path (SetFragment unloading a fragment during
        //  Scene::Destroy, a script returning a node to its pool) frees its
        //  quad-tree entry while the spatial pool keeps a chain link to it, so
        //  following that link dereferences freed memory -- the ASan fault was
        //  a heap-use-after-free read of the freed entry's field_20 here.
        //  A dead neighbour cannot be spliced (its link word is gone), so the
        //  chain is truncated at that point; the entries below it keep stale
        //  field_10 indices, which InsertEntryChecked already treats as
        //  unlinked and re-inserts.
        AuxQuadTree** link = reinterpret_cast<AuxQuadTree**>(&cell->field_8[slot]);
        while (*link && *link != entry)
        {
            if (!AuxQuadTree::IsLiveTree(*link))
            {
                TraceQuadPool("UnlinkEntry", cellIndex);
                *link = nullptr;
                break;
            }
            link = &bucketLink(*link, slot);
        }
        if (*link == entry)
            *link = bucketLink(entry, slot);

        if (cell->field_8[slot] != 0)
            continue;

        for (;;)
        {
            const int16_t parentIndex = cell->field_18;
            if (parentIndex == -1)
                break;

            //  Port guard: cells inherited from a previous tree's pool must not
            //  lead the collapse walk outside the live pool.
            if (!IsPoolCellUsable(parentIndex))
                break;

            bool empty = cell->field_0[0] == -1 && cell->field_0[1] == -1 &&
                cell->field_0[2] == -1 && cell->field_0[3] == -1;
            for (int bucket = 0; bucket < 4 && empty; ++bucket)
                empty = cell->field_8[bucket] == 0;
            if (!empty)
                break;

            const int16_t index = (int16_t)(cell - Scene::MainQuadTreeNodes);
            Scene::QuadTreeNode* const parent = &Scene::MainQuadTreeNodes[parentIndex];
            for (int child = 0; child < 4; ++child)
            {
                if (parent->field_0[child] == index)
                {
                    parent->field_0[child] = -1;
                    break;
                }
            }

            //  @89A4B0: push the cell onto the free list.
            cell->field_0[0] = Scene::_A120E8;
            Scene::_A120E8 = index;
            if (index == field_0)
                field_0 = -1;

            cell = parent;
            if (cell->field_8[slot] != 0)
                break;
        }
    }
}

void QuadTree::InsertEntryChecked(AuxQuadTree* entry, const Vector4f& minBounds, const Vector4f& maxBounds)
{
    //  @8A6B20 (observed): if every bounds corner still lies inside
    //  the cell recorded for its slot (center +/- half cell size,
    //  sentinel -1 half-size for unlinked slots), keep the existing
    //  placement; otherwise unlink and reinsert.
    const float corners[4][2] = {
        {minBounds.x, minBounds.z},
        {maxBounds.x, maxBounds.z},
        {minBounds.x, maxBounds.z},
        {maxBounds.x, minBounds.z},
    };
    float centers[4][2] = {};
    float halfs[4] = {};
    for (int slot = 0; slot < 4; ++slot)
    {
        const int16_t cellIndex = entry->field_10[slot];
        //  Port guard: a cached index from a released pool cannot be mapped
        //  back to a center; treat the slot as unlinked so the entry is
        //  re-inserted (InsertEntry no-ops while the pool is gone).
        if (cellIndex == -1 || !IsPoolCellUsable(cellIndex))
        {
            if (cellIndex != -1)
                TraceQuadPool("InsertEntryChecked", cellIndex);
            halfs[slot] = -1.0f; //  native sentinel float @9B3364
            continue;
        }
        GetCellCenter(cellIndex, centers[slot]);
        halfs[slot] = (float)(LeafsTotal >> (((int)(char)Scene::MainQuadTreeNodes[cellIndex].field_1A + 1) & 0x1F));
    }

    for (int corner = 0; corner < 4; ++corner)
    {
        bool found = false;
        for (int slot = 0; slot < 4; ++slot)
        {
            if (halfs[slot] < 0.0f)
                continue;
            const float dx = corners[corner][0] - centers[slot][0];
            const float dz = corners[corner][1] - centers[slot][1];
            if ((dx < 0.f ? -dx : dx) <= halfs[slot] && (dz < 0.f ? -dz : dz) <= halfs[slot])
            {
                found = true;
                break;
            }
        }
        if (!found)
        {
            UnlinkEntry(entry);
            InsertEntry(entry, minBounds, maxBounds);
            return;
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
    //  Signed 32-bit arithmetic (native @89FAE0 imul/cmp): near
    //  models (distance < MinFadeDist) get a negative fade product
    //  that passes the fade gate; uint32_t wrapped it to LOD 6.
    const double lodDistanceSqrt = sqrt((double)((uint32_t)LodDistance));
    const int32_t lodThresholdAdjusted = (int32_t)((uint32_t)lodDistanceSqrt * 64u * (uint8_t)LodThreshold);
    const int32_t lodFactorAdjusted = (int32_t)(float)((float)(factor << 12) * Script::LodFactor);

    Lod = 0;
    if (lodFactorAdjusted < lodThresholdAdjusted)
    {
        Lod = 1;
        if (lodFactorAdjusted < (lodThresholdAdjusted / 4))
            Lod = 2;
    }

    const int32_t lodFadeAdjusted = (int32_t)(64u * (FadeThreshold & 127) *
        (uint32_t)((int32_t)lodDistanceSqrt - (int32_t)Script::MinFadeDist));
    const int32_t lodFadeFactorAdjusted = (int32_t)(float)((float)(factor << 11) * Script::LodFactor);
    const int32_t lodFadeThresholdAdjusted = lodFadeAdjusted - (lodFadeAdjusted >> (2 - (FadeThreshold >> 7)));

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
//  @8BB120 (body 0x8BB120-0x8BB1FA): aux-tree twin of QuadTree::GetCellCenter
//  (@8A6500). Purpose: compute the world-space X/Z center of an aux quad-tree
//  cell for the aux (per-node/contact) tree queries — called by the slab
//  builder _8BB320 and by the aux collector _8BC9C0 on every visited cell.
//  Walks the cell's parent chain in Scene::AuxQuadTreeNodes (@A3BE38, 0x20
//  stride; parent short +0x1C, depth char +0x1E, quadrant bits +0x1F),
//  accumulating one origin bit per level shifted by (tree depth - cell
//  depth), then maps the origin to world coordinates with the tree object's
//  float extent (+4, halved via the 0.5f constant @9B37C8) and cell pitch
//  (+0xC), plus half a cell (extent / 2^(depth+1) of the starting cell).
void QuadTree::_8BB120(float* centerXY, const uint16_t cellIndex) const
{
	const uint8_t* const poolBase = reinterpret_cast<const uint8_t*>(Scene::AuxQuadTreeNodes);
	const uint8_t* const firstCell = poolBase + (uint32_t)cellIndex * 0x20;
	const uint8_t* const self = reinterpret_cast<const uint8_t*>(this);

	uint32_t originX = 0;
	uint32_t originY = 0;
	uint16_t parentIndex = *(const uint16_t*)(firstCell + 0x1C);
	if (parentIndex != 0xFFFF)
	{
		const uint8_t* cell = firstCell;
		do
		{
			const uint8_t bits = cell[0x1F];
			const int shift = (int)(char)field_10 - (int)(char)cell[0x1E];
			originY |= (uint32_t)((bits >> 1) & 1) << (shift & 0x1F);
			originX |= (uint32_t)(bits & 1) << (shift & 0x1F);
			parentIndex = *(const uint16_t*)(cell + 0x1C);
			cell = poolBase + (uint32_t)parentIndex * 0x20;
		} while (parentIndex != 0xFFFF);
	}

	const float extent = *(const float*)(self + 4);
	const float halfExtent = extent * 0.5f;
	const float halfCell = extent / (float)(1 << (((uint32_t)firstCell[0x1E] + 1) & 0x1F));
	const float cellPitch = *(const float*)(self + 0xC);

	centerXY[0] = ((float)(int)originX * cellPitch - halfExtent) + halfCell;
	centerXY[1] = ((float)(int)originY * cellPitch - halfExtent) + halfCell;
}

//  @8BB220 (body 0x8BB220-0x8BB252): grow-and-resync helper for the generic
//  allocator-backed word buffer ({word0, descriptor(+4), count(+8),
//  requested(+0xC), flags(+0x10)}). Purpose: the only caller is the generic
//  buffer grow _921A90 (used for script lists and probe node lists, e.g. the
//  Update_Impl tail list at probe+0xD4); when the buffer must grow, this
//  requests elemSize*count bytes through _488060 (allocator vtable kinds,
//  debug site ""/line 0x8B) and copies the possibly-relocated header words
//  0 (buffer pointer) and 1 (descriptor pointer) back into the object.
void _8BB220(void* bufferObj, const int elemSize, const int count)
{
	uint32_t* const words = (uint32_t*)bufferObj;
	uint32_t* const result = (uint32_t*)_488060(bufferObj, elemSize, "", 0x8B, count * 4);

	words[1] = result[1];
	words[0] = result[0];
}

//  @8BB260 (body 0x8BB260-0x8BB311): aux GetNextNode twin of QuadTree::GetNextNode
//  (@488360). Purpose: iterate the entries collected into the aux query
//  descriptor @A3BE40 by the aux seeds/collectors (_8BD890/_8BC9C0 family);
//  called from the Update_Impl candidate loop tail, from ResolveObject_Impl
//  (@8C7C30) and from the aux GetFirst _8BC640. `this` is ignored natively.
//  Null entry advances the packed-word cursor (field_24 index into field_28
//  total words), refilling the field_4 scratch from field_8 in 64-word chunks
//  (field_30) when the cursor passes 0x100 scratch bytes; exhaustion returns
//  null and clears only the field_0 cursor. Non-null entry follows its bucket
//  chain (field_2C bucket). Entries are aux entries (bucket next-links at
//  +4+bucket*4, traversal stamp int at +0x14 — raw native offsets, see header
//  note); already-stamped entries (stamp == descriptor field_20) are skipped.
AuxQuadTree* QuadTree::_8BB260(AuxQuadTree* entry)
{
	AuxQuadTreeInfo* const info = AuxQuadTreeInfo::Instance;
	uint32_t current = (uint32_t)(uintptr_t)entry;

	for (;;)
	{
		if (current != 0)
		{
			current = *(const uint32_t*)(current + 4 + info->field_2C * 4);
		}
		else
		{
			for (;;)
			{
				const int nextIndex = info->field_24 + 1;
				info->field_24 = nextIndex;
				if (nextIndex == info->field_28)
				{
					info->field_0 = nullptr;
					return nullptr;
				}

				// The cursor and both buffers are word pointers, with 64 words per page.
				uint32_t* const scratchBase = info->field_4;
				if (info->field_0 == scratchBase + 64)
				{
					const int remaining = info->field_28 - nextIndex;
					const int count = remaining < 64 ? remaining : 64;
					memcpy(scratchBase, info->field_8 + nextIndex, count * sizeof(uint32_t));
					info->field_0 = scratchBase;
					info->field_30++;
				}

				const uint32_t word = *info->field_0++;
				info->field_2C = (int)(word & 3);
				current = word & ~3u;
				break;
			}
		}

		if (current == 0)
			continue;

		for (;;)
		{
			int* const stamp = (int*)(uintptr_t)(current + 0x14);
			if (*stamp != info->field_20)
			{
				*stamp = info->field_20;
				return (AuxQuadTree*)(uintptr_t)current;
			}

			current = *(const uint32_t*)(current + 4 + info->field_2C * 4);
			if (current == 0)
				break;
		}
	}
}

//  @8BB320 (body 0x8BB320-0x8BB4C7): aux slab builder, twin of _8BB4D0.
//  Purpose: for the aux tree's root cell, compute the four capsule/box slab
//  parameters (entry t and lateral offset per axis side, 0xC bytes each:
//  bool valid, float t, float offset) of the segment stored in the aux query
//  descriptor @A3BE40 (field_C/field_14 = X endpoints, field_10/field_18 = Z
//  endpoints) against the root cell's square; written for the aux collector
//  _8BC9C0, which consumes the block as its param_2 slab array. Sides parallel
//  to the segment axis (zero axis delta) are marked invalid and left unwritten.
void QuadTree::_8BB320(void* outSlabs) const
{
	uint8_t* const out = (uint8_t*)outSlabs;
	const uint16_t rootIndex = *(const uint16_t*)this;
	const uint8_t* const rootCell = reinterpret_cast<const uint8_t*>(Scene::AuxQuadTreeNodes) + (uint32_t)rootIndex * 0x20;
	const float halfCell = *(const float*)(reinterpret_cast<const uint8_t*>(this) + 4) /
		(float)(1 << (((uint32_t)rootCell[0x1E] + 1) & 0x1F));

	float center[2];
	_8BB120(center, rootIndex);

	AuxQuadTreeInfo* const info = AuxQuadTreeInfo::Instance;
	const float dx = info->field_14 - info->field_C;
	const float dz = info->field_18 - info->field_10;

	const bool validZ = dz != 0.f;
	out[0x00] = validZ ? 1 : 0;
	if (validZ)
	{
		const float t = ((center[1] + halfCell) - info->field_10) / dz;
		*(float*)(out + 0x04) = t;
		*(float*)(out + 0x08) = (t * dx + info->field_C) - center[0];
	}

	out[0x0C] = validZ ? 1 : 0;
	if (validZ)
	{
		const float t = ((center[1] - halfCell) - info->field_10) / dz;
		*(float*)(out + 0x10) = t;
		*(float*)(out + 0x14) = (t * dx + info->field_C) - center[0];
	}

	const bool validX = dx != 0.f;
	out[0x18] = validX ? 1 : 0;
	if (validX)
	{
		const float t = ((center[0] + halfCell) - info->field_C) / dx;
		*(float*)(out + 0x1C) = t;
		*(float*)(out + 0x20) = (t * dz + info->field_10) - center[1];
	}

	out[0x24] = validX ? 1 : 0;
	if (validX)
	{
		const float t = ((center[0] - halfCell) - info->field_C) / dx;
		*(float*)(out + 0x28) = t;
		*(float*)(out + 0x2C) = (t * dz + info->field_10) - center[1];
	}
}

//  @8BB4D0 (body 0x8BB4D0-0x8BB66C): main-tree slab builder, twin of _8BB320.
//  Purpose: for the main quad tree's root cell, compute the same four
//  capsule/box slab parameters (0xC bytes each: bool valid, float t, float
//  offset) of the segment stored in the main query descriptor
//  QuadTreeInfo::Instance @A3B57C (field_C/field_14 = X endpoints,
//  field_10/field_18 = Z endpoints); the capsule seed _8BC6C0 builds this
//  block for the root cell and hands it to the main collector _8BB670.
//  Half-cell is LeafsTotal >> (root depth + 1) (integer cell arithmetic,
//  cf. SeedBox/GetCellCenter), unlike the aux float form in _8BB320.
void QuadTree::_8BB4D0(void* outSlabs) const
{
	uint8_t* const out = (uint8_t*)outSlabs;
	const int16_t rootIndex = field_0;
	const int depthShift = ((uint32_t)Scene::MainQuadTreeNodes[rootIndex].field_1A + 1) & 0x1F;
	const float halfCell = (float)(LeafsTotal >> depthShift);

	float center[2];
	GetCellCenter(rootIndex, center);

	QuadTreeInfo* const info = QuadTreeInfo::Instance;
	const float dx = info->field_14 - info->field_C;
	const float dz = info->field_18 - info->field_10;

	const bool validZ = dz != 0.f;
	out[0x00] = validZ ? 1 : 0;
	if (validZ)
	{
		const float t = ((center[1] + halfCell) - info->field_10) / dz;
		*(float*)(out + 0x04) = t;
		*(float*)(out + 0x08) = (t * dx + info->field_C) - center[0];
	}

	out[0x0C] = validZ ? 1 : 0;
	if (validZ)
	{
		const float t = ((center[1] - halfCell) - info->field_10) / dz;
		*(float*)(out + 0x10) = t;
		*(float*)(out + 0x14) = (t * dx + info->field_C) - center[0];
	}

	const bool validX = dx != 0.f;
	out[0x18] = validX ? 1 : 0;
	if (validX)
	{
		const float t = ((center[0] + halfCell) - info->field_C) / dx;
		*(float*)(out + 0x1C) = t;
		*(float*)(out + 0x20) = (t * dz + info->field_10) - center[1];
	}

	out[0x24] = validX ? 1 : 0;
	if (validX)
	{
		const float t = ((center[0] - halfCell) - info->field_C) / dx;
		*(float*)(out + 0x28) = t;
		*(float*)(out + 0x2C) = (t * dz + info->field_10) - center[1];
	}
}

AuxQuadTree* QuadTree::_8BC640()
{
	//  Purpose: prime an aux-quad-tree traversal and return its
	//  first entry — the aux analogue of QuadTree::GetFirstNode
	//  (@488880) for the main tree, over the aux query descriptor
	//  @A3BE40 instead of QuadTreeInfo. Runs after every aux
	//  contact query seed (_8BD890 sphere / _8BD9C0 line, from
	//  CollisionProbe::Update_Impl @8B62B0 and Node::ResolveObject
	//  @8C7C30) before the caller loops _8BB260 over the hits.
	//  Primes cursor index -1, bumps the generation stamp (+0x20,
	//  stamped into entries by _8BB260), resets the scratch chunk
	//  to 1 and, when more than 64 words were collected, copies
	//  the first 64-word chunk from the big buffer into scratch.
	//  An empty collection just nulls the cursor and returns null.
	//  @8BC640 (extent 0x8BC640-0x8BC6B4).
	AuxQuadTreeInfo* const info = AuxQuadTreeInfo::Instance;

	const int count = info->field_28;
	if (count == 0)
	{
		info->field_0 = nullptr;
		return nullptr;
	}

	info->field_24 = -1;
	info->field_20++;
	info->field_30 = 1;

	if (count > 0x40)
		memcpy(info->field_4, info->field_8, 0x40 * sizeof(uint32_t));

	info->field_0 = info->field_4;
	return _8BB260(nullptr);
}

void QuadTree::_8BC7F0(const uint16_t cellIndex)
{
	//  Purpose: recursively collect the bucket-head entries of
	//  every aux quad-tree cell overlapping the seeded query
	//  bounds — the aux analogue of QuadTree::CollectNodes
	//  (@488A88) for the main tree. Runs inside the aux contact
	//  queries _8BD890 (sphere) / _8BD9C0 (line) before _8BC640
	//  walks the collected words. Non-zero bucket heads are
	//  emitted into the descriptor scratch buffer tagged with
	//  their bucket index (low 2 bits), flushing full 64-word
	//  chunks to the big buffer; the cell entry-count dword
	//  (+0x18) accumulates into field_34 (callers grow their
	//  CachedProbe lists from it). Children whose quadrant mask
	//  (0xA965 nibbles, same table as CollectNodes) is not fully
	//  inside the query bounds are pruned; origin bits set for
	//  the descent are cleared again on the way back up with a
	//  sar/shl by the entry depth difference (x86 masks shift
	//  counts to 5 bits, mirrored by & 0x1F below).
	//  @8BC7F0 (extent 0x8BC7F0-0x8BC9B1, ret $4).
	AuxQuadTreeInfo* const info = AuxQuadTreeInfo::Instance;
	uint32_t* const cell = (uint32_t*)&Scene::AuxQuadTreeNodes[cellIndex];
	uint16_t* const children = (uint16_t*)((uint8_t*)cell + 0x10);

	for (int bucket = 0; bucket < 4; ++bucket)
	{
		const uint32_t head = cell[bucket];
		if (head == 0)
			continue;

		if (((info->field_0 - info->field_4) & ~3) >= 0x100)
		{
			memcpy(info->field_8 + info->field_28 * sizeof(uint32_t), info->field_4, 0x40 * sizeof(uint32_t));
			info->field_0 = info->field_4;
			info->field_28 += 0x40;
		}

		*(uint32_t*)info->field_0 = head | (uint32_t)bucket;
		info->field_0 += 4;
	}

	info->field_34 += (int)cell[6];

	if ((children[3] & children[2] & children[1] & children[0]) == 0xffff)
		return;

	const int depthDiff = field_10 - info->field_48;
	const int bitShift = depthDiff - 1;
	const int half = 1 << (bitShift & 0x1f);
	const int mid50 = info->field_50 + half;
	const int mid4C = info->field_4C + half;

	int quadrantBits = 0;
	if (info->field_44 < mid50)
		quadrantBits |= 8;
	if (info->field_40 >= mid50)
		quadrantBits |= 4;
	if (info->field_3C >= mid4C)
		quadrantBits |= 2;
	if (info->field_38 < mid4C)
		quadrantBits |= 1;

	info->field_48++;

	for (int slot = 0; slot < 4; ++slot)
	{
		const int required = (0xA965 >> (slot * 4)) & 0xF;
		if ((quadrantBits & required) != required || children[slot] == 0xffff)
			continue;

		info->field_4C |= (slot & 1) << (bitShift & 0x1f);
		info->field_50 |= (1 - (slot >> 1)) << (bitShift & 0x1f);
		_8BC7F0(children[slot]);
		info->field_4C = (info->field_4C >> (depthDiff & 0x1f)) << (depthDiff & 0x1f);
		info->field_50 = (info->field_50 >> (depthDiff & 0x1f)) << (depthDiff & 0x1f);
	}

	info->field_48--;
}

	//  Purpose: capsule/segment seed for a main-QuadTree query (@8BC6C0,
	//  body 0x8BC6C0-0x8BC7E8; home TU QuadTree.cpp, QuadTree member).
	//  `this` is Scene::MainQuadTree and the shared query descriptor is
	//  QuadTreeInfo::Instance (@A3B57C). Called from
	//  CollisionProbe::Update_Impl in line mode, with vec1/vec2 the
	//  segment endpoints already extended along the segment by the
	//  probe radius and thickness the probe line thickness. Stores the
	//  endpoints' x/z and the thickness into the descriptor
	//  (+0x0C..+0x1C), resets the traversal depth (+0x50, from this
	//  tree's field_10 at +0x10), quadrant origins (+0x54/+0x58) and
	//  the packed-word cursor/total (+0x00/+0x30), precomputes the
	//  segment slab table into a 48-byte stack block via _8BB4D0, then
	//  recursively collects the overlapping main-tree cells
	//  (Scene::MainQuadTreeNodes @A3B580) via _8BB670. The tail flush
	//  is the same one as SeedBox @488D30: when nothing was flushed
	//  yet the collected word count becomes the total, otherwise the
	//  scratch chunk is appended to the big buffer at field_8.
void QuadTree::_8BC6C0(const Vector4f& vec1, const Vector4f& vec2, const float thickness)
{
	QuadTreeInfo* info = QuadTreeInfo::Instance;

	info->field_C = vec1.x;
	info->field_10 = vec1.z;
	info->field_14 = vec2.x;
	info->field_18 = vec2.z;
	info->field_1C = thickness;
	info->field_50 = field_10;
	info->field_54 = 0;
	info->field_58 = 0;
	info->field_0 = info->field_4;
	info->field_30 = 0;

	uint8_t segmentInfo[48];
	_8BB4D0(segmentInfo);
	_8BB670(field_0, (int*)segmentInfo);

	const int collected = (int)(info->field_0 - info->field_4) >> 2;
	if (!info->field_30)
	{
		info->field_30 = collected;
		return;
	}

	if (collected)
	{
		memcpy(info->field_8 + info->field_30 * sizeof(uint32_t), info->field_4, collected * sizeof(uint32_t));
		info->field_30 += collected;
	}
}

	//  Purpose: sphere/box contact-cell query over a collision
	//  surface's auxiliary QuadTree (@8BD890, body 0x8BD890-0x8BD9B4;
	//  home TU AuxQuadTree.cpp, QuadTree member in the port layout).
	//  `this` is the per-surface aux-tree holder (the QuadTree object
	//  at the collision surface's tagged +0x54 payload +0x10, passed
	//  at the Update_Impl/@8C7C30 call sites), NOT the 88-byte
	//  AuxQuadTree node class: its root cell index is at +0x00, its
	//  total extent as a float at +0x04 and its cell size as a float
	//  at +0x0C (the port QuadTree stores those slots as the ints
	//  LeafsTotal/field_C, hence the bit reinterpret casts below).
	//  The shared aux query descriptor is AuxQuadTreeInfo::Instance
	//  (@A3BE40, not yet modeled in the port; field offsets below).
	//  Called from CollisionProbe::Update_Impl's sphere branch and
	//  from Node::ResolveObject_Impl, with vec1 the query centre and
	//  vec2 the extents (radius+thickness on every axis; only x/z are
	//  read, the tree is a 2D X/Z partition). Quantizes centre+-
	//  extents, shifted by half the total extent and divided by the
	//  cell size, into the descriptor's cell bounds (+0x38 minX,
	//  +0x3C maxX, +0x44 minZ, +0x40 maxZ; truncation matches the
	//  native cvttss2si), clears the depth/origin state (+0x48..
	//  +0x50), the flushed-word total (+0x28) and the accumulated
	//  cell count (+0x34, filled by the collector and read back by
	//  the caller), then recursively collects the overlapping aux
	//  cells (Scene::AuxQuadTreeNodes @A3BE38) via _8BC7F0. The tail
	//  flush mirrors SeedBox @488D30 at the aux descriptor offsets.
void QuadTree::_8BD890(const Vector4f& vec1, const Vector4f& vec2)
{
	const float totalExtent = *reinterpret_cast<const float*>(&LeafsTotal);
	const float cellSize = *reinterpret_cast<const float*>(&field_C);
	const float halfTotal = totalExtent * 0.5f;

	AuxQuadTreeInfo* info = AuxQuadTreeInfo::Instance;

	info->field_38 = (int)(((vec1.x - vec2.x) + halfTotal) / cellSize);
	info->field_3C = (int)(((vec1.x + vec2.x) + halfTotal) / cellSize);
	info->field_44 = (int)(((vec1.z - vec2.z) + halfTotal) / cellSize);
	info->field_40 = (int)(((vec1.z + vec2.z) + halfTotal) / cellSize);
	info->field_48 = 0;
	info->field_4C = 0;
	info->field_50 = 0;
	info->field_0 = info->field_4;
	info->field_28 = 0;
	info->field_34 = 0;

	_8BC7F0(field_0);

	const int collected = (int)(info->field_0 - info->field_4) >> 2;
	if (!info->field_28)
	{
		info->field_28 = collected;
		return;
	}

	if (collected)
	{
		memcpy(info->field_8 + info->field_28 * sizeof(uint32_t), info->field_4, collected * sizeof(uint32_t));
		info->field_28 += collected;
	}
}

	//  @8F1B10 (body 0x8F1B10-0x8F1C1E): aux-tree twin of @8FCBE0, used by
	//  DynamicSurroundGeometry::_8FA270 against a model's collision aux
	//  tree. Exactly _8BD890 @8BD890 with the two extents collapsed to one
	//  radius (the caller only has a scalar surround radius): quantize
	//  centre +/- radius into the @A3BE40 descriptor, reset the traversal
	//  counters, collect via _8BC7F0, then flush the scratch tail the same
	//  way. Delegating keeps the two copies of that tail in sync.
	void QuadTree::_8F1B10(const Vector4f& center, const float extent)
	{
		_8BD890(center, Vector4f(extent, extent, extent, 0.f));
	}

	//  Purpose: capsule/segment contact-cell query over a collision
	//  surface's auxiliary QuadTree (@8BD9C0, body 0x8BD9C0-0x8BDACF;
	//  home TU AuxQuadTree.cpp, QuadTree member; `this` and the
	//  @A3BE40 descriptor are as in _8BD890). The line-mode twin of
	//  the sphere query: called from CollisionProbe::Update_Impl's
	//  accept path with vec1/vec2 the segment endpoints (already
	//  extended along the segment by the probe radius, in the
	//  surface node's frame) and thickness the probe line thickness.
	//  Stores the endpoints' x/z and the thickness into the aux
	//  descriptor (+0x0C..+0x1C), resets the packed-word cursor/
	//  total (+0x00/+0x28) and the accumulated cell count (+0x34),
	//  precomputes the segment slab table into a 48-byte stack
	//  block via _8BB320, then recursively collects the overlapping
	//  aux cells (Scene::AuxQuadTreeNodes @A3BE38) via _8BC9C0. The
	//  tail flush mirrors SeedBox @488D30 at the aux offsets; the
	//  caller afterwards reads the packed words through the aux
	//  descriptor's GetNextNode analogue (@8BB260 via @8BC640).
void QuadTree::_8BD9C0(const Vector4f& vec1, const Vector4f& vec2, const float thickness)
{
	AuxQuadTreeInfo* info = AuxQuadTreeInfo::Instance;

	info->field_C = vec1.x;
	info->field_10 = vec1.z;
	info->field_14 = vec2.x;
	info->field_18 = vec2.z;
	info->field_1C = thickness;
	info->field_0 = info->field_4;
	info->field_28 = 0;
	info->field_34 = 0;

	uint8_t segmentInfo[48];
	_8BB320(segmentInfo);
	reinterpret_cast<AuxQuadTreeHeader*>(this)->_8BC9C0(field_0, (const AuxQuadTreeQueryShape*)segmentInfo);

	const int collected = (int)(info->field_0 - info->field_4) >> 2;
	if (!info->field_28)
	{
		info->field_28 = collected;
		return;
	}

	if (collected)
	{
		memcpy(info->field_8 + info->field_28 * sizeof(uint32_t), info->field_4, collected * sizeof(uint32_t));
		info->field_28 += collected;
	}
}

//  @8BB670 (body 0x8BB670-0x8BC5B5, GOG plaintext; a VM thunk in the old
//  dump): recursive capsule collector for the main QuadTree. Seeded by
//  @8BC6C0 (segment start/end and radius in QuadTreeInfo fields +0xC..+0x1C,
//  descriptor built by @8BB4D0) for CollisionProbe line-mode queries
//  (Update_Impl capsule seed). Emits the current cell's four bucket heads
//  into the QuadTreeInfo scratch/big word buffers (same fast/slow flush
//  as the box collector @488A88), then tests each child quadrant against
//  the capsule: the four descriptor edges (12-byte groups
//  {uint8 valid, float, float}; edge 0/1 valid iff segment dz != 0,
//  edge 2/3 valid iff segment dx != 0, per @8BB4D0) are swept by the
//  radius step along the segment, and a hit requires a swept edge
//  parameter in [0,1] with its perpendicular offset within
//  [-radius, radius+halfCell] (signs flip per quadrant) or the segment
//  start inside the cell bounds grew by radius/halfCell. Overlapping
//  children recurse with the descriptor halved toward the child edge
//  midpoints (+/- halfCell/2) and quadrant-origin bits accumulated in
//  field_54/field_58 at the decremented depth. No external callees;
//  recurses into itself four times (children 0,1,2,3 in that order).
//  Proposed declaration (QuadTree.h, private, next to CollectNodes):
//      void _8BB670(int16_t cellIndex, int* descriptor);  //  @8BB670
//  Home TU: QuadTree.cpp. Descriptor is the raw 12-int (48-byte) array
//  both @8BB4D0 and the @8BC6C0 seed stack buffer use.
void QuadTree::_8BB670(int16_t cellIndex, int* descriptor)
{
	QuadTreeInfo* info = QuadTreeInfo::Instance;
	Scene::QuadTreeNode& cell = Scene::MainQuadTreeNodes[(uint16_t)cellIndex];    //  native movzx word index

	//  Emit this cell's bucket heads, tagged with the bucket index.
	const int scratchUsed = (int)(info->field_0 - info->field_4) & ~3;
	if (scratchUsed < 0xF0)
	{
		for (int bucket = 0; bucket < 4; ++bucket)
		{
			const uint32_t head = (uint32_t)cell.field_8[bucket];
			if (!head)
				continue;
			*(uint32_t*)info->field_0 = head | (uint32_t)bucket;
			info->field_0 += 4;
		}
	}
	else
	{
		for (int bucket = 0; bucket < 4; ++bucket)
		{
			uint32_t head = (uint32_t)cell.field_8[bucket];
			if (!head)
				continue;
			head |= (uint32_t)bucket;
			if ((int)(info->field_0 - info->field_4) >= 0x100)
			{
				memcpy(info->field_8 + info->field_30 * 4, info->field_4, 0x100);
				info->field_0 = info->field_4;
				info->field_30 += 0x40;
			}
			*(uint32_t*)info->field_0 = head;
			info->field_0 += 4;
		}
	}

	const int16_t child0 = cell.field_0[0];
	const int16_t child1 = cell.field_0[1];
	const int16_t child2 = cell.field_0[2];
	const int16_t child3 = cell.field_0[3];
	if ((child0 & child1 & child2 & child3) == -1)
		return;

	const float* const edges = reinterpret_cast<const float*>(descriptor);
	const uint8_t* const edgeBytes = reinterpret_cast<const uint8_t*>(descriptor);
	const bool edge0Valid = edgeBytes[0] != 0;
	const bool edge1Valid = edgeBytes[12] != 0;
	const bool edge2Valid = edgeBytes[24] != 0;
	const bool edge3Valid = edgeBytes[36] != 0;

	const int halfTree = LeafsTotal >> 1;
	const float halfCell = (float)(LeafsTotal >> (((uint8_t)cell.field_1A + 1) & 0x1F));
	const float centerFrom54 = (float)(info->field_54 * field_8 - halfTree) + halfCell;
	const float centerFrom58 = (float)(info->field_58 * field_8 - halfTree) + halfCell;

	const float segDeltaX = info->field_14 - info->field_C;
	const float segDeltaZ = info->field_18 - info->field_10;
	const float radius = info->field_1C;
	const float radiusPlusHalf = radius + halfCell;
	const float outside = radiusPlusHalf * 4.0f;   //  native far sentinel: (radius+halfCell) * 4.0f (@9B355C)

	const bool hasDz = segDeltaZ != 0.0f;
	const bool hasDx = segDeltaX != 0.0f;

	//  Edge midpoints and radius steps along the segment. The native body
	//  leaves these uninitialized when the axis delta is zero; every use
	//  below is guarded by hasDz/hasDx (or an edge-valid flag, which the
	//  @8BB4D0 builder sets exactly when the axis delta is non-zero), so
	//  the port zero-initializes them instead.
	float edgeABFirst = 0.0f;
	float edgeABSecond = 0.0f;
	float stepZ = 0.0f;
	float deltaXByStepZ = 0.0f;
	if (hasDz)
	{
		edgeABFirst = (edges[4] + edges[1]) * 0.5f;
		edgeABSecond = (edges[5] + edges[2]) * 0.5f;
		stepZ = radius / segDeltaZ;
		deltaXByStepZ = segDeltaX * stepZ;
	}

	float edgeCDFirst = 0.0f;
	float edgeCDSecond = 0.0f;
	float stepX = 0.0f;
	float deltaZByStepX = 0.0f;
	if (hasDx)
	{
		edgeCDFirst = (edges[10] + edges[7]) * 0.5f;
		edgeCDSecond = (edges[11] + edges[8]) * 0.5f;
		stepX = radius / segDeltaX;
		deltaZByStepX = stepX * segDeltaZ;
	}

	const auto inRange = [](const float value, const float lo, const float hi)
	{
		return value >= lo && value <= hi;
	};
	const auto edgeHits = [&inRange](const float perp, const float t, const float lo, const float hi)
	{
		return inRange(perp, lo, hi) && t >= 0.0f && t <= 1.0f;
	};

	int overlap = 0;

	//  Child 0 (slot 0, bit 4).
	if (child0 != -1)
	{
		const float perp1 = edge0Valid ? edges[2] + deltaXByStepZ : outside;
		const float t1 = edge0Valid ? edges[1] + stepZ : 4.0f;
		const float perp2 = hasDz ? edgeABSecond - deltaXByStepZ : outside;
		const float t2 = hasDz ? edgeABFirst - stepZ : 4.0f;
		const float perp3 = hasDx ? deltaZByStepX + edgeCDSecond : outside;
		const float t3 = hasDx ? stepX + edgeCDFirst : 4.0f;
		const float perp4 = edge3Valid ? edges[11] - deltaZByStepX : outside;
		const float t4 = edge3Valid ? edges[10] - stepX : 4.0f;

		if (edgeHits(perp1, t1, -radiusPlusHalf, radius)
			|| edgeHits(perp2, t2, -radiusPlusHalf, radius)
			|| edgeHits(perp3, t3, -radius, radiusPlusHalf)
			|| edgeHits(perp4, t4, -radius, radiusPlusHalf)
			|| (inRange(info->field_C, centerFrom54 - radiusPlusHalf, centerFrom54 + radius)
				&& inRange(info->field_10, centerFrom58 - radius, centerFrom58 + radiusPlusHalf)))
			overlap |= 4;
	}

	//  Child 1 (slot 1, bit 8).
	if (child1 != -1)
	{
		const float perp1 = edge0Valid ? edges[2] + deltaXByStepZ : outside;
		const float t1 = edge0Valid ? edges[1] + stepZ : 4.0f;
		const float perp2 = hasDz ? edgeABSecond - deltaXByStepZ : outside;
		const float t2 = hasDz ? edgeABFirst - stepZ : 4.0f;
		const float perp3 = edge2Valid ? edges[8] + deltaZByStepX : outside;
		const float t3 = edge2Valid ? edges[7] + stepX : 4.0f;
		const float perp4 = hasDx ? edgeCDSecond - deltaZByStepX : outside;
		const float t4 = hasDx ? edgeCDFirst - stepX : 4.0f;

		if (edgeHits(perp1, t1, -radius, radiusPlusHalf)
			|| edgeHits(perp2, t2, -radius, radiusPlusHalf)
			|| edgeHits(perp3, t3, -radius, radiusPlusHalf)
			|| edgeHits(perp4, t4, -radius, radiusPlusHalf)
			|| (inRange(info->field_C, centerFrom54 - radius, centerFrom54 + radiusPlusHalf)
				&& inRange(info->field_10, centerFrom58 - radius, centerFrom58 + radiusPlusHalf)))
			overlap |= 8;
	}

	//  Child 2 (slot 2, bit 1).
	if (child2 != -1)
	{
		const float perp1 = hasDz ? deltaXByStepZ + edgeABSecond : outside;
		const float t1 = hasDz ? stepZ + edgeABFirst : 4.0f;
		const float perp2 = edge1Valid ? edges[5] - deltaXByStepZ : outside;
		const float t2 = edge1Valid ? edges[4] - stepZ : 4.0f;
		const float perp3 = hasDx ? deltaZByStepX + edgeCDSecond : outside;
		const float t3 = hasDx ? stepX + edgeCDFirst : 4.0f;
		const float perp4 = edge3Valid ? edges[11] - deltaZByStepX : outside;
		const float t4 = edge3Valid ? edges[10] - stepX : 4.0f;

		if (edgeHits(perp1, t1, -radiusPlusHalf, radius)
			|| edgeHits(perp2, t2, -radiusPlusHalf, radius)
			|| edgeHits(perp3, t3, -radiusPlusHalf, radius)
			|| edgeHits(perp4, t4, -radiusPlusHalf, radius)
			|| (inRange(info->field_C, centerFrom54 - radiusPlusHalf, centerFrom54 + radius)
				&& inRange(info->field_10, centerFrom58 - radiusPlusHalf, centerFrom58 + radius)))
			overlap |= 1;
	}

	//  Child 3 (slot 3, bit 2).
	if (child3 != -1)
	{
		const float perp1 = hasDz ? deltaXByStepZ + edgeABSecond : outside;
		const float t1 = hasDz ? stepZ + edgeABFirst : 4.0f;
		const float perp2 = edge1Valid ? edges[5] - deltaXByStepZ : outside;
		const float t2 = edge1Valid ? edges[4] - stepZ : 4.0f;
		const float perp3 = edge2Valid ? edges[8] + deltaZByStepX : outside;
		const float t3 = edge2Valid ? edges[7] + stepX : 4.0f;
		const float perp4 = hasDx ? edgeCDSecond - deltaZByStepX : outside;
		const float t4 = hasDx ? edgeCDFirst - stepX : 4.0f;

		if (edgeHits(perp1, t1, -radius, radiusPlusHalf)
			|| edgeHits(perp2, t2, -radius, radiusPlusHalf)
			|| edgeHits(perp3, t3, -radiusPlusHalf, radius)
			|| edgeHits(perp4, t4, -radiusPlusHalf, radius)
			|| (inRange(info->field_C, centerFrom54 - radius, centerFrom54 + radiusPlusHalf)
				&& inRange(info->field_10, centerFrom58 - radiusPlusHalf, centerFrom58 + radius)))
			overlap |= 2;
	}

	if (!overlap)
		return;

	const float halfStep = halfCell * 0.5f;
	//  The native body copies the flag bytes as whole stack dwords; only
	//  the low byte is ever tested downstream, so 0/1 words are equivalent.
	const int edgeABValidWord = hasDz ? 1 : 0;
	const int edgeCDValidWord = hasDx ? 1 : 0;

	info->field_50--;
	const int originBit = 1 << ((uint8_t)info->field_50 & 0x1F);
	const auto clearOriginBit = [info](int& origin)
	{
		const int shift = (((uint8_t)info->field_50 + 1) & 0x1F);
		origin = (origin >> shift) << shift;
	};

	if (overlap & 4)
	{
		int childDescriptor[12] = {};
		float* const childEdges = reinterpret_cast<float*>(childDescriptor);
		childDescriptor[0] = descriptor[0];
		childEdges[1] = edges[1];
		childEdges[2] = edges[2] + halfStep;
		childDescriptor[3] = edgeABValidWord;
		childEdges[4] = edgeABFirst;
		childEdges[5] = edgeABSecond + halfStep;
		childDescriptor[6] = edgeCDValidWord;
		childEdges[7] = edgeCDFirst;
		childEdges[8] = edgeCDSecond - halfStep;
		childDescriptor[9] = descriptor[9];
		childEdges[10] = edges[10];
		childEdges[11] = edges[11] - halfStep;

		info->field_58 |= originBit;
		_8BB670(child0, childDescriptor);
		clearOriginBit(info->field_58);
	}

	if (overlap & 8)
	{
		int childDescriptor[12] = {};
		float* const childEdges = reinterpret_cast<float*>(childDescriptor);
		childDescriptor[0] = descriptor[0];
		childEdges[1] = edges[1];
		childEdges[2] = edges[2] - halfStep;
		childDescriptor[3] = edgeABValidWord;
		childEdges[4] = edgeABFirst;
		childEdges[5] = edgeABSecond - halfStep;
		childDescriptor[6] = descriptor[6];
		childEdges[7] = edges[7];
		childEdges[8] = edges[8] - halfStep;
		childDescriptor[9] = edgeCDValidWord;
		childEdges[10] = edgeCDFirst;
		childEdges[11] = edgeCDSecond - halfStep;

		info->field_54 |= originBit;
		info->field_58 |= originBit;
		_8BB670(child1, childDescriptor);
		clearOriginBit(info->field_58);
		clearOriginBit(info->field_54);
	}

	if (overlap & 1)
	{
		int childDescriptor[12] = {};
		float* const childEdges = reinterpret_cast<float*>(childDescriptor);
		childDescriptor[0] = edgeABValidWord;
		childEdges[1] = edgeABFirst;
		childEdges[2] = edgeABSecond + halfStep;
		childDescriptor[3] = descriptor[3];
		childEdges[4] = edges[4];
		childEdges[5] = edges[5] + halfStep;
		childDescriptor[6] = edgeCDValidWord;
		childEdges[7] = edgeCDFirst;
		childEdges[8] = edgeCDSecond + halfStep;
		childDescriptor[9] = descriptor[9];
		childEdges[10] = edges[10];
		childEdges[11] = edges[11] + halfStep;

		_8BB670(child2, childDescriptor);
	}

	if (overlap & 2)
	{
		int childDescriptor[12] = {};
		float* const childEdges = reinterpret_cast<float*>(childDescriptor);
		childDescriptor[0] = edgeABValidWord;
		childEdges[1] = edgeABFirst;
		childEdges[2] = edgeABSecond - halfStep;
		childDescriptor[3] = descriptor[3];
		childEdges[4] = edges[4];
		childEdges[5] = edges[5] - halfStep;
		childDescriptor[6] = descriptor[6];
		childEdges[7] = edges[7];
		childEdges[8] = edges[8] + halfStep;
		childDescriptor[9] = edgeCDValidWord;
		childEdges[10] = edgeCDFirst;
		childEdges[11] = edgeCDSecond + halfStep;

		info->field_54 |= originBit;
		_8BB670(child3, childDescriptor);
		clearOriginBit(info->field_54);
	}

	info->field_50++;
}

//  Purpose: recursive collector for the aux (per-node) quad tree.
//  For the cell passed in (index into the @A3BE38 cell pool) it first
//  emits the cell's four tagged bucket heads into the shared aux
//  query descriptor (@A3BE40, the aux analogue of QuadTreeInfo,
//  flushing 0x40-word scratch chunks to the big buffer as it fills),
//  then tests each existing quadrant child against the query segment
//  (endpoints in the descriptor at +0x0C/+0x10 and +0x14/+0x18,
//  expansion/thickness at +0x1C, staged by @8BD9C0) using the four
//  12-byte edges of the shape built by _8BB320: an edge crossing the
//  child's box (in the segment's X/Z parameterisation) sets the
//  child's bit in a mask, and set bits recurse into that child with
//  the shape subdivided at the cell midpoint (half-step offsets).
//  Runs under every AuxQuadTree contact query (@8BD890/@8BD9C0) to
//  gather candidate contact nodes for a swept segment. ECX is the
//  aux-tree header (+0x04 float total size is the only field read
//  here); `this` propagates unchanged into the _8BB120 cell-origin
//  helper and the recursion. Body extent @8BC9C0-@8BD7F0, ret 8.
//  Home TU: QuadTree.cpp (next to CollectNodes @488A88/SeedBox).
//  Proposed declaration: void _8BC9C0(const uint16_t cellIndex,
//  const AuxQuadTreeQueryShape* shape); // @8BC9C0
//  Modelling assumed (main agent to add/reconcile in QuadTree.h):
//  AuxQuadTreeHeader { uint16_t field_0, field_2; float field_4,
//  field_8, field_C; int field_10; ... } (only field_4 read here;
//  _8BB120 also reads field_C/field_10);
//  AuxQuadTreeCell (0x20, @A3BE38 pool, Scene::AuxQuadTreeNodes):
//  { uint32_t m_Buckets[4]; int16_t m_Children[4]; int m_Count;
//    int16_t m_Parent; uint8_t m_Depth; uint8_t m_Flags; }
//  -- note this aux layout differs from Scene::QuadTreeNode (main
//  tree) currently typing that pool in Scene.h, hence the cast;
//  AuxQuadTreeInfo { uint32_t *field_0, *field_4, *field_8;
//  float field_C, field_10, field_14, field_18, field_1C;
//  uint32_t field_20, field_24; int field_28; uint32_t field_2C,
//  field_30; int field_34; static AuxQuadTreeInfo* Instance; }
//  (@A3BE40, allocated 0x54 by the @858600-initialised singleton);
//  AuxQuadTreeQueryShape { struct Edge { uint32_t m_Valid;
//  float m_T, m_Offset; }; Edge m_Edges[4]; } (0x30, built by
//  _8BB320). Assumed cross-batch: AuxQuadTreeHeader::_8BB120(
//  float* outCellMin, const uint16_t cellIndex) writes the cell's
//  min corner (X at [0], Z at [1]). Native edge-valid words and the
//  axis-valid bytes are tested by low byte only, and natives leave
//  the average/slope locals uninitialised when a span is zero
//  (guarded reads); the port zeroes them and writes clean 0/1 words.
void AuxQuadTreeHeader::_8BC9C0(const uint16_t cellIndex, const AuxQuadTreeQueryShape* shape)
{
	AuxQuadTreeInfo* const info = AuxQuadTreeInfo::Instance;
	const AuxQuadTreeCell* const cells = (const AuxQuadTreeCell*)Scene::AuxQuadTreeNodes;
	const AuxQuadTreeCell& cell = cells[cellIndex];

	//  Emit this cell's tagged bucket heads, flushing full scratch
	//  chunks to the big buffer (field_8) as in CollectNodes @488A88.
	for (int slot = 0; slot < 4; ++slot)
	{
		const uint32_t word = cell.m_Buckets[slot];
		if (word != 0)
		{
			const int scratchUsed = (int)((const uint8_t*)info->field_0 - (const uint8_t*)info->field_4);
			if (scratchUsed > 0xFF)
			{
				memcpy(info->field_8 + info->field_28, info->field_4, 0x40 * sizeof(uint32_t));
				info->field_0 = info->field_4;
				info->field_28 += 0x40;
			}
			*info->field_0 = word | (uint32_t)slot;
			info->field_0++;
		}
	}
	info->field_34 += cell.m_Count;

	const int16_t child0 = cell.m_Children[0];
	const int16_t child1 = cell.m_Children[1];
	const int16_t child2 = cell.m_Children[2];
	const int16_t child3 = cell.m_Children[3];
	if (child0 == -1 && child1 == -1 && child2 == -1 && child3 == -1)
		return;

	float cellMin[2];
	((QuadTree*)this)->_8BB120(cellMin, cellIndex);

	const AuxQuadTreeQueryShape::Edge& e0 = shape->m_Edges[0];
	const AuxQuadTreeQueryShape::Edge& e1 = shape->m_Edges[1];
	const AuxQuadTreeQueryShape::Edge& e2 = shape->m_Edges[2];
	const AuxQuadTreeQueryShape::Edge& e3 = shape->m_Edges[3];
	const auto edgeValid = [](const AuxQuadTreeQueryShape::Edge& edge) {
		return (edge.m_Valid & 0xFFu) != 0;
	};

	const float spanX = info->field_14 - info->field_C;
	const float spanZ = info->field_18 - info->field_10;
	const float expand = info->field_1C;

	bool validZ = false;
	float avgT01 = 0.0f;
	float avgO01 = 0.0f;
	float slopeZ = 0.0f;
	float deltaZ = 0.0f;
	if (spanZ != 0.0f)
	{
		avgT01 = (e1.m_T + e0.m_T) * 0.5f;
		avgO01 = (e1.m_Offset + e0.m_Offset) * 0.5f;
		slopeZ = expand / spanZ;
		deltaZ = spanX * slopeZ;
		validZ = true;
	}

	bool validX = false;
	float avgT23 = 0.0f;
	float avgO23 = 0.0f;
	float slopeX = 0.0f;
	float deltaX = 0.0f;
	if (spanX != 0.0f)
	{
		avgT23 = (e3.m_T + e2.m_T) * 0.5f;
		avgO23 = (e3.m_Offset + e2.m_Offset) * 0.5f;
		slopeX = expand / spanX;
		deltaX = slopeX * spanZ;
		validX = true;
	}

	const float step = field_4 / (float)(1 << ((cell.m_Depth + 1) & 0x1F));
	const float hiBound = step + expand;
	const float farBound = hiBound * 4.0f;
	const float negExpand = -expand;
	int childMask = 0;

	if (child0 != -1)
	{
		const float a1 = edgeValid(e0) ? e0.m_Offset + deltaZ : farBound;
		const float a2 = validZ ? avgO01 - deltaZ : farBound;
		const float a3 = validX ? deltaX + avgO23 : farBound;
		const float a4 = edgeValid(e3) ? e3.m_Offset - deltaX : farBound;
		const float b1 = edgeValid(e0) ? e0.m_T + slopeZ : 4.0f;
		const float b2 = validZ ? avgT01 - slopeZ : 4.0f;
		const float b3 = validX ? slopeX + avgT23 : 4.0f;
		const float b4 = edgeValid(e3) ? e3.m_T - slopeX : 4.0f;

		const bool hit = ((-hiBound <= a1 && a1 <= expand) && (0.0f <= b1 && b1 <= 1.0f))
			|| ((-hiBound <= a2 && a2 <= expand) && (0.0f <= b2 && b2 <= 1.0f))
			|| ((negExpand <= a3 && a3 <= hiBound) && (0.0f <= b3 && b3 <= 1.0f))
			|| ((negExpand <= a4 && a4 <= hiBound) && (0.0f <= b4 && b4 <= 1.0f))
			|| ((cellMin[0] - hiBound <= info->field_C && info->field_C <= cellMin[0] + expand)
				&& (cellMin[1] - expand <= info->field_10 && info->field_10 <= cellMin[1] + step + expand));
		if (hit)
			childMask = 4;
	}

	if (child1 != -1)
	{
		const float v1 = edgeValid(e0) ? e0.m_Offset + deltaZ : farBound;
		const float v2 = validZ ? avgO01 - deltaZ : farBound;
		const float v3 = edgeValid(e2) ? e2.m_Offset + deltaX : farBound;
		const float v4 = validX ? avgO23 - deltaX : farBound;
		const float t1 = edgeValid(e0) ? e0.m_T + slopeZ : 4.0f;
		const float t2 = validZ ? avgT01 - slopeZ : 4.0f;
		const float t3 = edgeValid(e2) ? e2.m_T + slopeX : 4.0f;
		const float t4 = validX ? avgT23 - slopeX : 4.0f;

		const bool outside = (((v1 < negExpand || hiBound < v1) || (t1 < 0.0f || 1.0f < t1))
			&& (((v2 < negExpand || hiBound < v2) || (t2 < 0.0f || 1.0f < t2))
				&& ((v3 < negExpand || hiBound < v3) || (t3 < 0.0f || 1.0f < t3)))
			&& ((v4 < negExpand || hiBound < v4) || (t4 < 0.0f || 1.0f < t4)));
		const bool boxOutside = (info->field_C < cellMin[0] - expand)
			|| (cellMin[0] + step + expand < info->field_C)
			|| (info->field_10 < cellMin[1] - expand)
			|| (cellMin[1] + step + expand < info->field_10);

		if (!outside || !boxOutside)
			childMask |= 8;
	}

	if (child2 != -1)
	{
		const float v1 = validZ ? deltaZ + avgO01 : farBound;
		const float v2 = edgeValid(e1) ? e1.m_Offset - deltaZ : farBound;
		const float v3 = validX ? deltaX + avgO23 : farBound;
		const float v4 = edgeValid(e3) ? e3.m_Offset - deltaX : farBound;
		const float t1 = validZ ? slopeZ + avgT01 : 4.0f;
		const float t2 = edgeValid(e1) ? e1.m_T - slopeZ : 4.0f;
		const float t3 = validX ? slopeX + avgT23 : 4.0f;
		const float t4 = edgeValid(e3) ? e3.m_T - slopeX : 4.0f;

		const bool hit = ((-hiBound <= v1 && v1 <= expand) && (0.0f <= t1 && t1 <= 1.0f))
			|| ((-hiBound <= v2 && v2 <= expand) && (0.0f <= t2 && t2 <= 1.0f))
			|| ((-hiBound <= v3 && v3 <= expand) && (0.0f <= t3 && t3 <= 1.0f))
			|| ((-hiBound <= v4 && v4 <= expand) && (0.0f <= t4 && t4 <= 1.0f))
			|| ((cellMin[0] - hiBound <= info->field_C && info->field_C <= cellMin[0] + expand)
				&& (cellMin[1] - hiBound <= info->field_10 && info->field_10 <= cellMin[1] + expand));
		if (hit)
			childMask |= 1;
	}

	if (child3 != -1)
	{
		const float v1 = validZ ? deltaZ + avgO01 : farBound;
		const float v2 = edgeValid(e1) ? e1.m_Offset - deltaZ : farBound;
		const float v3 = edgeValid(e2) ? e2.m_Offset + deltaX : farBound;
		const float v4 = validX ? avgO23 - deltaX : farBound;
		const float t1 = validZ ? slopeZ + avgT01 : 4.0f;
		const float t2 = edgeValid(e1) ? e1.m_T - slopeZ : 4.0f;
		const float t3 = edgeValid(e2) ? e2.m_T + slopeX : 4.0f;
		const float t4 = validX ? avgT23 - slopeX : 4.0f;

		const bool outside = (((v1 < negExpand || hiBound < v1) || (t1 < 0.0f || 1.0f < t1))
			&& ((v2 < negExpand || hiBound < v2) || (t2 < 0.0f || 1.0f < t2)))
			&& (((v3 < -hiBound || expand < v3) || (t3 < 0.0f || 1.0f < t3))
				&& ((v4 < -hiBound || expand < v4) || (t4 < 0.0f || 1.0f < t4)));
		const bool boxOutside = (info->field_C < cellMin[0] - expand)
			|| (cellMin[0] + step + expand < info->field_C)
			|| (info->field_10 < cellMin[1] - hiBound)
			|| (cellMin[1] + expand < info->field_10);

		if (!outside || !boxOutside)
			childMask |= 2;
	}

	if (childMask != 0)
	{
		const float halfStep = step * 0.5f;

		if ((childMask & 1) != 0)
		{
			AuxQuadTreeQueryShape child;
			child.m_Edges[0] = { validZ ? 1u : 0u, avgT01, avgO01 + halfStep };
			child.m_Edges[1] = { e1.m_Valid, e1.m_T, e1.m_Offset + halfStep };
			child.m_Edges[2] = { validX ? 1u : 0u, avgT23, avgO23 + halfStep };
			child.m_Edges[3] = { e3.m_Valid, e3.m_T, e3.m_Offset + halfStep };
			_8BC9C0((uint16_t)child2, &child);
		}
		if ((childMask & 2) != 0)
		{
			AuxQuadTreeQueryShape child;
			child.m_Edges[0] = { validZ ? 1u : 0u, avgT01, avgO01 - halfStep };
			child.m_Edges[1] = { e1.m_Valid, e1.m_T, e1.m_Offset - halfStep };
			child.m_Edges[2] = { e2.m_Valid, e2.m_T, e2.m_Offset + halfStep };
			child.m_Edges[3] = { validX ? 1u : 0u, avgT23, avgO23 + halfStep };
			_8BC9C0((uint16_t)child3, &child);
		}
		if ((childMask & 4) != 0)
		{
			AuxQuadTreeQueryShape child;
			child.m_Edges[0] = { e0.m_Valid, e0.m_T, e0.m_Offset + halfStep };
			child.m_Edges[1] = { validZ ? 1u : 0u, avgT01, avgO01 + halfStep };
			child.m_Edges[2] = { validX ? 1u : 0u, avgT23, avgO23 - halfStep };
			child.m_Edges[3] = { e3.m_Valid, e3.m_T, e3.m_Offset - halfStep };
			_8BC9C0((uint16_t)child0, &child);
		}
		if ((childMask & 8) != 0)
		{
			AuxQuadTreeQueryShape child;
			child.m_Edges[0] = { e0.m_Valid, e0.m_T, e0.m_Offset - halfStep };
			child.m_Edges[1] = { validZ ? 1u : 0u, avgT01, avgO01 - halfStep };
			child.m_Edges[2] = { e2.m_Valid, e2.m_T, e2.m_Offset - halfStep };
			child.m_Edges[3] = { validX ? 1u : 0u, avgT23, avgO23 - halfStep };
			_8BC9C0((uint16_t)child1, &child);
		}
	}
}

