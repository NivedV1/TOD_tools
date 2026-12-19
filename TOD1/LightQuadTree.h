#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include <map>
#include <cmath>
#include <algorithm>

// Standalone model of the native light quad tree storage and node helpers
// (@881CF0 pool init, @881D60 release, @881DA0 allocate, @881E00 node init,
// @881E70 attach). The recursive insert/query bodies (@881EC0..@882C63) are
// not modelled yet; this class covers the pool and node layer so they can be
// ported and tested incrementally.
//
// Native storage facts (TOD-GOG.exe):
//  - node pool @A3D838, node count @A3D834, free-list head @A11B14;
//  - nodes are 0x20 bytes: four uint16 child indices at +0x00, four entry
//    words at +0x08, parent index at +0x18, level at +0x1A, flags at +0x1B;
//  - the pool is linked as a free list through child[0].
//
// Decoded next layer (not modelled yet):
//  - @881EC0: unlink an owner from all four node entry chains and collapse
//    empty ancestors (owner chain at +0xCC, node indices at +0xBC).
//  - @882010: filtered iterator over owner chains (implemented as
//    BeginQuery/Next); tree +0x20 is the filter
//    mask, +0x28 the current key, +0x2C..+0x38 the page cursor, +0x34 the
//    current slot. Owners carry a key at +0xC4 and flags at +0xC8.
//  - @882500: range entry. It fills tree +0x3C/+0x40 with the min/max X cell,
//    +0x48/+0x44 with the min/max Z cell (Y is unused: the light tree is a 2D
//    X/Z quad tree), +0x50 with the level, +0x54/+0x58 with the current
//    origin, then calls @882100(tree, root, light, 0, 4).
//  - @882100: recursive insert (implemented as InsertRange/InsertRecursive);
//    @882720: setup.
//  - @8816EE (the light collector that loops over @882010) has no static
//    reference in TOD-GOG.exe: no direct call, no pushed address, and no
//    pointer in .text/.rdata/.data. It is unreachable in this image, so it
//    is unreachable in this image and is therefore omitted; its decoded body (range cull, attenuation, top-N
//    accumulator of {Light*, intensity}) is recorded here for completeness.
//  - External callers: Light methods at 0x880F64 (@882720),
//    0x880FE4/0x881433 (@881EC0), 0x881033/0x88136B (@882500),
//    0x881869 (@882690) and 0x8819EC (@882010).
class LightQuadTree
{
public:
    struct Node
    {
        uint16_t    m_Children[4];   //  +0x00 (child[0] is the free-list link)
        int         m_Entries[4];    //  +0x08
        uint16_t    m_Parent;        //  +0x18
        uint8_t     m_Level;         //  +0x1A
        uint8_t     m_Flags;         //  +0x1B
        int         field_1C;        //  +0x1C (unmodelled native word)
    };

    enum : uint16_t
    {
        NoNode = 0xFFFF
    };

    explicit LightQuadTree(const uint16_t nodeCount)
        : m_NodeCount(nodeCount)
    {
        m_Nodes = nodeCount ? new Node[nodeCount]() : nullptr;
        for (uint16_t i = 0; i + 1 < nodeCount; ++i)
            m_Nodes[i].m_Children[0] = (uint16_t)(i + 1);
        if (nodeCount)
            m_Nodes[nodeCount - 1].m_Children[0] = NoNode;
        m_FreeHead = nodeCount ? 0 : NoNode;
        m_Root = NoNode;
        m_Warned = false;
    }

    ~LightQuadTree()
    {
        delete[] m_Nodes;
    }

    LightQuadTree(const LightQuadTree&) = delete;
    LightQuadTree& operator=(const LightQuadTree&) = delete;

    //  @881DA0: pop one node from the free list (0xFFFF when exhausted).
    uint16_t Allocate()
    {
        if (m_FreeHead == NoNode)
        {
            m_Warned = true;
            return NoNode;
        }
        const uint16_t node = m_FreeHead;
        m_FreeHead = m_Nodes[node].m_Children[0];
        return node;
    }

    //  @881D60: push a node back onto the free list; releasing the root
    //  clears it.
    void Release(const uint16_t node)
    {
        if (node >= m_NodeCount)
            return;
        m_Nodes[node].m_Children[0] = m_FreeHead;
        m_FreeHead = node;
        if (node == m_Root)
            m_Root = NoNode;
    }

    //  @881E00: set the parent/level, derive the octant flag bits from
    //  'octant', and clear this node's children and entries.
    void InitializeNode(const uint16_t node, const uint16_t parent, const uint8_t octant)
    {
        if (node >= m_NodeCount)
            return;
        Node& n = m_Nodes[node];
        n.m_Parent = parent;
        if (parent == NoNode || parent >= m_NodeCount)
            n.m_Level = 0;
        else
            n.m_Level = (uint8_t)(m_Nodes[parent].m_Level + 1);
        n.m_Flags = (uint8_t)((n.m_Flags & 0xFC) | ((~octant) & 2) | (octant & 1));
        for (int i = 0; i < 4; ++i)
        {
            n.m_Children[i] = NoNode;
            n.m_Entries[i] = 0;
        }
    }

    static bool IsNodeEmpty(const Node& node)
    {
        for (int i = 0; i < 4; ++i)
            if (node.m_Entries[i] != 0 || node.m_Children[i] != NoNode)
                return false;
        return true;
    }

    //  Native recursive insert (@882100) on the node layer. The range is in
    //  cell coordinates; the tree is a 2D X/Z quad tree (Y unused). Slots are
    //  stepped 4/2/1 for 1/2/3+ intersecting quadrants so every quadrant gets
    //  its own owner chain slot.
    void InsertRange(char* const owner, const int minX, const int maxX,
                     const int minZ, const int maxZ, const int levels)
    {
        if (!owner || m_Root == NoNode || levels <= 0)
            return;
        m_MinX = minX;
        m_MaxX = maxX;
        m_MinZ = minZ;
        m_MaxZ = maxZ;
        m_LevelMax = levels;
        m_LevelCount = levels;
        mMaskX = 0;
        mMaskZ = 0;
        InsertRecursive(m_Root, owner, 0, 4);
    }

    //  Native-style range entry (@882500) with a fixed cell size and level
    //  count. Registers the light in the quad tree from its X/Z span.
    void InsertNative(char* const owner, const float* const pos, const float range,
                      const float cellSize = 64.f, const int levels = 6)
    {
        if (!owner || !pos || m_Root == NoNode)
            return;
        const float size = cellSize > 0.f ? cellSize : 64.f;
        const int minX = (int)std::floor((pos[0] - range) / size);
        const int maxX = (int)std::floor((pos[0] + range) / size);
        const int minZ = (int)std::floor((pos[2] - range) / size);
        const int maxZ = (int)std::floor((pos[2] + range) / size);
        InsertRange(owner, minX, maxX, minZ, maxZ, levels);
    }

    //  Recursive gather (@882870 shape): append the entry chains of every
    //  leaf intersecting the cell range.
    void GatherRange(const uint16_t nodeIndex, int level, const int maskX, const int maskZ,
                     const int minX, const int maxX, const int minZ, const int maxZ)
    {
        if (nodeIndex == NoNode || nodeIndex >= m_NodeCount)
            return;
        if (level <= 0)
        {
            const Node& leaf = m_Nodes[nodeIndex];
            for (int slot = 0; slot < 4; ++slot)
                if (leaf.m_Entries[slot])
                {
                    char* const owner = (char*)(intptr_t)leaf.m_Entries[slot];
                    *reinterpret_cast<int*>(owner + 0xC4) = 0;
                    m_PackedEntries.push_back((uint32_t)leaf.m_Entries[slot] | (uint32_t)slot);
                }
            return;
        }

        const int half = 1 << (level - 1);
        const int midX = maskX + half;
        const int midZ = maskZ + half;
        const bool quadrants[4] = {
            minX < midX && maxZ >= midZ,
            maxX >= midX && maxZ >= midZ,
            minX < midX && minZ < midZ,
            maxX >= midX && minZ < midZ
        };
        const Node& node = m_Nodes[nodeIndex];
        for (int q = 0; q < 4; ++q)
        {
            if (!quadrants[q] || node.m_Children[q] == NoNode)
                continue;
            GatherRange(node.m_Children[q], level - 1,
                        maskX + ((q & 1) ? half : 0),
                        maskZ + ((q >> 1) ? 0 : half),
                        minX, maxX, minZ, maxZ);
        }
    }

    //  Range query entry (@882B30 + @882690 shapes).
    void PrepareRangeQuery(const float* const pos, const float range,
                           const int filterMask = -1,
                           const float cellSize = 64.f, const int levels = 6)
    {
        if (!pos || m_Root == NoNode)
            return;
        const float size = cellSize > 0.f ? cellSize : 64.f;
        const int minX = (int)std::floor((pos[0] - range) / size);
        const int maxX = (int)std::floor((pos[0] + range) / size);
        const int minZ = (int)std::floor((pos[2] - range) / size);
        const int maxZ = (int)std::floor((pos[2] + range) / size);
        m_PackedEntries.clear();
        GatherRange(m_Root, levels, 0, 0, minX, maxX, minZ, maxZ);
        BeginQuery(0, filterMask);
    }

    char* QueryRange(const float* const pos, const float range,
                     const int filterMask = -1,
                     const float cellSize = 64.f, const int levels = 6)
    {
        PrepareRangeQuery(pos, range, filterMask, cellSize, levels);
        return Next(nullptr);
    }

    //  Leaf query (@8819EC shape): descend by cell coordinates, then serve
    //  that node's owner chains through the filtered iterator.
    char* QueryCell(const int cellX, const int cellZ, const int filterMask = -1)
    {
        uint16_t node = m_Root;
        int level = m_LevelCount;
        int maskX = 0;
        int maskZ = 0;
        while (level > 0 && node != NoNode)
        {
            const int half = 1 << (level - 1);
            const bool right = cellX >= maskX + half;
            const bool lowZ = cellZ < maskZ + half;
            const int quadrant = (right ? 1 : 0) | (lowZ ? 2 : 0);
            if (right)
                maskX += half;
            if (!lowZ)
                maskZ += half;
            node = m_Nodes[node].m_Children[quadrant];
            --level;
        }
        if (node == NoNode)
            return nullptr;

        m_PackedEntries.clear();
        const Node& leaf = m_Nodes[node];
        for (int slot = 0; slot < 4; ++slot)
            if (leaf.m_Entries[slot])
                m_PackedEntries.push_back((uint32_t)leaf.m_Entries[slot] | (uint32_t)slot);
        BeginQuery(0, filterMask);
        return Next(nullptr);
    }

    void InsertRecursive(const uint16_t nodeIndex, char* const owner,
                         int slot, const int maxQuadrants)
    {
        if (nodeIndex >= m_NodeCount)
            return;
        if (m_LevelMax <= 0)
        {
            Attach(owner, nodeIndex, slot);
            return;
        }

        const int half = 1 << (m_LevelMax - 1);
        const int midX = mMaskX + half;
        const int midZ = mMaskZ + half;
        const bool leftX = m_MinX < midX;
        const bool rightX = m_MaxX >= midX;
        const bool highZ = m_MaxZ >= midZ;
        const bool lowZ = m_MinZ < midZ;
        const bool quadrants[4] = {
            leftX && highZ, rightX && highZ,
            leftX && lowZ, rightX && lowZ
        };
        int intersecting = 0;
        for (int i = 0; i < 4; ++i)
            if (quadrants[i])
                ++intersecting;

        if (intersecting > maxQuadrants)
        {
            Attach(owner, nodeIndex, slot);
            return;
        }

        const int step = intersecting == 1 ? maxQuadrants
                       : intersecting == 2 ? maxQuadrants / 2 : 1;

        --m_LevelMax;
        Node& node = m_Nodes[nodeIndex];
        for (int quadrant = 0; quadrant < 4; ++quadrant)
        {
            if (!quadrants[quadrant])
                continue;

            if (node.m_Children[quadrant] == NoNode)
            {
                const uint16_t child = Allocate();
                if (child == NoNode)
                {
                    Attach(owner, nodeIndex, slot);
                    ++m_LevelMax;
                    return;
                }
                node.m_Children[quadrant] = child;
                InitializeNode(child, nodeIndex, (uint8_t)quadrant);
            }

            const uint16_t child = node.m_Children[quadrant];
            mMaskX |= (quadrant & 1) << m_LevelMax;
            mMaskZ |= (1 - (quadrant >> 1)) << m_LevelMax;
            InsertRecursive(child, owner, slot, maxQuadrants);
            const int clear = m_LevelMax + 1;
            mMaskX = (mMaskX >> clear) << clear;
            mMaskZ = (mMaskZ >> clear) << clear;
            slot += step;
        }
        ++m_LevelMax;
    }

    //  Behavioural model of @882100/@882500: a light is registered in every
    //  cell its position +/- range touches. The iterator then serves the
    //  owners of one cell. This keeps the observable light set per cell while
    //  the native octree recursion is still being ported.
    static uint32_t CellKey(const int x, const int y, const int z)
    {
        return ((uint32_t)(x & 0x3FF) << 20) | ((uint32_t)(y & 0x3FF) << 10) | (uint32_t)(z & 0x3FF);
    }

    uint32_t CellKeyForPoint(const float x, const float y, const float z) const
    {
        const float size = m_CellSize > 0.f ? m_CellSize : 64.f;
        return CellKey((int)std::floor(x / size), (int)std::floor(y / size), (int)std::floor(z / size));
    }

    void Insert(char* const owner, const float* const pos, const float range)
    {
        if (!owner || !pos || m_OwnerCells.count(owner))
            return;
        const float size = m_CellSize > 0.f ? m_CellSize : 64.f;
        const int minX = (int)std::floor((pos[0] - range) / size);
        const int maxX = (int)std::floor((pos[0] + range) / size);
        const int minY = (int)std::floor((pos[1] - range) / size);
        const int maxY = (int)std::floor((pos[1] + range) / size);
        const int minZ = (int)std::floor((pos[2] - range) / size);
        const int maxZ = (int)std::floor((pos[2] + range) / size);
        std::vector<uint32_t>& keys = m_OwnerCells[owner];
        for (int x = minX; x <= maxX; ++x)
            for (int y = minY; y <= maxY; ++y)
                for (int z = minZ; z <= maxZ; ++z)
                {
                    const uint32_t key = CellKey(x, y, z);
                    m_Cells[key].push_back(owner);
                    keys.push_back(key);
                }
    }

    void RemoveOwner(char* const owner)
    {
        const auto found = m_OwnerCells.find(owner);
        if (found == m_OwnerCells.end())
            return;
        for (const uint32_t key : found->second)
        {
            auto cell = m_Cells.find(key);
            if (cell == m_Cells.end())
                continue;
            auto& owners = cell->second;
            owners.erase(std::remove(owners.begin(), owners.end(), owner), owners.end());
            if (owners.empty())
                m_Cells.erase(cell);
        }
        m_OwnerCells.erase(found);
    }

    //  Seed the @882010 iterator with one cell's owners.
    void BeginQueryKey(const uint32_t key, const int filterMask = -1)
    {
        m_PackedEntries.clear();
        const auto cell = m_Cells.find(key);
        if (cell != m_Cells.end())
            for (char* const owner : cell->second)
            {
                //  The owner belongs to this cell; the iterator compares the
                //  stored key with the query key before returning it.
                *reinterpret_cast<int*>(owner + 0xC4) = (int)key;
                m_PackedEntries.push_back((uint32_t)(uintptr_t)owner);
            }
        BeginQuery((int)key, filterMask);
    }

    //  @881EC0: unlink 'owner' from each of its four node entry chains and
    //  collapse ancestors that become empty. Owner layout: node indices at
    //  +0xBC, chain words at +0xCC.
    void Unlink(char* const owner)
    {
        if (!owner)
            return;
        uint16_t* const indices = reinterpret_cast<uint16_t*>(owner + 0xBC);
        int* const chain = reinterpret_cast<int*>(owner + 0xCC);

        for (int slot = 0; slot < 4; ++slot)
        {
            uint16_t current = indices[slot];
            if (current == NoNode || current >= m_NodeCount)
                continue;

            Node* node = &m_Nodes[current];
            int* const head = &node->m_Entries[slot];
            if (*head == (int)(intptr_t)owner)
            {
                *head = chain[slot];
            }
            else
            {
                int previous = *head;
                while (previous &&
                       *reinterpret_cast<int*>((char*)(intptr_t)previous + 0xCC + slot * 4) != (int)(intptr_t)owner)
                    previous = *reinterpret_cast<int*>((char*)(intptr_t)previous + 0xCC + slot * 4);
                if (previous)
                    *reinterpret_cast<int*>((char*)(intptr_t)previous + 0xCC + slot * 4) = chain[slot];
            }

            for (;;)
            {
                Node& n = m_Nodes[current];
                if (n.m_Entries[slot] != 0)
                    break;
                if (n.m_Parent == NoNode || n.m_Parent >= m_NodeCount)
                    break;
                const uint16_t parentIndex = n.m_Parent;
                Node& parent = m_Nodes[parentIndex];
                if (!IsNodeEmpty(n))
                {
                    current = parentIndex;
                    continue;
                }
                for (int child = 0; child < 4; ++child)
                    if (parent.m_Children[child] == current)
                    {
                        parent.m_Children[child] = NoNode;
                        break;
                    }
                Release(current);
                current = parentIndex;
            }
        }
    }

    //  @882010: filtered owner iterator. BeginQuery seeds the key and mask;
    //  call Next(nullptr) for the first owner and Next(previous) for the rest.
    //  Each packed word is (owner pointer | slot).
    void BeginQuery(const int key, const int filterMask)
    {
        m_CurrentKey = key;
        m_FilterMask = filterMask;
        m_ReadIndex = 0;
        m_CurrentSlot = 0;
    }

    void ResetIterator()
    {
        m_ReadIndex = 0;
        m_CurrentSlot = 0;
        m_FilterMask = -1;
        m_CurrentKey = 0;
    }

    char* Next(char* owner)
    {
        for (;;)
        {
            if (!owner)
            {
                if (m_ReadIndex >= m_PackedEntries.size())
                {
                    ResetIterator();
                    return nullptr;
                }
                const uint32_t packed = m_PackedEntries[m_ReadIndex++];
                owner = (char*)(uintptr_t)(packed & ~3u);
                m_CurrentSlot = (int)(packed & 3);
            }
            else
            {
                owner = *reinterpret_cast<char**>(owner + 0xCC + m_CurrentSlot * 4);
            }

            while (owner)
            {
                const int key = *reinterpret_cast<int*>(owner + 0xC4);
                const int flags = *reinterpret_cast<int*>(owner + 0xC8);
                if (key == m_CurrentKey && (m_FilterMask == -1 || (flags & m_FilterMask) == 0))
                {
                    *reinterpret_cast<int*>(owner + 0xC4) = m_CurrentKey;
                    return owner;
                }
                owner = *reinterpret_cast<char**>(owner + 0xCC + m_CurrentSlot * 4);
            }
        }
    }

    //  @881E70: push 'owner' onto a node's entry chain for one slot. The
    //  owner block has its node index at +0xBC, previous chain entry at
    //  +0xCC and a cleared word at +0xDC (native layout).
    void Attach(char* const owner, const uint16_t node, const int slot)
    {
        if (!owner || node >= m_NodeCount || slot < 0 || slot > 3)
            return;
        Node& n = m_Nodes[node];
        uint16_t* const indices = reinterpret_cast<uint16_t*>(owner + 0xBC);
        int* const chain = reinterpret_cast<int*>(owner + 0xCC);
        int* const cleared = reinterpret_cast<int*>(owner + 0xDC);

        const int previous = n.m_Entries[slot];
        chain[slot] = previous;
        indices[slot] = node;
        *cleared = 0;
        n.m_Entries[slot] = (int)(intptr_t)owner;
    }

    const Node& GetNode(const uint16_t node) const { return m_Nodes[node]; }

    uint16_t    m_Root = NoNode;
    uint16_t    m_FreeHead = NoNode;
    uint16_t    m_NodeCount = 0;
    Node*       m_Nodes = nullptr;
    bool        m_Warned = false;
    //  @882010 iterator state (the native page buffers are modelled as one
    //  packed-entry vector; ordering and filtering are preserved).
    std::vector<uint32_t> m_PackedEntries;
    size_t      m_ReadIndex = 0;
    int         m_CurrentKey = 0;
    int         m_FilterMask = -1;
    int         m_CurrentSlot = 0;
    //  Cell model of the insert/range entry (@882100/@882500).
    float       m_CellSize = 64.f;
    std::map<uint32_t, std::vector<char*>> m_Cells;
    std::map<char*, std::vector<uint32_t>> m_OwnerCells;
    //  Native recursion state (@882100/@882500).
    int         m_LevelMax = 0;
    int         mMaskX = 0;
    int         mMaskZ = 0;
    int         m_MinX = 0;
    int         m_MaxX = 0;
    int         m_MinZ = 0;
    int         m_MaxZ = 0;
    int         m_LevelCount = 0;
};

static_assert(sizeof(LightQuadTree::Node) == 0x20, "light quad-tree node must match the native 0x20-byte layout");
