#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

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
//  - @882010: filtered iterator over owner chains; tree +0x20 is the filter
//    mask, +0x28 the current key, +0x2C..+0x38 the page cursor, +0x34 the
//    current slot. Owners carry a key at +0xC4 and flags at +0xC8.
//  - @882100: recursive insert; @882500: range entry; @882720: setup.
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
};

static_assert(sizeof(LightQuadTree::Node) == 0x20, "light quad-tree node must match the native 0x20-byte layout");
