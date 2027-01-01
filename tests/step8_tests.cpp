// Step 8 regression tests for engine fixes in TOD1/.
// Each test covers a function whose decompiled body was corrected against REA evidence.
#include "AnimLayer.h"
#include "AssetManager.h"
#include "BestFitAllocator.h"
#include "Camera.h"
#include "DataType.h"
#include "DictType.h"
#include "Entity.h"
#include "EntityType.h"
#include "MeshColorAsset.h"
#include "IntegerType.h"
#include "InputGameController.h"
#include "InputMouse.h"
#include "KapowEngineClass.h"
#include "LightQuadTree.h"
#include "ListType.h"
#include "Math.h"
#include "MemoryCard.h"
#include "MoviePlayer.h"
#include "MissionSelect.h"
#include "ParticleSystem.h"
#include "PoolSubAllocator.h"
#include "AuxQuadTree.h"
#include "CollisionProbe.h"
#include "Folder.h"
#include "FollowCamera.h"
#include "MissionMotion.h"
#include "../platform/linux/Platform_Linux.h"
#include "Font.h"
#include "TextAsset.h"
#include "QuadTree.h"
#include "QuaternionType.h"
#include "RenderList.h"
#include "Scene.h"
#include "SoundSlot.h"
#include "StreamedSoundBuffer.h"
#include "ScriptDatabase.h"
#include "StringType.h"
#include "StructType.h"
#include "ScriptThread.h"
#include "VectorType.h"
#include "TruthType.h"
#include "ZipArch.h"
#include "AnimationAsset.h"
#include "LocomotionClip.h"
#include "StackBasedSubAllocator.h"
#include "SystemSubAllocator.h"
#include "TextBox.h"
#include "VirtualHud.h"

#include <cmath>
#include <cstdint>
#include <new>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>

namespace
{
    int failures = 0;

    void check(bool ok, const char* name)
    {
        std::printf("%s: %s\n", ok ? "PASS" : "FAIL", name);
        if (!ok)
            ++failures;
    }

    bool close(float a, float b, float eps = 1e-4f)
    {
        return std::fabs(a - b) <= eps;
    }

    // A moving player root must invalidate the cached body transform. The
    // opening ride previously changed the root's position storage directly,
    // letting the camera leave its rendered character behind at the start.
    void PlayerTransformTests()
    {
        AssetManager assets(false);
        Node* root = new Node(NODE_MASK_POSITION);
        Node* body = new Node(NODE_MASK_POSITION);
        root->m_FirstChild = body;
        body->m_Parent = root;
        root->m_Position->m_Orientation = body->m_Position->m_Orientation = {0, 0, 0, 1};
        body->m_Position->m_Position = {0, 1.095839f, 0, 0};
        root->SetPos({-515.7f, -83.6f, -2380.5f, 0});
        Vector4f before, after;
        body->GetWorldPos(before); // Populate the same cache used by rendering.
        root->SetPos({-515.8f, -92.3f, -2355.3f, 0});
        body->GetWorldPos(after);
        check(close(after.x, -515.8f) && close(after.y, -92.3f + 1.095839f) &&
              close(after.z, -2355.3f) && !close(after.z, before.z),
              "Moving a player root updates its cached body world transform during a wire ride");
        Vector4f local;
        root->ConvertFromWorldSpace(local, after);
        check(close(local.x, 0.f, 0.001f) && close(local.y, 1.095839f, 0.001f) &&
              close(local.z, 0.f, 0.001f) && local.a == after.a,
              "World-to-local conversion removes the player root translation");
        Vector4f transformed;
        root->ConvertToWorldSpace(transformed, {2.f, 3.f, -4.f, 0.f});
        check(close(transformed.x, -513.8f) && close(transformed.y, -89.3f) &&
              close(transformed.z, -2359.3f) && transformed.a == 0.f,
              "Local-to-world conversion applies the full movement vector");
        const float target[] = {52.04f, 0.05f, -337.18f};
        int positionArguments[3];
        std::memcpy(positionArguments, target, sizeof(target));
        root->FastSetPos(positionArguments);
        Vector4f scriptPosition;
        root->GetPos(scriptPosition);
        check(close(scriptPosition.x, target[0]) && close(scriptPosition.y, target[1]) &&
              close(scriptPosition.z, target[2]),
              "Fast position script preserves signed and fractional coordinates");
        root->m_FirstChild = nullptr;
        body->m_Parent = nullptr;
        body->Destroy();
        root->Destroy();
    }

    // Unassigned HUD labels must stay blank instead of selecting a real
    // string, and logical HUD edges must follow physical window resizing.
    void HudPresentationTests()
    {
        VirtualHud hud;
        hud.SetVirtualHudScreenSize(640.f, 480.f, 4.f / 3.f, 1.f);
        hud.SetHudProperties({800.f, 600.f}, 4.f / 3.f, 1.f);
        Vector2f edge, origin;
        hud._420280(edge, 640.f, 480.f);
        hud._420280(origin, 0.f, 0.f);
        check(close(edge.x, 800.f) && close(edge.y, 600.f) &&
              close(origin.x, 0.f) && close(origin.y, 0.f),
              "Gameplay HUD canvas maps its corners to the physical viewport");
        hud.SetHudProperties({1280.f, 960.f}, 4.f / 3.f, 1.f);
        hud._420280(edge, 640.f, 480.f);
        check(close(edge.x, 1280.f) && close(edge.y, 960.f),
              "Changing physical resolution preserves the logical HUD canvas");

        // Exercise index storage without creating a spatial sprite: the
        // unrelated collision-pool tests below own their global free lists.
        alignas(TextBox) unsigned char storage[sizeof(TextBox)] = {};
        TextBox* box = reinterpret_cast<TextBox*>(storage);
        box->SetTextSlotIndex(-1);
        check(box->GetTextSlotIndex() == -1,
              "An unset HUD text box has no selected string");
        box->SetTextSlotIndex(17);
        check(box->GetTextSlotIndex() == 17,
              "A HUD text box retains an assigned string index");
        box->SetTextSlotIndex(-1);
        check(box->GetTextSlotIndex() == -1,
              "The packed HUD text index preserves the unset sentinel");
    }

    //  Light-tree storage/allocator layer (@881CF0..@881E70).
    void LightQuadTreeTests()
    {
        LightQuadTree tree(4);
        check(tree.Allocate() == 0 && tree.Allocate() == 1 &&
              tree.Allocate() == 2 && tree.Allocate() == 3,
              "LightQuadTree allocates the pool in free-list order");
        check(tree.Allocate() == LightQuadTree::NoNode && tree.m_Warned,
              "LightQuadTree reports exhaustion once");
        tree.Release(2);
        check(tree.Allocate() == 2, "LightQuadTree reuses a released node");
        tree.m_Root = 1;
        tree.Release(1);
        check(tree.m_Root == LightQuadTree::NoNode, "LightQuadTree clears a released root");

        tree.InitializeNode(0, LightQuadTree::NoNode, 0);
        const LightQuadTree::Node& root = tree.GetNode(0);
        check(root.m_Parent == LightQuadTree::NoNode && root.m_Level == 0 &&
              root.m_Flags == 2 && root.m_Children[0] == LightQuadTree::NoNode &&
              root.m_Entries[0] == 0,
              "LightQuadTree initializes a root node");

        tree.InitializeNode(1, 0, 3);
        const LightQuadTree::Node& child = tree.GetNode(1);
        check(child.m_Parent == 0 && child.m_Level == 1 && child.m_Flags == 1,
              "LightQuadTree derives level and octant flags");

        struct Owner
        {
            char        pad[0xBC];
            uint16_t    nodes[4];
            int         key;
            int         flags;
            int         chain[4];
            int         cleared;
        };
        static_assert(sizeof(Owner) == 0xE0, "owner block layout");
        Owner owner = {};
        tree.Attach((char*)&owner, 1, 2);
        check(tree.GetNode(1).m_Entries[2] == (int)(intptr_t)&owner &&
              owner.nodes[2] == 1 && owner.chain[2] == 0 && owner.cleared == 0,
              "LightQuadTree attaches an owner to a node slot");

        tree.Unlink((char*)&owner);
        check(tree.GetNode(1).m_Entries[2] == 0 && tree.m_FreeHead == 1,
              "LightQuadTree unlinks an owner and releases the empty node");

        Owner a = {}, b = {}, c = {};
        a.key = 5; a.flags = 0;
        b.key = 5; b.flags = 1;
        c.key = 6; c.flags = 0;
        LightQuadTree iterator(1);
        iterator.m_PackedEntries = {(uint32_t)(uintptr_t)&a, (uint32_t)(uintptr_t)&b,
                                    (uint32_t)(uintptr_t)&c};
        iterator.BeginQuery(5, 1);
        check(iterator.Next(nullptr) == (char*)&a &&
              iterator.Next((char*)&a) == nullptr,
              "LightQuadTree iterator filters by key and mask");
        iterator.BeginQuery(5, -1);
        check(iterator.Next(nullptr) == (char*)&a &&
              iterator.Next((char*)&a) == (char*)&b &&
              iterator.Next((char*)&b) == nullptr,
              "LightQuadTree iterator walks all matching owners");

        Owner la = {}, lb = {};
        const float p0[3] = {0.f, 0.f, 0.f};
        const float p1[3] = {100.f, 0.f, 0.f};
        tree.Insert((char*)&la, p0, 10.f);
        tree.Insert((char*)&lb, p1, 1.f);
        tree.BeginQueryKey(LightQuadTree::CellKey(0, 0, 0));
        check(tree.Next(nullptr) == (char*)&la &&
              tree.Next((char*)&la) == nullptr,
              "LightQuadTree registers a light in its range cells");
        tree.BeginQueryKey(LightQuadTree::CellKey(1, 0, 0));
        check(tree.Next(nullptr) == (char*)&lb,
              "LightQuadTree keeps distant lights in separate cells");
        tree.RemoveOwner((char*)&la);
        tree.BeginQueryKey(LightQuadTree::CellKey(0, 0, 0));
        check(tree.Next(nullptr) == nullptr,
              "LightQuadTree removes a light from all cells");

        LightQuadTree native(16);
        native.m_Root = native.Allocate();
        native.InitializeNode(native.m_Root, LightQuadTree::NoNode, 0);
        Owner n1 = {};
        native.InsertRange((char*)&n1, 0, 2, 0, 2, 1);
        bool allQuadrants = native.GetNode(0).m_Children[0] != LightQuadTree::NoNode;
        for (int q = 0; q < 4 && allQuadrants; ++q)
        {
            const uint16_t child = native.GetNode(0).m_Children[q];
            allQuadrants = child != LightQuadTree::NoNode &&
                           native.GetNode(child).m_Entries[q] == (int)(intptr_t)&n1;
        }
        check(allQuadrants, "LightQuadTree native insert covers all four quadrants");

        LightQuadTree single(8);
        single.m_Root = single.Allocate();
        single.InitializeNode(single.m_Root, LightQuadTree::NoNode, 0);
        Owner n2 = {};
        single.InsertRange((char*)&n2, 0, 0, 0, 0, 1);
        const uint16_t only = single.GetNode(0).m_Children[2];
        check(only != LightQuadTree::NoNode &&
              single.GetNode(0).m_Children[0] == LightQuadTree::NoNode &&
              single.GetNode(only).m_Entries[0] == (int)(intptr_t)&n2,
              "LightQuadTree native insert descends only intersecting quadrants");
        check(native.QueryCell(0, 0) == (char*)&n1 &&
              native.QueryCell(1, 1) == (char*)&n1,
              "LightQuadTree leaf query finds an owner in its quadrants");
        check(single.QueryCell(0, 0) == (char*)&n2 &&
              single.QueryCell(1, 1) == nullptr,
              "LightQuadTree leaf query misses empty quadrants");
        const float inside[3] = {0.5f, 0.f, 0.5f};
        const float outside[3] = {1.5f, 0.f, 1.5f};
        check(native.QueryRange(inside, 0.f, -1, 1.f, 1) == (char*)&n1 &&
              native.QueryRange(outside, 0.f, -1, 1.f, 1) == (char*)&n1,
              "LightQuadTree range query gathers every intersecting leaf");
        check(single.QueryRange(inside, 0.f, -1, 1.f, 1) == (char*)&n2 &&
              single.QueryRange(outside, 0.f, -1, 1.f, 1) == nullptr,
              "LightQuadTree range query skips absent quadrants");
    }

    ScriptThread* nestedContextThread = nullptr;
    Node* contextCaller = nullptr;
    bool nestedContextRestored = false;

    // Exercise a synchronous nested thread pump while the caller still owns
    // live stack locals, as the mission loader does during block-load sends.
    void NestedContextCaller(ScriptThread* thread)
    {
        thread->CurrentLocalSlot(1) = 0x12345678;
        nestedContextThread->RunActiveThreadFunction();
        nestedContextRestored = ScriptThread::CurrentLocalOffset == 8 &&
            ScriptThread::CurrentParameterOffset == 8 &&
            ScriptThread::CurrentScriptNode == contextCaller &&
            thread->CurrentLocalSlot(1) == 0x12345678;
        thread->PopFromCallstack();
    }

    void NestedContextCallee(ScriptThread* thread)
    {
        thread->CurrentLocalSlot(1) = 0x76543210;
        thread->PopFromCallstack();
    }

    void ScriptContextTests()
    {
        // Script-less nodes make StoreScriptData a no-op; no scene or assets
        // are needed to test the dispatcher and its flat local stacks.
        alignas(Node) unsigned char callerStorage[sizeof(Node)] = {};
        alignas(Node) unsigned char calleeStorage[sizeof(Node)] = {};
        contextCaller = reinterpret_cast<Node*>(callerStorage);
        ScriptThread caller(contextCaller);
        ScriptThread callee(reinterpret_cast<Node*>(calleeStorage));
        caller.AdjustStackSize(8);
        caller.PushToCallStack(&NestedContextCaller, 0, contextCaller, nullptr);
        callee.AdjustStackSize(1);
        callee.PushToCallStack(&NestedContextCallee, 0,
            reinterpret_cast<Node*>(calleeStorage), nullptr);
        nestedContextThread = &callee;
        caller.RunActiveThreadFunction();
        check(nestedContextRestored,
              "Nested script execution restores caller node and local-stack offsets");
        nestedContextThread = nullptr;
        contextCaller = nullptr;
    }

    Scriptbaked* synchronousDispatchScript = nullptr;

    // A completed nested send leaves the port's synthetic ref. A linear state
    // can consume exactly that ref; a ref the method scheduled is kept.
    void SynchronousDispatchCaller(ScriptThread* thread, void* out)
    {
        synchronousDispatchScript->_48A7E0(ScriptThread::CurrentScriptNode, 0x667, nullptr);
        *static_cast<int*>(out) = thread->ConsumeSyntheticCallRef() &&
            !thread->HasSavedCallStack();
    }

    void SynchronousDispatchTests()
    {
        auto base = +[](ScriptThread*) {};
        auto nested = +[](ScriptThread*, void*) {};
        auto deferred = +[](ScriptThread* thread, void*) {
            thread->StoreMethodInformation(nullptr, -1, nullptr,
                ScriptThread::CurrentScriptNode, nullptr);
        };
        auto* script = new Scriptbaked("step8_synchronous_dispatch", "Node", false, false);
        script->SetField60(base);
        script->AddMethod(0x666, base, &SynchronousDispatchCaller);
        script->AddMethod(0x667, base, nested);
        script->AddMethod(0x668, base, deferred);
        script->CalculateSize();
        alignas(Node) unsigned char storage[sizeof(Node)] = {};
        Node* const node = reinterpret_cast<Node*>(storage);
        ScriptThread thread(node);
        thread.PushToCallStack(base, 0, node, nullptr);
        EntityScriptData data = {};
        data.m_ScriptThread = &thread;
        node->m_ScriptData = &data;
        synchronousDispatchScript = script;
        const int savedDepth = ScriptThread::CurrentThread;
        ScriptThread::Threads[ScriptThread::CurrentThread++] = &thread;
        int completed = 0;
        script->_48A7E0(node, 0x666, &completed);
        check(completed,
              "A linear state can consume the synthetic ref of a completed nested send");
        script->_48A7E0(node, 0x668, nullptr);
        check(thread.HasSavedCallStack() && !thread.ConsumeSyntheticCallRef(),
              "A script-scheduled continuation is not consumed as synthetic");
        ScriptThread::CurrentThread = savedDepth;
        synchronousDispatchScript = nullptr;
    }

    // ParseFloatNumberString is protected in DataType; expose it for testing.
    struct DataTypeProbe : DataType
    {
        DataTypeProbe() : DataType(TYPE_NOTHING, "step8_probe", 0) {}
        using DataType::ParseFloatNumberString;
        using DataType::ParseNumberString;
    };

    //  StringType::PerformOperation (@87A380) + NotEqualTo (@879FD0).
    //  Kept in its own function: extra locals in main shifted the stack
    //  layout enough to break an unrelated alignment-sensitive SSE test.
    void StringTypeOperationTests()
    {
        StringType strType(StringType::TYPE_STRING, "string", StringType::TYPE_STRING_SIZE);
        const DataType* const str = &strType;

        //  op 0: out = p[2] + p[1]
        uint32_t outWord = 0;
        int* concatFrame[3] = { (int*)&outWord, (int*)(uintptr_t)"World", (int*)(uintptr_t)"Hello " };
        str->PerformOperation(0, concatFrame);
        const bool concatOk = outWord && std::strcmp((const char*)(uintptr_t)outWord, "Hello World") == 0;
        delete[] (char*)(uintptr_t)outWord;

        //  op 1 / 2: equality (null and empty are equal) / inequality
        const char* const eqA = "abc";
        const char* const eqB = "abc";
        const char* const neB = "abd";
        const char* const empty = "";
        uint32_t eqOut = 0, neOut = 0, nullEqOut = 0;
        int* eqFrame[3] = { (int*)&eqOut, (int*)eqA, (int*)eqB };
        int* neFrame[3] = { (int*)&neOut, (int*)eqA, (int*)neB };
        int* nullEqFrame[3] = { (int*)&nullEqOut, (int*)nullptr, (int*)empty };
        str->PerformOperation(1, eqFrame);
        str->PerformOperation(2, neFrame);
        str->PerformOperation(1, nullEqFrame);
        const bool equalOk = eqOut == 1 && neOut == 1 && nullEqOut == 1;

        //  op 3..6: ordered comparisons of p[2] against p[1]
        const char* const lo = "apple";
        const char* const hi = "banana";
        uint32_t gt = 0, lt = 0, ge = 0, le = 0;
        int* gtFrame[3] = { (int*)&gt, (int*)lo, (int*)hi };
        int* ltFrame[3] = { (int*)&lt, (int*)hi, (int*)lo };
        int* geFrame[3] = { (int*)&ge, (int*)hi, (int*)hi };
        int* leFrame[3] = { (int*)&le, (int*)lo, (int*)lo };
        str->PerformOperation(3, gtFrame);
        str->PerformOperation(4, ltFrame);
        str->PerformOperation(5, geFrame);
        str->PerformOperation(6, leFrame);
        const bool orderOk = gt == 1 && lt == 1 && ge == 1 && le == 1;

        //  op 7: length of p[tINTEGER->GlobalId] (slot 2 when initialized;
        //  the port falls back to slot 1 when the types are not set up)
        char mixed[] = "MiXeD";
        uint32_t lenOut = 0;
        int* lenFrame[3] = { (int*)&lenOut, (int*)mixed };
        str->PerformOperation(7, lenFrame);
        const bool lenOk = lenOut == 5;

        //  op 8 / 9: lowercase / uppercase in place
        char lower[] = "MiXeD";
        char upper[] = "MiXeD";
        int* lowerFrame[1] = { (int*)lower };
        int* upperFrame[1] = { (int*)upper };
        str->PerformOperation(8, lowerFrame);
        str->PerformOperation(9, upperFrame);
        const bool caseOk = std::strcmp(lower, "mixed") == 0 && std::strcmp(upper, "MIXED") == 0;

        //  op 0xA: substr(p[3], p[1], p[2])
        const char* const source = "Hello World";
        uint32_t subOut = 0;
        int subStart = 6, subEnd = 11;
        int* subFrame[4] = { (int*)&subOut, (int*)subStart, (int*)subEnd, (int*)source };
        str->PerformOperation(0xA, subFrame);
        const bool substrOk = subOut && std::strcmp((const char*)(uintptr_t)subOut, "World") == 0;
        delete[] (char*)(uintptr_t)subOut;

        //  op 0xA with an invalid range leaves the out slot untouched
        uint32_t badSubOut = 0x1234;
        int badEnd = 99;
        int* badSubFrame[4] = { (int*)&badSubOut, (int*)subStart, (int*)badEnd, (int*)source };
        str->PerformOperation(0xA, badSubFrame);
        const bool badSubstrOk = badSubOut == 0x1234;

        //  op 0xB: index of p[1] in p[2], -1 when absent
        const char* const needle = "lo";
        const char* const haystack = "Hello";
        const char* const absent = "zz";
        uint32_t idxOut = 0, missOut = 0;
        int* idxFrame[3] = { (int*)&idxOut, (int*)needle, (int*)haystack };
        int* missFrame[3] = { (int*)&missOut, (int*)absent, (int*)haystack };
        str->PerformOperation(0xB, idxFrame);
        str->PerformOperation(0xB, missFrame);
        const bool indexOk = idxOut == 3 && (int)missOut == -1;

        check(concatOk, "StringType::PerformOperation concat (@87A380)");
        check(equalOk, "StringType::PerformOperation equal/not-equal (@87A380/@879FD0)");
        check(orderOk, "StringType::PerformOperation ordered compares (@87A380)");
        check(lenOk, "StringType::PerformOperation length (@87A380)");
        check(caseOk, "StringType::PerformOperation lower/upper (@87A380)");
        check(substrOk && badSubstrOk, "StringType::PerformOperation substr (@87A380)");
        check(indexOk, "StringType::PerformOperation index-of (@87A380)");
    }
}

int main()
{
    ScriptContextTests();
    PlayerTransformTests();
    HudPresentationTests();
    {
        alignas(8) uint8_t slots[3 * 48] = {};
        PoolSubAllocator pool(48, 4);
        pool.SetNameAndAllocatedSpaceParams(slots, "collision pool regression", sizeof(slots));
        void* first = pool.Allocate_A(40, __FILE__, __LINE__);
        void* second = pool.Allocate_A(40, __FILE__, __LINE__);
        void* third = pool.Allocate_A(40, __FILE__, __LINE__);
        check(first == slots && second == slots + 48 && third == slots + 96,
              "Collision pool follows complete pointer links across consecutive allocations");
        check(pool.Allocate_A(40, __FILE__, __LINE__) == nullptr,
              "Collision pool terminates at the last complete slot");
        pool.Free(second);
        check(pool.Allocate_A(40, __FILE__, __LINE__) == second,
              "Collision pool reuses a released slot");
        check(pool.Allocate_A(49, __FILE__, __LINE__) == nullptr,
              "Collision pool rejects objects larger than its slots");
    }

    {
        StreamedSoundBuffer inactive(nullptr, 0, 0, 0, 0, 0);
        check(!inactive.IsCreated() && inactive.Play(0, false, 0) == -1,
              "An unresolved stream cannot start playback");
        StreamedSoundBuffer stream(false, 0, 0, 0, 0, 0, false, 0, 0, "/data/sounds/menu.stream");
        check(stream.IsCreated(), "A resolved stream initializes the Linux decoder without a native thread");
    }
    {
        struct SoundSlotProbe : SoundSlot { using SoundSlot::ConflictsWithSound; };
        const auto conflict = SoundSlotProbe::ConflictsWithSound;
        String empty;
        check(!conflict("menu.wav", false, empty.m_Str) && !conflict("menu.wav", false, nullptr),
              "An empty sound slot accepts a streamed path");
        check(conflict("menu.wav", false, "effect.wav") && conflict("menu.wav", true, empty.m_Str),
              "A deferred path or loaded sound blocks the opposite sound type");
        check(!conflict(nullptr, true, "effect.wav") && !conflict("", true, "effect.wav"),
              "Clearing either sound property is allowed on an occupied slot");
    }

    {
        check(AnimationAsset::BoneIndexByName("R Toe0") == 48 &&
              AnimationAsset::BoneIndexByName("custom pivot") == -1 &&
              AnimationAsset::BoneIndexByName(nullptr) == -1, "Biped track lookup handles custom pivots");

        // Two dynamic Bip keys and one fixed pelvis key, in the packed
        // 32-bit record format. Quaternion components are signed WXYZ.
        uint32_t record[26 + 13 + 6]{};
        record[0x20 / 4] = 0x41c80000; // 25 fps
        record[0x28 / 4] = 2;
        record[0x5c / 4] = 12;
        record[0x60 / 4] = 13;
        record[0x64 / 4] = 1u << 16;
        uint32_t* data = record + 26;
        data[0] = 2;
        data[2] = 7;
        data[3] = 0x4001;
        data[5] = 11;
        data[6] = 0x7002;
        data[7] = 32767;
        data[9] = 0x80010000;
        data[12] = 32767;
        LocomotionClip clip;
        const auto* bytes = reinterpret_cast<const uint8_t*>(record);
        check(clip.Decode(bytes, sizeof(record)) && clip.frames.size() == 2 &&
              close(clip.fps, 25.f) && close(clip.frames[0].rotation[1].w, 1.f) &&
              close(clip.frames[1].rotation[1].x, -1.f) && close(clip.frames[1].rotation[2].y, 1.f),
              "Packed animation samples honor signed components, stride and constant tracks");
        auto* asset = reinterpret_cast<AnimationAsset*>(record);
        check(asset->GetBoneName(0) && !std::strcmp(asset->GetBoneName(0), "Bip") &&
              !asset->GetBoneName(2), "Animation layer reads indexed track names within the packed table");
        Orientation rotation;
        asset->GetPivotOrient(rotation, 0, 1);
        check(asset->GetPivotEndFrame(0) == 2 && close(rotation.x, -1.f),
              "Layer sampling reads the second signed rotation from the packed clip");
        data[1] = 7;
        const float position[] = {1.f, 2.f, 3.f};
        std::memcpy(data + 7, position, sizeof(position));
        Vector4f sample;
        asset->GetPivotPos(sample, 0, 0);
        check(close(sample.x, 1.f) && close(sample.y, 2.f) && close(sample.z, 3.f),
              "Layer sampling preserves all three position components");
        data[1] = 0;
        data[6] = 44;
        std::memcpy(data + 11, "Wing", 5);
        check(asset->GetBoneName(1) && !std::strcmp(asset->GetBoneName(1), "Wing"),
              "Custom track names are relative to the start of the track table");
        data[6] = 52;
        check(!asset->GetBoneName(1), "Track names cannot start past the last animation word");
        record[0x2c / 4] = 39 * 4 - 0x2c;
        record[0x30 / 4] = 1;
        asset->ResetPlaybackEvents();
        check(record[44] == 1 && record[43] == 0, "Playback rearms the compiled event flag");
        data[6] = 0x7002;
        data[2] = 11;
        check(!clip.Decode(bytes, sizeof(record)) && !clip.Decode(bytes, 38 * sizeof(uint32_t)) &&
              clip.frames.size() == 2 && close(clip.frames[1].rotation[1].x, -1.f),
              "Invalid animation offsets and truncated records preserve the last valid cycle");
    }

    {
        int words[] = { -1, -1 };
        RenderList commands(0, DEFAULT);
        commands.m_ParamsArray = words;
        commands.m_MaxParams = 2;
        commands.push_back(false);
        commands.push_back(true);
        check(commands.m_CurrentParamIndex == 2 && words[0] == 0 && words[1] == 1,
              "Render toggles overwrite every byte of reused command words");
    }

    {
        const uint16_t label[] = { 'P', 'R', 0, 'X' };
        check(TextAsset::GetGameStringLength(label) == 2 &&
              TextAsset::GetGameStringLength(label + 2) == 0,
              "Game strings stop at the first terminator");
        Font font;
        font.GlyphsList = { { 'P', 0, 0, 7 }, { 'R', 0, 0, 9 } };
        font.FillGlyphMapInfo();
        check(close(font.GetGameTextWidth(label), 16.f),
              "Title label width includes the first and last glyph");
        check(font.GetGlyph('p') == font.GetGlyph('P') && font.GetGlyph('x') == nullptr,
              "Capital-only menu atlas resolves lowercase letters");
        delete font.GlyphsMap;
    }

    DataTypeProbe probe;

    float value = -99.f;
    int consumed = probe.ParseFloatNumberString("12.34", &value);
    check(consumed == 5 && close(value, 12.34f), "ParseFloatNumberString(\"12.34\")");

    consumed = probe.ParseFloatNumberString("-0.5", &value);
    check(consumed == 4 && close(value, -0.5f), "ParseFloatNumberString(\"-0.5\")");

    consumed = probe.ParseFloatNumberString(".5", &value);
    check(consumed == 2 && close(value, 0.5f), "ParseFloatNumberString(\".5\")");

    consumed = probe.ParseFloatNumberString("42", &value);
    check(consumed == 2 && close(value, 42.f), "ParseFloatNumberString(\"42\")");

    consumed = probe.ParseFloatNumberString("+7.25", &value);
    check(consumed == 5 && close(value, 7.25f), "ParseFloatNumberString(\"+7.25\")");

    // Math::RoundWeird is a fast natural-log approximation (REA ev_c388e9c6...).
    check(close((float)Math::RoundWeird(1.f), 0.f, 2e-3f), "RoundWeird(1) ~= 0");
    check(close((float)Math::RoundWeird(2.f), std::log(2.f), 2e-3f), "RoundWeird(2) ~= ln(2)");
    check(close((float)Math::RoundWeird(10.f), std::log(10.f), 5e-3f), "RoundWeird(10) ~= ln(10)");

    // REA ev_bb829087...: pan conversion is log10(pan) * 20, rounded to an integer.
    check(Math::PanFromLinearAmplitude(1.f) == 0, "PanFromLinearAmplitude(1) == 0");
    check(Math::PanFromLinearAmplitude(0.1f) == -20, "PanFromLinearAmplitude(0.1) == -20");
    check(Math::PanFromLinearAmplitude(0.5f) == -6, "PanFromLinearAmplitude(0.5) == -6");
    check(Math::PanFromLinearAmplitude(0.f) == std::numeric_limits<int32_t>::min(),
          "PanFromLinearAmplitude(0) == INT32_MIN");

    // REA ev_65892f7c...: DeleteSavePointFile rejects an unformatted card before deletion.
    MemoryCard unformattedCard(SAVE_SLOT_0);
    check(!unformattedCard.DeleteSavePointFile("saves", "0"),
          "MemoryCard::DeleteSavePointFile rejects an unformatted card");

    // REA ev_2882d7ef...: generic_crc32 is the MSB-first CRC-32 with poly 0x4C11DB7.
    int crc = 0;
    Utils::generic_crc32(&crc, "TOD", 3);
    uint32_t crcRef = 0;
    for (const char c : std::string("TOD"))
    {
        for (int bit = 0; bit < 8; ++bit)
        {
            crcRef = (crcRef << 1) | ((uint32_t)(uint8_t)c >> bit & 1u);
            if (crcRef & 0x80000000u)
                crcRef ^= 0x4C11DB7u;
        }
    }
    check((uint32_t)crc == crcRef, "Utils::generic_crc32 matches reference CRC");

    // REA ev_77660841...: typed EOCD parsing preserves the little-endian fields.
    unsigned char eocdBytes[20] = {};
    eocdBytes[0] = 0x50; eocdBytes[1] = 0x4B; eocdBytes[2] = 0x05; eocdBytes[3] = 0x06;
    eocdBytes[10] = 0x07; eocdBytes[11] = 0x00;
    eocdBytes[12] = 0x34; eocdBytes[13] = 0x12;
    eocdBytes[16] = 0x78; eocdBytes[17] = 0x56; eocdBytes[18] = 0x34; eocdBytes[19] = 0x12;
    const ZipEndOfCentralDirectory eocd = ZipEndOfCentralDirectory::Parse(eocdBytes);
    check(eocd.Signature == 0x06054B50u && eocd.FilesInArchive == 7 &&
          eocd.CentralDirectorySize == 0x1234u && eocd.CentralDirectoryStartOffset == 0x12345678u,
          "ZipEndOfCentralDirectory::Parse");

    // Config vector getters used to write one component per token with no limit;
    // six tokens into a Vector4f overflowed the destination. Verify the cap with a canary.
    struct ConfigProbe : ConfigVariables
    {
        ConfigProbe() : ConfigVariables(0) {}
        using ConfigVariables::m_KeyValueMap;
        using ConfigVariables::GetParamValueVector4;
    };
    struct Vector4Guard
    {
        Vector4f value;
        float canary;
    };

    ConfigProbe config;
    config.m_KeyValueMap["vec"] = "1,2,3,4,5,6";
    Vector4Guard guard{};
    guard.canary = 1234.f;
    config.GetParamValueVector4(guard.value, "vec", ',');
    check(close(guard.value.x, 1.f) && close(guard.value.y, 2.f) &&
          close(guard.value.z, 3.f) && close(guard.value.a, 4.f),
          "GetParamValueVector4 parses at most four components");
    check(guard.canary == 1234.f, "GetParamValueVector4 does not overflow its destination");

    // ParticleSystem::FloatToChar (@424C60) is the exact inverse of
    // CharToFloatLimited (@424CB0); the port's mantissa/exponent rebuild
    // was wrong for small values (0 encoded to 1). Encodings below are
    // the native values for FloatToChar(322.56f * radius), as used by
    // SetEmitterRadius with the radius decoded at limit 100.
    check((unsigned char)ParticleSystem::FloatToChar(0.f) == 0,
          "ParticleSystem::FloatToChar(0) == 0");
    check((unsigned char)ParticleSystem::FloatToChar(322.56f * 0.1f) == 32 &&
          close(ParticleSystem::CharToFloatLimited(32, 100.f), 0.09920636f, 1e-4f),
          "ParticleSystem::FloatToChar round-trip small radius");
    check((unsigned char)ParticleSystem::FloatToChar(322.56f * 1.f) == 65 &&
          close(ParticleSystem::CharToFloatLimited(65, 100.f), 0.9920635f, 1e-4f),
          "ParticleSystem::FloatToChar round-trip unit radius");
    check((unsigned char)ParticleSystem::FloatToChar(322.56f * 20.f) == 149 &&
          close(ParticleSystem::CharToFloatLimited(149, 100.f), 19.84127f, 1e-3f),
          "ParticleSystem::FloatToChar round-trip default radius");
    check((unsigned char)ParticleSystem::FloatToChar(322.56f * 100.f) == 255 &&
          close(ParticleSystem::CharToFloatLimited(255, 100.f), 100.f, 1e-3f),
          "ParticleSystem::FloatToChar saturates at max radius");

    // Upstream public repo Q498/Q494/Q495/Q495/CalculateEmitterLength/Q532:
    // ParticleSystemInfo initializes its flags and opacity, the short compander
    // keeps its 13-bit mantissa, the emitter-length gates match native @4250C0,
    // EmitterLifeTime uses the packed +0x24 field, and GetBounds has radius 9984.
    {
        ParticleSystemInfo info;
        check(info.m_Flags.Is3D && !info.m_Flags.Has2DEmitter &&
              (unsigned char)info.m_Opacity == 0x80,
              "ParticleSystemInfo starts as a 3D emitter with 0x80 opacity");
        check(close(ParticleSystem::ShortToFloatLimited(0xFFFF, 60.f), 60.f, 0.01f),
              "ParticleSystem::ShortToFloatLimited keeps the 13-bit mantissa");

        *(unsigned*)&info.m_BirthRateVariation = 1u << 8;   // non-zero BirthRate
        *(unsigned*)&info.m_BirthDistFade = 0;              // EmitterLifeTime == 0
        info.m_Flags.Is3D = 1;
        info.m_Flags.Has2DEmitter = 0;
        info.m_EmitterFadeThreshold = 31;
        info.m_EmitterRadius = 65;
        info.CalculateEmitterLength();
        const float finiteLength = info.m_EmitterLength;
        *(unsigned*)&info.m_BirthDistFade = 1u << 20;      // EmitterLifeTime != 0
        info.CalculateEmitterLength();
        check(finiteLength > 0.f && finiteLength < 1e30f &&
              info.m_EmitterLength == std::numeric_limits<float>::max(),
              "ParticleSystemInfo::CalculateEmitterLength honors EmitterLifeTime and BirthRate gates");
    }

    // ConfigVariables brace scopes (@411A30): "section { ... }" stores
    // keys as "section.key" and records the scope name in field_40.
    {
        const char* configPath = "step8_config_braces.txt";
        FILE* configFile = std::fopen(configPath, "w");
        check(configFile != nullptr, "config brace test file created");
        if (configFile)
        {
            std::fputs("top=1\nsection {\n    inner=42\n    nested {\n        deep=text\n    }\n}\nafter=2\n", configFile);
            std::fclose(configFile);

            struct ConfigFileProbe : ConfigVariables
            {
                ConfigFileProbe(const char* path) : ConfigVariables(path, true) {}
                using ConfigVariables::field_40;
            };
            ConfigFileProbe braceConfig(configPath);

            String stringValue;
            check(braceConfig.IsVariableSet("top") && braceConfig.GetParamValueInt("top") == 1,
                  "config top-level key parsed");
            check(braceConfig.GetParamValueInt("section.inner") == 42,
                  "config brace-scoped key stored dotted");
            check(!braceConfig.IsVariableSet("inner"),
                  "config brace-scoped key not stored unprefixed");
            braceConfig.GetParamValueString(stringValue, "section.nested.deep");
            check(stringValue.Equal("text"), "config nested brace-scoped key stored dotted");
            check(braceConfig.GetParamValueInt("after") == 2,
                  "config key after brace close stored unprefixed");
            check(braceConfig.field_40.count(1) && braceConfig.field_40[1].Equal("section") &&
                  braceConfig.field_40.count(3) && braceConfig.field_40[3].Equal("nested"),
                  "config brace scopes recorded in field_40 by line");

            std::remove(configPath);
        }
    }

    //  MoviePlayer::SetMovie path canonicalisation: fragment-authored movie
    //  names (".main" strings) must land on the "/data/..." form the videos
    //  .naz entries use ("data/cutsequences/cutsequence_final/..."), not the
    //  old GetPlatformSpecificPath+GetResourcePath double prefix
    //  ("/data/data_pc/Cutsequences/..."). Extension is forced to ".bik".
    //  Raw storage + FrameInfo placement-new only: the full MoviePlayer ctor
    //  chain reaches Entity::Entity -> g_AssetManager->AddEntity, and
    //  g_AssetManager is null in this test binary. SetMovie touches only
    //  m_FrameInfo.m_MovieName, so that subobject is all it needs.
    {
        struct MoviePlayerProbe : MoviePlayer
        {
            const char* MovieNameStr() const { return m_FrameInfo.m_MovieName.m_Str; }
            void InitFrameInfo() { new (&m_FrameInfo) decltype(m_FrameInfo)(); }
        };

        alignas(MoviePlayerProbe) static uint8_t moviePlayerStorage[sizeof(MoviePlayerProbe)] = {};
        MoviePlayerProbe* player = (MoviePlayerProbe*)moviePlayerStorage;
        player->InitFrameInfo();
        const auto moviePathIs = [player](const char* expected) {
            return player->MovieNameStr() && std::strcmp(player->MovieNameStr(), expected) == 0;
        };

        player->SetMovie("/Cutsequences/cutsequence_final/sci_vignette/sci_vignette_pc_lores.bik");
        check(moviePathIs("/data/Cutsequences/cutsequence_final/sci_vignette/sci_vignette_pc_lores.bik"),
              "SetMovie('/Cutsequences/...bik') -> '/data/Cutsequences/...bik' (no double prefix)");

        player->SetMovie("/Cutsequences/cutsequence_final/deadline_vignette/deadline_vignette_pc_lores.wmv");
        check(moviePathIs("/data/Cutsequences/cutsequence_final/deadline_vignette/deadline_vignette_pc_lores.bik"),
              "SetMovie('/Cutsequences/...wmv') forces '.bik'");

        player->SetMovie("cutsequence_final/uk_mm010_010_mc/uk_mm010_010_mc_pc_lores.bik");
        check(moviePathIs("/data/cutsequences/cutsequence_final/uk_mm010_010_mc/uk_mm010_010_mc_pc_lores.bik"),
              "SetMovie('cutsequence_final/...') -> '/data/cutsequences/cutsequence_final/...'");

        player->SetMovie("/data/cutsequences/cutsequence_final/intro_vignette/intro_vignette_pc_lores.bik");
        check(moviePathIs("/data/cutsequences/cutsequence_final/intro_vignette/intro_vignette_pc_lores.bik"),
              "SetMovie('/data/...') is idempotent (bootstrap form preserved)");

        player->SetMovie("/data_pc/Cutsequences/cutsequence_final/attractmode/attractmode_pc_lores.bik");
        check(moviePathIs("/data/Cutsequences/cutsequence_final/attractmode/attractmode_pc_lores.bik"),
              "SetMovie('/data_pc/...') -> '/data/...' (archive form, not double-prefixed)");
    }

    // REA ev_afde0301...: mesh bounds center/radius/half-extents from min/max.
    const float meshMin[3] = {0.f, 0.f, 0.f};
    const float meshMax[3] = {2.f, 4.f, 4.f};
    const Math::MeshBounds meshBounds = Math::FinalizeMeshBounds(meshMin, meshMax);
    check(close(meshBounds.center[0], 1.f) && close(meshBounds.center[1], 2.f) &&
          close(meshBounds.center[2], 2.f), "FinalizeMeshBounds center");
    check(close(meshBounds.radius, 3.f), "FinalizeMeshBounds radius");
    check(close(meshBounds.extent[0], -1.f) && close(meshBounds.extent[1], -2.f) &&
          close(meshBounds.extent[2], -2.f), "FinalizeMeshBounds extents");

    // REA ev_df719c66...: CopyValue is dword-wise and overlap-aware, signedness-agnostic.
    uint32_t copySrc[4] = {0x11223344u, 0x55667788u, 0x99AABBCCu, 0xDDEEFF00u};
    uint32_t copyDst[4] = {};
    DataType::CopyValue((int*)copyDst, (const int*)copySrc, 4);
    check(std::memcmp(copySrc, copyDst, sizeof(copySrc)) == 0, "DataType::CopyValue copies dwords");

    // Upstream public repo Q491c: CopyNoAllocate copies Size dwords and must be
    // overlap-safe (native @0x863760 is a memmove-style copy).
    {
        DataTypeProbe copyProbe;
        copyProbe.Size = 4;
        char overlap[32] = {};
        std::memcpy(overlap, "ABCDEFGHIJKLMNOP", 16);
        const int copied = copyProbe.CopyNoAllocate(overlap, overlap + 4);
        check(copied == 4 && std::memcmp(overlap + 4, "ABCDEFGHIJKLMNOP", 16) == 0,
              "DataType::CopyNoAllocate preserves overlapping source dwords");
        copyProbe.Size = 0;
    }

    // Upstream public repo GI-4 A2: EntityId packs the 20-bit entity index in
    // bits 8..27 and BlockId in bits 28..30 (native @0x86A1D0/@0x5A18B0).
    {
        Entity::EntityId id = {};
        id.Id = 0x12345;
        id.BlockId = 5;
        uint32_t raw = 0;
        std::memcpy(&raw, &id, sizeof(raw));
        check(sizeof(Entity::EntityId) == 4 &&
              ((raw >> 8) & 0xFFFFF) == 0x12345 &&
              ((raw >> 28) & 7) == 5,
              "EntityId packs Id in bits 8-27 and BlockId in bits 28-30");
    }

    // Upstream public repo Q499: CameraMatrix::IsPointInFrustum (@4086A0) tests
    // spheres against the five stored planes and advances the plane cursor.
    {
        CameraMatrix cameraMatrix;
        for (int i = 0; i < 5; ++i)
            cameraMatrix.m_Vec[i] = { 1.f, 0.f, 0.f, -10.f };   // positive side is x > 10
        cameraMatrix.m_Vec[5] = { 0.f, 0.f, 0.f, 0.f };
        int planeIndex = 0;
        const float visible[4] = { 5.f, 0.f, 0.f, 1.f };
        const float culled[4] = { 15.f, 0.f, 0.f, 1.f };
        check(cameraMatrix.IsPointInFrustum(visible, &planeIndex, 0) &&
              !cameraMatrix.IsPointInFrustum(culled, &planeIndex, 0),
              "CameraMatrix::IsPointInFrustum rejects points outside a frustum plane");
        planeIndex = 2;
        check(cameraMatrix.IsPointInFrustum(visible, &planeIndex, 1) && planeIndex == 3,
              "CameraMatrix::IsPointInFrustum advances the cached plane index");
    }

    // Upstream public repo GI-2: MeshColorAsset uses the native raw layout and
    // captures the dense RGBA blob from the block's instance data.
    {
        AssetManager assets(false);
        uint32_t colors[2] = { 0x11223344u, 0x55667788u };
        CompiledAssetInfo info(CompiledAssetInfo::THREE, nullptr, nullptr, 0, 0, -1);
        info.DataSize = (int)sizeof(colors);
        info.AssetInstanceDataPtr = (char*)colors;
        MeshColorAsset* meshColor = MeshColorAsset::Create();
        meshColor->ApplyAssetData(&info);
        check(meshColor->GetColorCount() == 2 &&
              meshColor->GetColorPacked(0) == 0x11223344u &&
              meshColor->GetColorPacked(1) == 0x55667788u &&
              meshColor->GetColorD3D(0) == 0x11443322u,
              "MeshColorAsset captures packed vertex colors");
        delete static_cast<Asset*>(meshColor);
    }

    // REA ev_a6b34bcc...: native GetMemoryReserved is a void body leaving EAX untouched.
    SystemSubAllocator systemAllocator;
    check(systemAllocator.GetMemoryReserved() == 0, "SystemSubAllocator::GetMemoryReserved() == 0");

    // Upstream public repo fix: aligned allocations must use _aligned_malloc in
    // every configuration (the old Release branch passed the filename as an offset).
    {
        void* alignedSystem = systemAllocator.AllocateAligned(64, 32, __FILE__, __LINE__);
        check(alignedSystem != nullptr && ((uintptr_t)alignedSystem % 32) == 0,
              "SystemSubAllocator::AllocateAligned returns aligned memory");
        systemAllocator.FreeAligned(alignedSystem);
    }

    // REA ev_de5e87a0...: native stub9 only walks the Previous chain and returns void.
    StackBasedSubAllocator stackAllocator;
    stackAllocator.stub9();
    check(true, "StackBasedSubAllocator::stub9() runs cleanly on an empty stack");

    // The SCRATCHPAD allocator is a StackBasedSubAllocator; QuadTree's ctor
    // asks it for a 256-byte 16-aligned block and Scene allocates/frees blocks
    // per frame. Verify the stack grows, aligns, and pops in LIFO order.
    {
        alignas(64) unsigned char stackStorage[1024] = {};
        StackBasedSubAllocator stackAlloc;
        stackAlloc.SetNameAndAllocatedSpaceParams(stackStorage, "step8_stack", (int)sizeof(stackStorage));
        void* first = stackAlloc.AllocateAligned(256, 16, __FILE__, __LINE__);
        void* second = stackAlloc.AllocateAligned(64, 8, __FILE__, __LINE__);
        check(first && second &&
              ((uintptr_t)first % 16) == 0 && ((uintptr_t)second % 8) == 0 &&
              (uint8_t*)second >= (uint8_t*)first + 256 &&
              stackAlloc.GetUsedBlocksTotal() == 2,
              "StackBasedSubAllocator allocates aligned blocks from the scratch buffer");
        stackAlloc.Free(second);
        stackAlloc.Free(first);
        check(stackAlloc.GetUsedBlocksTotal() == 0,
              "StackBasedSubAllocator frees the top allocations");
    }

    // Orbiting inside a room should keep the eye on the player's side
    // of walls, even when triangles are submitted in reverse depth order.
    {
        using namespace DirectX;
        FollowCamera arm{};
        arm.focus = XMVectorZero();
        const auto backward = XMVectorSet(0, 0, 1, 0);
        auto wall = [&](float z) {
            arm.ClipTriangle(arm.focus, backward, XMVectorSet(-1, -1, z, 1),
                             XMVectorSet(1, -1, z, 1), XMVectorSet(0, 1, z, 1));
        };
        wall(-1.f);
        wall(8.f);
        check(close(arm.distance, FollowCamera::Distance), "Camera ignores surfaces outside the orbit");
        wall(3.f);
        wall(2.f);
        wall(3.f);
        check(close(arm.distance, 1.82f), "Camera stops inside the nearest wall");
        check(!arm.InRange(XMMatrixTranslation(0, 0, 10), {0, 0, 0, 1}) &&
                  arm.InRange(XMMatrixIdentity(), {0, 0, 2, 1}),
              "Camera checks bounds in world space");
        // The opening wire ride uses a wider cinematic arm; keep that
        // configurable without changing normal gameplay framing.
        arm.ignoreCollision = true;
        arm.distanceLimit = 5.5f;
        check(close(arm.Clearance(XMMatrixIdentity()), 5.5f),
              "Camera honors the widened ride arm");
        arm.distanceLimit = FollowCamera::Distance;
        arm.ignoreCollision = false;
    }

    // Mission movement and camera use the same two-sided world geometry.
    {
        using namespace DirectX;
        FollowCamera arm{};
        arm.focus = XMVectorSet(0, 1.25f, 0, 1);
        auto& level = arm.geometry;
        auto point = [](float x, float y, float z) { return XMVectorSet(x, y, z, 1); };
        auto wall = [&](float z, float low, float high) {
            level.Add(point(-4, low, z), point(4, low, z), point(4, high, z), arm.focus, 4.4f);
            level.Add(point(-4, low, z), point(-4, high, z), point(4, high, z), arm.focus, 4.4f);
        };
        wall(-1, 0, 5);
        auto stopped = level.Move({0, 0, 0}, 0, -2);
        check(close(stopped.z, -1 + FollowCollision::Radius), "Long step stops before a thin wall");
        auto slide = level.Move({0, 0, 0}, 1, -2);
        check(close(slide.x, 1) && close(slide.z, stopped.z), "Diagonal movement slides along a wall");
        check(close(level.Move(stopped, 0, 1).z, stopped.z + 1), "Player can back away from contact");
        arm.focus = point(0, 1.25f, stopped.z);
        auto eye = arm.Resolve(XMMatrixIdentity());
        check(arm.distance > 2.25f && XMVectorGetZ(eye.r[3]) > -1 && XMVectorGetY(eye.r[3]) > 2 &&
              std::abs(XMVectorGetX(eye.r[3])) > 1.f, "Camera finds a clear side view at a wall");
        for (float x : {-.45f, .45f})
            level.Add(point(x, -5, -6), point(x, 9, -6), point(x, 2, 6), arm.focus, 4.4f);
        eye = arm.Resolve(XMMatrixIdentity());
        check(arm.distance > 1.65f && XMVectorGetZ(eye.r[3]) > -1 && XMVectorGetY(eye.r[3]) > 2,
              "Camera lifts over the actor when both sides are blocked");
        level.surfaces.clear();
        eye = arm.Resolve(XMMatrixIdentity());
        check(close(arm.distance, FollowCamera::Distance) && close(XMVectorGetY(eye.r[3]), 1.25f),
              "Camera returns to requested orbit after obstruction clears");
        wall(-1, 2.2f, 4);
        wall(-1, 0, .15f);
        check(close(level.Move({0, 0, 0}, 0, -2).z, -2), "Overhead beams and low curbs allow passage");
        const auto airborne = level.Move({0, .05f, 0}, 0, -2,
                                         FollowCollision::StandingHeight, false);
        check(close(airborne.z, -1 + FollowCollision::Radius),
              "Airborne movement collides with a curb above the feet");
        const auto aboveCurb = level.Move({0, .2f, 0}, 0, -2,
                                         FollowCollision::StandingHeight, false);
        check(close(aboveCurb.z, -2), "Airborne movement clears a curb below the feet");
        level.surfaces.clear();
        level.Add(point(-3, -.6f, -3), point(3, -.6f, -3), point(0, .6f, 3), arm.focus, 4.4f);
        auto uphill = level.Move({0, 0, 0}, 0, 1);
        auto downhill = level.Move(uphill, 0, -2);
        check(close(uphill.y, .2f) && close(downhill.y, -.2f), "Ground follows a slope in both directions");
        check(close(level.Move({0, 3, 0}, 0, 1).y, 3), "Distant floors do not pull the player through gaps");
    }

    {
        Platform_Linux platform("input probe", 1, 1);
        const bool initialized = SDL_InitSubSystem(SDL_INIT_EVENTS) == 0;
        SDL_Event event{};
        event.type = SDL_KEYDOWN;
        event.key.keysym.scancode = SDL_SCANCODE_SPACE;
        const bool down = initialized && SDL_PushEvent(&event) == 1;
        event.type = SDL_KEYUP;
        const bool tap = down && SDL_PushEvent(&event) == 1 && platform.ProcessEvents() &&
                         Platform_Linux::KeyWentDown(SDL_SCANCODE_SPACE);
        event.type = SDL_KEYDOWN;
        event.key.repeat = 1;
        check(tap && SDL_PushEvent(&event) == 1 && platform.ProcessEvents() &&
              !Platform_Linux::KeyWentDown(SDL_SCANCODE_SPACE),
              "One-frame jump tap survives key release and ignores auto-repeat");
        if (initialized)
            SDL_QuitSubSystem(SDL_INIT_EVENTS);
    }

    {
        const char* names[] = {
            "SELECT", "L3", "R3", "START", "D_UP", "D_RIGHT", "D_DOWN", "D_LEFT",
            "L2", "R2", "L1", "R1", "TRIANGLE", "CIRCLE", "CROSS", "SQUARE"
        };
        bool namesMatch = true;
        for (unsigned i = 0; i < SDL_arraysize(names); ++i)
            namesMatch &= !std::strcmp(Input::Gamepad::GamepadButtonToString(i), names[i]);
        check(namesMatch, "Gamepad binding names match all 16 scene button IDs");
        check(!std::strcmp(Input::Mouse::MousePositionTostr(0), "MOUSE_POSITION_X") &&
              !std::strcmp(Input::Mouse::MousePositionTostr(1), "MOUSE_POSITION_Y"),
              "Mouse axes match scene binding names");

#if SDL_VERSION_ATLEAST(2, 0, 14)
        // Simulate physical presses through SDL, including analog triggers.
        const bool init = SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) == 0;
        const int index = init ? SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
            SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0) : -1;
        SDL_Joystick* device = index >= 0 ? SDL_JoystickOpen(index) : nullptr;
        check(device != nullptr, "SDL virtual controller is available");
        if (device && index < INPUT_GAMEPAD_MAX_GAMEPADS)
        {
            Input::Gamepad pad(index, 1);
            const int buttons[] = {
                SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_LEFTSTICK,
                SDL_CONTROLLER_BUTTON_RIGHTSTICK, SDL_CONTROLLER_BUTTON_START,
                SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
                SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT,
                -1, -1, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
                SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_B,
                SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_X
            };
            SDL_JoystickSetVirtualAxis(device, SDL_CONTROLLER_AXIS_TRIGGERLEFT, -32768);
            SDL_JoystickSetVirtualAxis(device, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -32768);
            pad.ProcessController();
            for (int i = 0; i < INPUT_GAMEPAD_MAX_BUTTONS; ++i)
            {
                const auto setDown = [&](bool down) {
                    if (buttons[i] >= 0)
                        SDL_JoystickSetVirtualButton(device, buttons[i], down);
                    else
                        SDL_JoystickSetVirtualAxis(device, i == 8 ? SDL_CONTROLLER_AXIS_TRIGGERLEFT :
                                                  SDL_CONTROLLER_AXIS_TRIGGERRIGHT, down ? 32767 : -32768);
                    pad.ProcessController();
                };
                setDown(true);
                bool ok = pad.KeyPressed(i) && !pad.IsReleased(i) && pad.GetPressure(i) > .99;
                for (int j = 0; j < INPUT_GAMEPAD_MAX_BUTTONS; ++j)
                    ok &= bool(pad.IsButtonPressed(j)) == (i == j);
                setDown(true);
                ok &= !pad.KeyPressed(i) && pad.IsButtonPressed(i);
                setDown(false);
                ok &= pad.IsReleased(i) && !pad.IsButtonPressed(i);
                setDown(false);
                check(ok && !pad.IsReleased(i), names[i]);
            }
            SDL_JoystickSetVirtualAxis(device, SDL_CONTROLLER_AXIS_RIGHTY, -16384);
            pad.ProcessController();
            Vector4f axis;
            pad.GetAxisPosition(&axis, 1);
            check(close(axis.y, -.5f), "Right stick vertical movement reaches the engine");
        }
        if (device)
            SDL_JoystickClose(device);
        if (index >= 0)
            SDL_JoystickDetachVirtual(index);
        if (init)
            SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
#endif
    }

    // Exercise the fallback controller independently of render frame rate.
    {
        using namespace DirectX;
        FollowCollision level;
        auto platform = [&](float y, float left, float right) {
            const auto a = XMVectorSet(left, y, -3, 1), b = XMVectorSet(right, y, -3, 1);
            const auto c = XMVectorSet(left, y, 3, 1), d = XMVectorSet(right, y, 3, 1);
            level.Add(a, b, c, XMVectorZero(), 5);
            level.Add(b, c, d, XMVectorZero(), 5);
        };
        platform(0, -3, 3);
        MissionMotion motion;
        auto feet = motion.Advance(level, {0, -.1f, 0}, 0, 0, .05f, false, false);
        check(close(feet.y, 0), "Idle player settles onto spawn floor");
        feet = motion.Advance(level, feet, 0, 0, .4f, true, false);
        check(motion.airborne && close(feet.y, .96f), "Jump reaches expected apex");
        feet = motion.Advance(level, feet, 0, 0, .6f, true, false);
        feet = motion.Advance(level, feet, 0, 0, .2f, true, false);
        check(!motion.airborne && close(feet.y, 0), "Landing with jump held does not retrigger");
        platform(2.2f, -3, 3);
        feet = motion.Advance(level, feet, 0, 0, .05f, false, false);
        feet = motion.Advance(level, feet, 0, 0, .1f, true, false);
        check(motion.airborne && feet.y <= .321f && motion.velocity <= 0,
              "Low ceiling stops upward motion");
        feet = motion.Advance(level, feet, 0, 0, .5f, false, false);
        platform(1.5f, .3f, 2);
        feet = motion.Advance(level, feet, 1, 0, .2f, false, false);
        check(feet.x < .3f, "Standing player cannot enter a low passage");
        feet = motion.Advance(level, feet, 1, 0, .5f, false, true);
        feet = motion.Advance(level, feet, 0, 0, .1f, true, false);
        check(feet.x > 1 && motion.crouched && !motion.airborne, "Low passage blocks standing and jumping");
        level.surfaces.clear();
        platform(0, -3, 0);
        platform(-1, 0, 3);
        motion = {};
        feet = motion.Advance(level, {-.1f, 0, 0}, .4f, 0, .2f, false, false);
        check(motion.airborne && feet.y < 0 && feet.y > -1, "Leaving a ledge starts a fall");
        feet = motion.Advance(level, feet, 0, 0, .5f, true, false);
        check(!motion.airborne && close(feet.y, -1), "Midair jump is ignored and feet land on the lower platform");
    }

    //  ListType / DictType: script container operations.
    DataType::InitScriptTypes();

    {
        EntityType setup("step8_ControlSetup");
        EntityType control("step8_Control");
        check(DataType::GetScriptEntityByName("step8_control") == &control,
              "Entity type lookup distinguishes Control from ControlSetup");
    }


    // HUD icon caches must retain complete records after their temporary
    // source buffer changes; pointer-array op9 calls previously copied stack
    // addresses into widget slots and crashed the initialization walk.
    {
        StructType::ScriptFieldsList fields;
        for (int i = 0; i < 20; ++i)
            fields.Add("word", tINTEGER, 0);
        StructType iconType("step8_hud_icon_record", fields);
        ListType icons(&iconType);
        void* storage = nullptr;
        icons.ReturnNew(&storage);
        const uint32_t handle = (uint32_t)(uintptr_t)storage;
        int words[20];
        for (int i = 0; i < 20; ++i)
            words[i] = 100 + i;
        icons.AppendElementWords(handle, words);
        for (int i = 0; i < 20; ++i)
            words[i] = 200 + i;
        icons.AppendElementWords(handle, words);
        words[19] = -1;
        const int* first = (const int*)icons.ReadElementAddress(handle, 0);
        const int* second = (const int*)icons.ReadElementAddress(handle, 1);
        bool intact = first && second;
        for (int i = 0; intact && i < 20; ++i)
            intact = first[i] == 100 + i && second[i] == 200 + i;
        check(intact && icons.ReadElementAddress(handle, 2) == nullptr,
              "HUD icon list retains complete independent 20-word records");
        icons.Delete((char*)&storage);
    }

    {
        ListType listInt(tINTEGER);
        void* listValue = nullptr;
        listInt.ReturnNew(&listValue);

        int dummy = 0;
        int emptySizes[12] = {};
        check(listInt.GetSize((int*)&listValue, emptySizes) == 24 && emptySizes[DataType::TYPE_LIST] == 24,
            "ListType::GetSize of an empty list");

        listInt.Delete((char*)&listValue);
        check(listInt.MakeFromString("[1, 2, 3]", (char*)&listValue) == 9,
            "ListType::MakeFromString consumes the whole list");

        int listSizes[12] = {};
        check(listInt.GetSize((int*)&listValue, listSizes) == 36 &&
              listSizes[DataType::TYPE_LIST] == 24 && listSizes[DataType::TYPE_INTEGER] == 12,
            "ListType::GetSize counts elements");

        String listText;
        listInt.PrintFormattedValue(listText, &listValue, 0);
        check(std::strcmp(listText.m_Str, "[1, 2, 3]") == 0, "ListType::PrintFormattedValue");

        int one = 42;
        int* pushParams[2] = { (int*)(intptr_t)one, (int*)&listValue };
        listInt.PerformOperation(9, pushParams);

        int sizeOut = 0;
        int* sizeParams[2] = { &sizeOut, (int*)&listValue };
        listInt.PerformOperation(5, sizeParams);
        check(sizeOut == 4, "ListType::PerformOperation push_back/size");

        // The animation cache reads entry 173 from a vector with spare capacity.
        // Its end and capacity pointers are not an element buffer or a count.
        void* cache = nullptr;
        listInt.ReturnNew(&cache);
        auto* storage = static_cast<std::vector<char>*>(cache);
        storage->reserve(256 * sizeof(uint32_t));
        storage->resize(228 * sizeof(uint32_t));
        const uint32_t nodeWord = 0x0c4cc4c0u;
        std::memcpy(storage->data() + 173 * sizeof(nodeWord), &nodeWord, sizeof(nodeWord));
        const auto handle = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(cache));
        check(listInt.ReadElementWord(handle, 173) == nodeWord,
              "ListType reads animation cache entry 173 from live storage");
        check(listInt.ReadElementWord(handle, -1) == 0 &&
              listInt.ReadElementWord(handle, 228) == 0 &&
              listInt.ReadElementWord(0, 173) == 0,
              "ListType rejects missing and out-of-range animation entries");
        listInt.Delete(reinterpret_cast<char*>(&cache));

        char serialized[64] = {};
        const int words = listInt.CopyNoAllocate((char*)&listValue, serialized);
        check(words == 5 && *(int*)serialized == 4, "ListType::CopyNoAllocate");

        void* listCopy = nullptr;
        check(listInt.CopyAndAllocate(serialized, (char*)&listCopy) == words,
            "ListType::CopyAndAllocate round-trips");
        check(!listInt.NotEqualTo(&listValue, &listCopy), "ListType::NotEqualTo equal lists");

        listInt.PrintFormattedValue(listText, &listCopy, 0);
        check(std::strcmp(listText.m_Str, "[1, 2, 3, 42]") == 0,
            "ListType copy preserves values");

        //  Script ports must pass the ADDRESS of the word holding the
        //  list handle (p[0] is dereferenced by PerformOperation(3));
        //  passing the handle word itself crashed combo/barrel states.
        int* clearParams[1] = { (int*)&listValue };
        listInt.PerformOperation(3, clearParams);
        int clearedSize = -1;
        int* clearedSizeParams[2] = { &clearedSize, (int*)&listValue };
        listInt.PerformOperation(5, clearedSizeParams);
        check(clearedSize == 0, "ListType::PerformOperation(3) clears via &handle-word");

        listInt.Delete((char*)&listValue);
        listInt.Delete((char*)&listCopy);
    }

    {
        DictType dictInt(tINTEGER);
        void* dictValue = nullptr;
        dictInt.ReturnNew(&dictValue);

        int dummy = 0;
        int emptySizes[12] = {};
        check(dictInt.GetSize((int*)&dictValue, emptySizes) == 20 && emptySizes[DataType::TYPE_DICT] == 20,
            "DictType::GetSize of an empty dict");

        String dictText;
        dictInt.PrintFormattedValue(dictText, &dictValue, 0);
        check(std::strcmp(dictText.m_Str, "{}") == 0, "DictType::PrintFormattedValue empty");

        void* dictOther = nullptr;
        dictInt.ReturnNew(&dictOther);
        check(!dictInt.NotEqualTo(&dictValue, &dictOther), "DictType::NotEqualTo empty dicts");

        const char* key = "a";
        int intval = 7;
        int* insertParams[3] = { (int*)&key, &intval, (int*)&dictValue };
        dictInt.PerformOperation(5, insertParams);
        check(dictInt.NotEqualTo(&dictValue, &dictOther), "DictType::NotEqualTo different dicts");

        int haskeyOut = 0;
        int* haskeyParams[3] = { &haskeyOut, (int*)&key, (int*)&dictValue };
        dictInt.PerformOperation(6, haskeyParams);
        check(haskeyOut == 1, "DictType::PerformOperation haskey");

        int valueOut = 0;
        int* getParams[3] = { &valueOut, (int*)&key, (int*)&dictValue };
        dictInt.PerformOperation(7, getParams);
        check(valueOut == 7, "DictType::PerformOperation lookup");

        dictInt.Delete((char*)&dictValue);
        dictInt.Delete((char*)&dictOther);
    }

    //  REA ev_c1acd41c... (@40A2F0, observed): segment-vs-sphere test used by
    //  TrackPoint::_8F8650. Hit distance is the projection length along the segment.
    {
        const float segStart[3] = {0.f, 0.f, 0.f};
        const float segEnd[3] = {10.f, 0.f, 0.f};
        const float ahead[3] = {5.f, 0.f, 0.f};
        const float offAxis[3] = {5.f, 3.f, 0.f};
        const float nearEnd[3] = {10.2f, 0.f, 0.f};
        const float atStart[3] = {0.1f, 0.f, 0.f};
        const float behind[3] = {-5.f, 0.f, 0.f};
        const float grazing[3] = {5.f, 0.4f, 0.f};

        check(close(Math::SegmentSphereDistance(segStart, segEnd, ahead, 0.5f), 5.f),
              "SegmentSphereDistance hit ahead");
        check(Math::SegmentSphereDistance(segStart, segEnd, offAxis, 0.5f) == -1.f,
              "SegmentSphereDistance miss off-axis");
        check(close(Math::SegmentSphereDistance(segStart, segEnd, nearEnd, 0.5f), 10.f),
              "SegmentSphereDistance end point inside sphere");
        check(Math::SegmentSphereDistance(segStart, segEnd, atStart, 0.5f) == 0.f,
              "SegmentSphereDistance start point inside sphere");
        check(Math::SegmentSphereDistance(segStart, segEnd, behind, 0.5f) == -1.f,
              "SegmentSphereDistance miss behind start");
        check(close(Math::SegmentSphereDistance(segStart, segEnd, grazing, 0.5f), 5.f),
              "SegmentSphereDistance grazing hit");
    }

    //  BestFitAllocator bucket initialisation (@478740, observed): 20 buckets
    //  with ascending size thresholds from 32 (x1.5 growth), bucket 19 capped
    //  at INT_MAX, every free list empty. NOTE: allocate/free churn is NOT
    //  tested here - the split helper _479290 (@479290) is a SecuROM VM thunk
    //  in the unpacked EXE and its in-tree body corrupts the free lists, so
    //  Allocate_A remains blocked on that port (see BestFitAllocator.cpp).
    {
        struct BestFitProbe : BestFitAllocator
        {
            using BestFitAllocator::field_24;
        };

        BestFitProbe allocator;
        bool ok = allocator.field_24[0].field_4 == 32 && allocator.field_24[19].field_4 == 0x7FFFFFFFu;
        for (int i = 0; i < 20; ++i)
        {
            ok = ok && allocator.field_24[i].DataPtr == nullptr && allocator.field_24[i].field_8 == 0;
            if (i > 0 && i < 19)
                ok = ok && allocator.field_24[i].field_4 > allocator.field_24[i - 1].field_4;
        }
        check(ok, "BestFitAllocator bucket thresholds ascend from 32 (@478740)");

        static uint8_t arena[256 * 1024] __attribute__((aligned(16)));
        allocator.SetNameAndAllocatedSpaceParams(arena, "step8_test", (int)sizeof(arena));
        check(allocator.GetFreeBlocksTotal() == 1 && allocator.GetBiggestUsedMemoryBlock() >= 128 * 1024,
              "BestFitAllocator initial arena block in bucket 19");
    }

    //  BestFitAllocator allocate/free/realloc churn (derived clean-semantics
    //  tests for the @479290 split-helper gap): allocations must not overlap,
    //  aligned allocations must honour alignment, realloc must preserve data,
    //  and after freeing everything the arena must serve a large block again.
    {
        struct ChurnEntry { uint8_t* ptr; uint32_t size; uint8_t seed; };
        auto fillPattern = [](ChurnEntry& e) {
            for (uint32_t i = 0; i < e.size; ++i)
                e.ptr[i] = (uint8_t)(e.seed + (uint8_t)i);
        };
        auto patternOk = [](const ChurnEntry& e) {
            for (uint32_t i = 0; i < e.size; ++i)
                if (e.ptr[i] != (uint8_t)(e.seed + (uint8_t)i))
                    return false;
            return true;
        };

        BestFitAllocator churn;
        static uint8_t churnArena[1024 * 1024] __attribute__((aligned(16)));
        churn.SetNameAndAllocatedSpaceParams(churnArena, "step8_churn", (int)sizeof(churnArena));

        ChurnEntry live[64] = {};
        int liveCount = 0;
        bool ok = true;
        const uint32_t sizes[] = {16, 32, 100, 1000, 4096, 65536, 24, 511};
        for (uint32_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]) && ok; ++s)
        {
            auto* p = (uint8_t*)churn.Allocate_A(sizes[s], __FILE__, __LINE__);
            ok = ok && p != nullptr && liveCount < 64;
            if (!ok)
                break;
            // Alignment: Allocate_A aligns to 8 via AllocateAligned(size, 8).
            ok = ok && ((uintptr_t)p % 8 == 0);
            live[liveCount] = {p, sizes[s], (uint8_t)(0xA0 + s)};
            fillPattern(live[liveCount]);
            ++liveCount;
            for (int i = 0; i < liveCount; ++i)
                ok = ok && patternOk(live[i]);
        }
        check(ok, "BestFitAllocator basic allocations do not overlap");

        bool alignedOk = true;
        for (uint32_t alignment = 16; alignment <= 64; alignment *= 2)
        {
            auto* p = (uint8_t*)churn.AllocateAligned(100, alignment, __FILE__, __LINE__);
            if (!p || ((uintptr_t)p % alignment != 0))
                std::printf("  [diag] AllocateAligned(100,%u) -> %p (mod %u)\n",
                            alignment, (void*)p, p ? (unsigned)((uintptr_t)p % alignment) : 0u);
            alignedOk = alignedOk && p != nullptr && ((uintptr_t)p % alignment == 0);
            if (p)
            {
                ChurnEntry e{p, 100, 0x5A};
                fillPattern(e);
                alignedOk = alignedOk && patternOk(e);
                churn.Free(p);
            }
        }
        check(alignedOk, "BestFitAllocator AllocateAligned honours alignment");

        bool reallocOk = liveCount > 0;
        if (reallocOk)
        {
            uint8_t* p = (uint8_t*)churn.Realloc(live[0].ptr, 8192, __FILE__, __LINE__);
            reallocOk = p != nullptr;
            if (reallocOk)
            {
                // Old contents (min(old,new) bytes) must survive the grow.
                bool preserved = true;
                for (uint32_t i = 0; i < live[0].size; ++i)
                    preserved = preserved && p[i] == (uint8_t)(live[0].seed + (uint8_t)i);
                reallocOk = reallocOk && preserved;
                live[0].ptr = p;
                live[0].size = 8192;
                fillPattern(live[0]);
            }
        }
        check(reallocOk, "BestFitAllocator Realloc grow preserves contents");

        // Deterministic LCG churn: alloc/free mix with pattern verification.
        uint32_t rng = 0x12345678u;
        auto nextRand = [&rng]() { rng = rng * 1664525u + 1013904223u; return rng >> 16; };
        bool churnOk = true;
        ChurnEntry pool[128] = {};
        int poolCount = 0;
        for (int iter = 0; iter < 2000 && churnOk; ++iter)
        {
            const uint32_t op = nextRand() % 10;
            if (op < 6 && poolCount < 128)
            {
                const uint32_t size = 16 + nextRand() % 4096;
                auto* p = (uint8_t*)churn.Allocate_A(size, __FILE__, __LINE__);
                churnOk = churnOk && p != nullptr;
                if (p)
                {
                    pool[poolCount] = {p, size, (uint8_t)nextRand()};
                    fillPattern(pool[poolCount]);
                    ++poolCount;
                }
            }
            else if (poolCount > 0)
            {
                const int idx = (int)(nextRand() % (uint32_t)poolCount);
                churnOk = churnOk && patternOk(pool[idx]);
                churn.Free(pool[idx].ptr);
                pool[idx] = pool[--poolCount];
            }
            if (iter % 256 == 0)
                for (int i = 0; i < poolCount; ++i)
                    churnOk = churnOk && patternOk(pool[i]);
        }
        for (int i = 0; i < poolCount; ++i)
        {
            churnOk = churnOk && patternOk(pool[i]);
            churn.Free(pool[i].ptr);
        }
        for (int i = 0; i < liveCount; ++i)
            churn.Free(live[i].ptr);
        check(churnOk, "BestFitAllocator 2000-op churn keeps live patterns intact");

        auto* big = (uint8_t*)churn.Allocate_A(512 * 1024, __FILE__, __LINE__);
        check(big != nullptr, "BestFitAllocator serves 512KiB after churn frees all");
        if (big)
            churn.Free(big);
    }

    // Reused script slots must become canonical truth words, even when their
    // previous contents have nonzero upper bytes (cutscene readiness gates).
    {
        TruthType truth(DataType::ScriptTypeId::TYPE_TRUTH, "step8_truth",
                        DataType::ScriptTypeSize::TYPE_TRUTH_SIZE);
        int word = 0x12345600;
        check(truth.MakeFromString("false", (char*)&word) == 5 && word == 0,
              "false parsing clears the full script word");
        word = 0x12345600;
        check(truth.MakeFromString("true", (char*)&word) == 4 && word == 1,
              "true parsing clears stale upper bytes");
    }

    //  Quaternion/Vector MakeFromString whitespace skipping: the decompiled
    //  loops (`for (char ch = input[n]; isspace(ch); ++n);`) never updated ch
    //  and spun forever on the first space separator - tod_native --engine
    //  hung in QuaternionType::MakeFromString during fragment instantiation.
    {
        QuaternionType quat(DataType::ScriptTypeId::TYPE_QUATERNION, "step8_quat", DataType::ScriptTypeSize::TYPE_QUATERNION_SIZE);
        float qvals[4] = {};
        const char* qtext = "1.000000 0.000000 0.000000 0.500000";
        const int qconsumed = quat.MakeFromString(qtext, (char*)qvals);
        check(qconsumed == (int)std::strlen(qtext) && close(qvals[0], 1.f) &&
                  close(qvals[1], 0.f) && close(qvals[3], 0.5f),
              "QuaternionType::MakeFromString parses 4 floats");

        VectorType vec(DataType::ScriptTypeId::TYPE_VECTOR, "step8_vec", DataType::ScriptTypeSize::TYPE_VECTOR_SIZE);
        float vvals[3] = {};
        const char* vtext = "1.5  -2.25 3.0 ";
        const int vconsumed = vec.MakeFromString(vtext, (char*)vvals);
        check(vconsumed == (int)std::strlen(vtext) - 1 && close(vvals[0], 1.5f) &&
                  close(vvals[1], -2.25f) && close(vvals[2], 3.f),
              "VectorType::MakeFromString parses 3 floats (multi-space)");
        const char* gravity = "0.000000 -10.000000 0.000000";
        const int gravityConsumed = vec.MakeFromString(gravity, reinterpret_cast<char*>(vvals));
        check(gravityConsumed == (int)std::strlen(gravity) &&
                  close(vvals[0], 0.f) && close(vvals[1], -10.f) && close(vvals[2], 0.f),
              "VectorType accepts the authored gravity default without trailing whitespace");
    }

    //  Property-list checksum format (@873445, observed): each entry is
    //  prefixed with its little-endian index before its name+type string.
    {
        GetProperty("step8_aaa:integer", false);
        GetProperty("step8_bbb:string", false);

        std::string expected;
        for (size_t i = 0; i < GlobalPropertiesList.size(); ++i)
        {
            String tempstr;
            GlobalPropertiesList[i].GetNameAndType(tempstr);
            const uint32_t index = (uint32_t)i;
            expected.append((const char*)&index, sizeof(index));
            expected.append(tempstr.m_Str, tempstr.m_Length);
        }
        const unsigned int expectedCrc =
            (unsigned int)Utils::CalcCRC32(expected.data(), expected.size());
        check(GetGlobalPropertyListChecksum() == expectedCrc,
              "GetGlobalPropertyListChecksum uses index-prefixed entries (@873445)");
    }

    //  Command-list checksum cache invalidation: GetProperty resets its
    //  obtained flag on registration (ScriptDatabase.cpp:943); GetCommand
    //  must do the same, otherwise the engine keeps returning the
    //  builtin-only checksum after the full list loads from Database.bin.
    {
        GetCommand("step8_cmd_a", false);
        const unsigned int firstChecksum = GetGlobalCommandListChecksum();
        GetCommand("step8_cmd_b", false);
        const unsigned int secondChecksum = GetGlobalCommandListChecksum();
        check(firstChecksum != secondChecksum,
              "GetGlobalCommandListChecksum invalidated by new registration");
    }

    //  GlobalCommand::GetReturnTypeString (@871A90) must be idempotent:
    //  the ported body appended ":<return>" to the member
    //  m_ArgumentsString on every call (while returning the pre-append
    //  value), so recomputing the command checksum over the same list
    //  yielded a different CRC each time ("name", then "name:number",
    //  then "name:number:number"). Mirror
    //  GlobalProperty::GetNameAndType: build "name:return" in the
    //  output without mutating the entry.
    {
        GetCommand("step8_cmd_ret:number", false);
        GlobalCommand& cmd = GlobalCommandsList.back();

        String firstText;
        cmd.GetReturnTypeString(firstText);
        String secondText;
        cmd.GetReturnTypeString(secondText);
        check(std::strcmp(firstText.m_Str, "step8_cmd_ret:number") == 0 &&
                  std::strcmp(secondText.m_Str, "step8_cmd_ret:number") == 0,
              "GetReturnTypeString is idempotent and returns name:return (@871A90)");

        const unsigned int firstChecksum = GetGlobalCommandListChecksum();
        GlobalCommandListChecksumObtained = false;
        const unsigned int secondChecksum = GetGlobalCommandListChecksum();
        check(firstChecksum == secondChecksum,
              "GetGlobalCommandListChecksum is stable across recomputation");
    }

    //  QuadTree traversal (@488880 GetFirstNode / @488360 GetNextNode,
    //  observed): walks packed entry words over the 88-byte AuxQuadTree
    //  entries (stamp +0x18, UserType mask +0x1C, bucket links +0x20..),
    //  not Nodes. Raw storage avoids both ctors (QuadTree's touches scene
    //  pools; the native traversal reads only the global QuadTreeInfo).
    {
        struct QuadTreeInfoProbe : QuadTreeInfo
        {
            using QuadTreeInfo::field_0;
            using QuadTreeInfo::field_4;
            using QuadTreeInfo::field_8;
            using QuadTreeInfo::field_20;
            using QuadTreeInfo::field_24;
            using QuadTreeInfo::field_28;
            using QuadTreeInfo::field_2C;
            using QuadTreeInfo::field_30;
            using QuadTreeInfo::field_34;
            using QuadTreeInfo::field_38;
        };

        QuadTreeInfoProbe info;
        QuadTreeInfo::Instance = &info;

        alignas(AuxQuadTree) static uint8_t entryStorage[4 * sizeof(AuxQuadTree)] = {};
        AuxQuadTree* entries = (AuxQuadTree*)entryStorage;
        alignas(QuadTree) static uint8_t treeStorage[sizeof(QuadTree)] = {};
        QuadTree* tree = (QuadTree*)treeStorage;

        static uint8_t scratch[256] = {};
        static uint32_t source[65] = {};
        uint32_t* scratchWords = (uint32_t*)scratch;

        const auto resetEntries = [&]()
        {
            for (int i = 0; i < 4; ++i)
            {
                entries[i].field_18 = 0;
                entries[i].m_UserType = 0;
                entries[i].field_20 = entries[i].field_24 = nullptr;
                entries[i].field_28 = entries[i].field_2C = nullptr;
            }
            std::memset(scratch, 0, sizeof(scratch));
            std::memset(source, 0, sizeof(source));
            info.field_4 = scratch;
            info.field_8 = (uint8_t*)source;
            info.field_20 = -1;
            info.field_28 = 0;
            info.field_30 = 0;
        };

        resetEntries();
        check(tree->GetFirstNode() == nullptr && info.field_20 == -1,
              "QuadTree GetFirstNode on empty buffer returns nullptr, mask reset (@488880)");

        resetEntries();
        info.field_30 = 1;
        scratchWords[0] = (uint32_t)(uintptr_t)&entries[0];
        AuxQuadTree* first = tree->GetFirstNode();
        check(first == &entries[0] && entries[0].field_18 == info.field_28,
              "QuadTree traversal stamps and returns the packed entry (@488360)");
        check(tree->GetNextNode(first) == nullptr && info.field_0 == nullptr && info.field_20 == -1,
              "QuadTree traversal exhaustion resets cursor and mask (@48840F)");

        resetEntries();
        info.field_30 = 2;
        scratchWords[0] = scratchWords[1] = (uint32_t)(uintptr_t)&entries[0];
        AuxQuadTree* dedupFirst = tree->GetFirstNode();
        check(dedupFirst == &entries[0] && tree->GetNextNode(dedupFirst) == nullptr,
              "QuadTree traversal returns a stamped entry only once");

        resetEntries();
        info.field_30 = 1;
        info.field_20 = 0x8000000;
        scratchWords[0] = (uint32_t)(uintptr_t)&entries[1] | 1;
        entries[1].field_24 = &entries[2];
        entries[2].m_UserType = 0x8000000;
        check(tree->GetFirstNode() == &entries[2],
              "QuadTree mask reject follows the bucket chain (@4883FA)");

        resetEntries();
        info.field_30 = 65;
        source[64] = (uint32_t)(uintptr_t)&entries[3] | 2;
        AuxQuadTree* found = nullptr;
        AuxQuadTree* cursor = tree->GetFirstNode();
        for (int i = 0; i < 70 && !found; ++i)
        {
            if (cursor == &entries[3])
                found = cursor;
            else
                cursor = tree->GetNextNode(cursor);
        }
        check(found == &entries[3],
              "QuadTree traversal refills scratch in 64-word chunks (@48839B)");
    }

    //  QuadTree box seeding (@488D30 SeedBox + @488A88 collector,
    //  observed): quantizes the query box into cell-space bounds and
    //  collects bucket-head words from overlapping cells (quadrant
    //  mask 0xA965 per child slot), so GetFirstNode/GetNextNode walk
    //  real entries instead of an empty buffer.
    {
        struct QuadTreeInfoProbe2 : QuadTreeInfo
        {
            using QuadTreeInfo::field_0;
            using QuadTreeInfo::field_4;
            using QuadTreeInfo::field_8;
            using QuadTreeInfo::field_20;
            using QuadTreeInfo::field_30;
            using QuadTreeInfo::field_3C;
        };

        QuadTreeInfoProbe2 info;
        QuadTreeInfo::Instance = &info;

        alignas(AuxQuadTree) static uint8_t entryStorage2[2 * sizeof(AuxQuadTree)] = {};
        AuxQuadTree* entries = (AuxQuadTree*)entryStorage2;
        alignas(QuadTree) static uint8_t treeStorage2[sizeof(QuadTree)] = {};
        QuadTree* tree = (QuadTree*)treeStorage2;

        static Scene::QuadTreeNode cells[2] = {};
        Scene::MainQuadTreeNodes = cells;
        static uint8_t scratch2[256] = {};
        static uint8_t bigBuffer[1024] = {};
        info.field_4 = scratch2;
        info.field_8 = bigBuffer;

        //  QuadTree fields are private; write them by layout offset
        //  (field_0@0 int16, LeafsTotal@4, field_C@12, field_10@16).
        char* treeBytes = (char*)tree;
        const auto setTreeFields = [&](const int leafsTotal, const int shift, const int depth)
        {
            *(int16_t*)(treeBytes + 0) = 0;
            *(int32_t*)(treeBytes + 4) = leafsTotal;
            *(int32_t*)(treeBytes + 12) = shift;
            *(int32_t*)(treeBytes + 16) = depth;
        };

        //  Leaf root holding one entry in bucket 0.
        cells[0].field_0[0] = cells[0].field_0[1] = cells[0].field_0[2] = cells[0].field_0[3] = -1;
        cells[0].field_8[0] = (int)(uintptr_t)&entries[0];
        cells[0].field_8[1] = cells[0].field_8[2] = cells[0].field_8[3] = 0;
        setTreeFields(4, 0, 1);
        std::memset(scratch2, 0, sizeof(scratch2));

        tree->SeedBox({0.f, 0.f, 0.f, 0.f}, {1.f, 1.f, 1.f, 1.f}, -1);
        check(info.field_30 == 1 && info.field_3C == 1,
              "SeedBox quantizes bounds and collects leaf bucket head (@488D30)");
        check(tree->GetFirstNode() == &entries[0] && tree->GetNextNode(&entries[0]) == nullptr,
              "Seeded traversal returns the collected entry then exhausts (@488360)");

        //  Root with child in slot 1 (required mask 0x6); the wide box
        //  yields quadrant bits 0110 at the root, so child 1 is visited
        //  and its bucket-2 head is collected after the root's own.
        cells[0].field_0[1] = 1;
        cells[1] = {};
        cells[1].field_0[0] = cells[1].field_0[1] = cells[1].field_0[2] = cells[1].field_0[3] = -1;
        cells[1].field_8[2] = (int)(uintptr_t)&entries[1];
        setTreeFields(2048, 4, 2);
        std::memset(scratch2, 0, sizeof(scratch2));

        tree->SeedBox({0.f, 0.f, 0.f, 0.f}, {10.f, 10.f, 10.f, 10.f}, -1);
        check(info.field_30 == 2 && tree->GetFirstNode() == &entries[0] &&
                  tree->GetNextNode(&entries[0]) == &entries[1],
              "Collector recurses into the quadrant-covered child (@488A88)");

        Scene::MainQuadTreeNodes = nullptr;
    }

    //  QuadTree insert chain (@8A6B20 checked insert -> @8A6A30
    //  quantize -> @8A67F0 recursive descent -> leaf bucket link,
    //  observed via REA pseudocode): descending a depth-2 tree for a
    //  small bounds box allocates quadrant children and links the
    //  entry at the leaf; reinserting contained bounds is a no-op;
    //  the seeded collector then finds the entry.
    {
        struct QuadTreeInfoProbe3 : QuadTreeInfo
        {
            using QuadTreeInfo::field_0;
            using QuadTreeInfo::field_4;
            using QuadTreeInfo::field_8;
            using QuadTreeInfo::field_20;
            using QuadTreeInfo::field_30;
        };

        QuadTreeInfoProbe3 info;
        QuadTreeInfo::Instance = &info;

        Scene::AllocateMainQuadTreeNodes(64, RENDERLIST);
        Scene::QuadTreeNode* cells = Scene::MainQuadTreeNodes;

        alignas(AuxQuadTree) static uint8_t insertEntryStorage[sizeof(AuxQuadTree)] = {};
        AuxQuadTree* entry = (AuxQuadTree*)insertEntryStorage;
        entry->field_10[0] = entry->field_10[1] = entry->field_10[2] = entry->field_10[3] = -1;

        alignas(QuadTree) static uint8_t insertTreeStorage[sizeof(QuadTree)] = {};
        QuadTree* tree = (QuadTree*)insertTreeStorage;
        char* treeBytes = (char*)tree;
        *(int16_t*)(treeBytes + 0) = 0;      // field_0 root index
        *(int32_t*)(treeBytes + 4) = 2048;   // LeafsTotal
        *(int32_t*)(treeBytes + 8) = 32;     // field_8 cell world size
        *(int32_t*)(treeBytes + 12) = 4;     // field_C shift
        *(int32_t*)(treeBytes + 16) = 2;     // field_10 depth

        //  Consume pool index 0 as the root (mirrors QuadTree ctor),
        //  then initialize the root cell like the ctor does.
        tree->_89A3E0();
        for (int i = 0; i < 4; ++i)
        {
            cells[0].field_0[i] = -1;
            cells[0].field_8[i] = 0;
        }
        cells[0].field_18 = -1;
        cells[0].field_1A = 0;
        cells[0].field_1B = 0;

        static uint8_t insertScratch[256] = {};
        static uint8_t insertBigBuffer[4096] = {};
        info.field_4 = insertScratch;
        info.field_8 = insertBigBuffer;

        tree->InsertEntryChecked(entry, {-1.f, 0.f, -1.f, 0.f}, {1.f, 0.f, 1.f, 0.f});
        check(cells[0].field_0[1] == 1 && cells[1].field_0[1] == 2 &&
                  entry->field_10[0] == 2 && cells[2].field_8[0] == (int)(uintptr_t)entry,
              "Insert descends quadrants, allocates children, links leaf bucket (@8A67F0)");

        tree->InsertEntryChecked(entry, {-1.f, 0.f, -1.f, 0.f}, {1.f, 0.f, 1.f, 0.f});
        check(entry->field_10[0] == 2 && cells[2].field_8[0] == (int)(uintptr_t)entry,
              "Contained bounds skip reinsert (@8A6B20/@8A6500)");

        tree->SeedBox({0.f, 0.f, 0.f, 0.f}, {10.f, 10.f, 10.f, 10.f}, -1);
        check(tree->GetFirstNode() == entry,
              "Seeded collector finds the inserted entry (@488A88)");

        QuadTree* const savedMainTree = Scene::MainQuadTree;
        Scene::MainQuadTree = tree;
        entry->field_4D = 0x10;
        entry->UnlinkSpatialTree();
        check((entry->field_4D & 0x10) == 0 && cells[2].field_8[0] == 0,
              "Scene teardown unlinks spatial membership before freeing cell pools (@8A24C0)");
        const int freeHead = Scene::_A120E8;
        entry->UnlinkSpatialTree();
        check(Scene::_A120E8 == freeHead,
              "Repeated spatial teardown does not free a cell twice");
        Scene::MainQuadTree = savedMainTree;

        delete[] cells;
        Scene::MainQuadTreeNodes = nullptr;
    }

    //  ScriptThread::ClearNodePairIfTaggedForUnload (@629490, observed):
    //  pair[0] = pair[1] node, or null when Node::GetIsTaggedForUnload
    //  (@88D490) holds for it; pair[1] untouched, thread arg ignored.
    //  Raw storage avoids the Node/Folder ctors; the tagged case puts
    //  the node in a parent folder with the tagged bit of the flags
    //  word at folder+0x50 set. Native @88D490 reads bit 30 there,
    //  while this tree's Folder_ bitfield places m_TaggedForUnload
    //  at bit 29 (block id declared :28, native @87E630 extracts 29
    //  bits), so the fixture sets both bits.
    {
        //  Folder_-sized storage: FindParentFolder casts the node to
        //  Folder_* and reads the block-id word at +80 even on the
        //  climb to the parent folder.
        alignas(Folder_) static uint8_t nodeStorage[sizeof(Folder_)] = {};
        Node* node = (Node*)nodeStorage;

        uint32_t pair[2] = { 0xdeadbeefu, (uint32_t)(uintptr_t)node };
        ScriptThread::ClearNodePairIfTaggedForUnload(nullptr, pair);
        check(pair[0] == (uint32_t)(uintptr_t)node &&
                  pair[1] == (uint32_t)(uintptr_t)node,
              "ClearNodePairIfTaggedForUnload keeps untagged node (@629490)");

        pair[0] = 0xdeadbeefu;
        pair[1] = 0;
        ScriptThread::ClearNodePairIfTaggedForUnload(nullptr, pair);
        check(pair[0] == 0 && pair[1] == 0,
              "ClearNodePairIfTaggedForUnload nulls empty source (@629490)");

        alignas(Folder_) static uint8_t folderStorage[sizeof(Folder_)] = {};
        Folder_* folder = (Folder_*)folderStorage;
        EntityType* const savedTFolder = tFolder;
        tFolder = (EntityType*)folderStorage; // pointer-equality sentinel only
        node->m_ScriptEntity = tFolder;
        node->m_Parent = (Node*)folder;
        *(uint32_t*)((char*)folder + 0x50) |= (1u << 29) | (1u << 30);
        pair[0] = 0xdeadbeefu;
        pair[1] = (uint32_t)(uintptr_t)node;
        ScriptThread::ClearNodePairIfTaggedForUnload(nullptr, pair);
        check(pair[0] == 0 && pair[1] == (uint32_t)(uintptr_t)node,
              "ClearNodePairIfTaggedForUnload clears node tagged for unload (@629490)");
        *(uint32_t*)((char*)folder + 0x50) &= ~((1u << 29) | (1u << 30));
        node->m_Parent = nullptr;
        node->m_ScriptEntity = nullptr;
        tFolder = savedTFolder;
    }

    //  ScriptThread::FilterListPairEraseTaggedForUnload (@62F310, observed):
    //  pair[0] receives a clone of the list(entity) in pair[1] with
    //  tagged-for-unload elements erased (null elements kept, order
    //  preserved); pair[1] is untouched and the list originally in
    //  pair[0] is deleted (0 here, as in sentry State_5C9160, whose
    //  caller then deletes the input params slot -- mirrored below).
    //  Crafted repo storage: a stack ListType installed in
    //  GlobalScriptsArray[65] which the helper reads. The element type
    //  is integer rather than entity on purpose: on Linux
    //  EntityType::CopyAndAllocate remaps element words as entity-id
    //  references (EntityType.cpp, PLATFORM_LINUX), so live Node*
    //  fixtures cannot survive the public list(entity) ops in this
    //  binary (no AssetManager); integer elements hold the same
    //  pointer-valued words and exercise the identical word-level
    //  helper logic (fetch, tagged check, erase, clone). Node fixtures
    //  are Folder_-sized raw storage as in the @629490 test above
    //  (tagged case sets both bits 29/30 of the folder flags word).
    {
        alignas(Folder_) static uint8_t keepStorage[sizeof(Folder_)] = {};
        alignas(Folder_) static uint8_t keep2Storage[sizeof(Folder_)] = {};
        alignas(Folder_) static uint8_t taggedStorage[sizeof(Folder_)] = {};
        alignas(Folder_) static uint8_t folderStorage[sizeof(Folder_)] = {};
        Node* const keepNode = (Node*)keepStorage;
        Node* const keep2Node = (Node*)keep2Storage;
        Node* const taggedNode = (Node*)taggedStorage;
        Folder_* const folder = (Folder_*)folderStorage;
        EntityType* const savedTFolder = tFolder;
        tFolder = (EntityType*)folderStorage; // pointer-equality sentinel only
        taggedNode->m_ScriptEntity = tFolder;
        taggedNode->m_Parent = (Node*)folder;
        *(uint32_t*)((char*)folder + 0x50) |= (1u << 29) | (1u << 30);

        ListType listEntity(tINTEGER);
        void* const savedList65 = GlobalScriptsArray[65];
        GlobalScriptsArray[65] = &listEntity;

        uint32_t input = 0;
        listEntity.ReturnNew(&input);
        Node* const elems[4] = { keepNode, taggedNode, nullptr, keep2Node };
        for (int i = 0; i < 4; ++i)
        {
            int* pushParams[2] = { (int*)(intptr_t)elems[i], (int*)&input };
            listEntity.PerformOperation(9, pushParams);
        }

        uint32_t pair[2] = { 0, input };
        ScriptThread::FilterListPairEraseTaggedForUnload(nullptr, pair);
        check(pair[1] == input,
              "FilterListPairEraseTaggedForUnload leaves pair[1] untouched (@62F310)");
        check(pair[0] != 0 && pair[0] != input,
              "FilterListPairEraseTaggedForUnload installs filtered clone in pair[0] (@62F310)");

        //  Mirror the sentry caller: delete the input params slot.
        listEntity.Delete((char*)&input);

        int count = -1;
        int* sizeParams[2] = { &count, (int*)&pair[0] };
        listEntity.PerformOperation(5, sizeParams);
        check(count == 3,
              "FilterListPairEraseTaggedForUnload erases tagged element, keeps null (@62F310)");

        uint32_t e0 = 0, e1 = 0xffffffffu, e2 = 0;
        int idx0 = 0, idx1 = 1, idx2 = 2;
        int* get0[3] = { (int*)&e0, &idx0, (int*)&pair[0] };
        int* get1[3] = { (int*)&e1, &idx1, (int*)&pair[0] };
        int* get2[3] = { (int*)&e2, &idx2, (int*)&pair[0] };
        listEntity.PerformOperation(10, get0);
        listEntity.PerformOperation(10, get1);
        listEntity.PerformOperation(10, get2);
        check(e0 == (uint32_t)(uintptr_t)keepNode && e1 == 0 &&
                  e2 == (uint32_t)(uintptr_t)keep2Node,
              "FilterListPairEraseTaggedForUnload preserves surviving order (@62F310)");
        listEntity.Delete((char*)&pair[0]);

        uint32_t emptyInput = 0;
        listEntity.ReturnNew(&emptyInput);
        uint32_t pair2[2] = { 0, emptyInput };
        ScriptThread::FilterListPairEraseTaggedForUnload(nullptr, pair2);
        int count2 = -1;
        int* sizeParams2[2] = { &count2, (int*)&pair2[0] };
        listEntity.PerformOperation(5, sizeParams2);
        check(count2 == 0 && pair2[0] != emptyInput,
              "FilterListPairEraseTaggedForUnload clones empty list empty (@62F310)");
        listEntity.Delete((char*)&emptyInput);
        listEntity.Delete((char*)&pair2[0]);

        ScriptThread::FilterListPairEraseTaggedForUnload(nullptr, nullptr);
        check(true, "FilterListPairEraseTaggedForUnload null pair guard (@62F310)");

        GlobalScriptsArray[65] = savedList65;
        *(uint32_t*)((char*)folder + 0x50) &= ~((1u << 29) | (1u << 30));
        taggedNode->m_Parent = nullptr;
        taggedNode->m_ScriptEntity = nullptr;
        tFolder = savedTFolder;
    }

    //  Script re-registration (@48CAA0/@863320, observed): clearing must
    //  delete each Scriptbaked and keep the first 8 fundamental types, so a
    //  second registration round registers cleanly instead of returning a
    //  stale static instance with duplicated members. Runs last because
    //  ClearScriptLists tears down global type/property state.
    {
        struct ScriptProbe : Scriptbaked
        {
            ScriptProbe() : Scriptbaked("step8_probe", "Node", false, false) {}
            using Scriptbaked::m_ScriptSize;
        };

        const short pid = GetProperty("step8_probe:integer", false);
        ScriptProbe* first = new ScriptProbe;
        first->AddMember(pid, nullptr, 0);
        first->CalculateSize();
        const int firstSize = first->m_ScriptSize;
        check(pid >= 0 && Scriptbaked::ScriptsList.size() == 1 &&
                  Scriptbaked::GetGlobalScriptById(0) == first,
              "ScriptProbe registers once");
        check(!Scriptbaked::GetGlobalScriptByName("step8"),
              "An unregistered script prefix does not match a longer name");
        auto* shorter = new Scriptbaked("step8", "Node", false, false);
        check(Scriptbaked::GetGlobalScriptByName("step8") == shorter &&
                  Scriptbaked::GetGlobalScriptByName("step8_probe") == first,
              "An earlier longer name cannot shadow an exact script match");

        std::vector<uint32_t> params(firstSize, 0);
        params.back() = 0x12345650u;
        uint32_t value = 0;
        check(first->GetMappedPropertyValue(params.data(), pid, reinterpret_cast<uint8_t*>(&value)) &&
                  value == params.back(),
              "Mapped script property preserves all 32 bits");

        DataType::ClearScriptLists();
        check(Scriptbaked::ScriptsList.empty() && DataType::GetTypesListSize() == 8,
              "ClearScriptLists deletes scripts, keeps 8 fundamental types");

        const short pid2 = GetProperty("step8_probe:integer", false);
        ScriptProbe* second = new ScriptProbe;
        second->AddMember(pid2, nullptr, 0);
        second->CalculateSize();
        check(pid2 >= 0 && Scriptbaked::ScriptsList.size() == 1 &&
                  Scriptbaked::GetGlobalScriptById(0) == second &&
                  second->GetPropertiesListSize() == 1 && second->m_ScriptSize == firstSize,
              "re-register after clear: fresh registration, same size");
        //  `first` was deleted by ClearScriptLists; `second` leaks here on
        //  purpose (process exits immediately after).
    }

    //  CalculateSize method grouping (@48AA60, observed): each run of
    //  consecutive same-id methods stores its length in the head entry's
    //  m_PropertyBlockId. Runs last (leaks its probe): the implicit
    //  Scriptbaked destructor does not unregister from ScriptsList.
    {
        struct MethodProbe : Scriptbaked
        {
            MethodProbe() : Scriptbaked("step8_methods", "Node", false, false) {}
            using Scriptbaked::m_MethodsList;
        };

        auto* probe = new MethodProbe;
        auto stateHandler = [](ScriptThread*, void*) {};
        probe->AddMethod(0x285, &DummyFunction, stateHandler);
        probe->AddMethod(0x285, &DummyFunction, stateHandler);
        auto baseHandler = [](ScriptThread*) {};
        probe->SetField60(baseHandler);
        probe->AddMethod(0x451, baseHandler, stateHandler);
        probe->CalculateSize();
        check(probe->m_MethodsList.size() == 3 &&
                  probe->m_MethodsList[0].m_PropertyBlockId == 2 &&
                  probe->m_MethodsList[2].m_PropertyBlockId == 1,
              "CalculateSize groups consecutive method ids (@48AA60)");
        // A child-only command must be rejected before creating a thread,
        // even if the next command has a matching base handler.
        alignas(Node) unsigned char nodeStorage[sizeof(Node)] = {};
        check(!probe->_48A7E0(reinterpret_cast<Node*>(nodeStorage), 0x285, nullptr),
              "Fresh script dispatch stays within the requested method group");
    }

    //  Contact-record pool (@8C5F00 Pop / @8C5F20 Push / @8C5F40 Splice /
    //  @8C5520 Count, and the @A3DF98 dead-node siblings @8C54C0/@8C54E0/
    //  @8C5500, all observed): pure +0x38-record / +0x08-shell list upkeep.
    //  Runs last so the process-global lists start empty.
    {
        ProbeContactRecord records[3] = {};
        records[0].m_Next = &records[1];
        records[1].m_Next = &records[2];
        records[2].m_Next = nullptr;

        check(AuxQuadTree::ContactRecordFreeList == nullptr && AuxQuadTree::CountFreeContactRecords() == 0,
              "contact-record free list starts empty (@A3DF9C)");

        AuxQuadTree::SpliceContactRecords(&records[0]);
        check(AuxQuadTree::CountFreeContactRecords() == 3 && AuxQuadTree::ContactRecordFreeList == &records[2],
              "SpliceContactRecords pushes the whole list, reversed (@8C5F40)");

        check(AuxQuadTree::PopContactRecord() == &records[2] && records[2].m_Next == nullptr &&
                  AuxQuadTree::CountFreeContactRecords() == 2,
              "PopContactRecord unlinks the head and clears its link (@8C5F00)");

        AuxQuadTree::PushContactRecord(&records[2]);
        check(AuxQuadTree::ContactRecordFreeList == &records[2] && AuxQuadTree::CountFreeContactRecords() == 3,
              "PushContactRecord restores the head (@8C5F20)");

        while (AuxQuadTree::ContactRecordFreeList)
            AuxQuadTree::PopContactRecord();

        ProbeContactNode shells[2] = {};
        AuxQuadTree::PushDeadContactNode(&shells[0]);
        AuxQuadTree::PushDeadContactNode(&shells[1]);
        check(AuxQuadTree::CountDeadContactNodes() == 2 &&
                  AuxQuadTree::PopDeadContactNode() == &shells[1] && shells[1]._f8 == nullptr && shells[1]._fC == nullptr,
              "dead-node pool push/pop/count (@8C54C0/@8C54E0/@8C5500)");
        AuxQuadTree::PopDeadContactNode();

        //  ReleaseContactRecords (@8C5F70): root owner == this descends _f8,
        //  a foreign owner descends _fC (null here); both lists are spliced
        //  onto the free list and their heads/flags cleared.
        alignas(AuxQuadTree) static uint8_t auxStorage[sizeof(AuxQuadTree)] = {};
        AuxQuadTree* aux = (AuxQuadTree*)auxStorage;
        ProbeContactNode root = {};
        ProbeContactNode next = {};
        ProbeContactRecord extra[2] = {};
        ProbeContactRecord extra2[1] = {};
        extra[0].m_Next = &extra[1];
        root._f0 = (QuadTreeNode*)aux;
        root._f10 = (uint32_t*)&extra[0];
        root._f14 = 7;
        root._f8 = &next;
        next._f0 = (QuadTreeNode*)(uintptr_t)0x10;
        next._f10 = (uint32_t*)&extra2[0];
        next._f14 = 9;
        aux->m_ContactNode = (int*)&root;
        aux->ReleaseContactRecords();
        check(root._f10 == nullptr && root._f14 == 0 && next._f10 == nullptr && next._f14 == 0 &&
                  AuxQuadTree::CountFreeContactRecords() == 3,
              "ReleaseContactRecords splices both tree lists and clears heads/flags (@8C5F70)");

        while (AuxQuadTree::ContactRecordFreeList)
            AuxQuadTree::PopContactRecord();
    }

    //  Contact-pool seeding (@8610F0 body via the @8610E0 thunk, observed):
    //  a pool grows only when the count exceeds both its live and previously
    //  requested counts; the counts are then stored unconditionally, both
    //  free-list heads reset to the pool bases and the counted records
    //  (0x4C/+0x38) and dead shells (0x18/+0x08) are re-linked -- a full
    //  reset, not an append.  The AuxQuadTree ctor seeds once with port-chosen
    //  defaults (512 dead / 1024 records): deviation -- the native ctor
    //  @89F430 does not seed, and natively the counts are pool-descriptor
    //  runtime state fed through the VM-dispatched grow-check slice @951049,
    //  so there is no native constant to compare against.  Runs after the
    //  pool-ops block above (which asserts the lists start empty): no
    //  AuxQuadTree has been constructed yet in this binary.
    {
        check(AuxQuadTree::ContactRecordPoolBase == nullptr && AuxQuadTree::DeadContactNodePoolBase == nullptr &&
                  AuxQuadTree::ContactRecordPoolCount == 0 && AuxQuadTree::DeadContactNodePoolCount == 0,
              "contact pools unseeded before first construction (@8610F0)");

        alignas(AuxQuadTree) static uint8_t seedAuxStorage[sizeof(AuxQuadTree)] = {};
        new (seedAuxStorage) AuxQuadTree(nullptr);
        check(AuxQuadTree::CountFreeContactRecords() == 1024 && AuxQuadTree::CountDeadContactNodes() == 512 &&
                  AuxQuadTree::ContactRecordFreeList == AuxQuadTree::ContactRecordPoolBase &&
                  AuxQuadTree::DeadContactNodeList == AuxQuadTree::DeadContactNodePoolBase &&
                  AuxQuadTree::ContactRecordPoolRequested == 1024 && AuxQuadTree::DeadContactNodePoolRequested == 512,
              "AuxQuadTree ctor seeds both pools once, heads at bases (@8610F0 wiring)");

        //  Second construction must not re-seed (guard mirrors the native
        //  grow-check): drain one record, construct again, count unchanged.
        ProbeContactRecord* poppedHead = AuxQuadTree::PopContactRecord();
        alignas(AuxQuadTree) static uint8_t seedAuxStorage2[sizeof(AuxQuadTree)] = {};
        new (seedAuxStorage2) AuxQuadTree(nullptr);
        check(poppedHead == AuxQuadTree::ContactRecordPoolBase && poppedHead->m_Next == nullptr &&
                  AuxQuadTree::CountFreeContactRecords() == 1023,
              "second AuxQuadTree construction does not re-seed (@8610F0 guard)");

        //  Explicit seed below both live counts: no realloc, heads reset to
        //  the existing bases, lists truncated to the new counts.
        ProbeContactRecord* recordBase = AuxQuadTree::ContactRecordPoolBase;
        ProbeContactNode* deadBase = AuxQuadTree::DeadContactNodePoolBase;
        AuxQuadTree::SeedContactRecordPool_8610F0(4, 8);
        check(AuxQuadTree::CountFreeContactRecords() == 8 && AuxQuadTree::CountDeadContactNodes() == 4 &&
                  AuxQuadTree::ContactRecordPoolBase == recordBase && AuxQuadTree::DeadContactNodePoolBase == deadBase &&
                  AuxQuadTree::ContactRecordPoolCount == 8 && AuxQuadTree::DeadContactNodePoolCount == 4,
              "seed below live counts truncates without realloc (@8610F0 gates)");

        ProbeContactRecord* popped = AuxQuadTree::PopContactRecord();
        check(popped == recordBase && popped->m_Next == nullptr &&
                  AuxQuadTree::CountFreeContactRecords() == 7,
              "PopContactRecord returns the seeded head, link cleared (@8C5F00)");
        AuxQuadTree::PushContactRecord(popped);
        check(AuxQuadTree::CountFreeContactRecords() == 8 && AuxQuadTree::ContactRecordFreeList == popped,
              "PushContactRecord restores the seeded count (@8C5F20)");

        ProbeContactNode* poppedShell = AuxQuadTree::PopDeadContactNode();
        check(poppedShell == deadBase && poppedShell->_f8 == nullptr && poppedShell->_fC == nullptr &&
                  AuxQuadTree::CountDeadContactNodes() == 3,
              "PopDeadContactNode returns the seeded shell (@8C54C0)");

        //  Double-seed with the same counts: no realloc (the counts no longer
        //  exceed the live/requested counts), heads reset -- the popped
        //  record/shell are free again (native overwrite, not append).
        AuxQuadTree::SeedContactRecordPool_8610F0(4, 8);
        check(AuxQuadTree::CountFreeContactRecords() == 8 && AuxQuadTree::CountDeadContactNodes() == 4 &&
                  AuxQuadTree::ContactRecordPoolBase == recordBase && AuxQuadTree::DeadContactNodePoolBase == deadBase &&
                  AuxQuadTree::ContactRecordFreeList == recordBase && AuxQuadTree::DeadContactNodeList == deadBase,
              "double-seed resets both free lists without realloc (@8610F0)");

        //  Grow past the requested counts: both pools reallocate, only the
        //  live-count elements are copied across.
        for (int i = 0; i < 8; ++i)
            recordBase[i].field_30 = 0xC0FFEE00u + (uint32_t)i;
        recordBase[8].field_30 = 0xDEADBEEFu;
        AuxQuadTree::SeedContactRecordPool_8610F0(600, 2048);
        bool copiedOk = AuxQuadTree::ContactRecordPoolBase != recordBase &&
                        AuxQuadTree::DeadContactNodePoolBase != deadBase;
        for (int i = 0; i < 8; ++i)
            copiedOk = copiedOk && AuxQuadTree::ContactRecordPoolBase[i].field_30 == 0xC0FFEE00u + (uint32_t)i;
        check(copiedOk && AuxQuadTree::ContactRecordPoolBase[8].field_30 != 0xDEADBEEFu &&
                  AuxQuadTree::CountFreeContactRecords() == 2048 && AuxQuadTree::CountDeadContactNodes() == 600 &&
                  AuxQuadTree::ContactRecordPoolRequested == 2048 && AuxQuadTree::DeadContactNodePoolRequested == 600,
              "seed past requested grows both pools, copies live elements (@8610F0/@8C8A10)");
    }

    //  TransposeBasisMatrix34 (@4684E0, observed): transposed 3x3 basis with
    //  a zeroed w column, row 3 = basis-transformed point with w = 1.
    {
        BasisMatrix34 matrix = { { { 1, 2, 3, 9 }, { 4, 5, 6, 9 }, { 7, 8, 9, 9 }, { 10, 20, 30, 9 } } };
        TransposeBasisMatrix34(matrix);
        check(matrix.m_Rows[0].x == 1 && matrix.m_Rows[0].y == 4 && matrix.m_Rows[0].z == 7 && matrix.m_Rows[0].a == 0 &&
                  matrix.m_Rows[1].x == 2 && matrix.m_Rows[1].y == 5 && matrix.m_Rows[1].z == 8 && matrix.m_Rows[1].a == 0 &&
                  matrix.m_Rows[2].x == 3 && matrix.m_Rows[2].y == 6 && matrix.m_Rows[2].z == 9 && matrix.m_Rows[2].a == 0 &&
                  matrix.m_Rows[3].x == 102 && matrix.m_Rows[3].y == 225 && matrix.m_Rows[3].z == 348 && matrix.m_Rows[3].a == 1,
              "TransposeBasisMatrix34 transposes basis and transforms point (@4684E0)");
    }

    //  AnimLayer::GetGamePivotPos (@901730): native copies exactly 3 dwords
    //  (GamePivotPos_1.xyz at +0x50..0x58) -- out is vec3f, w untouched by
    //  definition since Vector3f has no w. Regression: the port took
    //  Vector4f& and copied all 4 components.
    {
        //  AnimLayer cannot be constructed here (Entity ctor dereferences
        //  the null g_AssetManager in this test binary), so exercise the
        //  method on raw storage with GamePivotPos_1 written at its offset.
        struct AnimLayerProbe : AnimLayer
        {
            static size_t GamePivotPos1Offset() { return offsetof(AnimLayerProbe, GamePivotPos_1); }
        };
        alignas(AnimLayer) unsigned char storage[sizeof(AnimLayer)] = {};
        const Vector4f pos(1.5f, -2.5f, 3.5f, 99.f);
        std::memcpy(storage + AnimLayerProbe::GamePivotPos1Offset(), &pos, sizeof(pos));
        Vector3f outPos(9.f, 9.f, 9.f);
        reinterpret_cast<AnimLayer*>(storage)->GetGamePivotPos(outPos);
        check(outPos.x == 1.5f && outPos.y == -2.5f && outPos.z == 3.5f &&
                  sizeof(Vector3f) == 12,
              "AnimLayer::GetGamePivotPos copies vec3 xyz (@901730)");
    }

    //  AuxQuadTree::_8A6000 (@8A6000 SecuROM thunk; runtime capture
    //  2026-12-12, dbg_tod5): with qdtree==nullptr the only observed
    //  writes are m_Bounds.a = 10000.0f and m_UserType bit31 set /
    //  bit28 cleared (0x18000000 -> 0x88000000).
    {
        alignas(AuxQuadTree) unsigned char storage[sizeof(AuxQuadTree)] = {};
        AuxQuadTree* tree = reinterpret_cast<AuxQuadTree*>(storage);
        tree->m_Bounds.a = 1.0f;
        tree->m_UserType = (int)0x18000000;
        tree->_8A6000(nullptr);
        check(tree->m_Bounds.a == 10000.0f &&
                  (uint32_t)tree->m_UserType == 0x88000000u &&
                  offsetof(AuxQuadTree, m_UserType) == 0x1C &&
                  offsetof(AuxQuadTree, m_Bounds) == 0x40,
              "AuxQuadTree::_8A6000 null-qdtree bounds/flags writes (@8A6000 capture)");
    }

    //  CollisionVolumeInfo::GetMaterialPropField (@8AFBF0, plaintext in
    //  TOD-GOG.exe): tagged holder {table,count} at +0x38; live table
    //  reads table[index], missing holder/count falls back to the
    //  default surface prop fields (@A11090 = 0x2007C00).
    {
        alignas(CollisionVolumeInfo) unsigned char storage[sizeof(CollisionVolumeInfo)] = {};
        CollisionVolumeInfo* surface = reinterpret_cast<CollisionVolumeInfo*>(storage);
        int out = 0;

        surface->m_MaterialHolder = 0;
        surface->GetMaterialPropField(2, &out);
        const bool noHolder = out == ModelAsset::DefaultSurfacePropFields;

        static int table[4] = { 11, 22, 33, 44 };
        static uint32_t holderWords[2];
        holderWords[0] = (uint32_t)(uintptr_t)table;
        holderWords[1] = 4;
        surface->m_MaterialHolder = (uint32_t)(uintptr_t)holderWords | 3u; // tagged
        surface->GetMaterialPropField(2, &out);
        const bool liveTable = out == 33;

        holderWords[1] = 0;
        surface->GetMaterialPropField(2, &out);
        const bool zeroCount = out == ModelAsset::DefaultSurfacePropFields;

        check(noHolder && liveTable && zeroCount,
              "CollisionVolumeInfo::GetMaterialPropField tagged holder/default (@8AFBF0)");
    }

    //  CollisionVolumeInfo::FindSurfaceIndex (@8B11E0) and
    //  GetBoundingSphere (@854130), plaintext in TOD-GOG.exe: packed
    //  LSB-first strip indices (width 4, sentinel 15) over a 4-vertex
    //  fan (0,0,0)(1,0,0)(0,1,0)(1,1,0); in-plane points hit strip
    //  triangles 0/1 with normals (0,0,-1)/(0,0,1), outside and
    //  off-plane points miss, a null stream misses. The sphere
    //  getter returns the valid cache; with an invalid cache and a
    //  zero vptr word it returns the cache unchanged.
    {
        alignas(CollisionVolumeInfo) unsigned char storage[sizeof(CollisionVolumeInfo)] = {};
        CollisionVolumeInfo* surface = reinterpret_cast<CollisionVolumeInfo*>(storage);

        static const Vector3f verts[4] = {
            { 0.f, 0.f, 0.f }, { 1.f, 0.f, 0.f }, { 0.f, 1.f, 0.f }, { 1.f, 1.f, 0.f }
        };
        static uint32_t stream[1] = {};
        {
            const int idx[5] = { 0, 1, 2, 3, 15 };
            uint32_t word = 0;
            for (int i = 0; i < 5; ++i)
                word |= (uint32_t)idx[i] << (4 * i);
            stream[0] = word;
        }
        surface->m_Vertices = verts;
        surface->m_IndexStream = stream;
        surface->m_TriangleFlags = (5u << 20) | (4u << 16);

        Vector4f normal;
        const int hit0 = surface->FindSurfaceIndex({ 0.25f, 0.25f, 0.f, 0.f }, &normal);
        const bool hit0ok = hit0 == 0 && normal.x == 0.f && normal.y == 0.f && normal.z == -1.f && normal.a == 0.f;
        const int hit1 = surface->FindSurfaceIndex({ 0.75f, 0.75f, 0.f, 0.f }, &normal);
        const bool hit1ok = hit1 == 1 && normal.x == 0.f && normal.y == 0.f && normal.z == 1.f;
        const int missOut = surface->FindSurfaceIndex({ 2.f, 2.f, 0.f, 0.f }, nullptr);
        const int missPlane = surface->FindSurfaceIndex({ 0.25f, 0.25f, 0.5f, 0.f }, nullptr);

        surface->m_IndexStream = nullptr;
        const int missStream = surface->FindSurfaceIndex({ 0.25f, 0.25f, 0.f, 0.f }, nullptr);

        surface->m_CachedSphere = { 1.f, 2.f, 3.f, 4.f };
        Vector4f sphere;
        surface->GetBoundingSphere(sphere);
        const bool cachedOk = sphere.x == 1.f && sphere.y == 2.f && sphere.z == 3.f && sphere.a == 4.f;

        surface->m_CachedSphere = { 5.f, 6.f, 7.f, -1.f };
        surface->GetBoundingSphere(sphere);
        const bool missOk = sphere.x == 5.f && sphere.y == 6.f && sphere.z == 7.f && sphere.a == -1.f;

        check(hit0ok && hit1ok && missOut == -1 && missPlane == -1 && missStream == -1 && cachedOk && missOk,
              "CollisionVolumeInfo::FindSurfaceIndex strip hit/miss + GetBoundingSphere cache (@8B11E0/@854130)");
    }

    //  Direct mission selection table (--mission=NAME|INDEX, TOD_MISSION):
    //  names match Missions.fragment, indices match database_Mission_ID, and
    //  "openworld" aliases the first free-roam InterMission.
    {
        uint32_t index = 99;
        const char* name = nullptr;
        check(NativeMissionParse("openworld", &index, &name) && index == 2 &&
              name && std::strcmp(name, "InterMission_AFTER_Tommy") == 0,
              "MissionParse: openworld -> InterMission_AFTER_Tommy (2)");
        check(NativeMissionParse("mm020_contactmarco", &index, &name) && index == 3,
              "MissionParse: mission name is case-insensitive");
        check(NativeMissionParse("24", &index, &name) && index == 24 &&
              name && std::strcmp(name, "MM092_EscapeJungle") == 0,
              "MissionParse: numeric index resolves name");
        check(NativeMissionParse("64", &index, &name) && index == 64 &&
              name && std::strcmp(name, "ARCADE_CHALLENGE_01") == 0,
              "MissionParse: arcade index 64 resolves ARCADE_CHALLENGE_01");
        check(!NativeMissionParse("NoSuchMission", &index, &name),
              "MissionParse: unknown mission rejected");
        check(!NativeMissionParse("", &index, &name),
              "MissionParse: empty mission rejected");
    }

    //  StringType::PerformOperation (@87A380) + NotEqualTo (@879FD0)
    SynchronousDispatchTests();

    LightQuadTreeTests();

    StringTypeOperationTests();

    //  Upstream public repo Q495/Q532: ParticleSystem::GetBounds and the packed
    //  EmitterLifeTime property. Constructed after the AuxQuadTree pool tests
    //  because Node(NODE_MASK_QUADTREE)'s AuxQuadTree ctor seeds those pools.
    {
        struct ParticleSystemProbe : public ParticleSystem
        {
            const ParticleSystemInfo& Properties() const { return m_Properties; }
        };
        AssetManager assets(false);
        ParticleSystemProbe particleSystem;
        Vector4f bounds;
        particleSystem.GetBounds(bounds);
        check(bounds.a == 9984.0f,
              "ParticleSystem::GetBounds returns the native 9984 radius");
        particleSystem.SetEmitterLifeTime(30.f);
        check(particleSystem.Properties().m_Flags._12 == 1 &&
              close(particleSystem.GetEmitterLifeTime(), 30.f, 0.1f),
              "ParticleSystem::SetEmitterLifeTime packs the +0x24 field and sets the dirty flag");
    }

    std::printf("step8_tests: %d failure(s)\n", failures);
    return failures ? 1 : 0;
}
