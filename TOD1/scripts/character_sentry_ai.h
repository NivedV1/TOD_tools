// character_sentry_ai script class.
//
// Native ctor 0x5E82A0 in the unpacked EXE (objdump linear listing):
// Scriptbaked call 0x48A530 at 0x5E82D2 with args pushed
// (0x9BFC00 "character_sentry_ai", 0x9BDE64 "Node", 0, 1), i.e.
// ("character_sentry_ai", "Node", false, true) -- note a4=true here
// (the previous stub header had false,false). field_60 is stored at
// 0x5E82E8: mov [esi+0x60], 0x5C90F0. Then 136 AddMember calls
// (0x48AF10; order/defaults below verified against the ctor push
// triples), 133 AddMethod calls (0x48A690; push order per triple is
// body, handler, id -- port AddMethod(id, handler, body)) and 192
// AddLocal calls (0x48A700; push order is type, proc). Local types are
// the DataType* globals the ctor loads: [0xA3CEB8]=tINTEGER,
// [0xA3CEC0]=tNUMBER, [0xA3CEC4]=tTRUTH, [0xA3CEB4]=tVECTOR,
// [0xA3CE98]=tQUATERNION, [0xA3CEE0]=tEntity, [0xA3B8A8]=
// GlobalScriptsArray[65] (list(entity)); 0 is passed null.
//
// Registration shape: 60 method-id groups (contiguous same-id runs;
// CalculateSize assigns each run's length to its first entry):
// 0x193 x2 (idx 7), 0x27B x3 (idx 14), 0x296 x3 (idx 18), 0x2FB x2 (idx 22), 0x4D9 x2 (idx 26), 0x534 x3 (idx 30), 0x587 x2 (idx 35), 0x589 x2 (idx 37), 0x5E2 x15 (idx 46), 0x603 x15 (idx 74), 0x604 x15 (idx 89), 0x606 x4 (idx 105), 0x607 x2 (idx 109), 0x608 x3 (idx 111), 0x609 x8 (idx 114), 0x60A x4 (idx 122), 0x60B x4 (idx 126), 0x60D x2 (idx 131) (all other ids x1).
// Unique handlers (28): 0x5C90F0 x2, 0x5C9C90 x1, 0x5C9D30 x1, 0x5CA6E0 x3, 0x5CA840 x7, 0x5CAA40 x1, 0x5CB960 x3, 0x5CCC60 x1, 0x5CCF40 x2, 0x5CD150 x5, 0x5CDE40 x3, 0x5CFF40 x8, 0x5D0890 x4, 0x5D1170 x3, 0x5D1E00 x2, 0x5D5E00 x8, 0x5D6B70 x1, 0x5D8E20 x6, 0x5DC360 x10, 0x5DCBD0 x8, 0x5DDA80 x7, 0x5DE530 x8, 0x5E0430 x4, 0x5E1CE0 x3, 0x5E3210 x15, 0x5E5B70 x4, 0x5E6E30 x6, 0x5E79B0 x7;
// unique local procs (33) additionally include the saved-method targets
// 0x5C9EC0, 0x5C9FE0, 0x5D8B80, 0x5DF660, 0x5E5A20, which are installed
// via StoreMethodInformation by bodies/handlers but never registered as
// method handlers. AddLocal counts per proc (native order below) are
// preserved exactly; types are resolved above instead of being nulled.
//
// Ported below: Proc_5C90F0 (field_60; the plain park handler), the
// bodies whose native code is a single StoreMethodInformation via
// 0x48CDF0 (phase -1) or 0x48CE10 (phase 0) followed by
// DecreaseStateMessageCount (0x48CD50) with no guard (the [0xA3B7BC]
// dummy argument is passed null, per the sibling script ports), the
// single-send bodies (TriggerGlobalScript 0x86A340 on the current node
// or a params[] node, and direct 0x869E60 sends via SendScript), the
// wake bodies (clear Sleeping / [thread+0x30]=-1), the local-slot
// constant/float-write bodies (CurrentLocalSlot), and the
// params[0x230]/params[0x234] copy bodies journaled with _86B4B0, plus
// the guarded Store/send bodies (saved-callstack gates, parent/params
// word and float comparisons), world-position bodies (0x88CA80 via
// GetWorldPos), the parent SetWorldOrient bodies (0x88E660 wrapper),
// property-poll bodies (0x86A6A0/0x869E80), and the rand/list body
// (tBuiltin Rand_number/Rand_integer, list(entity) GlobalScriptsArray
// [65]) and list(integer) PerformOperation body ([216]), and
// State_5C9160 (method 0x13C): 18 ClearNodePairIfTaggedForUnload
// blocks plus 3 list-filter blocks (0x62F310) over the entry node's
// params, leaving CurrentScriptNode = CommonScriptNode on return
// as native does (no restore in the 0x5C9160 epilogue), plus
// State_5D5C00 (method 0x331) via the script-local helper
// Helper_5D5910 (0x5D5910): Cache-list target select by the
// [params[0xD0] node +0x6C] bit, float property polls into the
// entry node's params, and the property-2/[+0x114] tail setting
// params[0xAC] (and clearing params[0x48] when set), plus
// State_5DC2E0/State_5E7CA0/State_5CAEA0/State_5DD5F0 and the
// method-0x609 bodies State_5DD870/State_5DDF00/State_5D5C40/
// State_5D69A0 via the script-local helpers Helper_5C98C6
// (0x5C98C6, behind the 0x5C98C0 trampoline: Rand_number mode
// check on params[0xD8]) and Helper_5C9950 (0x5C9950:
// GetWorldPos-distance check, 2.5f), plus the leaf SSE helpers
// Helper_4659A0 (0x4659A0: sinf(x + pi/2), i.e. cosf) and
// Helper_465AA0 (0x465AA0: sinf polynomial) used by State_5CFA80/
// State_5D0350 below, those two method-0x587 bodies (Rand_number
// angle, params[0x23C] quaternion rotated about Y via the helpers),
// and the thin Proc dispatchers Proc_5C9D30/Proc_5C9EC0/Proc_5CA6E0/
// Proc_5CA840/Proc_5E3210/Proc_5E5A20/Proc_5E79B0/Proc_5CCF40/
// Proc_5E5B70/Proc_5CAA40/Proc_5CCC60/Proc_5CFF40/Proc_5DDA80/
// Proc_5C9FE0/Proc_5D1E00/Proc_5DC360/Proc_5D0890/Proc_5D1170/
// Proc_5D5E00/Proc_5DCBD0 (saved-callstack gates, sends/triggers,
// sleep/frame-wait tails), and the remaining large Proc dispatchers
// Proc_5CB960 (Common-params[0x84]/parent worldpos distance states,
// ConvertToWorldSpace tail), Proc_5CD150 (list[65] element/HasProperty
// cascade, sleep tails), Proc_5DF660 (slot0 list(entity) built by
// PerformOperation(9) pushes, Cache-list switch, Delete-on-pop tail),
// Proc_5DE530 (PushToCallStack(CA840/CDE40/CD150/DCBD0/D1170) tails,
// Helper_5C98C6/Helper_5C9950), Proc_5E1CE0 (4659A0/465AA0 theta
// ConvertToWorldSpace, Cache-list switch, PerformOperation(9) push
// loop), Proc_5CDE40 (GetLod gate, ConvertFromWorldSpace wrapper,
// timer slots), and Proc_5E0430 (poll-0xE shortcut, theta convert,
// Cache-list switch, PerformOperation(9) loop, distance tail),
// State_5E7D50 (method 0x609: parent-params gate, slot3 list loop
// over parent params[0x28] params[0x58] (list [65]), property
// 0x2AB/0x372 polls, Cache params[0x25C] list [290] index check,
// SetUsingSecretFaction/SetUsingModifiedFaction, sends -13/-14/-12
// on params[0x244]), State_5CB180 (method 0x524: HasPropertyId
// ancestor walk on arg0's parent, TriggerScript(0x49,0x4E) on the
// scene, Cache params[0x460] list [65] membership, rand/list send
// -15, or direction-convert sends -39..-42 on params[0x230]), and
// State_5E63E0/State_5E5D80 (method 0x5E2: worldpos/entity-flag
// vector math in thread locals, Node::_86A250 index-0x47 dispatch
// on params[0x23C] params[0x1F0] node, Helper_62E140 Disable-bit
// set with CurrentScriptNode=CommonScriptNode).
// Native code dereferences the current node and params unchecked;
// null guards in this file are port-side. Every other handler/body is an
// env-gated (TOD_SCRIPT_TRACE) stub preserving registration indices and
// dispatch shape -- bodies run the native DecreaseStateMessageCount
// tail, handlers pop their own frame -- so a thread deterministically
// unwinds instead of executing unported gameplay logic. The stubbed
// native addresses are kept in the function names for follow-up ports.
class character_sentry_ai : public Scriptbaked
{
    static void Trace(const char* label)
    {
        static int logged = 0;
        static const bool enabled = std::getenv("TOD_SCRIPT_TRACE") != nullptr;
        if (enabled && logged < 400)
        {
            ++logged;
            LogDump::LogA((char*)label);
        }
    }

    static Node* ParamNode(Node* node, int byteOffset)
    {
        if (!node || !node->m_Parameters)
            return nullptr;
        return (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
    }
    static uint32_t ParamWord(Node* node, int byteOffset)
    {
        return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
    }
    // Native 0x869E60 thunk: node->m_ScriptEntity->Script->_48A7E0(
    // node, scriptId, args) -- direct send, no TriggerGlobalScript
    // fallback. Null guards are port-side.
    static void SendScript(Node* node, int scriptId, void* args)
    {
        if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
            node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
    }

    static uint32_t ParentParamWord(Node* node, int byteOffset)
    {
        return ParamWord(node ? node->m_Parent : nullptr, byteOffset);
    }
    static float ParamFloat(Node* node, int byteOffset)
    {
        const uint32_t bits = ParamWord(node, byteOffset);
        return *reinterpret_cast<const float*>(&bits);
    }
    static Node* CacheParamNode(int byteOffset) { return ParamNode(CacheScriptNode, byteOffset); }
    static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }
    // Native 0x88CA80: out[0..2] = node world position xyz (from
    // GetWorldMatrix row 3); modelled via GetWorldPos.
    static void WorldPos3(Node* node, uint32_t out[3])
    {
        Vector4f wp;
        if (node)
            node->GetWorldPos(wp);
        out[0] = *reinterpret_cast<uint32_t*>(&wp.x);
        out[1] = *reinterpret_cast<uint32_t*>(&wp.y);
        out[2] = *reinterpret_cast<uint32_t*>(&wp.z);
    }

    // Native 0x5C90F0, field_60: plain park handler with no stack
    // adjustment (its single AddLocal entry has a null type).
    // state 0 -> park; states 1/2 -> saved gate index 2
    // (-1 -> PopFromCallstack, 1 -> return, else park); any other
    // state -> pop. Park: state=1, clear bit25/set bit24 (Sleeping),
    // deadline -1 at [thread+0x2c] (native also calls GetSceneTime
    // 0x48CD00 on this path and discards the result; omitted here).
    static void Proc_5C90F0(ScriptThread* t)
    {
        const int state = t->CurrentStackState();
        if (state == 0)
        {
            // fall through to park
        }
        else if (state == 1 || state == 2)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(2);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
        }
        else
        {
            t->PopFromCallstack();
            return;
        }
        t->SetCurrentStackState(1);
        t->MarkSleepingNoFrameWait();
    }

    // Native 0x5C9C90 (registered handler for method 0x11E; AddLocal x1):
    // jump table 0x5C9D1C, states 0..3.
    // state 0: CurrentScriptNode = frame node; node->_86B4B0(0x62);
    //   params[0x1D4] = -1; saved gate index 1 (-1 -> pop, 1 -> return);
    //   sleep tail: state=2, SetSleepTime(-1.0f, false) (0x48F2E0).
    // state 1: gate index 1, then the same sleep tail
    //   (no saved callstack -> sleep tail directly).
    // states 2/3: gate index 3 (1 -> return), otherwise pop.
    // state >3: pop (PopFromCallstack 0x48E470).
    static void Proc_5C9C90(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5C9C90\n");
        const int state = t->CurrentStackState();
        if (state == 0)
        {
            Node* const node = t->CurrentCallStackNode();
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0xffffffff;
            }
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(1);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            t->SetCurrentStackState(2);
            t->SetSleepTime(-1.0f, false);
            return;
        }
        if (state == 1)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(1);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            t->SetCurrentStackState(2);
            t->SetSleepTime(-1.0f, false);
            return;
        }
        if (state == 2 || state == 3)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(3);
                if (result == 1)
                    return;
            }
        }
        t->PopFromCallstack();
    }

    // Native 0x5C9D30 (registered handler, AddLocal x1): jump table
    // 0x5C9E74, states 0..5: [0]=0x5C9D51, [1]=0x5C9D6D gate1,
    // [2]=0x5C9DA2 gate2, [3]=0x5C9DD7 gate3, [4]=[5]=0x5C9E33 gate5;
    // state >5 -> pop (0x48E470).
    // state 0: CurrentScriptNode = frame node; node _86B4B0(0x62);
    //   params[0x1D4] = 3; fall through to gate1 (idx 1).
    // gate1, then if params[0x234] node != 0: send -2 to it (0x869E60)
    //   and gate2 (idx 2; state 2 enters at gate2 regardless). If
    //   params[0x230] == 0 -> sleep tail. Else send -3 to params[0x230],
    //   gate3 (idx 3; state 3 enters at gate3), then params[0x230] node
    //   _86B4B0(0x19), its params[0xA4] = 0, _86B4B0(0x1A),
    //   its params[0xA8] = 0. Sleep tail: state = 4,
    //   SetSleepTime(-1.0f, false) (0x48F2E0). States 4/5 enter gate5
    //   (idx 5) and fall through to the sleep tail. Gates: -1 -> pop,
    //   1 -> return.
    static void Proc_5C9D30(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5C9D30\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 5)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        if (state == 0)
        {
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 3;
            }
        }
        if (state <= 1)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(1);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            if (ParamNode(node, 0x234))
            {
                SendScript(ParamNode(node, 0x234), -2, nullptr);
                if (t->HasSavedCallStack())
                {
                    const int result = t->PopFromStackAndSetCurrent(2);
                    if (result == -1)
                    {
                        t->PopFromCallstack();
                        return;
                    }
                    if (result == 1)
                        return;
                }
            }
        }
        else if (state == 2)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(2);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
        }
        if (state <= 2)
        {
            if (!ParamNode(node, 0x230))
            {
                t->SetCurrentStackState(4);
                t->SetSleepTime(-1.0f, false);
                return;
            }
            SendScript(ParamNode(node, 0x230), -3, nullptr);
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(3);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
        }
        if (state == 3)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(3);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
        }
        if (state <= 3)
        {
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 0;
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
            }
        }
        if (state >= 4)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(5);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
        }
        t->SetCurrentStackState(4);
        t->SetSleepTime(-1.0f, false);
    }

    // Native 0x5C9EC0 (saved-method target (AddLocal only), AddLocal x1):
    // jump table 0x5C9FC4, states 0..4: [0]=0x5C9EE5, [1]=0x5C9F03 gate1,
    // [2]=0x5C9F60 gate2, [3]=[4]=0x5C9F99 gate4; state >4 -> pop.
    // state 0: CurrentScriptNode = frame node; node _86B4B0(0x62);
    //   params[0x1D4] = 5; fall through to gate1 (idx 1).
    // gate1, then node _86B4B0(0x50); buf = {params[0x18C],
    //   CacheScriptNode ([0xA3B58C]) params[0x1DC]}; params[0x22C] node
    //   TriggerGlobalScript(0x5DC, buf) (0x86A340). gate2 (idx 2;
    //   state 2 enters at gate2), then sleep tail: state = 3,
    //   SetSleepTime(-1.0f, false) (0x48F2E0). States 3/4 enter gate4
    //   (idx 4; 1 -> return) and otherwise pop. Gates: -1 -> pop.
    static void Proc_5C9EC0(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5C9EC0\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 4)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        if (state == 0)
        {
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 5;
            }
        }
        if (state <= 1)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(1);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            if (node)
            {
                node->_86B4B0(0x50);
                uint32_t buf[2] = { ParamWord(node, 0x18c),
                                    ParamWord(CacheScriptNode, 0x1dc) };
                Node* const target = ParamNode(node, 0x22c);
                if (target)
                    target->TriggerGlobalScript(0x5dc, buf);
            }
        }
        if (state <= 2)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(2);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            t->SetCurrentStackState(3);
            t->SetSleepTime(-1.0f, false);
            return;
        }
        if (t->HasSavedCallStack())
        {
            const int result = t->PopFromStackAndSetCurrent(4);
            if (result == 1)
                return;
        }
        t->PopFromCallstack();
    }

    // Native 0x5C9FE0 (saved-method target (AddLocal only), AddLocal x1):
    // jump table 0x5CA6A0, states 0..15: [0]=0x5CA006, [1]=0x5CA022 gate1,
    // [2]=0x5CA056 gate2, [3]=0x5CA087 gate3, [4]=[5]=0x5CA101 gate5,
    // [6]=0x5CA132 gate6, [7]=0x5CA1D1 gate7, [8]=0x5CA3BE gate8,
    // [9]=0x5CA3EF gate9, [10]=0x5CA44A gate10, [11]=0x5CA63C gate11,
    // [12]=[13]=0x5CA184 gate13, [14]=[15]=0x5CA676 gate15; state >15
    // -> pop. No AdjustStackSize in any state.
    // state 0: CurrentScriptNode = frame node; node _86B4B0(0x62);
    //   params[0x1D4] = 6; fall through to gate1 (idx 1).
    // gate1, then params[0x22C] node TriggerGlobalScript(0x93, nullptr)
    //   (0x86A340); gate2 (idx 2; state 2 enters at gate2), then
    //   params[0x230] send -5 (0x869E60); gate3 (idx 3; state 3 enters
    //   at gate3), then: parent params[0x14] == 8 and params[0x230]
    //   node != 0 -> frame-wait tail state 4 ([thread+0x30] = frame+1,
    //   bit 0x10000000 selects Scene::TotalFrames). Otherwise
    //   fall through to the parent-params[0x14] check below.
    // States 4/5 enter gate5 (idx 5); params[0x230] send -72; gate6
    //   (idx 6; state 6 enters at gate6). Parent check: parent
    //   params[0x14] == 4 -> poll loop below; else sleep tail:
    //   state = 14, SetSleepTime(-1.0f, false) (0x48F2E0).
    // Poll loop (states 12/13 enter gate13 (idx 13) first; state 7
    //   enters at gate7): v = property 0x15 (0x869E80
    //   GetEntityPropertyValue thunk) on parent params[0x24] node;
    //   v != 0 -> node TriggerGlobalScript(0x2FA, nullptr) (0x86A340),
    //   gate7 (idx 7), and loop while its result is neither -1 nor 1
    //   (no saved callstack also loops). v == 0 -> distance block.
    // Distance block: node _86B4B0(5); params[0x38] = 360.0f
    //   ([0x9BF1F0]). posA = worldpos(parent) (0x88CA80), posB =
    //   worldpos(CommonScriptNode params[0x84] node); distSq =
    //   (posA - posB) squared length. params[0x228] != 0 branch:
    //   distSq <= params[0x224] (float, comiss/jbe) ->
    //   node _86B4B0(0x75), params[0x228] = 0, sleep tail. Else
    //   params[0x22C] TriggerGlobalScript(0x93, nullptr); gate8
    //   (idx 8; state 8 enters at gate8); params[0x230] send -5;
    //   gate9 (idx 9; state 9 enters at gate9); node _86B4B0(0x73),
    //   params[0x220] = 0, _86B4B0(0x75), params[0x228] = 0,
    //   StoreMethodInformation(Proc_5C9FE0, -1, &Proc_5C9FE0, node,
    //   nullptr) (0x48CDF0); gate10 (idx 10; state 10 enters at
    //   gate10). params[0x228] == 0 branch: params[0x224] < distSq
    //   (comiss/jb) -> sleep tail; else node _86B4B0(0x73),
    //   params[0x220] = 1, node TriggerGlobalScript(0x5DE, nullptr);
    //   gate11 (idx 11; state 11 enters at gate11). Sleep tail:
    //   state = 12, SetSleepTime(0.2f, false) (0x48F2E0). States 14/15
    //   enter gate15 (idx 15; no saved callstack -> pop, result 1 ->
    //   return, otherwise pop). Gates: -1 -> pop, 1 -> return.
    static void Proc_5C9FE0(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5C9FE0\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 15)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                t->PopFromCallstack();
                return false;
            }
            return result != 1;
        };
        auto sleepTail = [&]() {
            t->SetCurrentStackState(12);
            t->SetSleepTime(0.2f, false);
        };
        auto distSqParentCommon = [&]() -> float {
            uint32_t posA[3] = { 0, 0, 0 };
            WorldPos3(node ? node->m_Parent : nullptr, posA);
            uint32_t posB[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(CommonScriptNode, 0x84), posB);
            float d[3];
            for (int i = 0; i < 3; ++i)
                d[i] = *reinterpret_cast<float*>(&posA[i]) - *reinterpret_cast<float*>(&posB[i]);
            return d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
        };
        if (state >= 14)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(15);
                if (result == 1)
                    return;
            }
            t->PopFromCallstack();
            return;
        }
        if (state == 11)
        {
            if (!gate(11))
                return;
            sleepTail();
            return;
        }
        if (state >= 8 && state <= 10)
        {
            if (state == 8 && !gate(8))
                return;
            if (state <= 8)
                SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (state <= 9 && !gate(9))
                return;
            if (state <= 9)
            {
                if (node)
                {
                    node->_86B4B0(0x73);
                    if (node->m_Parameters)
                        node->m_Parameters[0x220 / 4] = 0;
                    node->_86B4B0(0x75);
                    if (node->m_Parameters)
                        node->m_Parameters[0x228 / 4] = 0;
                }
                t->StoreMethodInformation(&Proc_5C9FE0, -1, &Proc_5C9FE0, node, nullptr);
            }
            if (!gate(10))
                return;
            sleepTail();
            return;
        }
        bool enterPoll = false;
        if (state == 0)
        {
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 6;
            }
        }
        bool toParentCheck = false;
        if (state <= 3)
        {
            if (state <= 1)
            {
                if (!gate(1))
                    return;
                Node* const target = ParamNode(node, 0x22c);
                if (target)
                    target->TriggerGlobalScript(0x93, nullptr);
            }
            if (state <= 2)
            {
                if (!gate(2))
                    return;
                SendScript(ParamNode(node, 0x230), -5, nullptr);
            }
            if (!gate(3))
                return;
            if (node && ParentParamWord(node, 0x14) == 8 && ParamNode(node, 0x230))
            {
                t->SetCurrentStackState(4);
                t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
                return;
            }
            toParentCheck = true;
        }
        if (state >= 4 && state <= 6)
        {
            if (state <= 5)
            {
                if (!gate(5))
                    return;
                SendScript(ParamNode(node, 0x230), -72, nullptr);
            }
            if (!gate(6))
                return;
            toParentCheck = true;
        }
        if (toParentCheck)
        {
            if (!(node && ParentParamWord(node, 0x14) == 4))
            {
                t->SetCurrentStackState(14);
                t->SetSleepTime(-1.0f, false);
                return;
            }
            enterPoll = true;
        }
        if (state == 12 || state == 13)
        {
            if (!gate(13))
                return;
            enterPoll = true;
        }
        if (state == 7)
        {
            if (!gate(7))
                return;
            enterPoll = true;
        }
        if (!enterPoll)
            return;
        while (true)
        {
            Node* const parent = node ? node->m_Parent : nullptr;
            Node* const target = ParamNode(parent, 0x24);
            int v = 0;
            if (target && target->m_ScriptEntity && target->m_ScriptEntity->Script)
                target->m_ScriptEntity->Script->GetEntityPropertyValue(target, 0x15, &v);
            if (v == 0)
                break;
            if (node)
                node->TriggerGlobalScript(0x2fa, nullptr);
            if (!gate(7))
                return;
        }
        if (node)
        {
            node->_86B4B0(5);
            if (node->m_Parameters)
                *reinterpret_cast<float*>(&node->m_Parameters[0x38 / 4]) = 360.0f;
        }
        const float distSq = distSqParentCommon();
        if (node && ParamWord(node, 0x228) != 0)
        {
            if (!(distSq > ParamFloat(node, 0x224)))
            {
                if (node)
                {
                    node->_86B4B0(0x75);
                    if (node->m_Parameters)
                        node->m_Parameters[0x228 / 4] = 0;
                }
                sleepTail();
                return;
            }
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
            if (!gate(8))
                return;
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!gate(9))
                return;
            if (node)
            {
                node->_86B4B0(0x73);
                if (node->m_Parameters)
                    node->m_Parameters[0x220 / 4] = 0;
                node->_86B4B0(0x75);
                if (node->m_Parameters)
                    node->m_Parameters[0x228 / 4] = 0;
            }
            t->StoreMethodInformation(&Proc_5C9FE0, -1, &Proc_5C9FE0, node, nullptr);
            if (!gate(10))
                return;
            sleepTail();
            return;
        }
        if (ParamFloat(node, 0x224) < distSq)
        {
            sleepTail();
            return;
        }
        if (node)
        {
            node->_86B4B0(0x73);
            if (node->m_Parameters)
                node->m_Parameters[0x220 / 4] = 1;
            node->TriggerGlobalScript(0x5de, nullptr);
        }
        if (!gate(11))
            return;
        sleepTail();
    }

    // Native 0x5CA6E0 (registered handler, AddLocal x1): jump table
    // 0x5CA824, states 0..5: [0]=0x5CA702, [1]=0x5CA71C gate1,
    // [2]=0x5CA750 gate2, [3]=0x5CA7C5 gate3, [4]=[5]=0x5CA7E3 gate5;
    // state >5 -> pop.
    // state 0: CurrentScriptNode = frame node; node _86B4B0(0x62);
    //   params[0x1D4] = 0xC; fall through to gate1 (idx 1).
    // gate1, then params[0x22C] node TriggerGlobalScript(0x93, nullptr)
    //   (0x86A340); gate2 (idx 2; state 2 enters at gate2), then:
    //   v = params[0x234] node params[0x40]; params[0x230] node
    //   _86B4B0(0x1A), its params[0xA8] = v, _86B4B0(0x19), its
    //   params[0xA4] = 0, params[0x230] send -5 (0x869E60); gate3
    //   (idx 3; state 3 enters at gate3). Sleep tail: state = 4,
    //   SetSleepTime(-1.0f, false) (0x48F2E0). States 4/5 enter gate5
    //   (idx 5) and fall through to the sleep tail. Gates: -1 -> pop,
    //   1 -> return.
    static void Proc_5CA6E0(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CA6E0\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 5)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        if (state == 0)
        {
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0xc;
            }
        }
        if (state <= 1)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(1);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
        }
        if (state <= 2)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(2);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            const uint32_t v = ParamWord(ParamNode(node, 0x234), 0x40);
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = v;
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 0;
                SendScript(dst, -5, nullptr);
            }
        }
        if (state <= 3)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(3);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
        }
        if (state >= 4)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(5);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
        }
        t->SetCurrentStackState(4);
        t->SetSleepTime(-1.0f, false);
    }

    // Native 0x5CA840 (registered handler, AddLocal x1): jump table
    // 0x5CA970, states 0..5: [0]=0x5CA863, [1]=0x5CA87F gate1,
    // [2]=0x5CA8B0 gate2, [3]=0x5CA90D gate3, [4]=[5]=0x5CA92C gate5;
    // state >5 -> pop.
    // state 0: CurrentScriptNode = frame node; node _86B4B0(0x62);
    //   params[0x1D4] = 0x13; fall through to gate1 (idx 1).
    // gate1, then params[0x230] send -5 (0x869E60); gate2 (idx 2;
    //   state 2 enters at gate2), then: v = params[0x234] node
    //   params[0x8]; params[0x230] node _86B4B0(0x1A), its
    //   params[0xA8] = v; parent ([node+0x40]) send -14 with buf = {0}
    //   (0x869E60); gate3 (idx 3; state 3 enters at gate3). Sleep tail:
    //   state = 4, SetSleepTime(-1.0f, false) (0x48F2E0). States 4/5
    //   enter gate5 (idx 5) and fall through to the sleep tail.
    // Gates: -1 -> pop, 1 -> return.
    static void Proc_5CA840(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CA840\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 5)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        if (state == 0)
        {
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0x13;
            }
        }
        if (state <= 1)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(1);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            SendScript(ParamNode(node, 0x230), -5, nullptr);
        }
        if (state <= 2)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(2);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            const uint32_t v = ParamWord(ParamNode(node, 0x234), 0x8);
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = v;
            }
            uint32_t buf[1] = { 0 };
            Node* const parent = node ? node->m_Parent : nullptr;
            SendScript(parent, -14, buf);
        }
        if (state <= 3)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(3);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
        }
        if (state >= 4)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(5);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
        }
        t->SetCurrentStackState(4);
        t->SetSleepTime(-1.0f, false);
    }

    // Port-side helper for Proc_5CAA40's cross-thread wake: native
    // clears bits 26/27 (Suspended/MarkedForSuspend) of the flags word
    // at [thread+0x34] on another node's ScriptThread. No public
    // accessor exposes those bits and the port object layout differs
    // from the native offsets, so locate the flags byte via offsetof
    // on a derived probe (byte bit2=Suspended, bit3=MarkedForSuspend,
    // matching native word bits 26/27 in both layout variants).
    static void ClearOtherThreadSuspendFlags(ScriptThread* other)
    {
        struct FlagsProbe : ScriptThread
        {
            static size_t FlagsOffset()
            {
                return offsetof(FlagsProbe, m_ThreadFlags);
            }
        };
        unsigned char& flags = *reinterpret_cast<unsigned char*>(
            reinterpret_cast<char*>(other) + FlagsProbe::FlagsOffset());
        flags &= (unsigned char)~0x0C;
    }

    // Native 0x5CAA40 (registered handler, AddLocal x1): jump table
    // 0x5CACBC, states 0..8: [0]=0x5CAA65, [1]=0x5CAA81 gate1,
    // [2]=0x5CAAD5 gate2, [3]=0x5CAB3B gate3, [4]=[5]=0x5CAB87 gate5,
    // [6]=0x5CABE9 gate6, [7]=[8]=0x5CAC0A gate8; state >8 -> pop.
    // state 0: CurrentScriptNode = frame node; node _86B4B0(0x62);
    //   params[0x1D4] = 2; fall through to gate1 (idx 1). No
    //   AdjustStackSize. gate1, then: clear Suspended/MarkedForSuspend
    //   ([other+0x34] &= 0xF3FFFFFF) on the ScriptThread at
    //   params[0x234] node m_ScriptData+4 (when present), and
    //   params[0x234] send -2 (0x869E60); gate2 (idx 2; state 2 enters
    //   at gate2), then the params[0x230] journal block (_86B4B0(0x19),
    //   params[0xA4]=0, _86B4B0(0x1A), params[0xA8]=0, send -3);
    //   gate3 (idx 3; state 3 enters at gate3), then frame-wait tail:
    //   state = 4, [thread+0x30] = frame+1. States 4/5 enter gate5
    //   (idx 5) and repeat the journal block; gate6 (idx 6; state 6
    //   enters at gate6) and states 7/8 (gate8, idx 8) fall through to
    //   the timer tail: if params[0x264] (float) > 0.0f: node
    //   _86B4B0(0x84), params[0x264] -= Scene::TimePassed ([0xA3DCC4]),
    //   journaled again and clamped to 0.0f when negative. Final tail:
    //   state = 7, frame-wait. Gates: -1 -> pop, 1 -> return.
    static void Proc_5CAA40(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CAA40\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 8)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        if (state == 0)
        {
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 2;
            }
        }
        auto journal230 = [&]() {
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 0;
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
                SendScript(dst, -3, nullptr);
            }
        };
        if (state <= 1)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(1);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            Node* const p234 = ParamNode(node, 0x234);
            EntityScriptData* const scriptData = p234 ? p234->m_ScriptData : nullptr;
            ScriptThread* const other = scriptData ? scriptData->m_ScriptThread : nullptr;
            if (other)
                ClearOtherThreadSuspendFlags(other);
            SendScript(p234, -2, nullptr);
        }
        if (state <= 2)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(2);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            journal230();
        }
        if (state <= 3)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(3);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            t->SetCurrentStackState(4);
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
            return;
        }
        if (state <= 5)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(5);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            journal230();
        }
        if (state <= 6)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(6);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
        }
        else
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(8);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
        }
        float f = ParamFloat(node, 0x264);
        if (f > 0.0f)
        {
            if (node)
                node->_86B4B0(0x84);
            f -= Scene::TimePassed;
            if (node && node->m_Parameters)
                node->m_Parameters[0x264 / 4] = *reinterpret_cast<uint32_t*>(&f);
            if (f < 0.0f)
            {
                if (node)
                    node->_86B4B0(0x84);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x264 / 4] = 0;
            }
        }
        t->SetCurrentStackState(7);
        t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
    }

    // Native 0x5CB960 (registered handler, AddLocal x10): jump table
    // 0x5CCACC, states 0..15: [0]=0x5CB993 init, [1]=0x5CB9D0 gate1,
    // [2]=0x5CBBA2 gate2, [3]=0x5CBCA8 gate3, [4]=0x5CBE66 gate4,
    // [5]=[6]=0x5CBC46 gate6, [7]=0x5CC0E0 gate7 (xorps xmm2 entry),
    // [8]=0x5CC2EC gate8 (je slot10=1 tail else push 8 jmp shared gate
    // 0x5CC8F0), [9]=0x5CC4C7 gate9 (xorps xmm0 entry), [10]=0x5CC81C
    // gate10, [11]=0x5CC8E7 gate11 (je slot10=1 tail else shared gate),
    // [12]=0x5CC971 gate12 (xor esi,esi entry), [13]=0x5CCA35 gate13,
    // [14]=[15]=0x5CBF33 gate15; state >15 -> pop.
    // Slots (AdjustStackSize(0xE) in state 0): 0 flag, 1 timer float,
    // 2 float (25.0f), 3 float (9.0f), 4..6 vec, 7 distSq, 8 prevDistSq,
    // 9 flag, 10 flag, 11..13 vec.
    // state 0: AdjustStackSize(0xE) (0x48E6A0); CurrentScriptNode =
    //   frame node; node _86B4B0(0x62); params[0x1D4] = 0x1F;
    //   fall through to gate1 (idx 1).
    // gate1, then slot1 = 0.0f, slot2 = 25.0f ([0x9BDF00]), slot3 =
    //   9.0f ([0x9BF0C8]), slot9 = slot10 = 0, slot0 = 1; slots 4..6 =
    //   worldpos(CommonScriptNode params[0x84] node) (0x88CA80) -
    //   worldpos(parent) (0x88CA80) (first call minus second).
    // gate2 (idx 2; state 2 enters at gate2): slot7 = slot8 =
    //   ((slot6*slot6 + slot5*slot5) + slot4*slot4) (SSE order).
    // Slot9 check (states 5/6 enter at gate6 (idx 6) first): slot9 != 0
    //   -> main block below; else CacheScriptNode params[0x27C] node
    //   send -6 (0x869E60) with buf = {parent, Common params[0x84]};
    //   gate3 (idx 3; state 3 enters at gate3). That node's
    //   params[0x34] == 0 -> sleep tail state 5, SetSleepTime(0.2f,
    //   false) (0x48F2E0, bits 0x3E4CCCCD). Else slots 4..6 recomputed
    //   as above; gate4 (idx 4; state 4 enters at gate4): slot7 =
    //   ((slot4*slot4 + slot6*slot6) + slot5*slot5); slot7 > 16.0f
    //   ([0x9BF7E8]; comiss/jbe incl. unordered to sleep) -> slot9 = 1;
    //   sleep tail state 5. States 14/15 enter gate15 (idx 15) -> main.
    // Main block (0x5CBF55): slot0 == 0 -> timer: slot1 +=
    //   Scene::TimePassed ([0xA3DCC4]); slot1 >= 0.5f ([0x9B37C8];
    //   comiss/jb incl. unordered otherwise) -> slot0 = 1, slot10 = 0;
    //   frame-wait tail state 14. Else slots 4..6 recomputed; jmp gate7.
    // gate7 (idx 7; state 7 enters at gate7): slot8 = slot7; slot7 =
    //   ((slot4*slot4 + slot6*slot6) + slot5*slot5). !(slot7 > slot2)
    //   (comiss/jbe incl. unordered) -> slot3 block: !(slot3 > slot7)
    //   -> slot10 block below, else params[0x230] journal block
    //   (_86B4B0(0x19), params[0xA4] = 0, _86B4B0(0x1A), params[0xA8] = 0),
    //   slots 4..6 recomputed, gate9 norm block (see below).
    //   Else !(slot7 <= slot2 * 4.0f ([0x9B355C])) and slot8 > slot7
    //   (comiss/jbe incl. unordered) -> params[0x230] block:
    //   _86B4B0(0x19)/params[0xA4] = 0, _86B4B0(0x1A)/params[0xA8] =
    //   Common params[0x84] node, _86B4B0(0x1C)/params[0xB8] = 0,
    //   _86B4B0(0x1D)/params[0xBC] = 0. Otherwise (slot7 <= slot2*4 or
    //   !(slot8 > slot7)): same journals with params[0xA8] = 0,
    //   params[0xB8] = 1, params[0xBC] = Common params[0x84].
    //   Slot10 tail: slot10 != 0 -> frame-wait tail state 14; else
    //   params[0x230] send -4; gate8 (idx 8; state 8 enters at gate8);
    //   slot10 = 1; frame-wait tail.
    // Slot10 block (0x5CC915): slot10 == 0 -> convert block below.
    //   Else slot10 = 0; params[0x230] _86B4B0(0x1C)/params[0xB8] = 0,
    //   _86B4B0(0x1D)/params[0xBC] = 0, send -5; gate12 (idx 12; state
    //   12 enters at gate12 with esi = 0); params[0x230] _86B4B0(0x1A)/
    //   params[0xA8] = 0, _86B4B0(0x19)/params[0xA4] = 1; convert block.
    // Gate9 norm block (states 9/10 paths): gate9 (idx 9), then vec =
    //   slots 4..6, sq = ((v0*v0 + v2*v2) + v1*v1); sq != 0.0f
    //   (ucomiss/lahf/test 0x44/jnp: equal only skips) -> vec = vec *
    //   (1.0f [0x9B33EC] / sqrt(sq)) in the x87; slots 4..6 = vec.
    //   slots 11..13 = worldpos(Common params[0x84]) - vec * 4.0f
    //   ([0x9B355C]). gate10 (idx 10); params[0x230] _86B4B0(0x1D)/
    //   params[0xBC] = 0, _86B4B0(0x1E)/params[0xC0..0xC8] = slots 11..13,
    //   _86B4B0(0x1C)/params[0xB8] = 1; slot10 != 0 -> frame tail, else
    //   params[0x230] send -4; gate11 (idx 11; state 11 enters at
    //   gate11); slot10 = 1; frame tail.
    // Convert block (0x5CC9D2; state 13 enters at gate13 after it):
    //   out = Common params[0x84] node ConvertToWorldSpace (0x88C900
    //   wrapper -> 0x88BDE0, in = {0.0f, 0.0f, 4.0f ([0x9B355C])});
    //   params[0x230] _86B4B0(0x1B), params[0xAC..0xB4] = out xyz;
    //   gate13 (idx 13). Frame-wait tails: state = 14,
    //   [thread+0x30] = frame+1. Gates: -1 -> pop, 1 -> return.
    static void Proc_5CB960(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CB960\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 15)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        Node* const parent = node ? node->m_Parent : nullptr;
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                t->PopFromCallstack();
                return false;
            }
            return result != 1;
        };
        auto slotFloat = [&](int i) -> float& {
            return *reinterpret_cast<float*>(&t->CurrentLocalSlot(i));
        };
        auto frameTail = [&]() {
            t->SetCurrentStackState(14);
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
        };
        auto sleepTail = [&]() {
            t->SetCurrentStackState(5);
            t->SetSleepTime(0.2f, false);
        };
        auto diffCalc = [&]() {
            uint32_t posA[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(CommonScriptNode, 0x84), posA);
            uint32_t posB[3] = { 0, 0, 0 };
            WorldPos3(parent, posB);
            for (int i = 0; i < 3; ++i)
                slotFloat(4 + i) = *reinterpret_cast<float*>(&posA[i]) - *reinterpret_cast<float*>(&posB[i]);
        };
        auto distSqGate2 = [&]() -> float {
            const float v0 = slotFloat(4), v1 = slotFloat(5), v2 = slotFloat(6);
            return v2 * v2 + v1 * v1 + v0 * v0;
        };
        auto distSqNormOrder = [&]() -> float {
            const float v0 = slotFloat(4), v1 = slotFloat(5), v2 = slotFloat(6);
            return v0 * v0 + v2 * v2 + v1 * v1;
        };
        auto convertBlock = [&]() {
            Node* const target = ParamNode(CommonScriptNode, 0x84);
            Vector4f inPos(0.0f, 0.0f, 4.0f, 0.0f);
            Vector4f outPos;
            if (target)
                target->ConvertToWorldSpace(outPos, inPos);
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1b);
                if (dst->m_Parameters)
                {
                    dst->m_Parameters[0xac / 4] = *reinterpret_cast<uint32_t*>(&outPos.x);
                    dst->m_Parameters[0xb0 / 4] = *reinterpret_cast<uint32_t*>(&outPos.y);
                    dst->m_Parameters[0xb4 / 4] = *reinterpret_cast<uint32_t*>(&outPos.z);
                }
            }
            if (!gate(13))
                return;
            frameTail();
        };
        auto gate10Tail = [&]() -> bool {
            if (!gate(10))
                return false;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1d);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xbc / 4] = 0;
                dst->_86B4B0(0x1e);
                if (dst->m_Parameters)
                    for (int i = 0; i < 3; ++i)
                        dst->m_Parameters[(0xc0 / 4) + i] = (uint32_t)t->CurrentLocalSlot(11 + i);
                dst->_86B4B0(0x1c);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xb8 / 4] = 1;
            }
            if (t->CurrentLocalSlot(10) != 0)
            {
                frameTail();
                return true;
            }
            SendScript(ParamNode(node, 0x230), -4, nullptr);
            if (!gate(11))
                return false;
            t->CurrentLocalSlot(10) = 1;
            frameTail();
            return true;
        };
        auto normBlock = [&]() -> bool {
            if (!gate(9))
                return false;
            float vec[3] = { slotFloat(4), slotFloat(5), slotFloat(6) };
            const float sq = vec[0] * vec[0] + vec[2] * vec[2] + vec[1] * vec[1];
            if (sq != 0.0f)
            {
                const double d0 = vec[0], d1 = vec[1], d2 = vec[2];
                const double sqd = d0 * d0 + d2 * d2 + d1 * d1;
                const double inv = 1.0 / std::sqrt(sqd);
                vec[0] = (float)(d0 * inv);
                vec[1] = (float)(d1 * inv);
                vec[2] = (float)(d2 * inv);
            }
            for (int i = 0; i < 3; ++i)
                slotFloat(4 + i) = vec[i];
            uint32_t posC[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(CommonScriptNode, 0x84), posC);
            for (int i = 0; i < 3; ++i)
                slotFloat(11 + i) = *reinterpret_cast<float*>(&posC[i]) - vec[i] * 4.0f;
            return gate10Tail();
        };
        auto gate7Block = [&]() -> bool {
            if (!gate(7))
                return false;
            t->CurrentLocalSlot(8) = t->CurrentLocalSlot(7);
            const float distSq = distSqNormOrder();
            slotFloat(7) = distSq;
            if (!(distSq > slotFloat(2)))
            {
                if (!(slotFloat(3) > distSq))
                {
                    if (t->CurrentLocalSlot(10) == 0)
                    {
                        convertBlock();
                        return true;
                    }
                    t->CurrentLocalSlot(10) = 0;
                    Node* const dst = ParamNode(node, 0x230);
                    if (dst)
                    {
                        dst->_86B4B0(0x1c);
                        if (dst->m_Parameters)
                            dst->m_Parameters[0xb8 / 4] = 0;
                        dst->_86B4B0(0x1d);
                        if (dst->m_Parameters)
                            dst->m_Parameters[0xbc / 4] = 0;
                    }
                    SendScript(dst, -5, nullptr);
                    if (!gate(12))
                        return false;
                    if (dst)
                    {
                        dst->_86B4B0(0x1a);
                        if (dst->m_Parameters)
                            dst->m_Parameters[0xa8 / 4] = 0;
                        dst->_86B4B0(0x19);
                        if (dst->m_Parameters)
                            dst->m_Parameters[0xa4 / 4] = 1;
                    }
                    convertBlock();
                    return true;
                }
                Node* const dst = ParamNode(node, 0x230);
                if (dst)
                {
                    dst->_86B4B0(0x19);
                    if (dst->m_Parameters)
                        dst->m_Parameters[0xa4 / 4] = 0;
                    dst->_86B4B0(0x1a);
                    if (dst->m_Parameters)
                        dst->m_Parameters[0xa8 / 4] = 0;
                }
                diffCalc();
                return normBlock();
            }
            const bool farBlock = (distSq > slotFloat(2) * 4.0f) && (slotFloat(8) > distSq);
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 0;
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = farBlock ? ParamWord(CommonScriptNode, 0x84) : 0;
                dst->_86B4B0(0x1c);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xb8 / 4] = farBlock ? 0 : 1;
                dst->_86B4B0(0x1d);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xbc / 4] = farBlock ? 0 : ParamWord(CommonScriptNode, 0x84);
            }
            if (t->CurrentLocalSlot(10) != 0)
            {
                frameTail();
                return true;
            }
            SendScript(dst, -4, nullptr);
            if (!gate(8))
                return false;
            t->CurrentLocalSlot(10) = 1;
            frameTail();
            return true;
        };
        auto mainBlock = [&]() {
            if (t->CurrentLocalSlot(0) == 0)
            {
                slotFloat(1) = slotFloat(1) + Scene::TimePassed;
                if (slotFloat(1) >= 0.5f)
                {
                    t->CurrentLocalSlot(0) = 1;
                    t->CurrentLocalSlot(10) = 0;
                }
                frameTail();
                return;
            }
            diffCalc();
            gate7Block();
        };
        auto gate4Block = [&]() -> bool {
            if (!gate(4))
                return false;
            const float distSq = distSqNormOrder();
            slotFloat(7) = distSq;
            if (distSq > 16.0f)
                t->CurrentLocalSlot(9) = 1;
            sleepTail();
            return true;
        };
        auto gate3Block = [&]() -> bool {
            if (!gate(3))
                return false;
            if (ParamWord(ParamNode(CacheScriptNode, 0x27c), 0x34) == 0)
            {
                sleepTail();
                return true;
            }
            diffCalc();
            return gate4Block();
        };
        auto slot9Check = [&]() -> bool {
            if (t->CurrentLocalSlot(9) != 0)
            {
                mainBlock();
                return true;
            }
            uint32_t buf[2] = { (uint32_t)(uintptr_t)parent, ParamWord(CommonScriptNode, 0x84) };
            SendScript(ParamNode(CacheScriptNode, 0x27c), -6, buf);
            return gate3Block();
        };
        if (state >= 14)
        {
            if (!gate(15))
                return;
            mainBlock();
            return;
        }
        if (state == 13)
        {
            convertBlock();
            return;
        }
        if (state == 12)
        {
            if (!gate(12))
                return;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 1;
            }
            convertBlock();
            return;
        }
        if (state == 11)
        {
            if (!gate(11))
                return;
            t->CurrentLocalSlot(10) = 1;
            frameTail();
            return;
        }
        if (state == 10)
        {
            gate10Tail();
            return;
        }
        if (state == 9)
        {
            normBlock();
            return;
        }
        if (state == 8)
        {
            if (!gate(8))
                return;
            t->CurrentLocalSlot(10) = 1;
            frameTail();
            return;
        }
        if (state == 7)
        {
            gate7Block();
            return;
        }
        if (state == 4)
        {
            gate4Block();
            return;
        }
        if (state == 3)
        {
            gate3Block();
            return;
        }
        if (state == 5 || state == 6)
        {
            if (!gate(6))
                return;
            slot9Check();
            return;
        }
        if (state == 0)
        {
            t->AdjustStackSize(0xe);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0x1f;
            }
        }
        if (state <= 1)
        {
            if (!gate(1))
                return;
            slotFloat(1) = 0.0f;
            slotFloat(2) = 25.0f;
            slotFloat(3) = 9.0f;
            t->CurrentLocalSlot(9) = 0;
            t->CurrentLocalSlot(10) = 0;
            t->CurrentLocalSlot(0) = 1;
            diffCalc();
        }
        if (!gate(2))
            return;
        {
            const float distSq = distSqGate2();
            slotFloat(7) = distSq;
            slotFloat(8) = distSq;
        }
        slot9Check();
    }

    // Native 0x5CCC60 (registered handler, AddLocal x1): jump table
    // 0x5CCF0C, states 0..10: [0]=0x5CCC94, [1]=0x5CCCCD gate1,
    // [2]=0x5CCD74 gate2, [3]=0x5CCDA5 gate3, [4]=[5]=0x5CCDD8 gate5,
    // [6]=[7]=0x5CCE35 gate7, [8]=[9]=0x5CCEA6 gate9,
    // [10]=0x5CCEDC gate10; state >10 -> pop.
    // state 0: AdjustStackSize(1) (0x48E6A0); CurrentScriptNode =
    //   frame node; node _86B4B0(0x62); params[0x1D4] = 0x1E;
    //   fall through to gate1 (idx 1).
    // gate1, then: rf = Rand_number (0x484FA0 on tBuiltin [0xA3B578]);
    //   slot0 = (0.5f ([0x9B37C8]) > rf) ? 1 : 0 (comiss/jbe). If the
    //   params[0xD0] node's params[0x94] has bit 22 or 23 set, slot0=1;
    //   when neither holds and the rand flag is 0 -> frame-wait tail
    //   state 8. Otherwise: buf = {parent node}; the node at
    //   CacheScriptNode ([0xA3B58C]) params[0x254] -> its params[0x3C]
    //   node send -66 (0x869E60, args=&buf); gate2 (idx 2; state 2
    //   enters at gate2), then params[0x230] send -77; gate3 (idx 3;
    //   state 3 enters at gate3), then: params[0x230] node
    //   params[0x108] != 0 -> check32 below, else check23. States 4/5
    //   enter gate5 (idx 5) -> check23; states 6/7 enter gate7 (idx 7)
    //   -> check32. check23: params[0x230] node params[0x6C] == 0x23 ->
    //   frame-wait tail state 4, else state 8. check32: == 0x32 ->
    //   frame-wait tail state 6, else state 8. Frame-wait tails:
    //   [thread+0x30] = frame+1. States 8/9 enter gate9 (idx 9), then
    //   StoreMethodInformation(Proc_5CCC60, -1, &Proc_5DE530, node,
    //   nullptr) (0x48CDF0); gate10 (idx 10; state 10 enters at gate10)
    //   and otherwise pop. Gates: -1 -> pop, 1 -> return.
    static void Proc_5CCC60(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CCC60\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 10)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        if (state == 0)
        {
            t->AdjustStackSize(1);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0x1e;
            }
        }
        auto frameWaitTail = [&](int tailState) {
            t->SetCurrentStackState(tailState);
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
        };
        auto check23Tail = [&]() {
            if (ParamWord(ParamNode(node, 0x230), 0x6c) == 0x23)
                frameWaitTail(4);
            else
                frameWaitTail(8);
        };
        auto check32Tail = [&]() {
            if (ParamWord(ParamNode(node, 0x230), 0x6c) == 0x32)
                frameWaitTail(6);
            else
                frameWaitTail(8);
        };
        if (state <= 1)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(1);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            const uint32_t flag = (0.5f > rf) ? 1 : 0;
            t->CurrentLocalSlot(0) = (int)flag;
            bool send66 = false;
            Node* const pD0 = ParamNode(node, 0xd0);
            if (pD0)
            {
                const uint32_t w = ParamWord(pD0, 0x94);
                if (((w >> 0x16) & 1) || ((w >> 0x17) & 1))
                {
                    t->CurrentLocalSlot(0) = 1;
                    send66 = true;
                }
            }
            if (!send66 && flag == 0)
            {
                frameWaitTail(8);
                return;
            }
            uint32_t buf = (uint32_t)(uintptr_t)(node ? node->m_Parent : nullptr);
            Node* const cacheChild = ParamNode(CacheScriptNode, 0x254);
            Node* const target = (Node*)(uintptr_t)ParamWord(cacheChild, 0x3c);
            SendScript(target, -66, &buf);
        }
        if (state <= 2)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(2);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            SendScript(ParamNode(node, 0x230), -77, nullptr);
        }
        if (state <= 3)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(3);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            if (ParamWord(ParamNode(node, 0x230), 0x108) != 0)
                check32Tail();
            else
                check23Tail();
            return;
        }
        if (state <= 5)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(5);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            check23Tail();
            return;
        }
        if (state <= 7)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(7);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            check32Tail();
            return;
        }
        if (state <= 9)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(9);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            t->StoreMethodInformation(&Proc_5CCC60, -1, &Proc_5DE530, node, nullptr);
        }
        if (t->HasSavedCallStack())
        {
            const int result = t->PopFromStackAndSetCurrent(10);
            if (result == -1)
            {
                t->PopFromCallstack();
                return;
            }
            if (result == 1)
                return;
        }
        t->PopFromCallstack();
    }

    // Native 0x5CCF40 (registered handler, AddLocal x2): jump table
    // 0x5CD0B4, states 0..4: [0]=0x5CCF74, [1]=0x5CCFAD gate1,
    // [2]=0x5CD067 gate2, [3]=[4]=0x5CCFED gate4; state >4 -> pop.
    // Local slot 0 (at CurrentLocalOffset+0) is a float flag; slot 1
    // is the deadline. state 0: AdjustStackSize(2) (0x48E6A0);
    //   CurrentScriptNode = frame node; node _86B4B0(0x62);
    //   params[0x1D4] = 0xE; fall through to gate1 (idx 1).
    // gate1, then: slot1 = GetSceneTime() (0x48CD00) -
    //   (int)(params[0xCC] float * -1000.0f ([0x9BDD70]; cvttss2si).
    //   Compare block (also entered from states 3/4 via gate4):
    //   slot1 (unsigned) > GetSceneTime() -> timer block, else
    //   slot0 = 0.0f and pop. Timer block: when params[0x234] node's
    //   params[0x8] != 0 and 64.0f ([0x9BF250]) > that node's
    //   params[0x10] (float; comiss/jbe): slot0 = 0.0f;
    //   StoreMethodInformation(Proc_5CCF40, -1, nullptr, node, nullptr)
    //   (0x48CDF0); gate2 (idx 2; state 2 enters at gate2). Frame-wait
    //   tail: state = 3, [thread+0x30] = frame+1. Gates: -1 -> pop,
    //   1 -> return.
    static void Proc_5CCF40(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CCF40\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 4)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        if (state == 0)
        {
            t->AdjustStackSize(2);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0xe;
            }
        }
        bool doCompare = false;
        if (state <= 1)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(1);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            const float f = ParamFloat(node, 0xcc);
            t->CurrentLocalSlot(1) = (int)t->GetSceneTime() - (int)(f * -1000.0f);
            doCompare = true;
        }
        else if (state == 2)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(2);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            t->SetCurrentStackState(3);
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
            return;
        }
        else
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(4);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            doCompare = true;
        }
        if (doCompare)
        {
            if ((uint32_t)t->CurrentLocalSlot(1) > (uint32_t)t->GetSceneTime())
            {
                Node* const other = ParamNode(node, 0x234);
                if (other && ParamWord(other, 0x8) != 0 &&
                    64.0f > ParamFloat(other, 0x10))
                {
                    *reinterpret_cast<float*>(&t->CurrentLocalSlot(0)) = 0.0f;
                    t->StoreMethodInformation(&Proc_5CCF40, -1, nullptr, node, nullptr);
                    if (t->HasSavedCallStack())
                    {
                        const int result = t->PopFromStackAndSetCurrent(2);
                        if (result == -1)
                        {
                            t->PopFromCallstack();
                            return;
                        }
                        if (result == 1)
                            return;
                    }
                }
                t->SetCurrentStackState(3);
                t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
                return;
            }
            *reinterpret_cast<float*>(&t->CurrentLocalSlot(0)) = 0.0f;
        }
        t->PopFromCallstack();
    }

    // Native 0x5CD150 (registered handler, AddLocal x10): jump table
    // 0x5CDBF8, states 0..25: [0]=0x5CD183 init, [1]=0x5CD1C0 gate1,
    // [2]=0x5CD24D gate2, [3]=[4]=0x5CD3CB gate4, [5]=0x5CD50A,
    // [6]=0x5CD4E9, [7]=0x5CD4C8, [8]=0x5CD5B6, [9]=0x5CD5DC,
    // [10]=0x5CD5F2, [11]=0x5CD58A, [12]=0x5CD569, [13]=0x5CD548,
    // [14]=0x5CD612 (all shared-gate entries: no saved callstack ->
    // tail 0x5CD759, else push idx jmp shared gate 0x5CD61F),
    // [15]=0x5CD7AC gate15, [16]=0x5CD974 gate16 (xorps xmm0 entry),
    // [17]=0x5CDA65 gate17, [18]=0x5CDAA2 gate18, [19]=0x5CDAD3 gate19,
    // [20]=0x5CDB44 gate20, [21]=0x5CDBA9 gate21, [22]=[23]=0x5CD676
    // gate23, [24]=0x5CD6DB gate24, [25]=0x5CD737 gate25; state >25 ->
    // pop. Slots (AdjustStackSize(0xC)): 0, 1 float, 2, 3 Rand_number
    // float, 4/5/6 floats, 7 list-elem node, 8..10 vec, 11 length.
    // state 0: AdjustStackSize(0xC) (0x48E6A0); CurrentScriptNode =
    //   frame node; node _86B4B0(0x62); params[0x1D4] = 0xF;
    //   fall through to gate1 (idx 1).
    // gate1, then slot0 = 0, slot1 = 0.0f; node _86B4B0(0x51) and
    //   _86B4B0(0x52); params[0x194] = list [65] element
    //   params[0x198] of params[0x190] list (elemSize*index idiom);
    //   parent send -14 with buf = {0} (0x869E60). gate2 (idx 2;
    //   state 2 enters at gate2): slot3 = Rand_number (0x484FA0 on
    //   tBuiltin); sum = params[0x74] + params[0x78] (floats);
    //   sum > 100.0f ([0x9B39C0]; comiss/jbe incl. unordered to the
    //   else) -> slot4 = params[0x74]/sum, slot5 = params[0x78]/sum;
    //   else slot4 = params[0x74] * 0.01f ([0x9B342C]), slot5 =
    //   params[0x78] * 0.01f, slot6 = 1.0f ([0x9B33EC]) - (slot5+slot4).
    //   Node _86B4B0(0x51); slot7 = the list element again;
    //   HasPropertyId (0x86A130, ga={out, Cache params[0x134]}) on
    //   slot7 node: out != 0 -> poll = property 0x12C0 (0x86A6A0) on
    //   slot7, node _86B4B0(0x54), params[0x19C] = poll, and
    //   0.5f ([0x9B37C8]) > poll (comiss/jbe) -> node _86B4B0(0x54),
    //   params[0x19C] = 0.5f. Raw bit 0 of [[slot7]+0x28] != 0 ->
    //   flag block; else params[0x1AC] block below.
    // Flag block (states 3/4 enter at gate4 (idx 4)): node _86B4B0(0x51);
    //   bit 0 of [[list element]+0x28] != 0 -> frame-wait tail state 3;
    //   else params[0x1AC] block.
    // params[0x1AC] block: == 0 -> StoreMethodInformation(&Proc_5CD150,
    //   -1, nullptr, node, nullptr) (0x48CDF0); gate14 -> tail block.
    //   Else HasPropertyId (ga prop = Cache params[0xC0]) on slot7:
    //   out != 0 -> property 1 polls (0x869E80 GetEntityPropertyValue
    //   thunk, re-read per test) on slot7: ==1 -> params[0x230] send -4,
    //   gate5; ==2 -> send -4, gate6; ==3 -> send -70 (0xFFFFFFBA),
    //   gate7; other -> tail block (each gate passes -> tail block).
    //   out == 0 -> params[0x104]: 3 -> send -70 gate13; 2 -> send -4
    //   gate12; 1 -> send -5 (0xFFFFFFBB) gate11; 0 -> slot4 > slot3
    //   (comiss/jbe) -> send -70 gate8, else slot5+slot4 > slot3 ->
    //   send -5 gate9, else send -4 gate10; other -> tail block.
    //   Shared gate tail (0x5CD61F): result 1 -> return, else tail.
    // Tail block (0x5CD759): node _86B4B0(0x51); params[0x230] node
    //   _86B4B0(0x1A), its params[0xA8] = list element; params[0x23C]
    //   send -19 (0x869E60); gate15 (idx 15; state 15 enters at gate15);
    //   slots 8..10 = worldpos(node) (0x88CA80) - worldpos(list elem)
    //   (0x88CA80). gate16 (idx 16; state 16 enters at gate16): slot9 =
    //   0.0f; slot11 = sqrt(slot8^2 + slot10^2 + slot9^2) (x87);
    //   !(params[0x19C] > slot11) (fcomip/jbe incl. unordered) -> end
    //   block. Else node _86B4B0(0x51); count = [params[0x190] list +8]
    //   / elemSize [65]; params[0x198]+1 < count (idiv/jge) ->
    //   node _86B4B0(0x53), params[0x198]++, StoreMethodInformation(
    //   &Proc_5CD150, -1, &Proc_5CD150, node, nullptr); gate17 (idx 17;
    //   state 17 enters at gate17) -> end block. Else params[0x230]
    //   send -5; gate18 (idx 18); send -3 (0xFFFFFFFD); gate19 (idx 19);
    //   params[0x230] _86B4B0(0x1A)/params[0xA8] = 0, node _86B4B0(0x58),
    //   params[0x1AC] = 0, node _86B4B0(0x59), params[0x1B0] = 1,
    //   StoreMethodInformation(&Proc_5CD150, -1, nullptr, node, nullptr);
    //   gate20 (idx 20; state 20 enters at gate20) -> end block.
    // End block (0x5CDB66): params[0x108] != 0 -> sleep tail. Else
    //   params[0x230] node params[0x8] == 0 -> sleep tail. Else
    //   !(16.0f ([0x9BF7E8]) > params[0x230] params[0x10] float)
    //   (comiss/jbe incl. unordered) -> sleep tail. Else
    //   StoreMethodInformation(&Proc_5CD150, -1, nullptr, node, nullptr);
    //   gate21 (idx 21; state 21 enters at gate21) -> sleep tail:
    //   state = 22, SetSleepTime(0.01f (bits 0x3DA3D70A), false)
    //   (0x48F2E0).
    // Gate23 block (states 22/23): gate23 (idx 23); slot0 = 0;
    //   slot2 (float) > 0.0f (comiss/jbe) -> slot2 -= 0.15f ([0x9BE2A4])
    //   (stored first); !(0.0f >= slot2) (comiss/jb incl. unordered) ->
    //   params[0x230] params[0x6C] block. Else slot2 = 0.0f,
    //   StoreMethodInformation(&Proc_5CD150, -1, &Proc_5CD150, node,
    //   nullptr); gate24 (idx 24; state 24 enters at gate24) ->
    //   params[0x6C] block. Slot2 not > 0 also -> that block.
    // params[0x6C] block (0x5CD6FD): params[0x230] node params[0x6C]
    //   == 0 or == 0x37 -> StoreMethodInformation(&Proc_5CD150, -1,
    //   &Proc_5CD150, node, nullptr); gate25 (idx 25; state 25 enters
    //   at gate25) -> tail block; other -> tail block directly.
    // Gates: -1 -> pop, 1 -> return.
    static void Proc_5CD150(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CD150\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 25)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        Node* const parent = node ? node->m_Parent : nullptr;
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                t->PopFromCallstack();
                return false;
            }
            return result != 1;
        };
        auto slotFloat = [&](int i) -> float& {
            return *reinterpret_cast<float*>(&t->CurrentLocalSlot(i));
        };
        auto slotNode = [&](int i) -> Node* {
            return (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(i);
        };
        auto listElem = [&]() -> uint32_t {
            DataType* const listType = (DataType*)GlobalScriptsArray[65];
            const int elemSize = listType ? (int)listType->Size : 0;
            const uint32_t listWord = ParamWord(node, 0x190);
            const int index = (int)ParamWord(node, 0x198);
            if (!listWord || elemSize <= 0)
                return 0;
            const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize * index * 4);
        };
        auto hasProperty = [&](Node* target, uint32_t propWord) -> int {
            int ga[2] = { 0, (int)propWord };
            if (target && target->m_ScriptEntity)
                target->HasPropertyId(ga);
            return ga[0];
        };
        auto pollEntityProp1 = [&]() -> int {
            Node* const target = slotNode(7);
            int v = 0;
            if (target && target->m_ScriptEntity && target->m_ScriptEntity->Script)
                target->m_ScriptEntity->Script->GetEntityPropertyValue(target, 1, &v);
            return v;
        };
        auto raw28Bit0 = [&](Node* target) -> uint32_t {
            return target ? (*(const uint32_t*)((const char*)target + 0x28) & 1) : 0;
        };
        auto sleepTail = [&]() {
            t->SetCurrentStackState(22);
            t->SetSleepTime(0.01f, false);
        };
        auto endBlock = [&]() {
            if (ParamWord(node, 0x108) != 0)
            {
                sleepTail();
                return;
            }
            Node* const p230 = ParamNode(node, 0x230);
            if (ParamWord(p230, 0x8) == 0 || !(16.0f > ParamFloat(p230, 0x10)))
            {
                sleepTail();
                return;
            }
            t->StoreMethodInformation(&Proc_5CD150, -1, nullptr, node, nullptr);
            if (!gate(21))
                return;
            sleepTail();
        };
        auto tailBlock = [&]() -> bool {
            if (node)
                node->_86B4B0(0x51);
            const uint32_t elemWord = listElem();
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = elemWord;
            }
            SendScript(ParamNode(node, 0x23c), -19, nullptr);
            if (!gate(15))
                return false;
            uint32_t posA[3] = { 0, 0, 0 };
            WorldPos3(node, posA);
            uint32_t posB[3] = { 0, 0, 0 };
            WorldPos3((Node*)(uintptr_t)elemWord, posB);
            for (int i = 0; i < 3; ++i)
                slotFloat(8 + i) = *reinterpret_cast<float*>(&posA[i]) - *reinterpret_cast<float*>(&posB[i]);
            if (!gate(16))
                return false;
            slotFloat(9) = 0.0f;
            {
                const double d0 = slotFloat(8), d1 = slotFloat(9), d2 = slotFloat(10);
                slotFloat(11) = (float)std::sqrt(d0 * d0 + d2 * d2 + d1 * d1);
            }
            if (!(ParamFloat(node, 0x19c) > slotFloat(11)))
            {
                endBlock();
                return true;
            }
            if (node)
                node->_86B4B0(0x51);
            DataType* const listType = (DataType*)GlobalScriptsArray[65];
            const int elemSize = listType ? (int)listType->Size : 0;
            const uint32_t listWord = ParamWord(node, 0x190);
            int count = 0;
            if (listWord && elemSize > 0)
                count = (listWord >= 0x1000000 && elemSize > 0) ? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size() / ((size_t)elemSize * 4)) : 0;
            if ((int)ParamWord(node, 0x198) + 1 < count)
            {
                if (node)
                {
                    node->_86B4B0(0x53);
                    if (node->m_Parameters)
                        node->m_Parameters[0x198 / 4] += 1;
                }
                t->StoreMethodInformation(&Proc_5CD150, -1, &Proc_5CD150, node, nullptr);
                if (!gate(17))
                    return false;
                endBlock();
                return true;
            }
            SendScript(dst, -5, nullptr);
            if (!gate(18))
                return false;
            SendScript(dst, -3, nullptr);
            if (!gate(19))
                return false;
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
            }
            if (node)
            {
                node->_86B4B0(0x58);
                if (node->m_Parameters)
                    node->m_Parameters[0x1ac / 4] = 0;
                node->_86B4B0(0x59);
                if (node->m_Parameters)
                    node->m_Parameters[0x1b0 / 4] = 1;
            }
            t->StoreMethodInformation(&Proc_5CD150, -1, nullptr, node, nullptr);
            if (!gate(20))
                return false;
            endBlock();
            return true;
        };
        auto sendGateTail = [&](int sendId, int gateIndex) -> bool {
            SendScript(ParamNode(node, 0x230), sendId, nullptr);
            if (!gate(gateIndex))
                return false;
            return tailBlock();
        };
        auto params1ACBlock = [&]() {
            if (ParamWord(node, 0x1ac) == 0)
            {
                t->StoreMethodInformation(&Proc_5CD150, -1, nullptr, node, nullptr);
                if (!gate(14))
                    return;
                tailBlock();
                return;
            }
            if (hasProperty(slotNode(7), ParamWord(CacheScriptNode, 0xc0)) != 0)
            {
                if (pollEntityProp1() == 1)
                {
                    sendGateTail(-4, 5);
                    return;
                }
                if (pollEntityProp1() == 2)
                {
                    sendGateTail(-4, 6);
                    return;
                }
                if (pollEntityProp1() == 3)
                {
                    sendGateTail(-70, 7);
                    return;
                }
                tailBlock();
                return;
            }
            const uint32_t p104 = ParamWord(node, 0x104);
            if (p104 == 3)
            {
                sendGateTail(-70, 13);
                return;
            }
            if (p104 == 2)
            {
                sendGateTail(-4, 12);
                return;
            }
            if (p104 == 1)
            {
                sendGateTail(-5, 11);
                return;
            }
            if (p104 != 0)
            {
                tailBlock();
                return;
            }
            if (slotFloat(4) > slotFloat(3))
            {
                sendGateTail(-70, 8);
                return;
            }
            if (slotFloat(5) + slotFloat(4) > slotFloat(3))
            {
                sendGateTail(-5, 9);
                return;
            }
            sendGateTail(-4, 10);
        };
        auto flagBlock = [&]() {
            if (node)
                node->_86B4B0(0x51);
            if (raw28Bit0((Node*)(uintptr_t)listElem()) != 0)
            {
                t->SetCurrentStackState(3);
                t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
                return;
            }
            params1ACBlock();
        };
        auto block6FD = [&]() {
            const uint32_t w6c = ParamWord(ParamNode(node, 0x230), 0x6c);
            if (w6c == 0 || w6c == 0x37)
            {
                t->StoreMethodInformation(&Proc_5CD150, -1, &Proc_5CD150, node, nullptr);
                if (!gate(25))
                    return;
            }
            tailBlock();
        };
        if (state >= 22 && state <= 23)
        {
            if (!gate(23))
                return;
            t->CurrentLocalSlot(0) = 0;
            if (slotFloat(2) > 0.0f)
            {
                slotFloat(2) = slotFloat(2) - 0.15f;
                if (!(0.0f >= slotFloat(2)))
                {
                    block6FD();
                    return;
                }
                slotFloat(2) = 0.0f;
                t->StoreMethodInformation(&Proc_5CD150, -1, &Proc_5CD150, node, nullptr);
                if (!gate(24))
                    return;
            }
            block6FD();
            return;
        }
        if (state == 24)
        {
            if (!gate(24))
                return;
            block6FD();
            return;
        }
        if (state == 25)
        {
            if (!gate(25))
                return;
            tailBlock();
            return;
        }
        if (state == 21)
        {
            if (!gate(21))
                return;
            sleepTail();
            return;
        }
        if (state == 20)
        {
            if (!gate(20))
                return;
            endBlock();
            return;
        }
        if (state == 19)
        {
            if (!gate(19))
                return;
            if (ParamNode(node, 0x230))
            {
                Node* const dst = ParamNode(node, 0x230);
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
            }
            if (node)
            {
                node->_86B4B0(0x58);
                if (node->m_Parameters)
                    node->m_Parameters[0x1ac / 4] = 0;
                node->_86B4B0(0x59);
                if (node->m_Parameters)
                    node->m_Parameters[0x1b0 / 4] = 1;
            }
            t->StoreMethodInformation(&Proc_5CD150, -1, nullptr, node, nullptr);
            if (!gate(20))
                return;
            endBlock();
            return;
        }
        if (state == 18)
        {
            if (!gate(18))
                return;
            if (!gate(19))
                return;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
            }
            if (node)
            {
                node->_86B4B0(0x58);
                if (node->m_Parameters)
                    node->m_Parameters[0x1ac / 4] = 0;
                node->_86B4B0(0x59);
                if (node->m_Parameters)
                    node->m_Parameters[0x1b0 / 4] = 1;
            }
            t->StoreMethodInformation(&Proc_5CD150, -1, nullptr, node, nullptr);
            if (!gate(20))
                return;
            endBlock();
            return;
        }
        if (state == 17)
        {
            if (gate(17))
                endBlock();
            return;
        }
        if (state == 16)
        {
            if (!gate(16))
                return;
            slotFloat(9) = 0.0f;
            {
                const double d0 = slotFloat(8), d1 = slotFloat(9), d2 = slotFloat(10);
                slotFloat(11) = (float)std::sqrt(d0 * d0 + d2 * d2 + d1 * d1);
            }
            if (!(ParamFloat(node, 0x19c) > slotFloat(11)))
            {
                endBlock();
                return;
            }
            if (node)
                node->_86B4B0(0x51);
            DataType* const listType = (DataType*)GlobalScriptsArray[65];
            const int elemSize = listType ? (int)listType->Size : 0;
            const uint32_t listWord = ParamWord(node, 0x190);
            int count = 0;
            if (listWord && elemSize > 0)
                count = (listWord >= 0x1000000 && elemSize > 0) ? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size() / ((size_t)elemSize * 4)) : 0;
            if ((int)ParamWord(node, 0x198) + 1 < count)
            {
                if (node)
                {
                    node->_86B4B0(0x53);
                    if (node->m_Parameters)
                        node->m_Parameters[0x198 / 4] += 1;
                }
                t->StoreMethodInformation(&Proc_5CD150, -1, &Proc_5CD150, node, nullptr);
                if (gate(17))
                    endBlock();
                return;
            }
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!gate(18))
                return;
            SendScript(ParamNode(node, 0x230), -3, nullptr);
            if (!gate(19))
                return;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
            }
            if (node)
            {
                node->_86B4B0(0x58);
                if (node->m_Parameters)
                    node->m_Parameters[0x1ac / 4] = 0;
                node->_86B4B0(0x59);
                if (node->m_Parameters)
                    node->m_Parameters[0x1b0 / 4] = 1;
            }
            t->StoreMethodInformation(&Proc_5CD150, -1, nullptr, node, nullptr);
            if (!gate(20))
                return;
            endBlock();
            return;
        }
        if (state == 15)
        {
            if (!gate(15))
                return;
            const uint32_t elemWord = listElem();
            uint32_t posA[3] = { 0, 0, 0 };
            WorldPos3(node, posA);
            uint32_t posB[3] = { 0, 0, 0 };
            WorldPos3((Node*)(uintptr_t)elemWord, posB);
            for (int i = 0; i < 3; ++i)
                slotFloat(8 + i) = *reinterpret_cast<float*>(&posA[i]) - *reinterpret_cast<float*>(&posB[i]);
            if (!gate(16))
                return;
            slotFloat(9) = 0.0f;
            {
                const double d0 = slotFloat(8), d1 = slotFloat(9), d2 = slotFloat(10);
                slotFloat(11) = (float)std::sqrt(d0 * d0 + d2 * d2 + d1 * d1);
            }
            if (!(ParamFloat(node, 0x19c) > slotFloat(11)))
            {
                endBlock();
                return;
            }
            if (node)
                node->_86B4B0(0x51);
            DataType* const listType = (DataType*)GlobalScriptsArray[65];
            const int elemSize = listType ? (int)listType->Size : 0;
            const uint32_t listWord = ParamWord(node, 0x190);
            int count = 0;
            if (listWord && elemSize > 0)
                count = (listWord >= 0x1000000 && elemSize > 0) ? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size() / ((size_t)elemSize * 4)) : 0;
            if ((int)ParamWord(node, 0x198) + 1 < count)
            {
                if (node)
                {
                    node->_86B4B0(0x53);
                    if (node->m_Parameters)
                        node->m_Parameters[0x198 / 4] += 1;
                }
                t->StoreMethodInformation(&Proc_5CD150, -1, &Proc_5CD150, node, nullptr);
                if (gate(17))
                    endBlock();
                return;
            }
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!gate(18))
                return;
            SendScript(ParamNode(node, 0x230), -3, nullptr);
            if (!gate(19))
                return;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
            }
            if (node)
            {
                node->_86B4B0(0x58);
                if (node->m_Parameters)
                    node->m_Parameters[0x1ac / 4] = 0;
                node->_86B4B0(0x59);
                if (node->m_Parameters)
                    node->m_Parameters[0x1b0 / 4] = 1;
            }
            t->StoreMethodInformation(&Proc_5CD150, -1, nullptr, node, nullptr);
            if (!gate(20))
                return;
            endBlock();
            return;
        }
        if (state >= 5 && state <= 14)
        {
            if (!gate(state))
                return;
            tailBlock();
            return;
        }
        if (state == 3 || state == 4)
        {
            if (!gate(4))
                return;
            flagBlock();
            return;
        }
        if (state == 0)
        {
            t->AdjustStackSize(0xc);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0xf;
            }
        }
        if (state <= 1)
        {
            if (!gate(1))
                return;
            t->CurrentLocalSlot(0) = 0;
            slotFloat(1) = 0.0f;
            if (node)
            {
                node->_86B4B0(0x51);
                node->_86B4B0(0x52);
            }
            if (node && node->m_Parameters)
                node->m_Parameters[0x194 / 4] = listElem();
            uint32_t buf[1] = { 0 };
            SendScript(parent, -14, buf);
        }
        if (!gate(2))
            return;
        {
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            slotFloat(3) = rf;
            const float p74 = ParamFloat(node, 0x74);
            const float p78 = ParamFloat(node, 0x78);
            const float sum = p74 + p78;
            if (sum > 100.0f)
            {
                slotFloat(4) = p74 / sum;
                slotFloat(5) = p78 / sum;
            }
            else
            {
                slotFloat(4) = p74 * 0.01f;
                slotFloat(5) = p78 * 0.01f;
                slotFloat(6) = 1.0f - (slotFloat(5) + slotFloat(4));
            }
        }
        if (node)
            node->_86B4B0(0x51);
        t->CurrentLocalSlot(7) = (int)listElem();
        {
            const int out = hasProperty(slotNode(7), ParamWord(CacheScriptNode, 0x134));
            bool useDefault = (out == 0);
            if (!useDefault)
            {
                int pollBits = 0;
                Node* const target = slotNode(7);
                if (target && target->m_ScriptEntity)
                    target->GetScriptEntityPropertyValue(0x12c0, (uint8_t*)&pollBits);
                const float poll = *reinterpret_cast<float*>(&pollBits);
                if (node)
                {
                    node->_86B4B0(0x54);
                    if (node->m_Parameters)
                        *reinterpret_cast<float*>(&node->m_Parameters[0x19c / 4]) = poll;
                }
                if (!(0.5f > poll))
                    useDefault = false;
                else
                    useDefault = true;
            }
            if (useDefault)
            {
                if (node)
                {
                    node->_86B4B0(0x54);
                    if (node->m_Parameters)
                        *reinterpret_cast<float*>(&node->m_Parameters[0x19c / 4]) = 0.5f;
                }
            }
        }
        if (raw28Bit0(slotNode(7)) != 0)
        {
            flagBlock();
            return;
        }
        params1ACBlock();
    }

    // Native 0x5CDE40 (registered handler, AddLocal x14): jump table
    // 0x5CF54C, states 0..32: [0]=0x5CDE79 init, [1]=0x5CDEB6 gate1,
    // [2]=[3]=0x5CDFE5 gate3, [4]=0x5CE198 shared gate4,
    // [5]=0x5CE16E shared gate5, [6]=0x5CE11E gate6,
    // [7]=0x5CE1C2 gate7, [8]=0x5CE252 gate8, [9]=0x5CEBB8 gate9,
    // [10]=0x5CEF1F gate10, [11]=0x5CEFA6 gate11, [12]=0x5CEFE6 gate12,
    // [13]=0x5CF017 gate13, [14]=0x5CF07A gate14, [15]=0x5CF0AA gate15,
    // [16]=0x5CF106 gate16, [17]=0x5CF2C9 gate17 (xorps entry),
    // [18]=0x5CF3BA gate18, [19]=0x5CF41D gate19, [20]=0x5CF44E gate20,
    // [21]=0x5CF47F gate21, [22]=0x5CF4DD gate22,
    // [23]=[24]=0x5CE2BF gate24, [25]=0x5CE345 gate25,
    // [26]=0x5CE71B gate26, [27]=0x5CE8C4 gate27, [28]=0x5CE93C gate28,
    // [29]=0x5CE9C5 gate29, [30]=0x5CEA62 gate30, [31]=0x5CEAA3 gate31,
    // [32]=0x5CEAFC gate32; state >32 -> pop. (Re-verified census: no
    // 0x48F2E0 SetSleepTime calls in this range; frame-wait tails only.)
    // Slots (AdjustStackSize(0x18)): 0, 1/2 timer floats, 3 float (8.0),
    // 4 list-elem node, 5..7 vec, 8..10 vec, 11..13 vec, 14 length,
    // 15 next-elem node, 16/17 distSq floats, 18..20 vec, 21..23 vec.
    // state 0: AdjustStackSize(0x18) (0x48E6A0); CurrentScriptNode =
    //   frame node; node _86B4B0(0x62); params[0x1D4] = 0x10;
    //   fall through to gate1 (idx 1).
    // gate1: slot1 = slot2 = 0.0f, slot3 = 8.0f ([0x9B5D9C]), slot0 = 0;
    //   node _86B4B0(0x51) and _86B4B0(0x52); params[0x194] = list [65]
    //   element params[0x198] of params[0x190]; node _86B4B0(0x51);
    //   slot4 = same element; HasPropertyId (0x86A130, Cache
    //   params[0x134]) on slot4: out != 0 -> poll property 0x12C0
    //   (0x86A6A0) on slot4, journal 0x54, params[0x19C] = poll; == 0 ->
    //   journal 0x54, params[0x19C] = 0.5f. Bit 0 of [[slot4]+0x28] != 0
    //   -> flag block (states 2/3 enter at gate3 (idx 3)); else
    //   params[0x1AC] block.
    // Flag block (0x5CE007): node _86B4B0(0x51); bit 0 of
    //   [[list element]+0x28] != 0 -> frame-wait tail state 2.
    // params[0x1AC] block: == 0 -> pop tail (0x5CF534). Else
    //   params[0x23C] node _86B4B0(0x58), its params[0x280] = 0;
    //   HasPropertyId (Cache params[0xC0]) on slot4: out != 0 ->
    //   property 1 polls (0x869E80, re-read) on slot4: ==1 -> params[0x230]
    //   send -4, shared gate4 (0x5CE12B); ==2 -> send -5 (0xFFFFFFBB),
    //   shared gate5; ==3 -> send -70 (0xFFFFFFBA), gate6; other ->
    //   tail block. out == 0 -> send -4, gate7 (idx 7; state 7).
    //   Shared gate tail: result 1 -> ret, else tail block (0x5CE1E4):
    //   node _86B4B0(0x75); params[0x228] = 1; params[0x230] node
    //   _86B4B0(0x1A), its params[0xA8] = slot4 word; slots 5..7 =
    //   worldpos(parent) raw; gate8 (idx 8; state 8) -> EB1E block.
    // EB1E block (0x5CEB1E): params[0x230] _86B4B0(0x1A)/params[0xA8] =
    //   slot4; node _86B4B0(5); params[0x38] = 90.0f ([0x9BFBD0]);
    //   lod = parent GetLod (0x501080, Node::GetLod); !(params[0x270] >=
    //   slot3) (comiss/jb incl. unordered) -> F0CC block; lod <= 6
    //   (signed jle) -> F0CC block. Else slots 8..10 = worldpos(slot4
    //   node); gate9 (idx 9; state 9) -> EBDA block: fresh parent pos;
    //   dist1 = |slots8..10 - slots5..7|^2 ((dx^2+dz^2)+dy^2);
    //   dist2 = |slots8..10 - freshParent|^2 ((dz^2+dy^2)+dx^2);
    //   !(dist2 >= dist1) (comiss/jb) -> F0CC block. Else node
    //   _86B4B0(0x87); params[0x270] = 0.0f; node _86B4B0(0x51);
    //   params[0x198]+1 >= count ([params[0x190]+8]/elemSize [65]) ->
    //   F0CC block; else params[0x230] send -19 (0xFFFFFFED) buf =
    //   {worldpos(slot4 node)}; gate10 (idx 10; state 10); node
    //   _86B4B0(0x51); count check again: >= -> send230-5 block below;
    //   else _86B4B0(0x53), params[0x198]++, _86B4B0(0x87),
    //   params[0x270] = 0.0f, StoreMethodInformation(&Proc_5CDE40, -1,
    //   &Proc_5CDE40, node, nullptr); gate11 (idx 11; state 11) ->
    //   F0CC block.
    // send230-5 block (0x5CEFD7): params[0x230] send -5; gate12 (idx 12;
    //   state 12); send -3 (0xFFFFFFFD); gate13 (idx 13; state 13);
    //   params[0x230] _86B4B0(0x1A)/params[0xA8] = 0; node _86B4B0(0x58);
    //   params[0x1AC] = 0; params[0x22C] TriggerGlobalScript(0x93,
    //   nullptr); gate14 (idx 14; state 14); StoreMethodInformation(
    //   &Proc_5CDE40, -1, nullptr, node, nullptr); gate15 (idx 15;
    //   state 15) -> F0CC block.
    // F0CC block (0x5CF0CC): slots 5..7 = worldpos(parent); gate16
    //   (idx 16; state 16); slots 11..13 = worldpos(node) -
    //   worldpos(slot4 node); gate17 (idx 17; state 17): slot12 = 0.0f;
    //   slot14 = sqrt(slot11^2 + slot13^2 + slot12^2) (x87);
    //   !(params[0x19C] > slot14) (fcomip/jbe) -> frame-wait tail
    //   state 23. Else node _86B4B0(0x51); params[0x198]+1 < count ->
    //   _86B4B0(0x53), params[0x198]++, Store(&Proc_5CDE40, -1,
    //   &Proc_5CDE40, node, nullptr); gate18 (idx 18; state 18) ->
    //   frame tail. Else Cache params[0x254] node params[0x1C] send -4
    //   buf = {10, params[0xD0]}; gate19 (idx 19; state 19);
    //   params[0x230] send -5; gate20 (idx 20; state 20); send -3;
    //   gate21 (idx 21; state 21); params[0x230] _86B4B0(0x1A)/
    //   params[0xA8] = 0; node _86B4B0(0x58); params[0x1AC] = 0;
    //   Store(&Proc_5CDE40, -1, nullptr, node, nullptr); gate22 (idx 22;
    //   state 22) -> frame tail state 23.
    // gate24 block (states 23/24): gate24 (idx 24); slot1 (float) > 0 ->
    //   slot1 -= Scene::TimePassed ([0xA3DCC4]) (stored first);
    //   !(0.0f >= slot1) (comiss/jb) skips clamp, else slot1 = 0,
    //   slot0 = 0. Slot2 likewise; clamp branch: slot2 = 0,
    //   Store(&Proc_5CDE40, -1, &Proc_5CDE40, node, nullptr); gate25
    //   (idx 25; state 25). Node _86B4B0(0x87); params[0x270] +=
    //   TimePassed; params[0x228] == 0 -> EB1E block. Else
    //   distSq = |worldpos(parent) - worldpos(Common params[0x84])|^2
    //   ((dx^2+dy^2)+dz^2); !(distSq > params[0x224] float)
    //   (comiss/jbe) -> EB1E block.
    // Count block (0x5CE534): node _86B4B0(0x51); params[0x198]+1 >=
    //   count -> EB1E block. Else _86B4B0(0x51); slot15 = list element
    //   params[0x198]+1; slot16 = |worldpos(slot15) -
    //   worldpos(Common params[0x84])|^2 ((dx^2+dz^2)+dy^2); gate26
    //   (idx 26; state 26). Slot17 = |worldpos(slot15) -
    //   worldpos(parent)|^2 (same order); gate27 (idx 27; state 27);
    //   !(slot16 > slot17) (comiss/jbe) -> EB1E block. Else slots
    //   18..20 = worldpos(Common params[0x84]); gate28 (idx 28);
    //   slots 21..23 = node ConvertFromWorldSpace (0x88C960 wrapper ->
    //   0x88BC90, in = slots 18..20); gate29 (idx 29; state 29);
    //   !(-5.0f ([0x9BFBD4]) > slot23 (comiss/jbe)) -> EB1E block.
    //   Else params[0x22C] TriggerGlobalScript(0x93, nullptr); gate30
    //   (idx 30; state 30); params[0x230] send -5; gate31 (idx 31;
    //   state 31); node _86B4B0(0x73), _86B4B0(0x75), params[0x220] = 0,
    //   params[0x228] = 0; Store(&Proc_5CDE40, -1, nullptr, node,
    //   nullptr); gate32 (idx 32; state 32) -> EB1E block.
    // Gates: -1 -> pop, 1 -> return.
    static void Proc_5CDE40(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CDE40\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 32)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        Node* const parent = node ? node->m_Parent : nullptr;
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                t->PopFromCallstack();
                return false;
            }
            return result != 1;
        };
        auto slotFloat = [&](int i) -> float& {
            return *reinterpret_cast<float*>(&t->CurrentLocalSlot(i));
        };
        auto slotNode = [&](int i) -> Node* {
            return (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(i);
        };
        auto frameTail = [&](int tailState) {
            t->SetCurrentStackState(tailState);
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
        };
        DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
        const int elemSize65 = listType65 ? (int)listType65->Size : 0;
        auto listElemFromWord = [&](uint32_t listWord, int index) -> uint32_t {
            if (!listWord || elemSize65 <= 0)
                return 0;
            const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize65 * index * 4);
        };
        auto listElem = [&]() -> uint32_t {
            return listElemFromWord(ParamWord(node, 0x190), (int)ParamWord(node, 0x198));
        };
        auto listCount = [&]() -> int {
            const uint32_t listWord = ParamWord(node, 0x190);
            if (!listWord || elemSize65 <= 0)
                return 0;
            return (listWord >= 0x1000000) ? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size() / ((size_t)elemSize65 * 4)) : 0;
        };
        auto hasProperty = [&](Node* target, uint32_t propWord) -> int {
            int ga[2] = { 0, (int)propWord };
            if (target && target->m_ScriptEntity)
                target->HasPropertyId(ga);
            return ga[0];
        };
        auto pollEntityProp1 = [&]() -> int {
            Node* const target = slotNode(4);
            int v = 0;
            if (target && target->m_ScriptEntity && target->m_ScriptEntity->Script)
                target->m_ScriptEntity->Script->GetEntityPropertyValue(target, 1, &v);
            return v;
        };
        auto raw28Bit0 = [&](Node* target) -> uint32_t {
            return target ? (*(const uint32_t*)((const char*)target + 0x28) & 1) : 0;
        };
        auto blockF0CCAfter17 = [&]() {
            slotFloat(12) = 0.0f;
            {
                const double d0 = slotFloat(11), d1 = slotFloat(12), d2 = slotFloat(13);
                slotFloat(14) = (float)std::sqrt(d0 * d0 + d2 * d2 + d1 * d1);
            }
            if (!(ParamFloat(node, 0x19c) > slotFloat(14)))
            {
                frameTail(23);
                return;
            }
            if (node)
                node->_86B4B0(0x51);
            if ((int)ParamWord(node, 0x198) + 1 < listCount())
            {
                if (node)
                {
                    node->_86B4B0(0x53);
                    if (node->m_Parameters)
                        node->m_Parameters[0x198 / 4] += 1;
                }
                t->StoreMethodInformation(&Proc_5CDE40, -1, &Proc_5CDE40, node, nullptr);
                if (!gate(18))
                    return;
                frameTail(23);
                return;
            }
            uint32_t buf[2] = { 10, ParamWord(node, 0xd0) };
            SendScript((Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
            if (!gate(19))
                return;
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!gate(20))
                return;
            SendScript(ParamNode(node, 0x230), -3, nullptr);
            if (!gate(21))
                return;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
            }
            if (node)
            {
                node->_86B4B0(0x58);
                if (node->m_Parameters)
                    node->m_Parameters[0x1ac / 4] = 0;
            }
            t->StoreMethodInformation(&Proc_5CDE40, -1, nullptr, node, nullptr);
            if (!gate(22))
                return;
            frameTail(23);
        };
        auto blockF0CCAfter16 = [&]() {
            uint32_t posA[3] = { 0, 0, 0 };
            WorldPos3(node, posA);
            uint32_t posB[3] = { 0, 0, 0 };
            WorldPos3(slotNode(4), posB);
            for (int i = 0; i < 3; ++i)
                slotFloat(11 + i) = *reinterpret_cast<float*>(&posA[i]) - *reinterpret_cast<float*>(&posB[i]);
            if (!gate(17))
                return;
            blockF0CCAfter17();
        };
        auto blockF0CC = [&]() {
            uint32_t posP[3] = { 0, 0, 0 };
            WorldPos3(parent, posP);
            for (int i = 0; i < 3; ++i)
                t->CurrentLocalSlot(5 + i) = (int)posP[i];
            if (!gate(16))
                return;
            blockF0CCAfter16();
        };
        auto blockCEAC5 = [&]() -> bool {
            if (node)
            {
                node->_86B4B0(0x73);
                node->_86B4B0(0x75);
                if (node->m_Parameters)
                {
                    node->m_Parameters[0x220 / 4] = 0;
                    node->m_Parameters[0x228 / 4] = 0;
                }
            }
            t->StoreMethodInformation(&Proc_5CDE40, -1, nullptr, node, nullptr);
            return gate(32);
        };
        auto blockEB1E = [&]() {
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = (uint32_t)t->CurrentLocalSlot(4);
            }
            if (node)
                node->_86B4B0(5);
            if (node && node->m_Parameters)
            {
                float f90 = 90.0f;
                node->m_Parameters[0x38 / 4] = *reinterpret_cast<uint32_t*>(&f90);
            }
            const char lod = parent ? parent->GetLod() : 0;
            if (!(ParamFloat(node, 0x270) >= slotFloat(3)) || lod <= 6)
            {
                blockF0CC();
                return;
            }
            {
                uint32_t posS[3] = { 0, 0, 0 };
                WorldPos3(slotNode(4), posS);
                for (int i = 0; i < 3; ++i)
                    t->CurrentLocalSlot(8 + i) = (int)posS[i];
            }
            if (!gate(9))
                return;
            uint32_t posFresh[3] = { 0, 0, 0 };
            WorldPos3(parent, posFresh);
            float d1[3], d2[3];
            for (int i = 0; i < 3; ++i)
            {
                d1[i] = slotFloat(8 + i) - *reinterpret_cast<float*>(&t->CurrentLocalSlot(5 + i));
                d2[i] = slotFloat(8 + i) - *reinterpret_cast<float*>(&posFresh[i]);
            }
            const float dist1 = d1[0] * d1[0] + d1[2] * d1[2] + d1[1] * d1[1];
            const float dist2 = d2[2] * d2[2] + d2[1] * d2[1] + d2[0] * d2[0];
            if (!(dist2 >= dist1))
            {
                blockF0CC();
                return;
            }
            if (node)
            {
                node->_86B4B0(0x87);
                if (node->m_Parameters)
                    *reinterpret_cast<float*>(&node->m_Parameters[0x270 / 4]) = 0.0f;
                node->_86B4B0(0x51);
            }
            if ((int)ParamWord(node, 0x198) + 1 >= listCount())
            {
                blockF0CC();
                return;
            }
            {
                uint32_t posS[3] = { 0, 0, 0 };
                WorldPos3(slotNode(4), posS);
                SendScript(dst, -19, posS);
            }
            if (!gate(10))
                return;
            if (node)
                node->_86B4B0(0x51);
            if ((int)ParamWord(node, 0x198) + 1 >= listCount())
            {
                SendScript(dst, -5, nullptr);
                if (!gate(12))
                    return;
                SendScript(dst, -3, nullptr);
                if (!gate(13))
                    return;
                if (dst)
                {
                    dst->_86B4B0(0x1a);
                    if (dst->m_Parameters)
                        dst->m_Parameters[0xa8 / 4] = 0;
                }
                if (node)
                {
                    node->_86B4B0(0x58);
                    if (node->m_Parameters)
                        node->m_Parameters[0x1ac / 4] = 0;
                }
                Node* const trig = ParamNode(node, 0x22c);
                if (trig)
                    trig->TriggerGlobalScript(0x93, nullptr);
                if (!gate(14))
                    return;
                t->StoreMethodInformation(&Proc_5CDE40, -1, nullptr, node, nullptr);
                if (!gate(15))
                    return;
                blockF0CC();
                return;
            }
            if (node)
            {
                node->_86B4B0(0x53);
                if (node->m_Parameters)
                    node->m_Parameters[0x198 / 4] += 1;
                node->_86B4B0(0x87);
                if (node->m_Parameters)
                    *reinterpret_cast<float*>(&node->m_Parameters[0x270 / 4]) = 0.0f;
            }
            t->StoreMethodInformation(&Proc_5CDE40, -1, &Proc_5CDE40, node, nullptr);
            if (!gate(11))
                return;
            blockF0CC();
        };
        auto blockCE73D = [&]() {
            uint32_t posA[3] = { 0, 0, 0 };
            WorldPos3(slotNode(15), posA);
            uint32_t posB[3] = { 0, 0, 0 };
            WorldPos3(parent, posB);
            float d[3];
            for (int i = 0; i < 3; ++i)
                d[i] = *reinterpret_cast<float*>(&posA[i]) - *reinterpret_cast<float*>(&posB[i]);
            slotFloat(17) = d[0] * d[0] + d[2] * d[2] + d[1] * d[1];
            if (!gate(27))
                return;
            if (!(slotFloat(16) > slotFloat(17)))
            {
                blockEB1E();
                return;
            }
            uint32_t posC[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(CommonScriptNode, 0x84), posC);
            for (int i = 0; i < 3; ++i)
                t->CurrentLocalSlot(18 + i) = (int)posC[i];
            if (!gate(28))
                return;
            {
                Vector4f inPos(slotFloat(18), slotFloat(19), slotFloat(20), 0.0f);
                Vector4f outPos;
                if (node)
                    node->ConvertFromWorldSpace(outPos, inPos);
                slotFloat(21) = outPos.x;
                slotFloat(22) = outPos.y;
                slotFloat(23) = outPos.z;
            }
            if (!gate(29))
                return;
            if (!(-5.0f > slotFloat(23)))
            {
                blockEB1E();
                return;
            }
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
            if (!gate(30))
                return;
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!gate(31))
                return;
            if (blockCEAC5())
                blockEB1E();
        };
        auto blockCE534 = [&]() {
            if (node)
                node->_86B4B0(0x51);
            if ((int)ParamWord(node, 0x198) + 1 >= listCount())
            {
                blockEB1E();
                return;
            }
            if (node)
                node->_86B4B0(0x51);
            t->CurrentLocalSlot(15) = (int)listElemFromWord(ParamWord(node, 0x190), (int)ParamWord(node, 0x198) + 1);
            uint32_t posA[3] = { 0, 0, 0 };
            WorldPos3(slotNode(15), posA);
            uint32_t posB[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(CommonScriptNode, 0x84), posB);
            float d[3];
            for (int i = 0; i < 3; ++i)
                d[i] = *reinterpret_cast<float*>(&posA[i]) - *reinterpret_cast<float*>(&posB[i]);
            slotFloat(16) = d[0] * d[0] + d[2] * d[2] + d[1] * d[1];
            if (!gate(26))
                return;
            blockCE73D();
        };
        auto blockCE367 = [&]() {
            if (node)
                node->_86B4B0(0x87);
            if (node && node->m_Parameters)
            {
                float v = *reinterpret_cast<float*>(&node->m_Parameters[0x270 / 4]) + Scene::TimePassed;
                node->m_Parameters[0x270 / 4] = *reinterpret_cast<uint32_t*>(&v);
            }
            if (ParamWord(node, 0x228) == 0)
            {
                blockEB1E();
                return;
            }
            uint32_t posA[3] = { 0, 0, 0 };
            WorldPos3(parent, posA);
            uint32_t posB[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(CommonScriptNode, 0x84), posB);
            float d[3];
            for (int i = 0; i < 3; ++i)
                d[i] = *reinterpret_cast<float*>(&posA[i]) - *reinterpret_cast<float*>(&posB[i]);
            const float distSq = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
            if (!(distSq > ParamFloat(node, 0x224)))
            {
                blockEB1E();
                return;
            }
            blockCE534();
        };
        auto blockTail1E4 = [&]() {
            if (node)
                node->_86B4B0(0x75);
            if (node && node->m_Parameters)
                node->m_Parameters[0x228 / 4] = 1;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = (uint32_t)t->CurrentLocalSlot(4);
            }
            uint32_t posP[3] = { 0, 0, 0 };
            WorldPos3(parent, posP);
            for (int i = 0; i < 3; ++i)
                t->CurrentLocalSlot(5 + i) = (int)posP[i];
            if (!gate(8))
                return;
            blockEB1E();
        };
        auto blockParam1AC = [&]() {
            if (ParamWord(node, 0x1ac) == 0)
            {
                t->PopFromCallstack();
                return;
            }
            Node* const dst23C = ParamNode(node, 0x23c);
            if (dst23C)
            {
                dst23C->_86B4B0(0x58);
                if (dst23C->m_Parameters)
                    dst23C->m_Parameters[0x280 / 4] = 0;
            }
            auto sendGateTail = [&](int sendId, int gateIndex) -> bool {
                SendScript(ParamNode(node, 0x230), sendId, nullptr);
                if (!gate(gateIndex))
                    return false;
                blockTail1E4();
                return true;
            };
            if (hasProperty(slotNode(4), ParamWord(CacheScriptNode, 0xc0)) != 0)
            {
                if (pollEntityProp1() == 1)
                {
                    sendGateTail(-4, 4);
                    return;
                }
                if (pollEntityProp1() == 2)
                {
                    sendGateTail(-5, 5);
                    return;
                }
                if (pollEntityProp1() == 3)
                {
                    sendGateTail(-70, 6);
                    return;
                }
                blockTail1E4();
                return;
            }
            sendGateTail(-4, 7);
        };
        auto blockFlag = [&]() {
            if (node)
                node->_86B4B0(0x51);
            if (raw28Bit0((Node*)(uintptr_t)listElem()) != 0)
            {
                frameTail(2);
                return;
            }
            blockParam1AC();
        };
        if (state == 32)
        {
            if (!gate(32))
                return;
            blockEB1E();
            return;
        }
        if (state == 30 || state == 31)
        {
            if (state == 30)
            {
                if (!gate(30))
                    return;
                if (blockCEAC5())
                    blockEB1E();
                return;
            }
            if (!gate(31))
                return;
            if (blockCEAC5())
                blockEB1E();
            return;
        }
        if (state == 29)
        {
            if (!gate(29))
                return;
            if (!(-5.0f > slotFloat(23)))
            {
                blockEB1E();
                return;
            }
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
            if (!gate(30))
                return;
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!gate(31))
                return;
            if (blockCEAC5())
                blockEB1E();
            return;
        }
        if (state == 28)
        {
            if (!gate(28))
                return;
            {
                Vector4f inPos(slotFloat(18), slotFloat(19), slotFloat(20), 0.0f);
                Vector4f outPos;
                if (node)
                    node->ConvertFromWorldSpace(outPos, inPos);
                slotFloat(21) = outPos.x;
                slotFloat(22) = outPos.y;
                slotFloat(23) = outPos.z;
            }
            if (!gate(29))
                return;
            if (!(-5.0f > slotFloat(23)))
            {
                blockEB1E();
                return;
            }
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
            if (!gate(30))
                return;
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!gate(31))
                return;
            if (blockCEAC5())
                blockEB1E();
            return;
        }
        if (state == 27)
        {
            if (!gate(27))
                return;
            blockCE73D();
            return;
        }
        if (state == 26)
        {
            if (!gate(26))
                return;
            blockCE73D();
            return;
        }
        if (state == 25)
        {
            if (!gate(25))
                return;
            blockCE367();
            return;
        }
        if (state == 23 || state == 24)
        {
            if (!gate(24))
                return;
            if (slotFloat(1) > 0.0f)
            {
                slotFloat(1) = slotFloat(1) - Scene::TimePassed;
                if (!(0.0f >= slotFloat(1)))
                {
                    // jb taken: skip clamp
                }
                else
                {
                    slotFloat(1) = 0.0f;
                    t->CurrentLocalSlot(0) = 0;
                }
            }
            if (slotFloat(2) > 0.0f)
            {
                slotFloat(2) = slotFloat(2) - Scene::TimePassed;
                if (!(0.0f >= slotFloat(2)))
                {
                    blockCE367();
                    return;
                }
                slotFloat(2) = 0.0f;
                t->StoreMethodInformation(&Proc_5CDE40, -1, &Proc_5CDE40, node, nullptr);
                if (!gate(25))
                    return;
            }
            blockCE367();
            return;
        }
        if (state == 22)
        {
            if (!gate(22))
                return;
            frameTail(23);
            return;
        }
        if (state == 21)
        {
            if (!gate(21))
                return;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
            }
            if (node)
            {
                node->_86B4B0(0x58);
                if (node->m_Parameters)
                    node->m_Parameters[0x1ac / 4] = 0;
            }
            t->StoreMethodInformation(&Proc_5CDE40, -1, nullptr, node, nullptr);
            if (!gate(22))
                return;
            frameTail(23);
            return;
        }
        if (state == 20)
        {
            if (!gate(20))
                return;
            SendScript(ParamNode(node, 0x230), -3, nullptr);
            if (!gate(21))
                return;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
            }
            if (node)
            {
                node->_86B4B0(0x58);
                if (node->m_Parameters)
                    node->m_Parameters[0x1ac / 4] = 0;
            }
            t->StoreMethodInformation(&Proc_5CDE40, -1, nullptr, node, nullptr);
            if (!gate(22))
                return;
            frameTail(23);
            return;
        }
        if (state == 19)
        {
            if (!gate(19))
                return;
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!gate(20))
                return;
            SendScript(ParamNode(node, 0x230), -3, nullptr);
            if (!gate(21))
                return;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
            }
            if (node)
            {
                node->_86B4B0(0x58);
                if (node->m_Parameters)
                    node->m_Parameters[0x1ac / 4] = 0;
            }
            t->StoreMethodInformation(&Proc_5CDE40, -1, nullptr, node, nullptr);
            if (!gate(22))
                return;
            frameTail(23);
            return;
        }
        if (state == 18)
        {
            if (!gate(18))
                return;
            frameTail(23);
            return;
        }
        if (state == 17)
        {
            if (!gate(17))
                return;
            blockF0CCAfter17();
            return;
        }
        if (state == 16)
        {
            if (!gate(16))
                return;
            blockF0CCAfter16();
            return;
        }
        if (state == 15)
        {
            if (!gate(15))
                return;
            blockF0CC();
            return;
        }
        if (state == 14)
        {
            if (!gate(14))
                return;
            t->StoreMethodInformation(&Proc_5CDE40, -1, nullptr, node, nullptr);
            if (!gate(15))
                return;
            blockF0CC();
            return;
        }
        if (state == 13)
        {
            if (!gate(13))
                return;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
            }
            if (node)
            {
                node->_86B4B0(0x58);
                if (node->m_Parameters)
                    node->m_Parameters[0x1ac / 4] = 0;
            }
            Node* const trig = ParamNode(node, 0x22c);
            if (trig)
                trig->TriggerGlobalScript(0x93, nullptr);
            if (!gate(14))
                return;
            t->StoreMethodInformation(&Proc_5CDE40, -1, nullptr, node, nullptr);
            if (!gate(15))
                return;
            blockF0CC();
            return;
        }
        if (state == 12)
        {
            if (!gate(12))
                return;
            SendScript(ParamNode(node, 0x230), -3, nullptr);
            if (!gate(13))
                return;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
            }
            if (node)
            {
                node->_86B4B0(0x58);
                if (node->m_Parameters)
                    node->m_Parameters[0x1ac / 4] = 0;
            }
            Node* const trig = ParamNode(node, 0x22c);
            if (trig)
                trig->TriggerGlobalScript(0x93, nullptr);
            if (!gate(14))
                return;
            t->StoreMethodInformation(&Proc_5CDE40, -1, nullptr, node, nullptr);
            if (!gate(15))
                return;
            blockF0CC();
            return;
        }
        if (state == 11)
        {
            if (!gate(11))
                return;
            blockF0CC();
            return;
        }
        if (state == 10)
        {
            if (!gate(10))
                return;
            if (node)
                node->_86B4B0(0x51);
            if ((int)ParamWord(node, 0x198) + 1 >= listCount())
            {
                Node* const dst = ParamNode(node, 0x230);
                SendScript(dst, -5, nullptr);
                if (!gate(12))
                    return;
                SendScript(dst, -3, nullptr);
                if (!gate(13))
                    return;
                if (dst)
                {
                    dst->_86B4B0(0x1a);
                    if (dst->m_Parameters)
                        dst->m_Parameters[0xa8 / 4] = 0;
                }
                if (node)
                {
                    node->_86B4B0(0x58);
                    if (node->m_Parameters)
                        node->m_Parameters[0x1ac / 4] = 0;
                }
                Node* const trig = ParamNode(node, 0x22c);
                if (trig)
                    trig->TriggerGlobalScript(0x93, nullptr);
                if (!gate(14))
                    return;
                t->StoreMethodInformation(&Proc_5CDE40, -1, nullptr, node, nullptr);
                if (!gate(15))
                    return;
                blockF0CC();
                return;
            }
            if (node)
            {
                node->_86B4B0(0x53);
                if (node->m_Parameters)
                    node->m_Parameters[0x198 / 4] += 1;
                node->_86B4B0(0x87);
                if (node->m_Parameters)
                    *reinterpret_cast<float*>(&node->m_Parameters[0x270 / 4]) = 0.0f;
            }
            t->StoreMethodInformation(&Proc_5CDE40, -1, &Proc_5CDE40, node, nullptr);
            if (!gate(11))
                return;
            blockF0CC();
            return;
        }
        if (state == 9)
        {
            if (!gate(9))
                return;
            uint32_t posFresh[3] = { 0, 0, 0 };
            WorldPos3(parent, posFresh);
            float d1[3], d2[3];
            for (int i = 0; i < 3; ++i)
            {
                d1[i] = slotFloat(8 + i) - *reinterpret_cast<float*>(&t->CurrentLocalSlot(5 + i));
                d2[i] = slotFloat(8 + i) - *reinterpret_cast<float*>(&posFresh[i]);
            }
            const float dist1 = d1[0] * d1[0] + d1[2] * d1[2] + d1[1] * d1[1];
            const float dist2 = d2[2] * d2[2] + d2[1] * d2[1] + d2[0] * d2[0];
            if (!(dist2 >= dist1))
            {
                blockF0CC();
                return;
            }
            if (node)
            {
                node->_86B4B0(0x87);
                if (node->m_Parameters)
                    *reinterpret_cast<float*>(&node->m_Parameters[0x270 / 4]) = 0.0f;
                node->_86B4B0(0x51);
            }
            if ((int)ParamWord(node, 0x198) + 1 >= listCount())
            {
                blockF0CC();
                return;
            }
            {
                uint32_t posS[3] = { 0, 0, 0 };
                WorldPos3(slotNode(4), posS);
                SendScript(ParamNode(node, 0x230), -19, posS);
            }
            if (!gate(10))
                return;
            if (node)
                node->_86B4B0(0x51);
            if ((int)ParamWord(node, 0x198) + 1 >= listCount())
            {
                Node* const dst = ParamNode(node, 0x230);
                SendScript(dst, -5, nullptr);
                if (!gate(12))
                    return;
                SendScript(dst, -3, nullptr);
                if (!gate(13))
                    return;
                if (dst)
                {
                    dst->_86B4B0(0x1a);
                    if (dst->m_Parameters)
                        dst->m_Parameters[0xa8 / 4] = 0;
                }
                if (node)
                {
                    node->_86B4B0(0x58);
                    if (node->m_Parameters)
                        node->m_Parameters[0x1ac / 4] = 0;
                }
                Node* const trig = ParamNode(node, 0x22c);
                if (trig)
                    trig->TriggerGlobalScript(0x93, nullptr);
                if (!gate(14))
                    return;
                t->StoreMethodInformation(&Proc_5CDE40, -1, nullptr, node, nullptr);
                if (!gate(15))
                    return;
                blockF0CC();
                return;
            }
            if (node)
            {
                node->_86B4B0(0x53);
                if (node->m_Parameters)
                    node->m_Parameters[0x198 / 4] += 1;
                node->_86B4B0(0x87);
                if (node->m_Parameters)
                    *reinterpret_cast<float*>(&node->m_Parameters[0x270 / 4]) = 0.0f;
            }
            t->StoreMethodInformation(&Proc_5CDE40, -1, &Proc_5CDE40, node, nullptr);
            if (!gate(11))
                return;
            blockF0CC();
            return;
        }
        if (state == 8)
        {
            if (!gate(8))
                return;
            blockEB1E();
            return;
        }
        if (state == 7)
        {
            if (!gate(7))
                return;
            blockTail1E4();
            return;
        }
        if (state == 6)
        {
            if (!gate(6))
                return;
            blockTail1E4();
            return;
        }
        if (state == 5)
        {
            if (!gate(5))
                return;
            blockTail1E4();
            return;
        }
        if (state == 4)
        {
            if (!gate(4))
                return;
            blockTail1E4();
            return;
        }
        if (state == 2 || state == 3)
        {
            if (!gate(3))
                return;
            blockFlag();
            return;
        }
        if (state == 0)
        {
            t->AdjustStackSize(0x18);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0x10;
            }
        }
        if (!gate(1))
            return;
        slotFloat(1) = 0.0f;
        slotFloat(2) = 0.0f;
        slotFloat(3) = 8.0f;
        t->CurrentLocalSlot(0) = 0;
        if (node)
        {
            node->_86B4B0(0x51);
            node->_86B4B0(0x52);
        }
        if (node && node->m_Parameters)
            node->m_Parameters[0x194 / 4] = listElem();
        if (node)
            node->_86B4B0(0x51);
        t->CurrentLocalSlot(4) = (int)listElem();
        {
            float pollF = 0.5f;
            if (hasProperty(slotNode(4), ParamWord(CacheScriptNode, 0x134)) != 0)
            {
                int pollBits = 0;
                Node* const target = slotNode(4);
                if (target && target->m_ScriptEntity)
                    target->GetScriptEntityPropertyValue(0x12c0, (uint8_t*)&pollBits);
                pollF = *reinterpret_cast<float*>(&pollBits);
                if (node)
                    node->_86B4B0(0x54);
            }
            else if (node)
            {
                node->_86B4B0(0x54);
            }
            if (node && node->m_Parameters)
                *reinterpret_cast<float*>(&node->m_Parameters[0x19c / 4]) = pollF;
        }
        if (raw28Bit0(slotNode(4)) != 0)
        {
            blockFlag();
            return;
        }
        blockParam1AC();
    }

    // Native 0x5CFF40 (registered handler, AddLocal x8): jump table
    // 0x5D025C, states 0..7: [0]=0x5CFF73, [1]=0x5D0056 gate1,
    // [2]=[3]=0x5D00AC gate3, [4]=0x5D0143 gate4, [5]=0x5D016B gate5,
    // [6]=[7]=0x5D0209 gate7; state >7 -> pop.
    // state 0: AdjustStackSize(0xE) (0x48E6A0); slots 1..8 =
    //   {0.0f, 0.0f, 0.0f, 1.0f} x2 from [0x9B70D4..0x9B70E0];
    //   CurrentScriptNode = frame node; node _86B4B0(0x62);
    //   params[0x1D4] = 0x15; fall through to gate1 (idx 1).
    // gate1, then: slot0 = 0; slots 1..4 = params[0x23C] node
    //   params[0xB0..0xBC]; frame-wait tail: state = 2,
    //   [thread+0x30] = frame+1. States 2/3 enter gate3 (idx 3):
    //   slot0 != 1 -> the same state-2 frame-wait tail. Else slot0=0;
    //   f = params[0xFC] (float); g = params[0x234] node params[0x10]
    //   (float); when g > f*f (comiss/jbe): v = that node's
    //   params[0x8]; params[0x230] node _86B4B0(0x1A), its
    //   params[0xA8] = v; params[0xD8] == 2 ->
    //   StoreMethodInformation(Proc_5CFF40, -1, &Proc_5CA840, node,
    //   nullptr) (0x48CDF0) + gate5, else the same with &Proc_5DCBD0 +
    //   gate4 (states 4/5 enter at gates 4/5). Sleep tail: state = 6,
    //   SetSleepTime(-1.0f, false) (0x48F2E0). When g <= f*f (or NaN):
    //   params[0x230] node _86B4B0(0x1A), params[0xA8]=0, _86B4B0(0x19),
    //   params[0xA4]=0; slot13 = 2; state-2 frame-wait tail. States 6/7
    //   enter gate7 (idx 7) and fall through to the sleep tail.
    // Gates: -1 -> pop, 1 -> return.
    static void Proc_5CFF40(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CFF40\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 7)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        if (state == 0)
        {
            t->AdjustStackSize(0xe);
            const float init4[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
            for (int i = 0; i < 4; ++i)
            {
                const uint32_t bits = *reinterpret_cast<const uint32_t*>(&init4[i]);
                t->CurrentLocalSlot(1 + i) = (int)bits;
                t->CurrentLocalSlot(5 + i) = (int)bits;
            }
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0x15;
            }
        }
        if (state <= 1)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(1);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            t->CurrentLocalSlot(0) = 0;
            Node* const src = ParamNode(node, 0x23c);
            for (int i = 0; i < 4; ++i)
                t->CurrentLocalSlot(1 + i) = (int)ParamWord(src, 0xb0 + 4 * i);
            t->SetCurrentStackState(2);
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
            return;
        }
        if (state <= 3)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(3);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            if (t->CurrentLocalSlot(0) != 1)
            {
                t->SetCurrentStackState(2);
                t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
                return;
            }
            t->CurrentLocalSlot(0) = 0;
            const float f = ParamFloat(node, 0xfc);
            Node* const p234 = ParamNode(node, 0x234);
            Node* const p230 = ParamNode(node, 0x230);
            const float g = ParamFloat(p234, 0x10);
            if (g > f * f)
            {
                const uint32_t v = ParamWord(p234, 0x8);
                if (p230)
                {
                    p230->_86B4B0(0x1a);
                    if (p230->m_Parameters)
                        p230->m_Parameters[0xa8 / 4] = v;
                }
                int gateIndex;
                if (ParamWord(node, 0xd8) == 2)
                {
                    t->StoreMethodInformation(&Proc_5CFF40, -1, &Proc_5CA840, node, nullptr);
                    gateIndex = 5;
                }
                else
                {
                    t->StoreMethodInformation(&Proc_5CFF40, -1, &Proc_5DCBD0, node, nullptr);
                    gateIndex = 4;
                }
                if (t->HasSavedCallStack())
                {
                    const int result = t->PopFromStackAndSetCurrent(gateIndex);
                    if (result == -1)
                    {
                        t->PopFromCallstack();
                        return;
                    }
                    if (result == 1)
                        return;
                }
                t->SetCurrentStackState(6);
                t->SetSleepTime(-1.0f, false);
                return;
            }
            if (p230)
            {
                p230->_86B4B0(0x1a);
                if (p230->m_Parameters)
                    p230->m_Parameters[0xa8 / 4] = 0;
                p230->_86B4B0(0x19);
                if (p230->m_Parameters)
                    p230->m_Parameters[0xa4 / 4] = 0;
            }
            t->CurrentLocalSlot(13) = 2;
            t->SetCurrentStackState(2);
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
            return;
        }
        if (state <= 5)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(state);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            t->SetCurrentStackState(6);
            t->SetSleepTime(-1.0f, false);
            return;
        }
        if (t->HasSavedCallStack())
        {
            const int result = t->PopFromStackAndSetCurrent(7);
            if (result == -1)
            {
                t->PopFromCallstack();
                return;
            }
            if (result == 1)
                return;
        }
        t->SetCurrentStackState(6);
        t->SetSleepTime(-1.0f, false);
    }

    // Native 0x5D0890 (registered handler, AddLocal x5): jump table
    // 0x5D10B0, states 0..13: [0]=0x5D08CA init, [1]=0x5D08EF gate1,
    // [2]=0x5D0930 gate2, [3]=0x5D099E gate3, [4]=0x5D0A27 gate4,
    // [5]=0x5D0BDA gate5, [6]=0x5D0D34 gate6, [7]=[8]=0x5D0C81 gate8,
    // [9]=0x5D0DB7 gate9, [10]=0x5D0E39 gate10, [11]=0x5D0FEC gate11,
    // [12]=[13]=0x5D0CAB gate13; state >13 -> pop. Slots 0..6
    // (AdjustStackSize(7)): slot0/slot1 flags, slots 2..4 vector,
    // slot5 length, slot6 rand value.
    // state 0: AdjustStackSize(7) (0x48E6A0); CurrentScriptNode =
    //   frame node; node _86B4B0(0x62); params[0x1D4] = 0x16;
    //   fall through to gate1 (idx 1).
    // gate1, then params[0x230] send -45 (0x869E60); gate2 (idx 2;
    //   state 2 enters at gate2), then node _86B4B0(0x3D), slot0 = 0,
    //   params[0x120] = 0, slot1 = 0, parent params[0x9C] node send -3
    //   with buf = {6, 0.16f bits ([0x9BE29C]), 0}; gate3 (idx 3; state
    //   3 enters at gate3). params[0x48] (float) not > 0.0f -> pop
    //   (comiss/jbe). Convert block: parent ConvertDirectionToWorldSpace
    //   (0x88C9C0, in = {0.0f, 0.0f, -1.0f ([0x9B3364])}) -> slots 2..4.
    //   Gate4 (idx 4; state 4 enters at gate4): if the params[0x234]
    //   node's params[0x8] node is present, slots 2..4 = worldpos(parent)
    //   (0x88CA80) - worldpos(that node) (0x88CA80); a zero word skips
    //   gate5. Gate5 (idx 5; state 5 enters at gate5). Length block:
    //   slot5 = sqrt(slot2^2 + slot4^2 + slot3^2) (x87); params[0x48] <
    //   slot5 (fcomip, jae taken otherwise) -> pop.
    // Check block (0x5D0CC5; states 12/13 enter it after gate13 (idx 13)
    //   at 0x5D0CAB): params[0x48] < slot5 (comiss/jb) -> pop; slot1 != 0
    //   -> convert tail. Else slot6 = Rand_number (0x484FA0 on tBuiltin);
    //   params[0x94] (float) * 0.01f ([0x9B342C]) < slot6 (comiss/jb) ->
    //   params[0x230] send -80, gate9 (idx 9; state 9 enters at gate9),
    //   slot1 = 1, convert tail. Otherwise slot0 = 1, params[0x230]
    //   send -40, gate6 (idx 6; state 6 enters at gate6; states 7/8
    //   enter gate8 (idx 8) at 0x5D0C81), then slot0 == 1 ->
    //   frame-wait tail state 7 ([thread+0x30] = frame+1), else
    //   slot1 = 0 and the convert tail.
    // Convert tail (0x5D0DE0): the convert block above, gate10 (idx 10;
    //   state 10 enters at gate10), the distance block above with
    //   gate11 (idx 11; state 11 enters at gate11), the length block,
    //   then frame-wait tail state 12. Gates: -1 -> pop, 1 -> return.
    static void Proc_5D0890(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5D0890\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 13)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                t->PopFromCallstack();
                return false;
            }
            return result != 1;
        };
        auto slotFloat = [&](int i) -> float& {
            return *reinterpret_cast<float*>(&t->CurrentLocalSlot(i));
        };
        auto frameWaitTail = [&](int tailState) {
            t->SetCurrentStackState(tailState);
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
        };
        auto convertDir = [&]() {
            Node* const parent = node ? node->m_Parent : nullptr;
            float inDir[3] = { 0.0f, 0.0f, -1.0f };
            uint32_t convBuf[6] = { 0, 0, 0,
                                    *reinterpret_cast<uint32_t*>(&inDir[0]),
                                    *reinterpret_cast<uint32_t*>(&inDir[1]),
                                    *reinterpret_cast<uint32_t*>(&inDir[2]) };
            if (parent)
                parent->ConvertDirectionToWorldSpace((int*)convBuf);
            for (int i = 0; i < 3; ++i)
                slotFloat(2 + i) = *reinterpret_cast<float*>(&convBuf[i]);
        };
        auto distCalc = [&]() -> bool {
            Node* const child = ParamNode(ParamNode(node, 0x234), 0x8);
            if (!child)
                return false;
            uint32_t posA[3] = { 0, 0, 0 };
            WorldPos3(node ? node->m_Parent : nullptr, posA);
            uint32_t posB[3] = { 0, 0, 0 };
            WorldPos3(child, posB);
            for (int i = 0; i < 3; ++i)
                slotFloat(2 + i) = *reinterpret_cast<float*>(&posA[i]) - *reinterpret_cast<float*>(&posB[i]);
            return true;
        };
        auto lengthCalc = [&]() {
            const double d0 = slotFloat(2), d1 = slotFloat(3), d2 = slotFloat(4);
            slotFloat(5) = (float)std::sqrt(d0 * d0 + d2 * d2 + d1 * d1);
        };
        auto convertTail = [&]() -> bool {
            convertDir();
            if (!gate(10))
                return false;
            if (distCalc() && !gate(11))
                return false;
            lengthCalc();
            frameWaitTail(12);
            return true;
        };
        auto slot0Check = [&]() -> bool {
            if (t->CurrentLocalSlot(0) == 1)
            {
                frameWaitTail(7);
                return false;
            }
            t->CurrentLocalSlot(1) = 0;
            return true;
        };
        auto checkBlock = [&]() -> bool {
            if (!(ParamFloat(node, 0x48) >= slotFloat(5)))
            {
                t->PopFromCallstack();
                return false;
            }
            if (t->CurrentLocalSlot(1) != 0)
                return true;
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            slotFloat(6) = rf;
            if (ParamFloat(node, 0x94) * 0.01f < rf)
            {
                SendScript(ParamNode(node, 0x230), -80, nullptr);
                if (!gate(9))
                    return false;
                t->CurrentLocalSlot(1) = 1;
                return true;
            }
            t->CurrentLocalSlot(0) = 1;
            SendScript(ParamNode(node, 0x230), -40, nullptr);
            if (!gate(6))
                return false;
            return slot0Check();
        };
        if (state >= 12)
        {
            if (!gate(13))
                return;
            if (checkBlock())
                convertTail();
            return;
        }
        if (state == 9)
        {
            if (!gate(9))
                return;
            t->CurrentLocalSlot(1) = 1;
            convertTail();
            return;
        }
        if (state == 10)
        {
            if (!gate(10))
                return;
            if (distCalc() && !gate(11))
                return;
            lengthCalc();
            frameWaitTail(12);
            return;
        }
        if (state == 11)
        {
            if (!gate(11))
                return;
            lengthCalc();
            frameWaitTail(12);
            return;
        }
        if (state == 6)
        {
            if (!gate(6))
                return;
            if (slot0Check())
                convertTail();
            return;
        }
        if (state == 7 || state == 8)
        {
            if (!gate(8))
                return;
            if (slot0Check())
                convertTail();
            return;
        }
        if (state == 0)
        {
            t->AdjustStackSize(7);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0x16;
            }
        }
        if (state <= 1)
        {
            if (!gate(1))
                return;
            SendScript(ParamNode(node, 0x230), -45, nullptr);
        }
        if (state <= 2)
        {
            if (!gate(2))
                return;
            if (node)
                node->_86B4B0(0x3d);
            t->CurrentLocalSlot(0) = 0;
            if (node && node->m_Parameters)
                node->m_Parameters[0x120 / 4] = 0;
            t->CurrentLocalSlot(1) = 0;
            float bt = 0.16f;
            uint32_t sendBuf[3] = { 6, *reinterpret_cast<uint32_t*>(&bt), 0 };
            SendScript(ParamNode(node ? node->m_Parent : nullptr, 0x9c), -3, sendBuf);
        }
        if (state <= 3)
        {
            if (!gate(3))
                return;
            if (!(ParamFloat(node, 0x48) > 0.0f))
            {
                t->PopFromCallstack();
                return;
            }
            convertDir();
        }
        if (state <= 4)
        {
            if (!gate(4))
                return;
            if (distCalc() && !gate(5))
                return;
        }
        else if (!gate(5))
        {
            return;
        }
        lengthCalc();
        if (!(ParamFloat(node, 0x48) >= slotFloat(5)))
        {
            t->PopFromCallstack();
            return;
        }
        if (checkBlock())
            convertTail();
    }

    // Native 0x5D1170 (registered handler, AddLocal x4): jump table
    // 0x5D1B80, states 0..27: [0]=0x5D11A7 init, [1]=0x5D11CC gate1,
    // [2]=0x5D1220 gate2, [3]=0x5D1396 gate3, [4]=0x5D1515 gate4,
    // [5]=0x5D15EB gate5, [6]=0x5D161C gate6, [7]=0x5D164D gate7,
    // [8]=[9]=0x5D168F gate9, [10]=0x5D16E7 gate10, [11]=0x5D1738
    // gate11, [12]=0x5D1769 gate12, [13]=0x5D17B3 gate13,
    // [14]=0x5D181E gate14, [15]=0x5D186C gate15, [16]=0x5D18A5
    // gate16, [17]=0x5D19DB gate17, [18]=0x5D1A1C gate18,
    // [19]=0x5D1AD9 gate19, [20]=[21]=0x5D18D3 gate21,
    // [22]=0x5D1B32 gate22, [23]=[24]=0x5D18F9 gate24,
    // [25]=0x5D1969 gate25, [26]=[27]=0x5D19AA gate27; state >27 ->
    // pop. Slots: 0..2 vector, slot3 rand-integer result, slot4 float
    // sleep time, slot5 float.
    // state 0: AdjustStackSize(6) (0x48E6A0); CurrentScriptNode =
    //   frame node; node _86B4B0(0x62); params[0x1D4] = 0x17;
    //   fall through to gate1 (idx 1).
    // gate1, then params[0x230] node _86B4B0(0x1A), its params[0xA8] = 0,
    //   params[0x22C] TriggerGlobalScript(0x93, nullptr) (0x86A340);
    //   gate2 (idx 2; state 2 enters at gate2), then slots 0..2 =
    //   params[0x110..0x118] (floats) - worldpos(parent) (0x88CA80);
    //   gate3 (idx 3; state 3 enters at gate3): worldpos(parent) again,
    //   node _86B4B0(0x42), params[0x13C..0x144] = worldpos - slots 0..2;
    //   gate4 (idx 4; state 4 enters at gate4): params[0x230] node
    //   _86B4B0(0x19), params[0xA4] = 1, _86B4B0(0x1A), params[0xA8] = 0,
    //   _86B4B0(0x1B), params[0x230] params[0xAC..0xB4] = params[0x13C..],
    //   parent params[0x9C] node send -3 (0x869E60) with
    //   buf = {2, 0.16f ([0x9BE29C]), 0}; gate5 (idx 5; state 5 enters
    //   at gate5): params[0x234] send -2; gate6 (idx 6; state 6 enters
    //   at gate6): params[0x234] send -7; gate7 (idx 7; state 7 enters
    //   at gate7). Sleep tail: state = 8, SetSleepTime(0.2f, false)
    //   (0x48F2E0, bits 0x3E4CCCCD).
    // States 8/9 enter gate9 (idx 9), then parent params[0x9C] node
    //   send -3 with buf = {5, 3.0f ([0x9B3798]), 0}; gate10 (idx 10;
    //   state 10 enters at gate10): params[0x230] node _86B4B0(0x19),
    //   params[0xA4] = 0, params[0x230] send -81 (0xFFFFFFAF); gate11
    //   (idx 11; state 11 enters at gate11): params[0x230] send -5;
    //   gate12 (idx 12; state 12 enters at gate12). The params[0x238]
    //   blocks: params[0x28] != 0 and params[0x20] != 0 -> params[0x20]
    //   node send -11 (gate13 (idx 13; state 13 enters at gate13) in
    //   between), then params[0x238] _86B4B0(5), params[0x20] = 0; the
    //   same shape on params[0x2C]/params[0x24] with gate14 (idx 14;
    //   state 14 enters at gate14), _86B4B0(6), params[0x24] = 0. Then
    //   params[0x238] send -9; gate15 (idx 15; state 15 enters at
    //   gate15); parent send -14 with buf = {0}; gate16 (idx 16; state
    //   16 enters at gate16) -> phase 3.
    // Phase 3 (0x5D19CC): params[0x230] send -70; gate17 (idx 17; state
    //   17 enters at gate17); params[0x240] send -12; gate18 (idx 18;
    //   state 18 enters at gate18); ri = Rand_integer (0x484F80 on
    //   tBuiltin, buf = {out, 2} so the bound at buf[1] is 2) -> slot3;
    //   slot4 = Rand_number (0x484FA0) * 3.0f ([0x9B3798]);
    //   slot5 = Rand_number * 500.0f ([0x9BFBD8]); params[0x230] send -2
    //   with buf = {-slot5} (single float at the stack temp). ri == 0 ->
    //   gate19 (idx 19; state 19 enters at gate19) and sleep tail
    //   state = 20 with slot4; ri != 0 -> gate22 (idx 22; state 22
    //   enters at gate22) and sleep tail state = 23 with slot4.
    // Wake tails: states 20/21 enter gate21 (idx 21) and states 23/24
    //   enter gate24 (idx 24), both -> 0x5D191B block: slot4 =
    //   Rand_number * 3.0f, params[0x230] send -2 with buf = {0.0f},
    //   gate25 (idx 25; state 25 enters at gate25), sleep tail
    //   state = 26 with slot4. States 26/27 enter gate27 (idx 27) ->
    //   phase 3. Gates: -1 -> pop, 1 -> return.
    static void Proc_5D1170(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5D1170\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 27)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        Node* const parent = node ? node->m_Parent : nullptr;
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                t->PopFromCallstack();
                return false;
            }
            return result != 1;
        };
        auto slotFloat = [&](int i) -> float& {
            return *reinterpret_cast<float*>(&t->CurrentLocalSlot(i));
        };
        auto randBlock = [&]() -> bool {
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            slotFloat(4) = rf * 3.0f;
            float zero = 0.0f;
            uint32_t sendBuf[1] = { *reinterpret_cast<uint32_t*>(&zero) };
            SendScript(ParamNode(node, 0x230), -2, sendBuf);
            if (!gate(25))
                return false;
            t->SetCurrentStackState(26);
            t->SetSleepTime(slotFloat(4), false);
            return true;
        };
        auto randCalcPhase3 = [&]() -> bool {
            int riBuf[2] = { 0, 2 };
            if (tBuiltin)
                tBuiltin->Rand_integer(riBuf);
            const int ri = riBuf[0];
            t->CurrentLocalSlot(3) = ri;
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            slotFloat(4) = rf * 3.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            slotFloat(5) = rf * 500.0f;
            float negSlot5 = -slotFloat(5);
            uint32_t sendBuf[1] = { *reinterpret_cast<uint32_t*>(&negSlot5) };
            SendScript(ParamNode(node, 0x230), -2, sendBuf);
            if (ri == 0)
            {
                if (!gate(19))
                    return false;
                t->SetCurrentStackState(20);
                t->SetSleepTime(slotFloat(4), false);
                return true;
            }
            if (!gate(22))
                return false;
            t->SetCurrentStackState(23);
            t->SetSleepTime(slotFloat(4), false);
            return true;
        };
        auto phase3 = [&]() -> bool {
            SendScript(ParamNode(node, 0x230), -70, nullptr);
            if (!gate(17))
                return false;
            SendScript(ParamNode(node, 0x240), -12, nullptr);
            if (!gate(18))
                return false;
            return randCalcPhase3();
        };
        auto afterGate15 = [&]() -> bool {
            uint32_t sendBuf[1] = { 0 };
            SendScript(parent, -14, sendBuf);
            if (!gate(16))
                return false;
            return phase3();
        };
        auto afterBlockB = [&]() -> bool {
            SendScript(ParamNode(node, 0x238), -9, nullptr);
            if (!gate(15))
                return false;
            return afterGate15();
        };
        auto blockB = [&]() -> bool {
            Node* const p238 = ParamNode(node, 0x238);
            if (ParamWord(p238, 0x2c) != 0 && ParamWord(p238, 0x24) != 0)
            {
                SendScript(ParamNode(p238, 0x24), -11, nullptr);
                if (!gate(14))
                    return false;
                if (p238)
                {
                    p238->_86B4B0(6);
                    if (p238->m_Parameters)
                        p238->m_Parameters[0x24 / 4] = 0;
                }
            }
            return afterBlockB();
        };
        auto blockAB = [&]() -> bool {
            Node* const p238 = ParamNode(node, 0x238);
            if (ParamWord(p238, 0x28) != 0 && ParamWord(p238, 0x20) != 0)
            {
                SendScript(ParamNode(p238, 0x20), -11, nullptr);
                if (!gate(13))
                    return false;
                if (p238)
                {
                    p238->_86B4B0(5);
                    if (p238->m_Parameters)
                        p238->m_Parameters[0x20 / 4] = 0;
                }
            }
            return blockB();
        };
        auto fromGate11 = [&]() -> bool {
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!gate(12))
                return false;
            return blockAB();
        };
        auto fromGate10 = [&]() -> bool {
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 0;
                SendScript(dst, -81, nullptr);
            }
            if (!gate(11))
                return false;
            return fromGate11();
        };
        auto fromGate9 = [&]() -> bool {
            float bt = 3.0f;
            uint32_t sendBuf[3] = { 5, *reinterpret_cast<uint32_t*>(&bt), 0 };
            SendScript(ParamNode(parent, 0x9c), -3, sendBuf);
            if (!gate(10))
                return false;
            return fromGate10();
        };
        if (state >= 26)
        {
            if (!gate(27))
                return;
            phase3();
            return;
        }
        if (state == 25)
        {
            if (!gate(25))
                return;
            t->SetCurrentStackState(26);
            t->SetSleepTime(slotFloat(4), false);
            return;
        }
        if (state >= 23)
        {
            if (!gate(24))
                return;
            randBlock();
            return;
        }
        if (state == 22)
        {
            if (!gate(22))
                return;
            t->SetCurrentStackState(23);
            t->SetSleepTime(slotFloat(4), false);
            return;
        }
        if (state >= 20)
        {
            if (!gate(21))
                return;
            randBlock();
            return;
        }
        if (state == 19)
        {
            if (!gate(19))
                return;
            t->SetCurrentStackState(20);
            t->SetSleepTime(slotFloat(4), false);
            return;
        }
        if (state == 18)
        {
            if (!gate(18))
                return;
            randCalcPhase3();
            return;
        }
        if (state == 17)
        {
            if (!gate(17))
                return;
            SendScript(ParamNode(node, 0x240), -12, nullptr);
            if (!gate(18))
                return;
            randCalcPhase3();
            return;
        }
        if (state == 16)
        {
            if (!gate(16))
                return;
            phase3();
            return;
        }
        if (state == 15)
        {
            if (!gate(15))
                return;
            afterGate15();
            return;
        }
        if (state == 14)
        {
            if (!gate(14))
                return;
            Node* const p238 = ParamNode(node, 0x238);
            if (p238)
            {
                p238->_86B4B0(6);
                if (p238->m_Parameters)
                    p238->m_Parameters[0x24 / 4] = 0;
            }
            afterBlockB();
            return;
        }
        if (state == 13)
        {
            if (!gate(13))
                return;
            Node* const p238 = ParamNode(node, 0x238);
            if (p238)
            {
                p238->_86B4B0(5);
                if (p238->m_Parameters)
                    p238->m_Parameters[0x20 / 4] = 0;
            }
            blockB();
            return;
        }
        if (state == 12)
        {
            if (!gate(12))
                return;
            blockAB();
            return;
        }
        if (state == 11)
        {
            if (!gate(11))
                return;
            fromGate11();
            return;
        }
        if (state == 10)
        {
            if (!gate(10))
                return;
            fromGate10();
            return;
        }
        if (state >= 8)
        {
            if (!gate(9))
                return;
            fromGate9();
            return;
        }
        if (state == 0)
        {
            t->AdjustStackSize(6);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0x17;
            }
        }
        if (state <= 1)
        {
            if (!gate(1))
                return;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
            }
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
        }
        if (state <= 2)
        {
            if (!gate(2))
                return;
            uint32_t pos[3] = { 0, 0, 0 };
            WorldPos3(parent, pos);
            for (int i = 0; i < 3; ++i)
                slotFloat(i) = ParamFloat(node, 0x110 + 4 * i) - *reinterpret_cast<float*>(&pos[i]);
        }
        if (state <= 3)
        {
            if (!gate(3))
                return;
            uint32_t pos[3] = { 0, 0, 0 };
            WorldPos3(parent, pos);
            if (node)
                node->_86B4B0(0x42);
            if (node && node->m_Parameters)
            {
                for (int i = 0; i < 3; ++i)
                {
                    float v = *reinterpret_cast<float*>(&pos[i]) - slotFloat(i);
                    node->m_Parameters[(0x13c + 4 * i) / 4] = *reinterpret_cast<uint32_t*>(&v);
                }
            }
        }
        if (state <= 4)
        {
            if (!gate(4))
                return;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 1;
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
                dst->_86B4B0(0x1b);
                if (dst->m_Parameters)
                {
                    for (int i = 0; i < 3; ++i)
                        dst->m_Parameters[(0xac + 4 * i) / 4] = ParamWord(node, 0x13c + 4 * i);
                }
            }
            float bt = 0.16f;
            uint32_t sendBuf[3] = { 2, *reinterpret_cast<uint32_t*>(&bt), 0 };
            SendScript(ParamNode(parent, 0x9c), -3, sendBuf);
        }
        if (state <= 5)
        {
            if (!gate(5))
                return;
            SendScript(ParamNode(node, 0x234), -2, nullptr);
        }
        if (state <= 6)
        {
            if (!gate(6))
                return;
            SendScript(ParamNode(node, 0x234), -7, nullptr);
        }
        if (!gate(7))
            return;
        t->SetCurrentStackState(8);
        t->SetSleepTime(0.2f, false);
    }

    // Native 0x5D1E00 (registered handler, AddLocal x1): jump table
    // 0x5D2550, states 0..7: [0]=0x5D1E33, [1]=0x5D1E58 gate1,
    // [2]=0x5D1EB0 gate2, [3]=0x5D2026 gate3, [4]=0x5D20D7 gate4,
    // [5]=0x5D24E5 gate5, [6]=[7]=0x5D251F gate7; state >7 -> pop.
    // state 0: AdjustStackSize(3) (0x48E6A0); CurrentScriptNode =
    //   frame node; node _86B4B0(0x62); params[0x1D4] = 0x1D;
    //   fall through to gate1 (idx 1).
    // gate1, then parent params[0x9C] node send -3 (0x869E60) with
    //   buf = {2, 2.0f ([0x9B363C]), 0}; gate2 (idx 2; state 2 enters
    //   at gate2), then slots 0..2 = worldpos(parent) (0x88CA80) -
    //   params[0x1F4..0x1FC] (floats, component-wise); gate3 (idx 3;
    //   state 3 enters at gate3), then slot1 =
    //   worldpos(parent).y (0x88CA80 re-read; state 4 enters after
    //   xorps xmm0 at 0x5D20D7, skipping the slot1 store). Gate4
    //   (idx 4). Then the slot vector (s0, s1, s2): squared length
    //   (s0*s0 + s2*s2) + s1*s1 (SSE) compared to 0.0f by
    //   ucomiss/lahf/jp (jp taken iff not equal, incl. NaN): != 0 ->
    //   vec = s * (1.0f / sqrt(squared length)) computed in the x87
    //   (0x5D21D8-0x5D2256, fdivrs 1.0f [0x9B33EC]); == 0 -> vec = s.
    //   scale = Rand_number (0x484FA0 on tBuiltin) * 10.0f
    //   ([0x9B3BA8]) + 5.0f ([0x9BBEC8]); slots 0..2 = vec * scale;
    //   final = slots + worldpos(params[0x20C] node) (0x88CA80);
    //   params[0x22C] node TriggerGlobalScript(0x5E4, buf) (0x86A340)
    //   with buf = {final.x, final.y, final.z, CacheScriptNode
    //   ([0xA3B58C]) params[0x1E4]}. Gate5 (idx 5; state 5 enters at
    //   gate5). Sleep tail: state = 6, SetSleepTime(-1.0f, false)
    //   (0x48F2E0). States 6/7 enter gate7 (idx 7; no saved callstack
    //   -> pop, result 1 -> return, otherwise pop). Gates: -1 -> pop,
    //   1 -> return.
    static void Proc_5D1E00(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5D1E00\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 7)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                t->PopFromCallstack();
                return false;
            }
            return result != 1;
        };
        auto slotFloat = [&](int i) -> float& {
            return *reinterpret_cast<float*>(&t->CurrentLocalSlot(i));
        };
        if (state >= 6)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(7);
                if (result == 1)
                    return;
            }
            t->PopFromCallstack();
            return;
        }
        if (state == 0)
        {
            t->AdjustStackSize(3);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0x1d;
            }
        }
        if (state <= 1)
        {
            if (!gate(1))
                return;
            float two = 2.0f;
            uint32_t sendBuf[3] = { 2, *reinterpret_cast<uint32_t*>(&two), 0 };
            SendScript(ParamNode(node ? node->m_Parent : nullptr, 0x9c), -3, sendBuf);
        }
        if (state <= 2)
        {
            if (!gate(2))
                return;
            uint32_t pos[3] = { 0, 0, 0 };
            WorldPos3(node ? node->m_Parent : nullptr, pos);
            for (int i = 0; i < 3; ++i)
            {
                const float p = *reinterpret_cast<float*>(&pos[i]);
                slotFloat(i) = p - ParamFloat(node, 0x1f4 + 4 * i);
            }
        }
        if (state <= 3)
        {
            if (!gate(3))
                return;
            uint32_t pos[3] = { 0, 0, 0 };
            WorldPos3(node ? node->m_Parent : nullptr, pos);
            slotFloat(1) = *reinterpret_cast<float*>(&pos[1]);
        }
        if (state <= 4)
        {
            if (!gate(4))
                return;
            float s[3];
            for (int i = 0; i < 3; ++i)
                s[i] = slotFloat(i);
            float vec[3] = { s[0], s[1], s[2] };
            const float lenSq = s[0] * s[0] + s[2] * s[2] + s[1] * s[1];
            if (lenSq != 0.0f)
            {
                const double d0 = s[0], d1 = s[1], d2 = s[2];
                const double sq = d0 * d0 + d2 * d2 + d1 * d1;
                const double scaleInv = 1.0 / std::sqrt(sq);
                vec[0] = (float)(d0 * scaleInv);
                vec[1] = (float)(d1 * scaleInv);
                vec[2] = (float)(d2 * scaleInv);
            }
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            const float scale = rf * 10.0f + 5.0f;
            for (int i = 0; i < 3; ++i)
            {
                vec[i] = vec[i] * scale;
                slotFloat(i) = vec[i];
            }
            uint32_t posT[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(node, 0x20c), posT);
            float finalVec[3];
            for (int i = 0; i < 3; ++i)
                finalVec[i] = vec[i] + *reinterpret_cast<float*>(&posT[i]);
            uint32_t trigBuf[4];
            for (int i = 0; i < 3; ++i)
                trigBuf[i] = *reinterpret_cast<uint32_t*>(&finalVec[i]);
            trigBuf[3] = ParamWord(CacheScriptNode, 0x1e4);
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x5e4, trigBuf);
        }
        if (!gate(5))
            return;
        t->SetCurrentStackState(6);
        t->SetSleepTime(-1.0f, false);
    }

    // Native 0x5D5E00 (registered handler, AddLocal x13): jump table
    // 0x5D6928, states 0..26: [0]=0x5D5E33 init, [1]=0x5D5F16 gate1,
    // [2]=0x5D5F6F gate2, [3]=0x5D5FD0 gate3 (shared gate at
    // 0x5D6239), [4]=0x5D62B6 gate4, [5]=0x5D68AF gate5,
    // [6]=[7]=0x5D5FE2 gate7 (shared gate at 0x5D60F7),
    // [8]=0x5D6825 gate8, [9]=0x5D67E0 gate9,
    // [10]=[11]=0x5D5FF4 gate11 (shared), [12]=[13]=0x5D6006 gate13,
    // [14]=0x5D6047 gate14, [15]=[16]=0x5D60B2 gate16,
    // [17]=0x5D60E3 gate17 (shared), [18]=0x5D671B gate18,
    // [19]=0x5D66E6 gate19, [20]=[21]=0x5D60EE gate21 (shared),
    // [22]=0x5D6173 gate22, [23]=[24]=0x5D61BC gate24,
    // [25]=0x5D6230 gate25 (shared), [26]=0x5D6275 gate26; state >26
    // -> pop. (AdjustStackSize(0x13) in state 0, slots 0..18; slot4
    // is left untouched by the state-0 init.)
    // state 0: AdjustStackSize(0x13) (0x48E6A0); slots 0..3 =
    //   {0.0f, 0.0f, 0.0f, 1.0f} and slots 5..8 the same, loaded from
    //   [0x9B70D4..0x9B70E0]; CurrentScriptNode = frame node; node
    //   _86B4B0(0x62); params[0x1D4] = 0x14; fall through to gate1.
    // gate1, then slots 0..3 = params[0x238] node's params[0xB0..0xBC]
    //   (raw words), params[0x22C] TriggerGlobalScript(0x93, nullptr)
    //   (0x86A340); gate2 (idx 2), then params[0x230] node _86B4B0(0x1A),
    //   its params[0xA8] = params[0x234] node's params[0x8] word, parent
    //   send -14 with buf = {1} (0x869E60); gate3 (idx 3; shared gate
    //   also used at idx 25) -> send block: params[0x230] send -5;
    //   gate4 (idx 4; state 4 enters at gate4) -> rand/cascade block.
    // Rand/cascade block (0x5D62D8): sum = params[0x88]+[0x8C]+[0x90]+
    //   [0x94]+[0x98]+[0x9C]+[0xA0]+[0xA4] (floats, sequential addss);
    //   slot10 = 100.0f ([0x9B39C0]) - sum; slot11 = slot10 > 0.0f ?
    //   Rand_number (0x484FA0 on tBuiltin) * 100.0f : sum * Rand_number
    //   (comiss/jbe incl. unordered); node _86B4B0(0x72). Count =
    //   [list+8] / type Size ([0xA3BB04] +0x24) for the list(integer)
    //   value at params[0x21C]; count != 0 -> post block. count == 0 ->
    //   the op-9 cascade (each push preceded by node _86B4B0(0x72)):
    //   !(params[0x8C] < slot11) -> push 2; else !(sum(0x88..0x8C) <
    //   slot11) -> push 1; else !(sum(..0x90) < slot11) -> push 2, 1;
    //   else !(sum(..0x94) < slot11) -> push 3; else !(sum(..0x98) <
    //   slot11) -> push 3, 2, 1; else !(sum(..0x9C) < slot11) -> push 3,
    //   1; else !(sum(..0xA0) < slot11) -> push 1, 3, 2; else !(sum(..0xA4)
    //   < slot11) -> push 2, 3, 2; else push 0 (comiss/jb incl.
    //   unordered at every compare). Pushes are PerformOperation op 9
    //   (vtable+0x44; the type global [0xA3BB04] is GlobalScriptsArray
    //   [216] list(integer), as in State_5CF8F0) with the repo
    //   pointer-array adaptation {(int*)(intptr_t)idx, (int*)&listWord}.
    // Post block (0x5D65DA): node _86B4B0(0x72); count <= 0 (idiv/test/
    //   jle) -> after block. Else node _86B4B0(0x72); slot12 =
    //   [[list+4]+4] first element word (list(integer) type Size
    //   stride idiom); node _86B4B0(0x72); PerformOperation op 4
    //   (erase(integer)) on [0xA3BB04] with pointer-array params
    //   {&idx0, (int*)&listWord}. By slot12: 0 -> params[0x230] send
    //   -5, gate5 (idx 5; state 5 enters at gate5), sleep tail state 6
    //   with slot13 = params[0x60] + (params[0x64]-params[0x60]) *
    //   Rand_number; 1 -> frame-wait tail state 12; 2 -> ri =
    //   Rand_integer (0x484F80, buf[1] = 2) + 1 -> slot14: ==1 send -78
    //   gate8 (idx 8; state 8 enters at gate8), ==2 send -79 gate9
    //   (idx 9; state 9 enters at gate9), other -> sleep10 tail:
    //   slot15 = params[0x4C] + (params[0x50]-params[0x4C]) *
    //   Rand_number, state = 10, SetSleepTime(slot15, false); 3 ->
    //   slot17 = 1 (cleared to 0 when params[0x234] node's params[0x8]
    //   != 0 and its params[0x10] > params[0xBC]^2, comiss/jbe), slot17
    //   == 0 -> after block; else ri = Rand_integer (buf[1] = 1) + 1 ->
    //   slot14: ==1 send -41 gate18 (idx 18; state 18 enters at
    //   gate18), ==2 send -42 gate19 (idx 19; state 19 enters at
    //   gate19), other -> sleep20 tail: state = 20,
    //   SetSleepTime(2.0f, false) (bits 0x40000000); any other slot12
    //   -> after block.
    // After block (0x5D6110; also the target of shared gates 7/11/17/
    //   21): if params[0x234] node's params[0x8] != 0 and its
    //   params[0x10] > (params[0xFC] + 2.0f ([0x9B363C]))^2
    //   (comiss/jbe): params[0x230] node _86B4B0(0x1A), params[0xA8] = 0,
    //   params[0x22C] TriggerGlobalScript(0x93, nullptr), gate22 (idx
    //   22; state 22 enters at gate22). Push tail: state = 23,
    //   PushToCallStack(Proc_5D0890, 0, node, nullptr) (0x48E700; the
    //   native dummy [0xA3B7BC] is passed null per file precedent), return.
    // Gate13 block (states 12/13): params[0x230] send -76 (0xFFFFFFB4);
    //   gate14 (idx 14; state 14 enters at gate14): slot16 =
    //   params[0x54] + (params[0x58]-params[0x54]) * Rand_number, sleep
    //   tail state = 15 with slot16. Gate16 block (states 15/16):
    //   params[0x230] send -45 (0xFFFFFFD3); gate17 (shared; state 17
    //   enters at gate17) -> after block.
    // Gate24 block (states 23/24): parent params[0x18] == 0xD -> send
    //   block above. Else slot18 = Rand_number; params[0x80] (float) *
    //   0.01f ([0x9B342C]) < slot18 (comiss/jb) -> params[0x84] * 0.01f
    //   check: < slot18 -> send block, else node TriggerGlobalScript
    //   (0x5F5, nullptr) (0x86A340), gate26 (idx 26; state 26 enters at
    //   gate26), send block. First check not < -> node
    //   TriggerGlobalScript(0x5F4, nullptr), gate25 (idx 25; state 25
    //   enters at gate25), send block. Gates: -1 -> pop, 1 -> return.
    //   Sleep tails use SetSleepTime (0x48F2E0) with sleepRealTime false.
    static void Proc_5D5E00(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5D5E00\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 26)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        Node* const parent = node ? node->m_Parent : nullptr;
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                t->PopFromCallstack();
                return false;
            }
            return result != 1;
        };
        auto slotFloat = [&](int i) -> float& {
            return *reinterpret_cast<float*>(&t->CurrentLocalSlot(i));
        };
        auto perform9 = [&](int idxValue) {
            if (node)
                node->_86B4B0(0x72);
            uint32_t listWord = ParamWord(node, 0x21c);
            int* pp[2] = { (int*)(intptr_t)idxValue, (int*)&listWord };
            DataType* const listType = (DataType*)GlobalScriptsArray[216];
            if (listType)
                listType->PerformOperation(9, pp);
        };
        auto pushBlock = [&]() {
            t->SetCurrentStackState(23);
            t->PushToCallStack(&Proc_5D0890, 0, node, nullptr);
        };
        auto blockAfter = [&]() -> bool {
            Node* const p234 = ParamNode(node, 0x234);
            if (ParamWord(p234, 0x8) != 0)
            {
                const float fc2 = ParamFloat(node, 0xfc) + 2.0f;
                if (ParamFloat(p234, 0x10) > fc2 * fc2)
                {
                    Node* const dst = ParamNode(node, 0x230);
                    if (dst)
                    {
                        dst->_86B4B0(0x1a);
                        if (dst->m_Parameters)
                            dst->m_Parameters[0xa8 / 4] = 0;
                    }
                    Node* const target = ParamNode(node, 0x22c);
                    if (target)
                        target->TriggerGlobalScript(0x93, nullptr);
                    if (!gate(22))
                        return false;
                }
            }
            pushBlock();
            return true;
        };
        auto sleep6Tail = [&]() -> bool {
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            slotFloat(13) = ParamFloat(node, 0x60) + (ParamFloat(node, 0x64) - ParamFloat(node, 0x60)) * rf;
            t->SetCurrentStackState(6);
            t->SetSleepTime(slotFloat(13), false);
            return true;
        };
        auto sleep10Tail = [&]() -> bool {
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            slotFloat(15) = ParamFloat(node, 0x4c) + (ParamFloat(node, 0x50) - ParamFloat(node, 0x4c)) * rf;
            t->SetCurrentStackState(10);
            t->SetSleepTime(slotFloat(15), false);
            return true;
        };
        auto sleep15Tail = [&]() -> bool {
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            slotFloat(16) = ParamFloat(node, 0x54) + (ParamFloat(node, 0x58) - ParamFloat(node, 0x54)) * rf;
            t->SetCurrentStackState(15);
            t->SetSleepTime(slotFloat(16), false);
            return true;
        };
        auto sleep20Tail = [&]() -> bool {
            t->SetCurrentStackState(20);
            t->SetSleepTime(2.0f, false);
            return true;
        };
        auto randSumPost = [&]() -> bool {
            float sum = ParamFloat(node, 0x88);
            sum += ParamFloat(node, 0x8c);
            sum += ParamFloat(node, 0x90);
            sum += ParamFloat(node, 0x94);
            sum += ParamFloat(node, 0x98);
            sum += ParamFloat(node, 0x9c);
            sum += ParamFloat(node, 0xa0);
            sum += ParamFloat(node, 0xa4);
            const float slot10val = 100.0f - sum;
            slotFloat(10) = slot10val;
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            slotFloat(11) = (slot10val > 0.0f) ? rf * 100.0f : sum * rf;
            if (node)
                node->_86B4B0(0x72);
            auto listCount = [&]() -> int {
                const uint32_t listWord = ParamWord(node, 0x21c);
                DataType* const listType = (DataType*)GlobalScriptsArray[216];
                const int elemSize = listType ? (int)listType->Size : 0;
                int count = 0;
                if (listWord && elemSize > 0)
                    count = (listWord >= 0x1000000 && elemSize > 0) ? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size() / ((size_t)elemSize * 4)) : 0;
                return count;
            };
            if (listCount() == 0)
            {
                const float c1 = ParamFloat(node, 0x8c);
                const float c2 = ParamFloat(node, 0x88) + c1;
                const float c3 = c2 + ParamFloat(node, 0x90);
                const float c4 = c3 + ParamFloat(node, 0x94);
                const float c5 = c4 + ParamFloat(node, 0x98);
                const float c6 = c5 + ParamFloat(node, 0x9c);
                const float c7 = c6 + ParamFloat(node, 0xa0);
                const float c8 = c7 + ParamFloat(node, 0xa4);
                const float thr = slotFloat(11);
                if (!(c1 < thr))
                    perform9(2);
                else if (!(c2 < thr))
                    perform9(1);
                else if (!(c3 < thr))
                {
                    perform9(2);
                    perform9(1);
                }
                else if (!(c4 < thr))
                    perform9(3);
                else if (!(c5 < thr))
                {
                    perform9(3);
                    perform9(2);
                    perform9(1);
                }
                else if (!(c6 < thr))
                {
                    perform9(3);
                    perform9(1);
                }
                else if (!(c7 < thr))
                {
                    perform9(1);
                    perform9(3);
                    perform9(2);
                }
                else if (!(c8 < thr))
                {
                    perform9(2);
                    perform9(3);
                    perform9(2);
                }
                else
                    perform9(0);
            }
            if (node)
                node->_86B4B0(0x72);
            if (listCount() <= 0)
                return blockAfter();
            if (node)
                node->_86B4B0(0x72);
            uint32_t firstElem = 0;
            {
                const uint32_t listWord = ParamWord(node, 0x21c);
                if (listWord)
                {
                    if (listWord >= 0x1000000)
                    {
                        const auto* sentryList = (const std::vector<char>*)(uintptr_t)listWord;
                        if (sentryList->size() >= 4)
                            firstElem = *(const uint32_t*)sentryList->data();
                    }
                }
            }
            t->CurrentLocalSlot(12) = (int)firstElem;
            if (node)
                node->_86B4B0(0x72);
            {
                int idx0 = 0;
                uint32_t listWord = ParamWord(node, 0x21c);
                int* pp[2] = { &idx0, (int*)&listWord };
                DataType* const listType = (DataType*)GlobalScriptsArray[216];
                if (listType)
                    listType->PerformOperation(4, pp);
            }
            if (firstElem == 0)
            {
                SendScript(ParamNode(node, 0x230), -5, nullptr);
                if (!gate(5))
                    return false;
                return sleep6Tail();
            }
            if (firstElem == 1)
            {
                t->SetCurrentStackState(12);
                t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
                return true;
            }
            if (firstElem == 2)
            {
                int riBuf[2] = { 0, 2 };
                if (tBuiltin)
                    tBuiltin->Rand_integer(riBuf);
                const int v = riBuf[0] + 1;
                t->CurrentLocalSlot(14) = v;
                if (v == 1)
                {
                    SendScript(ParamNode(node, 0x230), -78, nullptr);
                    if (!gate(8))
                        return false;
                }
                else if (v == 2)
                {
                    SendScript(ParamNode(node, 0x230), -79, nullptr);
                    if (!gate(9))
                        return false;
                }
                return sleep10Tail();
            }
            if (firstElem == 3)
            {
                t->CurrentLocalSlot(17) = 1;
                Node* const p234 = ParamNode(node, 0x234);
                if (ParamWord(p234, 0x8) != 0)
                {
                    const float bc = ParamFloat(node, 0xbc);
                    if (ParamFloat(p234, 0x10) > bc * bc)
                        t->CurrentLocalSlot(17) = 0;
                }
                if (t->CurrentLocalSlot(17) == 0)
                    return blockAfter();
                int riBuf[2] = { 0, 1 };
                if (tBuiltin)
                    tBuiltin->Rand_integer(riBuf);
                const int v = riBuf[0] + 1;
                t->CurrentLocalSlot(14) = v;
                if (v == 1)
                {
                    SendScript(ParamNode(node, 0x230), -41, nullptr);
                    if (!gate(18))
                        return false;
                }
                else if (v == 2)
                {
                    SendScript(ParamNode(node, 0x230), -42, nullptr);
                    if (!gate(19))
                        return false;
                }
                return sleep20Tail();
            }
            return blockAfter();
        };
        auto blockSend5Gate4 = [&]() -> bool {
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!gate(4))
                return false;
            return randSumPost();
        };
        auto randCrash = [&]() -> bool {
            if (ParamWord(parent, 0x18) == 0xd)
                return blockSend5Gate4();
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            slotFloat(18) = rf;
            if (ParamFloat(node, 0x80) * 0.01f >= rf)
            {
                if (node)
                    node->TriggerGlobalScript(0x5f4, nullptr);
                if (!gate(25))
                    return false;
                return blockSend5Gate4();
            }
            if (ParamFloat(node, 0x84) * 0.01f >= rf)
            {
                if (node)
                    node->TriggerGlobalScript(0x5f5, nullptr);
                if (!gate(26))
                    return false;
                return blockSend5Gate4();
            }
            return blockSend5Gate4();
        };
        if (state == 26)
        {
            if (!gate(26))
                return;
            blockSend5Gate4();
            return;
        }
        if (state == 25)
        {
            if (!gate(25))
                return;
            blockSend5Gate4();
            return;
        }
        if (state >= 23)
        {
            if (!gate(24))
                return;
            randCrash();
            return;
        }
        if (state == 22)
        {
            if (!gate(22))
                return;
            pushBlock();
            return;
        }
        if (state >= 20)
        {
            if (!gate(21))
                return;
            blockAfter();
            return;
        }
        if (state == 19)
        {
            if (!gate(19))
                return;
            sleep20Tail();
            return;
        }
        if (state == 18)
        {
            if (!gate(18))
                return;
            sleep20Tail();
            return;
        }
        if (state >= 15 && state <= 17)
        {
            if (state <= 16)
            {
                if (!gate(16))
                    return;
                SendScript(ParamNode(node, 0x230), -45, nullptr);
                if (!gate(17))
                    return;
            }
            else if (!gate(17))
            {
                return;
            }
            blockAfter();
            return;
        }
        if (state == 14)
        {
            if (!gate(14))
                return;
            sleep15Tail();
            return;
        }
        if (state >= 12)
        {
            if (!gate(13))
                return;
            SendScript(ParamNode(node, 0x230), -76, nullptr);
            if (!gate(14))
                return;
            sleep15Tail();
            return;
        }
        if (state >= 10)
        {
            if (!gate(11))
                return;
            blockAfter();
            return;
        }
        if (state == 8)
        {
            if (!gate(8))
                return;
            sleep10Tail();
            return;
        }
        if (state == 9)
        {
            if (!gate(9))
                return;
            sleep10Tail();
            return;
        }
        if (state >= 6)
        {
            if (!gate(7))
                return;
            blockAfter();
            return;
        }
        if (state == 5)
        {
            if (!gate(5))
                return;
            sleep6Tail();
            return;
        }
        if (state == 0)
        {
            t->AdjustStackSize(0x13);
            slotFloat(0) = 0.0f;
            slotFloat(1) = 0.0f;
            slotFloat(2) = 0.0f;
            slotFloat(3) = 1.0f;
            slotFloat(5) = 0.0f;
            slotFloat(6) = 0.0f;
            slotFloat(7) = 0.0f;
            slotFloat(8) = 1.0f;
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0x14;
            }
        }
        if (state <= 1)
        {
            if (!gate(1))
                return;
            Node* const p23c = ParamNode(node, 0x23c);
            for (int i = 0; i < 4; ++i)
                t->CurrentLocalSlot(i) = (int)ParamWord(p23c, 0xb0 + 4 * i);
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
        }
        if (state <= 2)
        {
            if (!gate(2))
                return;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = ParamWord(ParamNode(node, 0x234), 0x8);
            }
            uint32_t sendBuf[1] = { 1 };
            SendScript(parent, -14, sendBuf);
        }
        if (state <= 3)
        {
            if (!gate(3))
                return;
            blockSend5Gate4();
            return;
        }
        if (!gate(4))
            return;
        randSumPost();
    }

    // Purpose: native 0x5C9820 (script-local helper, not
    // registered; called by Proc_5D6B70 with (thread, &out)):
    // HasPropertyId (0x86A130, ga={out, Cache params[0x1B4]}) on
    // the parent node; a zero result or a zero parent params
    // [0x24] word stores 0 to *out. Otherwise properties 0x285
    // and 0x286 (0x86A6A0) on the parent params[0x24] node are
    // compared against 0x17/0x13: both matching stores 1, else 0.
    static void Helper_5C9820(ScriptThread*, int* outPtr)
    {
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const parent = node ? node->m_Parent : nullptr;
        int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0x1b4) };
        if (parent && parent->m_ScriptEntity)
            parent->HasPropertyId(ga);
        Node* const p24 = ParamNode(parent, 0x24);
        auto setOut = [&](int v) {
            if (outPtr)
                *outPtr = v;
        };
        if (ga[0] == 0 || !p24)
        {
            setOut(0);
            return;
        }
        int p285 = 0;
        int p286 = 0;
        p24->GetScriptEntityPropertyValue(0x285, (uint8_t*)&p285);
        p24->GetScriptEntityPropertyValue(0x286, (uint8_t*)&p286);
        setOut(p285 == 0x17 && p286 == 0x13 ? 1 : 0);
    }

    // Purpose: native 0x5D2D20 (script-local helper, not
    // registered; called by Proc_5D6B70 with (thread, &pair)
    // where pair = {out, inputDist}): visibility/target check
    // for the sentry. pair[0] is only stored on the two entry
    // failures (0) and at the LAB_5D3FAA exit (the result flag,
    // 1 once the distance test passes); saved-callstack returns
    // in between leave it untouched (here the caller slot is
    // pre-zeroed port-side). Entry: property 0 (0x869E80) on
    // node < 2 -> *out = 0, return; parent params[0x24] node
    // nonzero and its property 0x283 (0x86A6A0) nonzero ->
    // *out = 0, return. HasPropertyId (0x86A130, ga={out2,
    // Cache params[0xCC]}) on node: zero -> LAB. Property 0
    // twice (slots a/b); params[0x170] in {1,2} is the mode
    // flag. When slot a is 0, inputDist <= 200.0f, the mode flag
    // is clear, or slot b == 14: property 0 selects the branch
    // (14: property 1 in {0,1,2,3}; 6: property 1 in
    // {0,1,3,4,17,18,19,20}; otherwise LAB), and the diff between
    // worldpos(parent params[0x50] node) and worldpos(params
    // [0x150] node) must be < 1.3f long or LAB. Result flag = 1.
    // Cache params[0x284] node nonzero: node SetPos (@88D6C0) of
    // the Cache node to node's worldpos, journal Cache
    // _86B4B0(0xD6), then _86A250(0x48, {CacheList[0x3D8]
    // element 125 float, 0xFFFFFFFF}) on the Cache node; saved
    // callstack -> return. Rand_number journal node _86B4B0
    // (0xDC), worldpos(node), Helper_629AD0 quat from direction
    // (0,1,0), TriggerGlobalScript(0xF6, {wp, quat}) on the
    // Cache[0x3D8] list element at index 174/175/176 by rand
    // thresholds 0.33f/0.66f ([0x9BF370]/[0x9BF294]); saved ->
    // return. Params[0x23C] node params[0x294] (float) == 0:
    // send -6 (0x869E60) to the Cache params[0x254] node's
    // params[0x58] node with buf {params[0x23C] params
    // [0x2A4/0x2A8/0x2AC], params[0x1CC/0x1D0/0x1D4] floats,
    // GetZeroVector (@487F70), 1.3f, 5, params[0x1F0] word, 0};
    // saved -> return. Worldpos(parent params[0x50] node) is
    // kept; saved -> return. The params[0x23C] params[0x1F0]
    // node's raw +0xF0 word = 0; saved -> return. Six tries:
    // random direction ((r-0.5)*1.5, (r-0.5)*1.5, r-0.9),
    // normalized when nonzero, point = wp + dir*4;
    // TriggerScript(0x47, 0xB1, {out, -1, wp, point, ...})
    // (0x86A2B0) on the 1F0 node; out nonzero and bit 1 of the
    // flag words at [1F0+0x80]+0x28 / [1F0+0x84]+0x28 clear:
    // vecA = copy of [1F0+0x70] (@496C60), vecB =
    // GetNextTargetPoint (@91CD80) on the 1F0 node, GetZeroVector
    // (@487F70), send -6 to the same params[0x58] target with
    // buf {vecB, vecA, zero, rand*0.8f+1.4f, 5, 0, parent};
    // saved -> return. Finally Helper_62E140 on the parent
    // params[0x24] word under CommonScriptNode; saved ->
    // return; LAB stores the result flag.
    static void Helper_5D2D20(ScriptThread* t, float* pair)
    {
        Trace("[character_sentry_ai] helper 0x5D2D20\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const parent = node ? node->m_Parent : nullptr;
        auto poll869 = [&](Node* target, int prop) -> uint32_t {
            uint32_t v = 0;
            if (target && target->m_ScriptEntity && target->m_ScriptEntity->Script)
                target->m_ScriptEntity->Script->GetEntityPropertyValue(target, prop, &v);
            return v;
        };
        auto poll86A = [&](Node* target, int prop) -> uint32_t {
            uint32_t v = 0;
            if (target && target->m_ScriptEntity)
                target->GetScriptEntityPropertyValue(prop, (uint8_t*)&v);
            return v;
        };
        auto setOut = [&](float v) {
            if (pair)
                pair[0] = v;
        };
        auto saved = [&]() -> bool { return t && t->HasSavedCallStack(); };
        if ((int)poll869(node, 0) < 2)
        {
            setOut(0.0f);
            return;
        }
        if (ParamWord(parent, 0x24) != 0 && poll86A(ParamNode(parent, 0x24), 0x283) != 0)
        {
            setOut(0.0f);
            return;
        }
        int outResult = 0;
        auto finish = [&]() {
            setOut((float)outResult);
        };
        int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
        if (node && node->m_ScriptEntity)
            node->HasPropertyId(ga);
        if (ga[0] == 0)
        {
            finish();
            return;
        }
        const uint32_t slotA = poll869(node, 0);
        const bool modeFlag = ParamWord(node, 0x170) == 1 || ParamWord(node, 0x170) == 2;
        const uint32_t slotB = poll869(node, 0);
        const float inputDist = pair ? pair[1] : 0.0f;
        if (slotA == 0 || inputDist <= 200.0f || !modeFlag || slotB == 14)
        {
            const uint32_t mode0 = poll869(node, 0);
            bool branchOk = false;
            if (mode0 == 14)
            {
                const uint32_t p1 = poll869(node, 1);
                branchOk = p1 == 0 || p1 == 1 || p1 == 2 || p1 == 3;
            }
            else if (mode0 == 6)
            {
                const uint32_t p1 = poll869(node, 1);
                branchOk = p1 == 0 || p1 == 1 || p1 == 3 || p1 == 4 || p1 == 17 || p1 == 18 || p1 == 19 || p1 == 20;
            }
            if (!branchOk)
            {
                finish();
                return;
            }
            uint32_t wpA[3] = { 0, 0, 0 };
            uint32_t wpB[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(parent, 0x50), wpA);
            WorldPos3(ParamNode(node, 0x150), wpB);
            const float dx = *reinterpret_cast<float*>(&wpA[0]) - *reinterpret_cast<float*>(&wpB[0]);
            const float dy = *reinterpret_cast<float*>(&wpA[1]) - *reinterpret_cast<float*>(&wpB[1]);
            const float dz = *reinterpret_cast<float*>(&wpA[2]) - *reinterpret_cast<float*>(&wpB[2]);
            if (1.3f <= sqrtf(dx * dx + dy * dy + dz * dz))
            {
                finish();
                return;
            }
            outResult = 1;
            Node* const cache284 = ParamNode(CacheScriptNode, 0x284);
            if (cache284)
            {
                uint32_t wp[3] = { 0, 0, 0 };
                WorldPos3(node, wp);
                Vector4f pos(*reinterpret_cast<float*>(&wp[0]), *reinterpret_cast<float*>(&wp[1]), *reinterpret_cast<float*>(&wp[2]), 0.0f);
                cache284->SetPos(pos);
                if (saved())
                    return;
                if (CacheScriptNode)
                    CacheScriptNode->_86B4B0(0xd6);
                DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
                const int elemSize65 = listType65 ? (int)listType65->Size : 0;
                uint32_t elem500 = 0;
                {
                    const uint32_t listWord = ParamWord(CacheScriptNode, 0x3d8);
                    if (listWord && elemSize65 > 0)
                    {
                        const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
                        if (data)
                            elem500 = *(const uint32_t*)((const char*)data + elemSize65 * 500);
                    }
                }
                uint32_t buf48[2] = { elem500, 0xffffffff };
                cache284->_86A250(0x48, buf48);
                if (saved())
                    return;
            }
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            if (node)
                node->_86B4B0(0xdc);
            uint32_t wpN[3] = { 0, 0, 0 };
            WorldPos3(node, wpN);
            float qbuf[7] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
            ScriptThread::CurrentScriptNode = CommonScriptNode;
            Helper_629AD0(t, qbuf);
            int trigIndex = 174;
            if (rf < 0.33f)
                trigIndex = 175;
            else if (rf < 0.66f)
                trigIndex = 176;
            Node* trigTarget = nullptr;
            {
                DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
                const int elemSize65 = listType65 ? (int)listType65->Size : 0;
                const uint32_t listWord = ParamWord(CacheScriptNode, 0x3d8);
                if (listWord && elemSize65 > 0)
                {
                    const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
                    if (data)
                        trigTarget = (Node*)(uintptr_t)*(const uint32_t*)((const char*)data + elemSize65 * trigIndex * 4);
                }
            }
            {
                uint32_t trigBuf[7];
                trigBuf[0] = wpN[0];
                trigBuf[1] = wpN[1];
                trigBuf[2] = wpN[2];
                trigBuf[3] = *reinterpret_cast<uint32_t*>(&qbuf[0]);
                trigBuf[4] = *reinterpret_cast<uint32_t*>(&qbuf[1]);
                trigBuf[5] = *reinterpret_cast<uint32_t*>(&qbuf[2]);
                trigBuf[6] = *reinterpret_cast<uint32_t*>(&qbuf[3]);
                if (trigTarget)
                    trigTarget->TriggerGlobalScript(0xf6, trigBuf);
            }
            if (saved())
                return;
            Node* const n23c = ParamNode(node, 0x23c);
            if (ParamFloat(n23c, 0x294) == 0.0f)
            {
                Vector4f zeroVec;
                if (tBuiltin)
                    tBuiltin->GetZeroVector(zeroVec);
                uint32_t buf[11];
                buf[0] = ParamWord(n23c, 0x2a4);
                buf[1] = ParamWord(n23c, 0x2a8);
                buf[2] = ParamWord(n23c, 0x2ac);
                buf[3] = ParamWord(n23c, 0x1cc);
                buf[4] = ParamWord(n23c, 0x1d0);
                buf[5] = ParamWord(n23c, 0x1d4);
                buf[6] = *reinterpret_cast<uint32_t*>(&zeroVec.x);
                buf[7] = *reinterpret_cast<uint32_t*>(&zeroVec.y);
                buf[8] = *reinterpret_cast<uint32_t*>(&zeroVec.z);
                float v13 = 1.3f;
                buf[9] = *reinterpret_cast<uint32_t*>(&v13);
                buf[10] = 5;
                SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x58), -6, buf);
                if (saved())
                    return;
            }
            uint32_t wpKeep[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(parent, 0x50), wpKeep);
            if (saved())
                return;
            Node* const obj1F0 = ParamNode(n23c, 0x1f0);
            if (obj1F0)
                *reinterpret_cast<uint32_t*>((char*)obj1F0 + 0xf0) = 0;
            if (saved())
                return;
            const float keepX = *reinterpret_cast<float*>(&wpKeep[0]);
            const float keepY = *reinterpret_cast<float*>(&wpKeep[1]);
            const float keepZ = *reinterpret_cast<float*>(&wpKeep[2]);
            int tries = 6;
            while (tries > 0)
            {
                float rx = 0.0f, ry = 0.0f, rz = 0.0f;
                if (tBuiltin)
                {
                    tBuiltin->Rand_number(&rx);
                    tBuiltin->Rand_number(&ry);
                    tBuiltin->Rand_number(&rz);
                }
                float dirX = (rx - 0.5f) * 1.5f;
                float dirY = (ry - 0.5f) * 1.5f;
                float dirZ = rz - 0.9f;
                --tries;
                if (dirX != 0.0f || dirY != 0.0f || dirZ != 0.0f)
                {
                    const float len2 = dirX * dirX + dirY * dirY + dirZ * dirZ;
                    float nX = dirX, nY = dirY, nZ = dirZ;
                    if (len2 != 0.0f)
                    {
                        const float invLen = 1.0f / sqrtf(len2);
                        nX = dirX * invLen;
                        nY = dirY * invLen;
                        nZ = dirZ * invLen;
                    }
                    const float pointX = nX * 4.0f + keepX;
                    const float pointY = nY * 4.0f + keepY;
                    const float pointZ = nZ * 4.0f + keepZ;
                    uint32_t losBuf[11] = { 0, 0xffffffff, wpKeep[0], wpKeep[1], wpKeep[2],
                                            *reinterpret_cast<const uint32_t*>(&pointX),
                                            *reinterpret_cast<const uint32_t*>(&pointY),
                                            *reinterpret_cast<const uint32_t*>(&pointZ), 0, 0, 0 };
                    losBuf[9] = ParamWord(CacheScriptNode, 0xcc);
                    if (obj1F0)
                        obj1F0->TriggerScript(0x47, 0xb1, (const uint8_t*)losBuf);
                    const uint32_t flag80 = obj1F0 ? *(const uint32_t*)((const char*)obj1F0 + 0x80) : 0;
                    const uint32_t flag84 = obj1F0 ? *(const uint32_t*)((const char*)obj1F0 + 0x84) : 0;
                    const uint32_t bits80 = flag80 ? *(const uint32_t*)((const char*)(uintptr_t)flag80 + 0x28) : 0;
                    const uint32_t bits84 = flag84 ? *(const uint32_t*)((const char*)(uintptr_t)flag84 + 0x28) : 0;
                    if (losBuf[0] != 0 && ((bits80 & 0xfff) >> 1 & 1) == 0 && ((bits84 & 0xfff) >> 1 & 1) == 0)
                    {
                        float vecA[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
                        if (obj1F0)
                        {
                            const float* words = reinterpret_cast<const float*>((const char*)obj1F0 + 0x70);
                            for (int i = 0; i < 4; ++i)
                                vecA[i] = words[i];
                        }
                        Vector4f vecB;
                        if (obj1F0)
                            static_cast<Navigator*>(obj1F0)->GetNextTargetPoint(vecB);
                        Vector4f zeroVec;
                        if (tBuiltin)
                            tBuiltin->GetZeroVector(zeroVec);
                        float rf2 = 0.0f;
                        if (tBuiltin)
                            tBuiltin->Rand_number(&rf2);
                        const float scale = rf2 * 0.8f + 1.4f;
                        uint32_t buf[16];
                        buf[0] = *reinterpret_cast<uint32_t*>(&vecB.x);
                        buf[1] = *reinterpret_cast<uint32_t*>(&vecB.y);
                        buf[2] = *reinterpret_cast<uint32_t*>(&vecB.z);
                        buf[3] = *reinterpret_cast<uint32_t*>(&vecA[0]);
                        buf[4] = *reinterpret_cast<uint32_t*>(&vecA[1]);
                        buf[5] = *reinterpret_cast<uint32_t*>(&vecA[2]);
                        buf[6] = *reinterpret_cast<uint32_t*>(&zeroVec.x);
                        buf[7] = *reinterpret_cast<uint32_t*>(&zeroVec.y);
                        buf[8] = *reinterpret_cast<uint32_t*>(&zeroVec.z);
                        buf[9] = *reinterpret_cast<const uint32_t*>(&scale);
                        buf[10] = 5;
                        buf[11] = 0;
                        buf[12] = (uint32_t)(uintptr_t)parent;
                        for (int i = 13; i < 16; ++i)
                            buf[i] = 0;
                        SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x58), -6, buf);
                        if (saved())
                            return;
                    }
                }
            }
            uint32_t p24word = ParamWord(parent, 0x24);
            ScriptThread::CurrentScriptNode = CommonScriptNode;
            Helper_62E140(t, (int*)&p24word);
            if (saved())
                return;
        }
        finish();
    }

    // Purpose: build the orientation quaternion for a direction
    // vector in place in a 7-word message buffer (native helper
    // @629AD0, character_Combat_Move_ctrl copy): reads direction
    // at buf[4..6], builds an orthonormal basis, converts the
    // rotation matrix rows (n2, n1, dir) to a quaternion, writing
    // buf[0..3] = (x,y,z,w).
    static void Helper_629AD0(ScriptThread*, float* buf)
    {
        const float vx = buf[4], vy = buf[5], vz = buf[6];
        float cx = 0.0f, cy = -vz, cz = vy;
        float len2 = cx * cx + cy * cy + cz * cz;
        if (len2 < 0.9f)
        {
            cx = vz;
            cy = 0.0f;
            cz = -vx;
            len2 = cx * cx + cy * cy + cz * cz;
        }
        if (len2 != 0.0f)
        {
            const float invLen = 1.0f / sqrtf(len2);
            cx *= invLen;
            cy *= invLen;
            cz *= invLen;
        }
        const float nx = cy * vz - cz * vy;
        const float ny = cz * vx - cx * vz;
        const float nz = cx * vy - cy * vx;
        const float m00 = nx, m01 = ny, m02 = nz;
        const float m10 = cx, m11 = cy, m12 = cz;
        const float m20 = vx, m21 = vy, m22 = vz;
        float qx, qy, qz, qw;
        const float trace = m00 + m11 + m22;
        if (trace > 0.0f)
        {
            const float s = sqrtf(trace + 1.0f);
            const float invS = 0.5f / s;
            qx = (m21 - m12) * invS;
            qy = (m02 - m20) * invS;
            qz = (m10 - m01) * invS;
            qw = 0.5f * s;
        }
        else if (m00 > m11 && m00 > m22)
        {
            const float s = sqrtf(1.0f + m00 - m11 - m22);
            const float invS = 0.5f / s;
            qw = (m21 - m12) * invS;
            qx = 0.5f * s;
            qy = (m01 + m10) * invS;
            qz = (m02 + m20) * invS;
        }
        else if (m11 > m22)
        {
            const float s = sqrtf(1.0f + m11 - m00 - m22);
            const float invS = 0.5f / s;
            qw = (m02 - m20) * invS;
            qx = (m01 + m10) * invS;
            qy = 0.5f * s;
            qz = (m12 + m21) * invS;
        }
        else
        {
            const float s = sqrtf(1.0f + m22 - m00 - m11);
            const float invS = 0.5f / s;
            qw = (m10 - m01) * invS;
            qx = (m02 + m20) * invS;
            qy = (m12 + m21) * invS;
            qz = 0.5f * s;
        }
        buf[0] = qx;
        buf[1] = qy;
        buf[2] = qz;
        buf[3] = qw;
    }

    // Purpose: native @62E110 enable-flag helper (pair of this
    // file's Helper_62E140 @62E140, HUD_SettingsMenu copy): unless
    // the current node's params[0x88] is set, clear the target
    // node's Disable bit via SetFlags(flags & 0xFFE). Called by
    // Helper_5D4190 under CommonScriptNode on the parent
    // params[0x90] node.
    static void Helper_62E110(ScriptThread*, int* targetSlot)
    {
        Node* const node = ScriptThread::CurrentScriptNode;
        if (!node || ParamWord(node, 0x88) != 0)
            return;
        Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
        if (!target)
            return;
        target->SetFlags((int)(target->m_Flags.m_Flags & 0xffe));
    }

    // Purpose: modelled advance step of native @629A10 pair helper
    // (character_animation_ctrl Helper_629A10 copy): pair[0] =
    // pair[1], or its next sibling when pair[1] is named
    // "NodeCursor"; null input yields 0. Used by Helper_5D4190's
    // chain walks under CommonScriptNode.
    static void Helper_629A10(ScriptThread*, uint32_t pair[2])
    {
        if (!pair)
            return;
        Node* const input = (Node*)(uintptr_t)pair[1];
        if (!input)
        {
            pair[0] = 0;
            return;
        }
        const char* const name = input->GetName();
        if (name && std::strcmp(name, "NodeCursor") == 0)
            pair[0] = (uint32_t)(uintptr_t)input->m_NextSibling;
        else
            pair[0] = pair[1];
    }

    // Purpose: native 0x5D4190-0x5D5906 (script-local helper, not
    // registered; called by State_5E7BE0 with (thread, &flag) where
    // flag starts as the thread pointer): full sentry init from its
    // source node (params[0xD0]). node = CurrentScriptNode at
    // entry, parent = node->m_Parent, src = params[0xD0] node.
    // Sets params[0x26C] to a pool-strdup of "0" ([0x9B5108],
    // releasing the old word @4778D0) journaled node _86B4B0(0x86);
    // params[0x24] = parent params[0x10] (journal 0); property
    // 0x28E (0x86A6A0) on src twice: parent params[0x14] (journal
    // on parent, 1) and params[0x28] (journal 1). Cache params
    // [0x470] list (journal Cache 0xFC): property 0x2AF on src
    // indexes it; a nonzero element re-polls 0x2AF on src and
    // 0xADA on the element into parent params[0x10C] (journal on
    // parent, 0x38). Copies from parent params: [0x6C]->[0x238]
    // (journal 0x79), [0x68]->[0x23C] (0x7A), [0x4C]->[0x240]
    // (0x7B) on node; params[0x23C] node's params[0x88] = 1
    // (journal on that node, 0x13) and [0x84] = 0.1f (0x12);
    // [0x50]->[0x20C] (0x6E), Cache params[0x278] node's
    // params[0x20]->[0x244] (0x7C), [0x54]->[0x22C] (0x76),
    // [0x48]->[0x230] (0x77), [0x64]->[0x234] (0x78); journal 0x72
    // then PerformOperation(3) clear of the params[0x21C] list
    // (GlobalScriptsArray[216]). Cache params[0x3A8] count
    // (journal Cache 0xCA) <= params[0x28] -> *flag = 0, return.
    // params[0x38] = 360.0f (journal 5), [0x3C] = 70.0f (6).
    // Parent params[0x90] node: Helper_62E110 under
    // CommonScriptNode; saved callstack -> return (flag kept).
    // Bit 1 of the raw word at [src+0x6C] selects the Cache list
    // for the model rows (set -> [0x3A8] by params[0x28], journal
    // 0xCA; clear -> [0x470] by src property 0x285, journal 0xFC);
    // a null element -> *flag = 0, return. Float polls
    // 0x1444..0x145A/0x145C (0x1454 before 0x1453) on the element
    // store to params[0x48..0xBC] each journaled (9..0x26), then
    // property 0x294 on src to params[0xF4] (journal 0x34). Speed:
    // Cache [0x470] element by src property 0x285 (journal 0xFC);
    // null -> AnimLayer SetSpeedMultiplier (@5010A0) 0.8f on the
    // params[0x230] and [0x240] nodes; else property 0xE0 on the
    // element sets the [0x230] node speed, re-polled for [0x240]
    // (journal 0xFC before each re-poll). Property 0x286 on src
    // -> Character::SetActiveTextureSet (@90B380) on the parent
    // params[0x50] node; property 0x285 on src -> params[0xD4]
    // (journal 0x2C); property 0x8A2 on src -> params[0x194]
    // (journal 0x52). Src polls 0x28F/0x2A3/0x2A4/0x2A2/0x290/
    // 0x291/0x295/0x296/0x297/0x293/0xAC5/0x2A6/0x2A7/0x29F/0x287/
    // 0x299/0x29A/0x29B/0x29E store to params[0xD8/0xC0/0xC4/0xC8/
    // 0xCC/0xF8/0xDC/0xE0/0xE4/0xF0/0x200/0x180/0x184/0x1B4/0x30/
    // 0x104/0x108/0x10C/0xB8] (journals 0x2D/0x27/0x28/0x29/0x2A/
    // 0x35/0x2E/0x2F/0x30/0x33/0x6B/0x4D/0x4E/0x5A/3/0x38/0x39/
    // 0x3A/0x25); property 0x298 twice (test then store) ->
    // params[0xE8] (journal 0x31); property 0xAC3 -> params[0xEC]
    // (0x32); property 0x294 nonzero -> re-poll -> params[0xF4]
    // (0x34). Cache [0x470] element by params[0xD4] (journal
    // 0xFC): null -> params[0x2C] = params[0xC0] (float) * 100.0f
    // (journal 2), params[0x248] = 0 (journal 0x7D); else property
    // 0x619 on it * params[0xC0] (journals 0xFC/2) and property
    // 0x1443 -> params[0x248] (journals 0xFC/0x7D). params[0x100]
    // (float) = params[0x1B4] * 0.01f * params[0x2C] (journal
    // 0x37). Bits 23/22 of the raw word at [src+0x94] gate
    // property 0x2A8/0x2AB polls on src feeding send -13
    // (0x869E60) to params[0x244] (buf result -> parent
    // params[0x18], journal 2 on parent; saved callstack ->
    // return) or a direct poll into parent params[0x18].
    // params[0x1E8] = (parent params[0x18] is 6 or 8) (journal
    // 0x67, twice when set). params[0xFC] = params[0xF8] == 1 ?
    // raw [src+0x78] word : 10.0f (journal 0x36). Journals 0x51/
    // 0x50 clear the params[0x190]/[0x18C] lists
    // (PerformOperation(3), GlobalScriptsArray[65]). Chain walk:
    // head = raw [src->m_Parent+0x44], links raw +0x34;
    // HasPropertyId (0x86A130, Cache params[0x174]) on each link,
    // property 0 (0x869E80) splitting links into slot24
    // (nonzero) / slot28 (zero); each slot's chain is advanced
    // with Helper_629A10 under CommonScriptNode and pushed
    // (PerformOperation(9)) onto params[0x18C] (slot24, journal
    // 0x50) / params[0x190] (slot28, journal 0x51), returning on a
    // saved callstack. params[0x1AC]/[0x1B0] = 0 (journals
    // 0x58/0x59, plus journal 0x51); a nonempty [0x190] list sets
    // [0x1AC] to its last element (journals 0x51/0x51/0x58).
    // params[0x28] != 4: property 0xACB on src -> params[0x1B0]
    // (journal 0x59). params[0x194] == 0 -> params[0x198] = 0
    // (journal 0x53); else PerformOperation(7) index of
    // params[0x194] in the [0x190] list (journal 0x51) ->
    // params[0x198] (journal 0x53). params[0x200] == 0 ->
    // FindNode_Impl (@88EB60) "Health_Bar" on the grandparent
    // node -> params[0x200] (journal 0x6B); saved callstack ->
    // return. Then, when params[0x200] is still 0 or its
    // TriggerGlobalScript(0xB8) leaves no saved callstack:
    // property 0x28E on src == 4 -> params[0x23C] node's
    // params[0x8C] = 1 else 0 (journal 0x14 on that node);
    // params[0x34] = 0 (journal 4); params[0x19C] = 3.0f
    // (journal 0x54); params[0x23C] node's params[0x88] = 1
    // (journal 0x13), params[0x220] = params[0x28] == 4 ? 0 : 1
    // (journal 0x73), and when == 4 property 0x2A5 on src ->
    // params[0x224] (journal 0x74). Property 2 (0x869E80) on src
    // (re-polled when the found node is nonzero): params[0xAC]
    // = 1 iff the found word is 0 or ([word+0x114] >> 3 & 0x1F)
    // == 0xE (journal 0x22). params[0xAC] == 1 resets the model
    // params (journals 9/0xA/0xB/0x1C/0x1D/0x1E/0x14/0x15/0x16/
    // 0x36/0x17/0x18: [0x48]=0, [0x4C]=0.5f, [0x50]=1.5f,
    // [0x94]=[0x98]=[0x9C]=0, [0x74]=100.0f, [0x78]=[0x7C]=0,
    // [0xFC]=1.5f, [0x80]=[0x84]=0); params[0x1E0] = 0 (journal
    // 0x65), params[0x178] = 0 (journal 0x4B), *flag = 1.
    static void Helper_5D4190(ScriptThread* t, int* outFlag)
    {
        Trace("[character_sentry_ai] helper 0x5D4190\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const parent = node ? node->m_Parent : nullptr;
        Node* const src = ParamNode(node, 0xd0);
        DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
        const int elemSize65 = listType65 ? (int)listType65->Size : 0;
        auto listCount = [&](uint32_t listWord) -> int {
            if (!listWord || elemSize65 <= 0)
                return 0;
            return (listWord >= 0x1000000) ? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size() / ((size_t)elemSize65 * 4)) : 0;
        };
        auto listElem = [&](uint32_t listWord, int index) -> uint32_t {
            if (!listWord || elemSize65 <= 0)
                return 0;
            const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize65 * index * 4);
        };
        auto pollOn = [&](Node* target, int prop) -> uint32_t {
            uint32_t v = 0;
            if (target && target->m_ScriptEntity)
                target->GetScriptEntityPropertyValue(prop, (uint8_t*)&v);
            return v;
        };
        auto journal = [&](Node* target, uint32_t marker) {
            if (target)
                target->_86B4B0((int)marker);
        };
        auto setParam = [&](Node* target, int off, uint32_t v) {
            if (target && target->m_Parameters)
                target->m_Parameters[off / 4] = v;
        };
        const uint32_t copyStr = PoolStrdup_488290("0");
        journal(node, 0x86);
        uint32_t old26c = ParamWord(node, 0x26c);
        ReleaseStringWord_4778D0(old26c);
        setParam(node, 0x26c, copyStr);
        journal(node, 0);
        setParam(node, 0x24, ParamWord(parent, 0x10));
        journal(parent, 1);
        setParam(parent, 0x14, pollOn(src, 0x28e));
        journal(node, 1);
        setParam(node, 0x28, pollOn(src, 0x28e));
        journal(CacheScriptNode, 0xfc);
        uint32_t list470 = ParamWord(CacheScriptNode, 0x470);
        const uint32_t elem470a = listElem(list470, (int)pollOn(src, 0x2af));
        if (elem470a != 0)
        {
            journal(CacheScriptNode, 0xfc);
            pollOn(src, 0x2af);
            journal(parent, 0x38);
            setParam(parent, 0x10c, pollOn((Node*)(uintptr_t)elem470a, 0xada));
        }
        journal(node, 0x79);
        setParam(node, 0x238, ParamWord(parent, 0x6c));
        journal(node, 0x7a);
        setParam(node, 0x23c, ParamWord(parent, 0x68));
        journal(node, 0x7b);
        setParam(node, 0x240, ParamWord(parent, 0x4c));
        Node* const p23c = ParamNode(node, 0x23c);
        journal(p23c, 0x13);
        setParam(p23c, 0x88, 1);
        journal(p23c, 0x12);
        {
            float tenth = 0.1f;
            setParam(p23c, 0x84, *reinterpret_cast<uint32_t*>(&tenth));
        }
        journal(node, 0x6e);
        setParam(node, 0x20c, ParamWord(parent, 0x50));
        journal(node, 0x7c);
        setParam(node, 0x244, ParamWord(ParamNode(CacheScriptNode, 0x278), 0x20));
        journal(node, 0x76);
        setParam(node, 0x22c, ParamWord(parent, 0x54));
        journal(node, 0x77);
        setParam(node, 0x230, ParamWord(parent, 0x48));
        journal(node, 0x78);
        setParam(node, 0x234, ParamWord(parent, 0x64));
        journal(node, 0x72);
        {
            uint32_t listWord = ParamWord(node, 0x21c);
            int* pp[1] = { (int*)&listWord };
            DataType* const listType216 = (DataType*)GlobalScriptsArray[216];
            if (listType216)
                listType216->PerformOperation(3, pp);
        }
        journal(CacheScriptNode, 0xca);
        if (listCount(ParamWord(CacheScriptNode, 0x3a8)) <= (int)ParamWord(node, 0x28))
        {
            if (outFlag)
                *outFlag = 0;
            return;
        }
        journal(node, 5);
        {
            float v360 = 360.0f;
            setParam(node, 0x38, *reinterpret_cast<uint32_t*>(&v360));
        }
        journal(node, 6);
        {
            float v70 = 70.0f;
            setParam(node, 0x3c, *reinterpret_cast<uint32_t*>(&v70));
        }
        if (ParamWord(parent, 0x90) != 0)
        {
            int w90 = (int)ParamWord(parent, 0x90);
            ScriptThread::CurrentScriptNode = CommonScriptNode;
            Helper_62E110(t, &w90);
            if (t && t->HasSavedCallStack())
                return;
        }
        const uint32_t src6C = src ? *(const uint32_t*)((const char*)src + 0x6c) : 0;
        Node* target = nullptr;
        if (((src6C >> 1) & 1) == 0)
        {
            journal(CacheScriptNode, 0xfc);
            target = (Node*)(uintptr_t)listElem(ParamWord(CacheScriptNode, 0x470), (int)pollOn(src, 0x285));
        }
        else
        {
            journal(CacheScriptNode, 0xca);
            target = (Node*)(uintptr_t)listElem(ParamWord(CacheScriptNode, 0x3a8), (int)ParamWord(node, 0x28));
        }
        if (!target)
        {
            if (outFlag)
                *outFlag = 0;
            return;
        }
        struct PollRow { int prop; uint32_t marker; int off; };
        static const PollRow modelRows[] = {
            { 0x1444, 0x9, 0x48 }, { 0x1445, 0xa, 0x4c }, { 0x1446, 0xb, 0x50 },
            { 0x1447, 0xc, 0x54 }, { 0x1448, 0xd, 0x58 }, { 0x1449, 0xf, 0x60 },
            { 0x144a, 0x10, 0x64 }, { 0x144b, 0x11, 0x68 }, { 0x144c, 0x12, 0x6c },
            { 0x144d, 0x13, 0x70 }, { 0x144e, 0x14, 0x74 }, { 0x144f, 0x15, 0x78 },
            { 0x1450, 0x16, 0x7c }, { 0x1451, 0x17, 0x80 }, { 0x1452, 0x18, 0x84 },
            { 0x1454, 0x1a, 0x8c }, { 0x1453, 0x19, 0x88 }, { 0x1455, 0x1b, 0x90 },
            { 0x1456, 0x1c, 0x94 }, { 0x1457, 0x1d, 0x98 }, { 0x1458, 0x1e, 0x9c },
            { 0x1459, 0x1f, 0xa0 }, { 0x145a, 0x20, 0xa4 }, { 0x145b, 0x21, 0xa8 },
            { 0x145c, 0x26, 0xbc },
        };
        for (const PollRow& row : modelRows)
        {
            const uint32_t v = pollOn(target, row.prop);
            journal(node, row.marker);
            setParam(node, row.off, v);
        }
        journal(node, 0x34);
        setParam(node, 0xf4, pollOn(src, 0x294));
        journal(CacheScriptNode, 0xfc);
        const int idx44 = (int)pollOn(src, 0x285);
        Node* const elem470 = (Node*)(uintptr_t)listElem(list470, idx44);
        float speed = 0.8f;
        if (!elem470)
        {
            Node* const anim230 = ParamNode(node, 0x230);
            if (anim230)
                static_cast<AnimLayer*>(anim230)->SetSpeedMultiplier(0.8f);
        }
        else
        {
            journal(CacheScriptNode, 0xfc);
            pollOn(src, 0x285);
            {
                const uint32_t v = pollOn(elem470, 0xe0);
                speed = *reinterpret_cast<const float*>(&v);
            }
            Node* const anim230 = ParamNode(node, 0x230);
            if (anim230)
                static_cast<AnimLayer*>(anim230)->SetSpeedMultiplier(speed);
            journal(CacheScriptNode, 0xfc);
            pollOn(src, 0x285);
            {
                const uint32_t v = pollOn(elem470, 0xe0);
                speed = *reinterpret_cast<const float*>(&v);
            }
        }
        {
            Node* const anim240 = ParamNode(node, 0x240);
            if (anim240)
                static_cast<AnimLayer*>(anim240)->SetSpeedMultiplier(speed);
        }
        {
            const int tex = (int)pollOn(src, 0x286);
            Node* const texNode = ParamNode(parent, 0x50);
            if (texNode)
                static_cast<Character*>(texNode)->SetActiveTextureSet(tex);
        }
        journal(node, 0x2c);
        setParam(node, 0xd4, pollOn(src, 0x285));
        journal(node, 0x52);
        setParam(node, 0x194, pollOn(src, 0x8a2));
        static const PollRow srcRows[] = {
            { 0x28f, 0x2d, 0xd8 }, { 0x2a3, 0x27, 0xc0 }, { 0x2a4, 0x28, 0xc4 },
            { 0x2a2, 0x29, 0xc8 }, { 0x290, 0x2a, 0xcc }, { 0x291, 0x35, 0xf8 },
            { 0x295, 0x2e, 0xdc }, { 0x296, 0x2f, 0xe0 }, { 0x297, 0x30, 0xe4 },
            { 0x293, 0x33, 0xf0 }, { 0xac5, 0x6b, 0x200 }, { 0x2a6, 0x4d, 0x180 },
            { 0x2a7, 0x4e, 0x184 }, { 0x29f, 0x5a, 0x1b4 }, { 0x287, 3, 0x30 },
            { 0x299, 0x38, 0x104 }, { 0x29a, 0x39, 0x108 }, { 0x29b, 0x3a, 0x10c },
            { 0x29e, 0x25, 0xb8 },
        };
        for (const PollRow& row : srcRows)
        {
            const uint32_t v = pollOn(src, row.prop);
            journal(node, row.marker);
            setParam(node, row.off, v);
        }
        pollOn(src, 0x298);
        journal(node, 0x31);
        setParam(node, 0xe8, pollOn(src, 0x298));
        journal(node, 0x32);
        setParam(node, 0xec, pollOn(src, 0xac3));
        if (pollOn(src, 0x294) != 0)
        {
            journal(node, 0x34);
            setParam(node, 0xf4, pollOn(src, 0x294));
        }
        journal(CacheScriptNode, 0xfc);
        Node* const elemD4 = (Node*)(uintptr_t)listElem(list470, (int)ParamWord(node, 0xd4));
        if (!elemD4)
        {
            journal(node, 2);
            {
                const float v = ParamFloat(node, 0xc0) * 100.0f;
                setParam(node, 0x2c, *reinterpret_cast<const uint32_t*>(&v));
            }
            journal(node, 0x7d);
            setParam(node, 0x248, 0);
        }
        else
        {
            journal(CacheScriptNode, 0xfc);
            float f619 = 0.0f;
            {
                const uint32_t v619 = pollOn(elemD4, 0x619);
                f619 = *reinterpret_cast<const float*>(&v619);
            }
            journal(node, 2);
            {
                const float v = f619 * ParamFloat(node, 0xc0);
                setParam(node, 0x2c, *reinterpret_cast<const uint32_t*>(&v));
            }
            journal(CacheScriptNode, 0xfc);
            const uint32_t v1443 = pollOn(elemD4, 0x1443);
            journal(node, 0x7d);
            setParam(node, 0x248, v1443);
        }
        journal(node, 0x37);
        {
            const float v = ParamFloat(node, 0x1b4) * 0.01f * ParamFloat(node, 0x2c);
            setParam(node, 0x100, *reinterpret_cast<const uint32_t*>(&v));
        }
        const uint32_t src94 = src ? *(const uint32_t*)((const char*)src + 0x94) : 0;
        bool savedReturn = false;
        if (((src94 >> 23) & 1) == 0)
        {
            const int v2a8 = (int)pollOn(src, 0x2a8);
            if (v2a8 >= 0)
            {
                if (((src94 >> 22) & 1) == 0)
                {
                    const uint32_t t2 = pollOn(src, 0x2a8);
                    journal(parent, 2);
                    setParam(parent, 0x18, t2);
                }
                else
                {
                    uint32_t buf[2] = { (uint32_t)(uintptr_t)parent, pollOn(src, 0x2a8) };
                    SendScript(ParamNode(node, 0x244), -13, buf);
                    journal(parent, 2);
                    setParam(parent, 0x18, buf[0]);
                    if (t && t->HasSavedCallStack())
                        savedReturn = true;
                }
            }
        }
        else if (((src94 >> 22) & 1) != 0)
        {
            uint32_t buf[2] = { (uint32_t)(uintptr_t)parent, pollOn(src, 0x2ab) };
            SendScript(ParamNode(node, 0x244), -13, buf);
            journal(parent, 2);
            setParam(parent, 0x18, buf[0]);
            if (t && t->HasSavedCallStack())
                savedReturn = true;
        }
        else
        {
            const uint32_t t2 = pollOn(src, 0x2ab);
            journal(parent, 2);
            setParam(parent, 0x18, t2);
        }
        if (savedReturn)
            return;
        journal(node, 0x67);
        setParam(node, 0x1e8, 0);
        if (ParamWord(parent, 0x18) == 6 || ParamWord(parent, 0x18) == 8)
        {
            journal(node, 0x67);
            setParam(node, 0x1e8, 1);
        }
        journal(node, 0x36);
        if (ParamWord(node, 0xf8) == 1)
            setParam(node, 0xfc, src ? *(const uint32_t*)((const char*)src + 0x78) : 0);
        else
        {
            float ten = 10.0f;
            setParam(node, 0xfc, *reinterpret_cast<uint32_t*>(&ten));
        }
        journal(node, 0x51);
        {
            uint32_t listWord = ParamWord(node, 0x190);
            int* pp[1] = { (int*)&listWord };
            if (listType65)
                listType65->PerformOperation(3, pp);
        }
        journal(node, 0x50);
        {
            uint32_t listWord = ParamWord(node, 0x18c);
            int* pp[1] = { (int*)&listWord };
            if (listType65)
                listType65->PerformOperation(3, pp);
        }
        uint32_t slot24 = 0;
        uint32_t slot28 = 0;
        uint32_t chainHead = 0;
        Node* const srcParent = src ? src->m_Parent : nullptr;
        if (srcParent)
            chainHead = *(const uint32_t*)((const char*)srcParent + 0x44);
        if (chainHead != 0)
        {
            uint32_t cur = chainHead;
            const uint32_t propId174 = ParamWord(CacheScriptNode, 0x174);
            while (cur != 0)
            {
                Node* const curNode = (Node*)(uintptr_t)cur;
                int ga[2] = { 0, (int)propId174 };
                if (curNode && curNode->m_ScriptEntity)
                    curNode->HasPropertyId(ga);
                if (ga[0] != 0)
                {
                    int prop0 = 0;
                    if (curNode && curNode->m_ScriptEntity && curNode->m_ScriptEntity->Script)
                        curNode->m_ScriptEntity->Script->GetEntityPropertyValue(curNode, 0, &prop0);
                    if (prop0 == 0)
                        slot28 = cur;
                    else
                        slot24 = cur;
                }
                cur = curNode ? *(const uint32_t*)((const char*)curNode + 0x34) : 0;
            }
            auto advanceLoop = [&](uint32_t start, uint32_t marker, int listOff) -> bool {
                uint32_t pair[2] = { 0, 0 };
                Node* const startNode = (Node*)(uintptr_t)start;
                pair[1] = startNode ? *(const uint32_t*)((const char*)startNode + 0x44) : 0;
                ScriptThread::CurrentScriptNode = CommonScriptNode;
                Helper_629A10(t, pair);
                uint32_t nodeWord = pair[0];
                while (true)
                {
                    if (t && t->HasSavedCallStack())
                        return false;
                    if (nodeWord == 0)
                        break;
                    journal(node, marker);
                    uint32_t listWord = ParamWord(node, listOff);
                    int* pp[2] = { (int*)(intptr_t)nodeWord, (int*)&listWord };
                    if (listType65)
                        listType65->PerformOperation(9, pp);
                    Node* const nw = (Node*)(uintptr_t)nodeWord;
                    pair[0] = 0;
                    pair[1] = nw ? *(const uint32_t*)((const char*)nw + 0x34) : 0;
                    ScriptThread::CurrentScriptNode = CommonScriptNode;
                    Helper_629A10(t, pair);
                    nodeWord = pair[0];
                }
                return true;
            };
            if (slot24 != 0 && !advanceLoop(slot24, 0x50, 0x18c))
                return;
            if (slot28 != 0 && !advanceLoop(slot28, 0x51, 0x190))
                return;
        }
        journal(node, 0x58);
        setParam(node, 0x1ac, 0);
        journal(node, 0x59);
        setParam(node, 0x1b0, 0);
        journal(node, 0x51);
        if (listCount(ParamWord(node, 0x190)) > 0)
        {
            journal(node, 0x51);
            journal(node, 0x51);
            journal(node, 0x58);
            setParam(node, 0x1ac, listElem(ParamWord(node, 0x190), listCount(ParamWord(node, 0x190)) - 1));
        }
        if (ParamWord(node, 0x28) != 4)
        {
            const uint32_t v = pollOn(src, 0xacb);
            journal(node, 0x59);
            setParam(node, 0x1b0, v);
        }
        if (ParamWord(node, 0x194) == 0)
        {
            journal(node, 0x53);
            setParam(node, 0x198, 0);
        }
        else
        {
            journal(node, 0x51);
            int foundIndex = -1;
            uint32_t valWord = ParamWord(node, 0x194);
            uint32_t listWord190 = ParamWord(node, 0x190);
            int* pp[3] = { &foundIndex, (int*)&valWord, (int*)&listWord190 };
            if (listType65)
                listType65->PerformOperation(7, pp);
            journal(node, 0x53);
            setParam(node, 0x198, (uint32_t)foundIndex);
        }
        uint32_t foundWord = 0;
        if (ParamWord(node, 0x200) == 0)
        {
            Node* const grandparent = parent ? parent->m_Parent : nullptr;
            int found[2] = { 0, (int)(uintptr_t)"Health_Bar" };
            if (grandparent)
                grandparent->FindNode_Impl(found);
            journal(node, 0x6b);
            setParam(node, 0x200, (uint32_t)found[0]);
            foundWord = (uint32_t)found[0];
            if (t && t->HasSavedCallStack())
                return;
        }
        bool enterTail = ParamWord(node, 0x200) == 0;
        if (!enterTail)
        {
            Node* const hb = ParamNode(node, 0x200);
            if (hb)
                hb->TriggerGlobalScript(0xb8, nullptr);
            enterTail = !(t && t->HasSavedCallStack());
        }
        if (enterTail)
        {
            const uint32_t v28e = pollOn(src, 0x28e);
            journal(p23c, 0x14);
            setParam(p23c, 0x8c, v28e == 4 ? 1 : 0);
            journal(node, 4);
            setParam(node, 0x34, 0);
            journal(node, 0x54);
            {
                float three = 3.0f;
                setParam(node, 0x19c, *reinterpret_cast<uint32_t*>(&three));
            }
            journal(p23c, 0x13);
            setParam(p23c, 0x88, 1);
            journal(node, 0x73);
            if (ParamWord(node, 0x28) == 4)
            {
                setParam(node, 0x220, 0);
                const uint32_t v2a5 = pollOn(src, 0x2a5);
                journal(node, 0x74);
                setParam(node, 0x224, v2a5);
            }
            else
                setParam(node, 0x220, 1);
            {
                int prop2 = 0;
                if (src && src->m_ScriptEntity && src->m_ScriptEntity->Script)
                    src->m_ScriptEntity->Script->GetEntityPropertyValue(src, 2, &prop2);
            }
            bool acValue = true;
            if (foundWord != 0)
            {
                int prop2b = 0;
                if (src && src->m_ScriptEntity && src->m_ScriptEntity->Script)
                    src->m_ScriptEntity->Script->GetEntityPropertyValue(src, 2, &prop2b);
                const uint32_t field114 = *(const uint32_t*)((const char*)(uintptr_t)foundWord + 0x114);
                acValue = ((field114 >> 3) & 0x1f) == 0xe;
            }
            journal(node, 0x22);
            setParam(node, 0xac, acValue ? 1 : 0);
            if (ParamWord(node, 0xac) == 1)
            {
                struct ResetRow { uint32_t marker; int off; uint32_t val; };
                static const ResetRow rows[] = {
                    { 0x9, 0x48, 0 }, { 0xa, 0x4c, 0x3f000000 }, { 0xb, 0x50, 0x3fc00000 },
                    { 0x1c, 0x94, 0 }, { 0x1d, 0x98, 0 }, { 0x1e, 0x9c, 0 },
                    { 0x14, 0x74, 0x42c80000 }, { 0x15, 0x78, 0 }, { 0x16, 0x7c, 0 },
                    { 0x36, 0xfc, 0x3fc00000 }, { 0x17, 0x80, 0 }, { 0x18, 0x84, 0 },
                };
                for (const ResetRow& row : rows)
                {
                    journal(node, row.marker);
                    setParam(node, row.off, row.val);
                }
            }
            journal(node, 0x65);
            setParam(node, 0x1e0, 0);
            journal(node, 0x4b);
            setParam(node, 0x178, 0);
            if (outFlag)
                *outFlag = 1;
        }
    }

    // Purpose: native 0x5D2610 (script-local helper, not registered;
    // called by State_5D6B50 with (thread, 0)): throttled random
    // target broadcast for the sentry. Returns at once when the
    // Cache params[0x274] node's params[0x4] word minus node
    // params[0x260] is <= 0x1F4 (500). Otherwise sends -3 (0x869E60)
    // to the parent params[0x9C] node with buf {0, 0.5f, 0}; on a
    // saved callstack ([thread+0x3C]) returns. Then node
    // _86B4B0(0x83) and params[0x260] = that word; property 0
    // (0x869E80) on the Cache params[0x278] node's params[0x20]
    // node, journaled _86B4B0(0) on that node, gives an outer
    // list(list(integer)) (GlobalScriptsArray[58] type [0xA3B88C]
    // stride); property 0x2AB (0x86A6A0) on the params[0xD0] node
    // indexes it, and the inner list's first integer must be 4 or
    // it returns. The mode word params[0xD4] selects a Cache
    // params[0x490..0x4B8] list(entity) (GlobalScriptsArray[65]),
    // high or low by Rand_number (0x484FA0) >= 0.7f: modes 0/1/0x1B
    // (0x494/0x105 vs 0x490/0x104), 2/3 (0x488/0x102 vs 0x484/0x101),
    // 5/0x18/0xF (0x4A0/0x108 vs 0x49C/0x107), 9/0x1E (0x4AC/0x10B vs
    // 0x4A8/0x10A), 0x16 (0x4B8/0x10E vs 0x4B4/0x10D); any other mode
    // goes to the tail. Each pick journals the Cache node
    // _86B4B0(marker) before the count check (byte count / Size);
    // count < 1 or a negative Rand_integer(count) (0x484F80) also
    // goes to the tail. A pick journals the marker again, sends -15
    // (0x869E60) to the Cache params[0x254]->params[0x3C] target
    // with buf {element, parent}, returns on a saved callstack, and
    // otherwise falls into the tail: Rand_integer bound 3, send -3
    // to the parent params[0x9C] node with buf {rand + 8, 1.0f, 0}.
    static void Helper_5D2610(ScriptThread* t, int)
    {
        Trace("[character_sentry_ai] helper 0x5D2610\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const parent = node ? node->m_Parent : nullptr;
        const uint32_t word274 = ParamWord(ParamNode(CacheScriptNode, 0x274), 0x4);
        if ((int)word274 - (int)ParamWord(node, 0x260) <= 0x1f4)
            return;
        float half = 0.5f;
        uint32_t buf0[3] = { 0, *reinterpret_cast<uint32_t*>(&half), 0 };
        SendScript(ParamNode(parent, 0x9c), -3, buf0);
        if (t && t->HasSavedCallStack())
            return;
        if (node)
            node->_86B4B0(0x83);
        if (node && node->m_Parameters)
            node->m_Parameters[0x260 / 4] = word274;
        Node* const target278 = ParamNode(ParamNode(CacheScriptNode, 0x278), 0x20);
        int poll0 = 0;
        if (target278 && target278->m_ScriptEntity && target278->m_ScriptEntity->Script)
            target278->m_ScriptEntity->Script->GetEntityPropertyValue(target278, 0, &poll0);
        if (target278)
            target278->_86B4B0(0);
        int index = 0;
        Node* const pD0 = ParamNode(node, 0xd0);
        if (pD0 && pD0->m_ScriptEntity)
            pD0->GetScriptEntityPropertyValue(0x2ab, (uint8_t*)&index);
        DataType* const outerType = (DataType*)GlobalScriptsArray[58];
        const int outerElemSize = outerType ? (int)outerType->Size : 0;
        auto listElemFromWord = [&](uint32_t listWord, int idx, int elemSize) -> uint32_t {
            if (!listWord || elemSize <= 0)
                return 0;
            const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize * idx * 4);
        };
        const uint32_t innerList = listElemFromWord((uint32_t)poll0, index, outerElemSize);
        uint32_t first = 0;
        if (innerList)
        {
            const char* const data = (innerList >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)innerList)->data() : nullptr;
            if (data)
                first = *(const uint32_t*)data;
        }
        if (first != 4)
            return;
        DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
        const int elemSize65 = listType65 ? (int)listType65->Size : 0;
        auto tailSend = [&]() {
            int riBuf[2] = { 0, 3 };
            if (tBuiltin)
                tBuiltin->Rand_integer(riBuf);
            float one = 1.0f;
            uint32_t buf[3] = { (uint32_t)(riBuf[0] + 8), *reinterpret_cast<uint32_t*>(&one), 0 };
            SendScript(ParamNode(parent, 0x9c), -3, buf);
        };
        auto pick = [&](int lowOff, uint32_t lowMarker, int highOff, uint32_t highMarker) {
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            int listOff = lowOff;
            uint32_t marker = lowMarker;
            if (0.7f <= rf)
            {
                listOff = highOff;
                marker = highMarker;
            }
            if (CacheScriptNode)
                CacheScriptNode->_86B4B0(marker);
            const uint32_t listWord = ParamWord(CacheScriptNode, listOff);
            int count = 0;
            if (listWord && elemSize65 > 0)
                count = (listWord >= 0x1000000) ? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size() / ((size_t)elemSize65 * 4)) : 0;
            if (count < 1)
            {
                tailSend();
                return;
            }
            int riBuf[2] = { 0, count };
            if (tBuiltin)
                tBuiltin->Rand_integer(riBuf);
            const int ri = riBuf[0];
            if (ri < 0)
            {
                tailSend();
                return;
            }
            if (CacheScriptNode)
                CacheScriptNode->_86B4B0(marker);
            const uint32_t elem = listElemFromWord(listWord, ri, elemSize65);
            uint32_t buf[2] = { elem, (uint32_t)(uintptr_t)parent };
            SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -15, buf);
            if (t && t->HasSavedCallStack())
                return;
            tailSend();
        };
        const uint32_t mode = ParamWord(node, 0xd4);
        if (mode == 0 || mode == 1 || mode == 0x1b)
            pick(0x490, 0x104, 0x494, 0x105);
        else if (mode == 2 || mode == 3)
            pick(0x484, 0x101, 0x488, 0x102);
        else if (mode == 5 || mode == 0x18 || mode == 0xf)
            pick(0x49c, 0x107, 0x4a0, 0x108);
        else if (mode == 9 || mode == 0x1e)
            pick(0x4a8, 0x10a, 0x4ac, 0x10b);
        else if (mode == 0x16)
            pick(0x4b4, 0x10d, 0x4b8, 0x10e);
        else
            tailSend();
    }

    // Purpose: native 0x5D88B0 (script-local helper, not registered;
    // called by Proc_5D8B80 gate5 with mode 2 and by State_5D8B50
    // with mode = *args): resolves a random entity for the sentry.
    // Bails when the parent node's GetLodDistance (@493F70) is
    // >= 30.0f ([0x9B744C]), and when the Cache params[0x254] ->
    // params[0x3C] node's send -31 (0x869E60, buf {out, parent})
    // leaves a nonzero result word. The group word is node
    // params[0xD4], replaced by property 0x2AF (0x86A6A0) on the
    // parent params[0x24] node when that word is nonzero. Group
    // 0xB/0x16/0x1C/0x1D picks a Cache params list by mode
    // (5 -> 0x504/0x121, 0 and 4 -> 0x4F0/0x11C, 1 -> 0x4F4/0x11D,
    // 2 -> 0x4FC/0x11F, 3 -> 0x4F8/0x11E); any other group except
    // 4/0xD picks by mode (5 -> 0x4EC/0x11B, 0 -> 0x4D8/0x116,
    // 1 -> 0x4DC/0x117, 2 -> 0x4E4/0x119, 3 -> 0x4E0/0x118,
    // 4 -> 0x4E8/0x11A); other modes return. The Cache node is
    // journaled _86B4B0(marker), then Helper_5D3FD0 picks from the
    // list under the restored CurrentScriptNode; on a saved
    // callstack ([thread+0x3C]) or a null pick it returns. Otherwise
    // node _86B4B0(0x83), node params[0x260] = Cache params[0x274]
    // node's params[0x4] word, and send -15 (0x869E60) to the same
    // params[0x254]->params[0x3C] target with buf {pick, parent}.
    static void Helper_5D88B0(ScriptThread* t, int* modePtr)
    {
        Trace("[character_sentry_ai] helper 0x5D88B0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const parent = node ? node->m_Parent : nullptr;
        const float lod = parent ? parent->GetLodDistance() : 0.0f;
        if (30.0f <= lod)
            return;
        Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c);
        uint32_t buf[2] = { 0, (uint32_t)(uintptr_t)parent };
        SendScript(target, -31, buf);
        if (buf[0] != 0)
            return;
        int group = (int)ParamWord(node, 0xd4);
        Node* const parent24 = ParamNode(parent, 0x24);
        if (parent24)
        {
            int poll = 0;
            parent24->GetScriptEntityPropertyValue(0x2af, (uint8_t*)&poll);
            group = poll;
        }
        const int mode = modePtr ? *modePtr : 0;
        int listOff = 0;
        uint32_t marker = 0;
        if (group == 0xb || group == 0x16 || group == 0x1c || group == 0x1d)
        {
            if (mode == 5)
            {
                listOff = 0x504;
                marker = 0x121;
            }
            else if (mode == 0 || mode == 4)
            {
                listOff = 0x4f0;
                marker = 0x11c;
            }
            else if (mode == 1)
            {
                listOff = 0x4f4;
                marker = 0x11d;
            }
            else if (mode == 2)
            {
                listOff = 0x4fc;
                marker = 0x11f;
            }
            else if (mode == 3)
            {
                listOff = 0x4f8;
                marker = 0x11e;
            }
            else
                return;
        }
        else
        {
            if (group == 4 || group == 0xd)
                return;
            if (mode == 5)
            {
                listOff = 0x4ec;
                marker = 0x11b;
            }
            else if (mode == 0)
            {
                listOff = 0x4d8;
                marker = 0x116;
            }
            else if (mode == 1)
            {
                listOff = 0x4dc;
                marker = 0x117;
            }
            else if (mode == 2)
            {
                listOff = 0x4e4;
                marker = 0x119;
            }
            else if (mode == 3)
            {
                listOff = 0x4e0;
                marker = 0x118;
            }
            else if (mode == 4)
            {
                listOff = 0x4e8;
                marker = 0x11a;
            }
            else
                return;
        }
        const uint32_t listWord = ParamWord(CacheScriptNode, listOff);
        if (CacheScriptNode)
            CacheScriptNode->_86B4B0(marker);
        ScriptThread::CurrentScriptNode = node;
        uint32_t pair[2] = { 0, listWord };
        Helper_5D3FD0(t, pair);
        if (t && t->HasSavedCallStack())
            return;
        const uint32_t elem = pair[0];
        if (!elem)
            return;
        const uint32_t word274 = ParamWord(ParamNode(CacheScriptNode, 0x274), 0x4);
        if (node)
            node->_86B4B0(0x83);
        if (node && node->m_Parameters)
            node->m_Parameters[0x260 / 4] = word274;
        uint32_t sendBuf[2] = { elem, (uint32_t)(uintptr_t)parent };
        SendScript(target, -15, sendBuf);
    }

    // Purpose: string equality for Helper_5D3FD0's tSTRING
    // PerformOperation(1)/(2) name compares (repo StringType
    // inherits the no-op DataType::PerformOperation, so the
    // compares are modelled locally; Tracking_Ctrl precedent).
    // Null never equals.
    static bool StringEqual(const char* a, const char* b)
    {
        if (!a || !b)
            return false;
        while (*a && *a == *b)
        {
            ++a;
            ++b;
        }
        return *a == *b;
    }

    // Purpose: native @0x488290 pool strdup (cdecl (str, 0x2D, 0);
    // Trigger_Activate_Camera PoolStrdup_488290 precedent): give a
    // script string word its own owned copy, paired with
    // ReleaseStringWord_4778D0 below.
    static uint32_t PoolStrdup_488290(const char* src)
    {
        if (!src)
            return 0;
        char* const copy = new char[std::strlen(src) + 1];
        std::strcpy(copy, src);
        return (uint32_t)(uintptr_t)copy;
    }

    // Purpose: native @0x4778D0 ReleaseMemory: free an owned
    // script string word; the slot is zeroed here (native leaves
    // the slot unchanged, freeing only).
    static void ReleaseStringWord_4778D0(uint32_t& word)
    {
        if (word)
        {
            delete[] (char*)(uintptr_t)word;
            word = 0;
        }
    }

    // Purpose: native 0x5D3FD0 (script-local helper, not registered;
    // called by Helper_5D88B0 with pair {out, listWord}): picks a
    // random entity from the pair[1] list(entity) (GlobalScriptsArray
    // [65] type [0xA3B8A8] Size stride, up to 5 tries) and stores the
    // picked node word to pair[0]. Each pick's name (GetName @48C3E0
    // on the element, pool-strdup @488290) is compared with tSTRING
    // PerformOperation(2) against "4320" ([0x9B50FC]): equal picks
    // return at once. Otherwise the name is compared with
    // PerformOperation(1) against "0" ([0x9B5108]) and against the
    // current node's params[0x26C] string, both journaled with
    // node _86B4B0(0x86) (ECX = CurrentScriptNode) on the retry path;
    // a match pool-strdups the name into params[0x26C] (releasing the
    // old word @4778D0) and returns the pick. The owned clone is
    // released on exit; exhausting the tries returns the last pick.
    static void Helper_5D3FD0(ScriptThread*, uint32_t pair[2])
    {
        Trace("[character_sentry_ai] helper 0x5D3FD0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        DataType* const listType = (DataType*)GlobalScriptsArray[65];
        const int elemSize = listType ? (int)listType->Size : 0;
        auto listElem = [&](uint32_t listWord, int index) -> uint32_t
        {
            if (!listWord || elemSize <= 0)
                return 0;
            const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize * index * 4);
        };
        auto listCount = [&](uint32_t listWord) -> int
        {
            if (!listWord || elemSize <= 0)
                return 0;
            return (listWord >= 0x1000000) ? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size() / ((size_t)elemSize * 4)) : 0;
        };
        const uint32_t listWord = pair ? pair[1] : 0;
        const int count = listCount(listWord);
        uint32_t stringWord = 0;
        uint32_t elemWord = 0;
        if (count < 1)
        {
            if (pair)
                pair[0] = 0;
            ReleaseStringWord_4778D0(stringWord);
            return;
        }
        int attempts = 0;
        while (true)
        {
            if (attempts > 4)
            {
                if (pair)
                    pair[0] = elemWord;
                ReleaseStringWord_4778D0(stringWord);
                return;
            }
            ++attempts;
            int riBuf[2] = { 0, count };
            if (tBuiltin)
                tBuiltin->Rand_integer(riBuf);
            elemWord = listElem(listWord, riBuf[0]);
            Node* const elemNode = (Node*)(uintptr_t)elemWord;
            if (!elemNode)
                continue;
            const char* const name = elemNode->GetName();
            const uint32_t cloneWord = name ? PoolStrdup_488290(name) : 0;
            ReleaseStringWord_4778D0(stringWord);
            stringWord = cloneWord;
            const char* const cloneStr = (const char*)(uintptr_t)stringWord;
            if (StringEqual(cloneStr, "4320"))
            {
                if (pair)
                    pair[0] = elemWord;
                ReleaseStringWord_4778D0(stringWord);
                return;
            }
            if (node)
                node->_86B4B0(0x86);
            if (!StringEqual(cloneStr, "0"))
            {
                if (node)
                    node->_86B4B0(0x86);
                const char* const stored = (const char*)(uintptr_t)ParamWord(node, 0x26c);
                if (!StringEqual(stored, cloneStr))
                    continue;
            }
            const uint32_t clone2 = name ? PoolStrdup_488290(name) : 0;
            if (node)
                node->_86B4B0(0x86);
            uint32_t oldStored = ParamWord(node, 0x26c);
            ReleaseStringWord_4778D0(oldStored);
            if (node && node->m_Parameters)
                node->m_Parameters[0x26c / 4] = clone2;
            if (pair)
                pair[0] = elemWord;
            ReleaseStringWord_4778D0(stringWord);
            return;
        }
    }

    // Purpose: native 0x5D6B70 (registered handler, AddLocal x9):
    // jump table 0x5D6BA6, states 0..0x29. State 0:
    // AdjustStackSize(11) (0x48E6A0); CurrentScriptNode = frame
    // node; node _86B4B0(0x62); params[0x1D4] = 0x1C. Gate1, then
    // slot0 (float) = params[0x30] - params[0x2C], node
    // _86B4B0(3), params[0x30] = params[0x2C]. Parent params
    // [0x18] == 13: Cache _86B4B0(0xD6), send -16 (0x869E60) to
    // the Cache params[0x254]->params[0x3C] node with buf =
    // {Cache params[0x3D8] list element at byte offset
    // Size*0x178}, gate2 (state 2 enters at gate2). Rand_number
    // (0x484FA0) -> slot2; >=0.9 sends -3 buf {3,2.0f,0} (gate6),
    // >=0.7 {5,2.0f,0} (gate5), >=0.4 {7,2.0f,0} (gate4), else
    // {2,2.0f,0} (gate3), all to the parent params[0x9C] node;
    // states 3..6 enter at their gates. Common: params[0x234]
    // send -7, gate7 (state 7 enters at gate7). Params[0x178]
    // nonzero: Cache params[0x270] node's params[0xC] == 0 ->
    // HasPropertyId (0x86A130, ga={out, Cache params[0x16C]}) on
    // params[0x178] node; nonzero out -> property 0x2A8 on it ->
    // Cache params[0x28C] node send -7 {out}, gate8 (state 8
    // enters at gate8). Slot3: journal Cache params[0x270] node
    // _86B4B0(0); slot3 = (GlobalScriptsArray[216] list at that
    // node's params[0x4], index parent params[0x18], == 4);
    // property 0x289 == 1 on the parent params[0x24] node clears
    // it. Slot3 == 0 and Cache[0x270] params[0xC] == 0: Cache
    // params[0x25C] node's params[0x2C] += 1 (journal 8). Else:
    // params[0x14C] != parent word -> TriggerGlobalScript
    // (0x1FF) on parent with buf {params[0x238] params[0x20],
    // parent, params[0x174], params[0x178], worldpos(parent),
    // params[0x1EC]}, gate9 (state 9 enters). Cache params
    // [0x254]->params[0x1C] node send -4 {1, parent params
    // [0x24]}, gate0xA (state 0xA enters), Cache params[0x25C]
    // node's params[0x28] += 1 (journal 7). Common params[0x84]
    // word == params[0x178]: slot4 = that node's params[0x70];
    // nonzero -> its TriggerGlobalScript(0x5C9), gate0xB (state
    // 0xB enters). Params[0xD0] node property 0x15 nonzero and
    // 0x2B5 zero: property 0x15 (result node property 3 nonzero,
    // property 0x372 on that node) -> that node's
    // TriggerGlobalScript(0x17E), gate0xC (state 0xC enters).
    // Parent params[0x28] nonzero: parent GetUserType (@48F390)
    // & ~0x40 -> SetUserType (@48F3A0), Cache params[0x26C] node
    // send -8 {parent, masked}, gate0xD (state 0xD enters), then
    // state = 0xE and the frame-wait tail ([thread+0x30] =
    // synced ? TotalFrames : NewFrameNumber, + 1). States
    // 0xE/0xF: gate0xF; slot5 from parent params[0x24] node
    // properties 0x285 == 23 and 0x286 in {0, 12} handling;
    // params[0x238] send -2, gate0x10 (LAB_5D74C8, state 0x10
    // enters). Slot5 == 0: params[0x238] params[0x28]/[0x20]
    // nonzero -> params[0x20] node send -11, gate0x11 (state
    // 0x11); params[0x2C]/[0x24] nonzero -> params[0x24] node
    // send -11, gate0x12 (state 0x12). Slot5 nonzero: send -13
    // (gate0x13, state 0x13). Common: params[0x240] send -22,
    // gate0x14 (state 0x14); params[0x234] send -7, gate0x15
    // (state 0x15); params[0x238] send -9, gate0x16 (state
    // 0x16); params[0x22C] TriggerGlobalScript(0x93), gate0x17
    // (state 0x17). Params[0x230] node _86B4B0(0x1A), its
    // params[0xA8] = 0.0f; slots 6/7/8 = params[0x158/0x15C/
    // 0x160] floats. Flag (params[0x170] in {1,2}) and
    // HasPropertyId (Cache params[0xCC]) and property 0 == 8 on
    // node: scale slots by Rand*400+500, slot7 < 6 -> slot7 =
    // Rand*3+2. Node _86B4B0(0x47); params[0x158..0x160] = slots.
    // Params[0x210] == 0: add params[0x23C] params[0x108..0x110]
    // into slots and store back (journal on that node, 0x23);
    // params[0x230] params[0x6C] != 40: node _86B4B0(6),
    // AddScriptProperty (0x869EA0) 0xF = params[0x150] float;
    // slot length > 2.0: params[0x23C] params[0x1F0] node
    // _86A250(0x3A, {params[0x150]}), gate0x1A (state 0x1A), its
    // _86A250(0x44, null), gate0x1B (state 0x1B). Else
    // (params[0x210] != 0): slot7 += 2.0 (journal 0x47, stores);
    // same params[0x108] add-back; journal 6, AddScriptProperty
    // 0xF, journal 0x73 -> params[0x23C] params[0x318] =
    // params[0x150]; _86A250(0x3A) on the 1F0 node, gate0x18
    // (state 0x18), _86A250(0x44), gate0x19 (state 0x19).
    // Params[0x230] params[0x6C] == 43: node _86B4B0(6),
    // property 0x12 -> slot9; nonzero -> journal 0x73 ->
    // params[0x23C] params[0x318] = slot9, _86A250(0x3A), gate
    // 0x1C (state 0x1C). Common: params[0x230] send -11,
    // gate0x1D (state 0x1D), state = 0x1E, frame-wait tail.
    // States 0x1E/0x1F: gate0x1F, then the parent params[0xD8]
    // list walk (slot1 index, journal parent 0x30): element
    // property 7/1 handling with AddScriptProperty 0xD,
    // ConvertDirectionToWorldSpace (@88C9C0) of GetOutVector
    // (@487E80), TriggerGlobalScript(0x2E5) gate0x20 (state
    // 0x20), _86A250(0x46) on parent params[0x50] node gate0x21
    // (state 0x21), send -15 gate0x22 (state 0x22),
    // property 0xF5 -> TriggerGlobalScript(0x2EF) gate0x23
    // (state 0x23), property 5, AddScriptProperty 0xD,
    // PerformOperation(4) removal at slot1. Walk end: slot10 =
    // 0, Helper_5C9820; zero -> journal Cache 0xDC,
    // TriggerScript(0x48, 0xFA) gate0x24. Case 0x24: gate0x24,
    // Helper_5D2D20(slot0) -> slot10. Case 0x25: gate0x25.
    // After-switch: params[0x230] params[0x2C] != 1 -> its send
    // -11, gate0x26 (state 0x26); slot10 == 0 and slot0 > 200 ->
    // Helper_5D2D20 again, gate0x27 (state 0x27); state = 0x28,
    // SetSleepTime(0.2f, false). States 0x28/0x29 enter gate0x29
    // to the after-switch tail. Gates: PopFromStackAndSetCurrent
    // (0x48E8F0) on a saved callstack: -1 -> default pop (stack
    // size -11, PopFromCallstack), 1 -> return. State >0x29 ->
    // default pop.
    static void Proc_5D6B70(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5D6B70\n");
        auto popTail = [&]() {
            for (int i = 0; i < 11; ++i)
                t->DecrementStackSize();
            t->PopFromCallstack();
        };
        const int state = t->CurrentStackState();
        if (state < 0 || state > 0x29)
        {
            popTail();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        Node* const parent = node ? node->m_Parent : nullptr;
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                popTail();
                return false;
            }
            return result != 1;
        };
        auto slotFloat = [&](int i) -> float& {
            return *reinterpret_cast<float*>(&t->CurrentLocalSlot(i));
        };
        auto poll869 = [&](Node* target, int prop) -> uint32_t {
            uint32_t v = 0;
            if (target && target->m_ScriptEntity && target->m_ScriptEntity->Script)
                target->m_ScriptEntity->Script->GetEntityPropertyValue(target, prop, &v);
            return v;
        };
        auto poll86A = [&](Node* target, int prop) -> uint32_t {
            uint32_t v = 0;
            if (target && target->m_ScriptEntity)
                target->GetScriptEntityPropertyValue(prop, (uint8_t*)&v);
            return v;
        };
        auto frameWaitTail = [&]() {
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
        };
        DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
        const int elemSize65 = listType65 ? (int)listType65->Size : 0;
        auto listElemFromWord = [&](uint32_t listWord, int index, int elemSize) -> uint32_t {
            if (!listWord || elemSize <= 0)
                return 0;
            const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize * index * 4);
        };
        auto listCountFromWord = [&](uint32_t listWord, int elemSize) -> int {
            if (!listWord || elemSize <= 0)
                return 0;
            return (listWord >= 0x1000000) ? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size() / ((size_t)elemSize * 4)) : 0;
        };
        if (state == 0)
        {
            t->AdjustStackSize(11);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0x1c;
            }
        }
        if (state <= 2)
        {
            if (state <= 1)
            {
                if (!gate(1))
                    return;
                slotFloat(0) = ParamFloat(node, 0x30) - ParamFloat(node, 0x2c);
                if (node)
                    node->_86B4B0(3);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x30 / 4] = ParamWord(node, 0x2c);
                if (ParamWord(parent, 0x18) == 13)
                {
                    if (CacheScriptNode)
                        CacheScriptNode->_86B4B0(0xd6);
                    const uint32_t elem94 = listElemFromWord(ParamWord(CacheScriptNode, 0x3d8), 94, elemSize65);
                    uint32_t buf[1] = { elem94 };
                    SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -16, buf);
                    if (!gate(2))
                        return;
                }
            }
            else if (!gate(2))
                return;
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            t->CurrentLocalSlot(2) = *reinterpret_cast<int*>(&rf);
            if (0.4f <= rf)
            {
                if (0.7f <= rf)
                {
                    if (0.9f <= rf)
                    {
                        float two = 2.0f;
                        uint32_t buf[3] = { 3, *reinterpret_cast<uint32_t*>(&two), 0 };
                        SendScript(ParamNode(parent, 0x9c), -3, buf);
                        if (!gate(6))
                            return;
                    }
                    else
                    {
                        float two = 2.0f;
                        uint32_t buf[3] = { 5, *reinterpret_cast<uint32_t*>(&two), 0 };
                        SendScript(ParamNode(parent, 0x9c), -3, buf);
                        if (!gate(5))
                            return;
                    }
                }
                else
                {
                    float two = 2.0f;
                    uint32_t buf[3] = { 7, *reinterpret_cast<uint32_t*>(&two), 0 };
                    SendScript(ParamNode(parent, 0x9c), -3, buf);
                    if (!gate(4))
                        return;
                }
            }
            else
            {
                float two = 2.0f;
                uint32_t buf[3] = { 2, *reinterpret_cast<uint32_t*>(&two), 0 };
                SendScript(ParamNode(parent, 0x9c), -3, buf);
                if (!gate(3))
                    return;
            }
        }
        if (state >= 3 && state <= 6 && state > 2)
        {
            // Entries 3..6 gate their own index, then fall through
            // to the common send below. (States <=2 already gated
            // inside the rand branches above.)
            if (!gate(state))
                return;
        }
        if (state >= 8 && state <= 13)
        {
            // Entries 8..13 jump straight to their gates in the
            // case-7 block below; the tails are shared lambdas.
            auto inc25c28 = [&]() {
                Node* const c25c = ParamNode(CacheScriptNode, 0x25c);
                if (c25c)
                    c25c->_86B4B0(7);
                if (c25c && c25c->m_Parameters)
                    *reinterpret_cast<float*>(&c25c->m_Parameters[0x28 / 4]) = ParamFloat(c25c, 0x28) + 1.0f;
            };
            auto send4Tail = [&]() -> bool {
                uint32_t buf4[2] = { 1, ParamWord(parent, 0x24) };
                SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf4);
                if (!gate(10))
                    return false;
                inc25c28();
                return true;
            };
            auto slot3Block = [&]() -> bool {
                Node* const cache270b = ParamNode(CacheScriptNode, 0x270);
                if (cache270b)
                    cache270b->_86B4B0(0);
                DataType* const listType216 = (DataType*)GlobalScriptsArray[216];
                const int elemSize216 = listType216 ? (int)listType216->Size : 0;
                const uint32_t elem216 = listElemFromWord(ParamWord(cache270b, 4), (int)ParamWord(parent, 0x18), elemSize216);
                slotFloat(3) = elem216 == 4 ? 1.0f : 0.0f;
                if (ParamWord(parent, 0x24) != 0 && poll86A(ParamNode(parent, 0x24), 0x289) == 1)
                    slotFloat(3) = 0.0f;
                if (slotFloat(3) == 0.0f && ParamWord(cache270b, 0xc) == 0)
                {
                    Node* const c25c = ParamNode(CacheScriptNode, 0x25c);
                    if (c25c)
                        c25c->_86B4B0(8);
                    if (c25c && c25c->m_Parameters)
                        *reinterpret_cast<float*>(&c25c->m_Parameters[0x2c / 4]) = ParamFloat(c25c, 0x2c) + 1.0f;
                    return true;
                }
                if (ParamWord(node, 0x14c) != (uint32_t)(uintptr_t)parent)
                {
                    uint32_t wp[3] = { 0, 0, 0 };
                    WorldPos3(parent, wp);
                    uint32_t buf[8];
                    buf[0] = ParamWord(ParamNode(node, 0x238), 0x20);
                    buf[1] = (uint32_t)(uintptr_t)parent;
                    buf[2] = ParamWord(node, 0x174);
                    buf[3] = ParamWord(node, 0x178);
                    buf[4] = wp[0];
                    buf[5] = wp[1];
                    buf[6] = wp[2];
                    buf[7] = ParamWord(node, 0x1ec);
                    if (parent)
                        parent->TriggerGlobalScript(0x1ff, buf);
                    if (!gate(9))
                        return false;
                }
                return send4Tail();
            };
            auto tailAfter11 = [&]() -> bool {
                Node* const srcD0 = ParamNode(node, 0xd0);
                if (srcD0 && poll869(srcD0, 0x15) != 0 && poll86A(srcD0, 0x2b5) == 0)
                {
                    const uint32_t r15 = poll869(srcD0, 0x15);
                    if (poll869((Node*)(uintptr_t)r15, 3) != 0)
                    {
                        const uint32_t r15b = poll869(srcD0, 0x15);
                        const uint32_t r3b = poll869((Node*)(uintptr_t)r15b, 3);
                        const uint32_t r372 = poll86A((Node*)(uintptr_t)r3b, 0x372);
                        Node* const t372 = (Node*)(uintptr_t)r372;
                        if (t372)
                            t372->TriggerGlobalScript(0x17e, nullptr);
                        if (!gate(12))
                            return false;
                    }
                }
                if (ParamWord(parent, 0x28) != 0)
                {
                    const int userType = parent ? parent->GetUserType() : 0;
                    if (parent)
                        parent->SetUserType(userType & ~0x40);
                    uint32_t buf[2] = { (uint32_t)(uintptr_t)parent, (uint32_t)(userType & ~0x40) };
                    SendScript(ParamNode(CacheScriptNode, 0x26c), -8, buf);
                    if (!gate(13))
                        return false;
                }
                t->SetCurrentStackState(0xe);
                frameWaitTail();
                return true;
            };
            if (state == 8)
            {
                if (!gate(8))
                    return;
                if (!slot3Block())
                    return;
            }
            else if (state == 9)
            {
                if (!gate(9))
                    return;
                if (!send4Tail())
                    return;
            }
            else if (state == 10)
            {
                if (!gate(10))
                    return;
                inc25c28();
            }
            else if (state == 11)
            {
                if (!gate(11))
                    return;
                tailAfter11();
                return;
            }
            else if (state == 12)
            {
                if (!gate(12))
                    return;
                if (ParamWord(parent, 0x28) != 0)
                {
                    const int userType = parent ? parent->GetUserType() : 0;
                    if (parent)
                        parent->SetUserType(userType & ~0x40);
                    uint32_t buf[2] = { (uint32_t)(uintptr_t)parent, (uint32_t)(userType & ~0x40) };
                    SendScript(ParamNode(CacheScriptNode, 0x26c), -8, buf);
                    if (!gate(13))
                        return;
                }
                t->SetCurrentStackState(0xe);
                frameWaitTail();
                return;
            }
            else
            {
                if (!gate(13))
                    return;
                t->SetCurrentStackState(0xe);
                frameWaitTail();
                return;
            }
            if (ParamWord(node, 0x178) == ParamWord(CommonScriptNode, 0x84))
            {
                const uint32_t v70 = ParamWord(ParamNode(CommonScriptNode, 0x84), 0x70);
                t->CurrentLocalSlot(4) = (int)v70;
                if (v70 != 0)
                {
                    Node* const t70 = (Node*)(uintptr_t)v70;
                    t70->TriggerGlobalScript(0x5c9, nullptr);
                    if (!gate(11))
                        return;
                }
            }
            tailAfter11();
            return;
        }
        if (state <= 7)
        {
            if (state <= 6)
            {
                SendScript(ParamNode(node, 0x234), -7, nullptr);
            }
            if (state <= 7)
            {
                if (state == 7 && !gate(7))
                    return;
                if (ParamWord(node, 0x178) != 0)
                {
                    Node* const cache270 = ParamNode(CacheScriptNode, 0x270);
                    if (ParamWord(cache270, 0xc) == 0)
                    {
                        int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0x16c) };
                        Node* const n178 = ParamNode(node, 0x178);
                        if (n178 && n178->m_ScriptEntity)
                            n178->HasPropertyId(ga);
                        if (ga[0] != 0)
                        {
                            const uint32_t temp = poll86A(n178, 0x2a8);
                            uint32_t buf[1] = { temp };
                            SendScript(ParamNode(CacheScriptNode, 0x28c), -7, buf);
                            if (!gate(8))
                                return;
                        }
                    }
                    Node* const cache270b = ParamNode(CacheScriptNode, 0x270);
                    if (cache270b)
                        cache270b->_86B4B0(0);
                    DataType* const listType216 = (DataType*)GlobalScriptsArray[216];
                    const int elemSize216 = listType216 ? (int)listType216->Size : 0;
                    const uint32_t elem216 = listElemFromWord(ParamWord(cache270b, 4), (int)ParamWord(parent, 0x18), elemSize216);
                    slotFloat(3) = elem216 == 4 ? 1.0f : 0.0f;
                    if (ParamWord(parent, 0x24) != 0 && poll86A(ParamNode(parent, 0x24), 0x289) == 1)
                        slotFloat(3) = 0.0f;
                    if (slotFloat(3) == 0.0f && ParamWord(cache270b, 0xc) == 0)
                    {
                        Node* const c25c = ParamNode(CacheScriptNode, 0x25c);
                        if (c25c)
                            c25c->_86B4B0(8);
                        if (c25c && c25c->m_Parameters)
                            *reinterpret_cast<float*>(&c25c->m_Parameters[0x2c / 4]) = ParamFloat(c25c, 0x2c) + 1.0f;
                    }
                    else
                    {
                        if (ParamWord(node, 0x14c) != (uint32_t)(uintptr_t)parent)
                        {
                            uint32_t wp[3] = { 0, 0, 0 };
                            WorldPos3(parent, wp);
                            uint32_t buf[8];
                            buf[0] = ParamWord(ParamNode(node, 0x238), 0x20);
                            buf[1] = (uint32_t)(uintptr_t)parent;
                            buf[2] = ParamWord(node, 0x174);
                            buf[3] = ParamWord(node, 0x178);
                            buf[4] = wp[0];
                            buf[5] = wp[1];
                            buf[6] = wp[2];
                            buf[7] = ParamWord(node, 0x1ec);
                            if (parent)
                                parent->TriggerGlobalScript(0x1ff, buf);
                            if (!gate(9))
                                return;
                        }
                        float one = 1.0f;
                        (void)one;
                        uint32_t buf4[2] = { 1, ParamWord(parent, 0x24) };
                        SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf4);
                        if (!gate(10))
                            return;
                        Node* const c25c = ParamNode(CacheScriptNode, 0x25c);
                        if (c25c)
                            c25c->_86B4B0(7);
                        if (c25c && c25c->m_Parameters)
                            *reinterpret_cast<float*>(&c25c->m_Parameters[0x28 / 4]) = ParamFloat(c25c, 0x28) + 1.0f;
                    }
                }
                if (ParamWord(node, 0x178) == ParamWord(CommonScriptNode, 0x84))
                {
                    const uint32_t v70 = ParamWord(ParamNode(CommonScriptNode, 0x84), 0x70);
                    t->CurrentLocalSlot(4) = (int)v70;
                    if (v70 != 0)
                    {
                        Node* const t70 = (Node*)(uintptr_t)v70;
                        t70->TriggerGlobalScript(0x5c9, nullptr);
                        if (!gate(11))
                            return;
                    }
                }
                Node* const srcD0 = ParamNode(node, 0xd0);
                if (srcD0 && poll869(srcD0, 0x15) != 0 && poll86A(srcD0, 0x2b5) == 0)
                {
                    const uint32_t r15 = poll869(srcD0, 0x15);
                    Node* const r15node = (Node*)(uintptr_t)r15;
                    if (poll869(r15node, 3) != 0)
                    {
                        const uint32_t r15b = poll869(srcD0, 0x15);
                        const uint32_t r3b = poll869((Node*)(uintptr_t)r15b, 3);
                        const uint32_t r372 = poll86A((Node*)(uintptr_t)r3b, 0x372);
                        Node* const t372 = (Node*)(uintptr_t)r372;
                        if (t372)
                            t372->TriggerGlobalScript(0x17e, nullptr);
                        if (!gate(12))
                            return;
                    }
                }
                if (ParamWord(parent, 0x28) != 0)
                {
                    const int userType = parent ? parent->GetUserType() : 0;
                    if (parent)
                        parent->SetUserType(userType & ~0x40);
                    uint32_t buf[2] = { (uint32_t)(uintptr_t)parent, (uint32_t)(userType & ~0x40) };
                    SendScript(ParamNode(CacheScriptNode, 0x26c), -8, buf);
                    if (!gate(13))
                        return;
                }
                t->SetCurrentStackState(0xe);
                frameWaitTail();
                return;
            }
        }
        if (state >= 0xe && state <= 0xf)
        {
            if (!gate(0xf))
                return;
            slotFloat(5) = 0.0f;
            Node* const p24 = ParamNode(parent, 0x24);
            if (p24 && ParamWord(p24, 0x24) != 0)
            {
                if (poll86A(p24, 0x285) == 23)
                {
                    const uint32_t t286 = poll86A(p24, 0x286);
                    bool slot5 = true;
                    if (t286 != 0)
                    {
                        if (poll86A(p24, 0x286) != 12)
                            slot5 = false;
                    }
                    if (slot5)
                        slotFloat(5) = 1.0f;
                }
            }
            SendScript(ParamNode(node, 0x238), -2, nullptr);
        }
        auto send22Tail = [&]() -> bool {
            SendScript(ParamNode(node, 0x240), -22, nullptr);
            if (!gate(0x14))
                return false;
            SendScript(ParamNode(node, 0x234), -7, nullptr);
            if (!gate(0x15))
                return false;
            SendScript(ParamNode(node, 0x238), -9, nullptr);
            if (!gate(0x16))
                return false;
            Node* const trig = ParamNode(node, 0x22c);
            if (trig)
                trig->TriggerGlobalScript(0x93, nullptr);
            if (!gate(0x17))
                return false;
            return true;
        };
        if (state >= 0x10)
        {
            if (state == 0x10)
            {
                if (!gate(0x10))
                    return;
                if (slotFloat(5) == 0.0f)
                {
                    Node* const n238 = ParamNode(node, 0x238);
                    if (ParamWord(n238, 0x28) != 0 && ParamWord(n238, 0x20) != 0)
                    {
                        SendScript(ParamNode(n238, 0x20), -11, nullptr);
                        if (!gate(0x11))
                            return;
                    }
                    if (ParamWord(n238, 0x2c) != 0 && ParamWord(n238, 0x24) != 0)
                    {
                        SendScript(ParamNode(n238, 0x24), -11, nullptr);
                        if (!gate(0x12))
                            return;
                    }
                }
                else
                {
                    SendScript(ParamNode(node, 0x240), -13, nullptr);
                    if (!gate(0x13))
                        return;
                }
                if (!send22Tail())
                    return;
            }
            else if (state == 0x11)
            {
                if (!gate(0x11))
                    return;
                Node* const n238 = ParamNode(node, 0x238);
                if (ParamWord(n238, 0x2c) != 0 && ParamWord(n238, 0x24) != 0)
                {
                    SendScript(ParamNode(n238, 0x24), -11, nullptr);
                    if (!gate(0x12))
                        return;
                }
                if (!send22Tail())
                    return;
            }
            else if (state == 0x12)
            {
                if (!gate(0x12))
                    return;
                if (!send22Tail())
                    return;
            }
            else if (state == 0x13)
            {
                if (!gate(0x13))
                    return;
                if (!send22Tail())
                    return;
            }
            else if (state == 0x14)
            {
                if (!gate(0x14))
                    return;
                SendScript(ParamNode(node, 0x234), -7, nullptr);
                if (!gate(0x15))
                    return;
                SendScript(ParamNode(node, 0x238), -9, nullptr);
                if (!gate(0x16))
                    return;
                Node* const trig = ParamNode(node, 0x22c);
                if (trig)
                    trig->TriggerGlobalScript(0x93, nullptr);
                if (!gate(0x17))
                    return;
            }
            else if (state == 0x15)
            {
                if (!gate(0x15))
                    return;
                SendScript(ParamNode(node, 0x238), -9, nullptr);
                if (!gate(0x16))
                    return;
                Node* const trig = ParamNode(node, 0x22c);
                if (trig)
                    trig->TriggerGlobalScript(0x93, nullptr);
                if (!gate(0x17))
                    return;
            }
            else if (state == 0x16)
            {
                if (!gate(0x16))
                    return;
                Node* const trig = ParamNode(node, 0x22c);
                if (trig)
                    trig->TriggerGlobalScript(0x93, nullptr);
                if (!gate(0x17))
                    return;
            }
            else if (state == 0x17)
            {
                if (!gate(0x17))
                    return;
            }
            else if (state >= 0x18 && state <= 0x1d)
            {
                Node* const p230e = ParamNode(node, 0x230);
                Node* const p23ce = ParamNode(node, 0x23c);
                Node* const obj1F0e = ParamNode(p23ce, 0x1f0);
                auto converge43 = [&]() {
                    if (ParamWord(p230e, 0x6c) == 43)
                    {
                        if (node)
                            node->_86B4B0(6);
                        const uint32_t v12 = poll869(node, 0x12);
                        t->CurrentLocalSlot(9) = (int)v12;
                        if (v12 != 0)
                        {
                            if (p23ce)
                                p23ce->_86B4B0(0x73);
                            if (p23ce && p23ce->m_Parameters)
                                p23ce->m_Parameters[0x318 / 4] = v12;
                            uint32_t buf[1] = { v12 };
                            if (obj1F0e)
                                obj1F0e->_86A250(0x3a, buf);
                            if (!gate(0x1c))
                                return;
                        }
                    }
                    SendScript(p230e, -11, nullptr);
                    if (!gate(0x1d))
                        return;
                    t->SetCurrentStackState(0x1e);
                    frameWaitTail();
                };
                if (state == 0x18)
                {
                    if (!gate(0x18))
                        return;
                    if (obj1F0e)
                        obj1F0e->_86A250(0x44, nullptr);
                    if (!gate(0x19))
                        return;
                    converge43();
                    return;
                }
                if (state == 0x19)
                {
                    if (!gate(0x19))
                        return;
                    converge43();
                    return;
                }
                if (state == 0x1a)
                {
                    if (!gate(0x1a))
                        return;
                    if (obj1F0e)
                        obj1F0e->_86A250(0x44, nullptr);
                    if (!gate(0x1b))
                        return;
                    converge43();
                    return;
                }
                if (state == 0x1b)
                {
                    if (!gate(0x1b))
                        return;
                    converge43();
                    return;
                }
                if (state == 0x1c)
                {
                    if (!gate(0x1c))
                        return;
                    SendScript(p230e, -11, nullptr);
                    if (!gate(0x1d))
                        return;
                    t->SetCurrentStackState(0x1e);
                    frameWaitTail();
                    return;
                }
                if (!gate(0x1d))
                    return;
                t->SetCurrentStackState(0x1e);
                frameWaitTail();
                return;
            }
            // Case 0x17 body (states 0x10..0x17 fall through here).
            Node* const p230 = ParamNode(node, 0x230);
            if (p230)
                p230->_86B4B0(0x1a);
            if (p230 && p230->m_Parameters)
                p230->m_Parameters[0xa8 / 4] = 0;
            slotFloat(6) = ParamFloat(node, 0x158);
            slotFloat(7) = ParamFloat(node, 0x15c);
            slotFloat(8) = ParamFloat(node, 0x160);
            {
                const bool flag170 = ParamWord(node, 0x170) == 1 || ParamWord(node, 0x170) == 2;
                int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
                if (node && node->m_ScriptEntity)
                    node->HasPropertyId(ga);
                if (flag170 && ga[0] != 0 && poll869(node, 0) == 8)
                {
                    float rf = 0.0f;
                    if (tBuiltin)
                        tBuiltin->Rand_number(&rf);
                    const float scale = rf * 400.0f + 500.0f;
                    slotFloat(6) *= scale;
                    slotFloat(7) *= scale;
                    slotFloat(8) *= scale;
                    if (slotFloat(7) < 6.0f)
                    {
                        float rf2 = 0.0f;
                        if (tBuiltin)
                            tBuiltin->Rand_number(&rf2);
                        slotFloat(7) = rf2 * 3.0f + 2.0f;
                    }
                }
            }
            if (node)
                node->_86B4B0(0x47);
            if (node && node->m_Parameters)
            {
                *reinterpret_cast<float*>(&node->m_Parameters[0x158 / 4]) = slotFloat(6);
                *reinterpret_cast<float*>(&node->m_Parameters[0x15c / 4]) = slotFloat(7);
                *reinterpret_cast<float*>(&node->m_Parameters[0x160 / 4]) = slotFloat(8);
            }
            auto addBack23c = [&]() {
                Node* const p23c = ParamNode(node, 0x23c);
                float sums[3];
                for (int i = 0; i < 3; ++i)
                    sums[i] = slotFloat(6 + i) + ParamFloat(p23c, 0x108 + 4 * i);
                if (p23c)
                    p23c->_86B4B0(0x23);
                if (p23c && p23c->m_Parameters)
                {
                    for (int i = 0; i < 3; ++i)
                        *reinterpret_cast<float*>(&p23c->m_Parameters[(0x108 + 4 * i) / 4]) = sums[i];
                }
            };
            Node* const p23c = ParamNode(node, 0x23c);
            Node* const obj1F0 = ParamNode(p23c, 0x1f0);
            if (ParamWord(node, 0x210) == 0)
            {
                addBack23c();
                if (ParamWord(p230, 0x6c) != 40)
                {
                    if (node)
                        node->_86B4B0(6);
                    {
                        const float v150 = ParamFloat(node, 0x150);
                        uint32_t vbits = *reinterpret_cast<const uint32_t*>(&v150);
                        if (node)
                            node->AddScriptProperty(0xf, &vbits);
                    }
                    const float len = sqrtf(slotFloat(6) * slotFloat(6) + slotFloat(7) * slotFloat(7) + slotFloat(8) * slotFloat(8));
                    if (2.0f < len)
                    {
                        uint32_t buf[1] = { ParamWord(node, 0x150) };
                        if (obj1F0)
                            obj1F0->_86A250(0x3a, buf);
                        if (!gate(0x1a))
                            return;
                        if (obj1F0)
                            obj1F0->_86A250(0x44, nullptr);
                        if (!gate(0x1b))
                            return;
                    }
                }
            }
            else
            {
                slotFloat(7) = ParamFloat(node, 0x15c) + 2.0f;
                if (node)
                    node->_86B4B0(0x47);
                if (node && node->m_Parameters)
                {
                    *reinterpret_cast<float*>(&node->m_Parameters[0x158 / 4]) = slotFloat(6);
                    *reinterpret_cast<float*>(&node->m_Parameters[0x15c / 4]) = slotFloat(7);
                    *reinterpret_cast<float*>(&node->m_Parameters[0x160 / 4]) = slotFloat(8);
                }
                addBack23c();
                if (node)
                    node->_86B4B0(6);
                {
                    const float v150 = ParamFloat(node, 0x150);
                    uint32_t vbits = *reinterpret_cast<const uint32_t*>(&v150);
                    if (node)
                        node->AddScriptProperty(0xf, &vbits);
                }
                if (p23c)
                    p23c->_86B4B0(0x73);
                if (p23c && p23c->m_Parameters)
                    p23c->m_Parameters[0x318 / 4] = ParamWord(node, 0x150);
                {
                    uint32_t buf[1] = { ParamWord(node, 0x150) };
                    if (obj1F0)
                        obj1F0->_86A250(0x3a, buf);
                }
                if (!gate(0x18))
                    return;
                if (obj1F0)
                    obj1F0->_86A250(0x44, nullptr);
                if (!gate(0x19))
                    return;
            }
            if (ParamWord(p230, 0x6c) == 43)
            {
                if (node)
                    node->_86B4B0(6);
                const uint32_t v12 = poll869(node, 0x12);
                t->CurrentLocalSlot(9) = (int)v12;
                if (v12 != 0)
                {
                    if (p23c)
                        p23c->_86B4B0(0x73);
                    if (p23c && p23c->m_Parameters)
                        p23c->m_Parameters[0x318 / 4] = v12;
                    uint32_t buf[1] = { v12 };
                    if (obj1F0)
                        obj1F0->_86A250(0x3a, buf);
                    if (!gate(0x1c))
                        return;
                }
            }
            SendScript(p230, -11, nullptr);
            if (!gate(0x1d))
                return;
            t->SetCurrentStackState(0x1e);
            frameWaitTail();
            return;
        }
        const uint32_t listD8 = ParamWord(parent, 0xd8);
        auto walkD8 = [&]() -> bool {
            while (true)
            {
                if (parent)
                    parent->_86B4B0(0x30);
                if (listCountFromWord(listD8, elemSize65) <= (int)slotFloat(1))
                    break;
                if (parent)
                    parent->_86B4B0(0x30);
                const uint32_t elem = listElemFromWord(listD8, (int)slotFloat(1), elemSize65);
                Node* const elemNode = (Node*)(uintptr_t)elem;
                if (elem == 0)
                {
                    slotFloat(1) += 1.0f;
                    continue;
                }
                poll869(elemNode, 7);
                const uint32_t p1 = poll869(elemNode, 1);
                if (p1 == 0 && ParamWord(parent, 0x18) != 0x12)
                {
                    const float len = sqrtf(slotFloat(6) * slotFloat(6) + slotFloat(7) * slotFloat(7) + slotFloat(8) * slotFloat(8));
                    if (2.0f < len || ParamFloat(node, 0x154) == ParamFloat(ParamNode(node, 0x23c), 0x250))
                    {
                        if (parent)
                            parent->_86B4B0(0x30);
                        poll869(elemNode, 5);
                        if (elemNode)
                        {
                            float zero = 0.0f;
                            uint32_t zb = *reinterpret_cast<uint32_t*>(&zero);
                            elemNode->AddScriptProperty(0xd, &zb);
                        }
                        if (parent)
                            parent->_86B4B0(6);
                        Vector4f outVec;
                        if (tBuiltin)
                            tBuiltin->GetOutVector(outVec);
                        uint32_t conv[6] = { 0, 0, 0,
                                             *reinterpret_cast<uint32_t*>(&outVec.x),
                                             *reinterpret_cast<uint32_t*>(&outVec.y),
                                             *reinterpret_cast<uint32_t*>(&outVec.z) };
                        if (node)
                            node->ConvertDirectionToWorldSpace((int*)conv);
                        uint32_t trigBuf[4];
                        trigBuf[0] = conv[0];
                        trigBuf[1] = conv[1];
                        trigBuf[2] = conv[2];
                        trigBuf[3] = 0;
                        if (elemNode)
                            elemNode->TriggerGlobalScript(0x2e5, trigBuf);
                        if (!gate(0x20))
                            return false;
                        slotFloat(1) += 1.0f;
                    }
                    else
                        slotFloat(1) += 1.0f;
                }
                else
                {
                    poll869(elemNode, 7);
                    if (poll869(elemNode, 1) != 3)
                    {
                        slotFloat(1) += 1.0f;
                        continue;
                    }
                    {
                        uint32_t oneBuf[1] = { 1 };
                        Node* const p50 = ParamNode(parent, 0x50);
                        if (p50)
                            p50->_86A250(0x46, oneBuf);
                    }
                    if (!gate(0x21))
                        return false;
                    if (parent)
                        parent->_86B4B0(0x30);
                    const uint32_t p7 = poll869(elemNode, 7);
                    uint32_t sendBuf[1] = { p7 };
                    SendScript(elemNode, -15, sendBuf);
                    if (!gate(0x22))
                        return false;
                    if (parent)
                        parent->_86B4B0(0x30);
                    poll86A(elemNode, 0xf5);
                    if (elemNode)
                        elemNode->TriggerGlobalScript(0x2ef, nullptr);
                    if (!gate(0x23))
                        return false;
                    if (parent)
                        parent->_86B4B0(0x30);
                    poll869(elemNode, 5);
                    if (elemNode)
                    {
                        float zero = 0.0f;
                        uint32_t zb = *reinterpret_cast<uint32_t*>(&zero);
                        elemNode->AddScriptProperty(0xd, &zb);
                    }
                    if (parent)
                        parent->_86B4B0(0x30);
                    {
                        uint32_t listWord = listD8;
                        float idxf = slotFloat(1);
                        uint32_t idxBits = *reinterpret_cast<uint32_t*>(&idxf);
                        int* pp[2] = { (int*)&idxBits, (int*)&listWord };
                        if (listType65)
                            listType65->PerformOperation(4, pp);
                    }
                }
            }
            slotFloat(10) = 0.0f;
            ScriptThread::CurrentScriptNode = node;
            int helperOut = 0;
            Helper_5C9820(t, &helperOut);
            if (helperOut == 0)
            {
                if (CacheScriptNode)
                    CacheScriptNode->_86B4B0(0xdc);
                uint32_t trigBuf[1] = { ParamWord(parent, 0x50) };
                Node* const p50 = ParamNode(parent, 0x50);
                if (p50)
                    p50->TriggerScript(0x48, 0xfa, (const uint8_t*)trigBuf);
                if (!gate(0x24))
                    return false;
            }
            else
            {
                if (!gate(0x24))
                    return false;
            }
            {
                float pair2[2] = { 0.0f, slotFloat(0) };
                ScriptThread::CurrentScriptNode = node;
                Helper_5D2D20(t, pair2);
                slotFloat(10) = pair2[0];
            }
            return true;
        };
        if (state >= 0x1e && state <= 0x1f)
        {
            if (!gate(0x1f))
                return;
            if (!walkD8())
                return;
        }
        else if (state >= 0x20 && state <= 0x23)
        {
            Node* const elemNode = (Node*)(uintptr_t)listElemFromWord(listD8, (int)slotFloat(1), elemSize65);
            auto op4Tail = [&]() -> bool {
                if (parent)
                    parent->_86B4B0(0x30);
                poll869(elemNode, 5);
                if (elemNode)
                {
                    float zero = 0.0f;
                    uint32_t zb = *reinterpret_cast<uint32_t*>(&zero);
                    elemNode->AddScriptProperty(0xd, &zb);
                }
                if (parent)
                    parent->_86B4B0(0x30);
                uint32_t listWord = listD8;
                float idxf = slotFloat(1);
                uint32_t idxBits = *reinterpret_cast<uint32_t*>(&idxf);
                int* pp[2] = { (int*)&idxBits, (int*)&listWord };
                if (listType65)
                    listType65->PerformOperation(4, pp);
                return true;
            };
            if (state == 0x20)
            {
                if (!gate(0x20))
                    return;
                slotFloat(1) += 1.0f;
            }
            else if (state == 0x21)
            {
                if (!gate(0x21))
                    return;
                if (parent)
                    parent->_86B4B0(0x30);
                const uint32_t p7 = poll869(elemNode, 7);
                uint32_t sendBuf[1] = { p7 };
                SendScript(elemNode, -15, sendBuf);
                if (!gate(0x22))
                    return;
                if (parent)
                    parent->_86B4B0(0x30);
                poll86A(elemNode, 0xf5);
                if (elemNode)
                    elemNode->TriggerGlobalScript(0x2ef, nullptr);
                if (!gate(0x23))
                    return;
                op4Tail();
            }
            else if (state == 0x22)
            {
                if (!gate(0x22))
                    return;
                if (parent)
                    parent->_86B4B0(0x30);
                poll86A(elemNode, 0xf5);
                if (elemNode)
                    elemNode->TriggerGlobalScript(0x2ef, nullptr);
                if (!gate(0x23))
                    return;
                op4Tail();
            }
            else
            {
                if (!gate(0x23))
                    return;
                op4Tail();
            }
            if (!walkD8())
                return;
        }
        if (state == 0x24)
        {
            if (!gate(0x24))
                return;
            ScriptThread::CurrentScriptNode = node;
            float pair2[2] = { 0.0f, slotFloat(0) };
            Helper_5D2D20(t, pair2);
            slotFloat(10) = pair2[0];
        }
        if (state == 0x25)
        {
            if (!gate(0x25))
                return;
        }
        if (state == 0x26)
        {
            if (!gate(0x26))
                return;
        }
        else if (state >= 0x26)
        {
            if (ParamWord(ParamNode(node, 0x230), 0x2c) != 1)
            {
                SendScript(ParamNode(node, 0x230), -11, nullptr);
                if (!gate(0x26))
                    return;
            }
        }
        if (state == 0x27)
        {
            if (!gate(0x27))
                return;
        }
        else if (slotFloat(10) == 0.0f && 200.0f < slotFloat(0))
        {
            ScriptThread::CurrentScriptNode = node;
            float pair2[2] = { 0.0f, slotFloat(0) };
            Helper_5D2D20(t, pair2);
            slotFloat(10) = pair2[0];
            if (!gate(0x27))
                return;
        }
        if (state == 0x28 || state == 0x29)
        {
            if (!gate(0x29))
                return;
        }
        t->SetCurrentStackState(0x28);
        t->SetSleepTime(0.2f, false);
    }

    // Purpose: native 0x5D8B80 (saved-method target, AddLocal x1;
    // also installed via StoreMethodInformation by State_5D1...):
    // jump table 0x5D8DEC, states 0..10. State 0: CurrentScriptNode =
    // frame node, node _86B4B0(0x62), params[0x1D4] = 8, fall through
    // to gate1. Gate1, then params[0x22C] node TriggerGlobalScript
    // (0x93) (0x86A340); gate2, then params[0x230] send -74 (0x869E60,
    // null args); gate3 (states 0..3 enter at their gates), then
    // state = 4, SetSleepTime(Rand_number (0x484FA0) * 5.0f, false)
    // (0x48F2E0). States 4/5: gate5, then Helper_5D88B0(thread,
    // &mode) with mode = 2 under the frame node, falling through to
    // gate6; gate6, then Rand_integer (0x484F80, bound 3) and send
    // -3 (0x869E60) to the parent params[0x9C] node with buf
    // {rand + 8, 1.7f ([0x9B999A]), 0}; fall through to gate7
    // (state 6/7 enter at gate6/gate7). Gate7 (-1 -> pop, 1 ->
    // return; no saved callstack goes straight through), then
    // state = 8, SetSleepTime(Rand_number * 10.0f, false). States
    // 8/9: gate9, then frame node TriggerGlobalScript(0x5E1),
    // falling through to gate10; gate10 (result 1 -> return),
    // otherwise pop. State >10 -> pop. Gates are
    // PopFromStackAndSetCurrent (0x48E8F0) when a saved callstack
    // ([thread+0x3C]) exists: -1 -> PopFromCallstack (0x48E470),
    // 1 -> return.
    static void Proc_5D8B80(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5D8B80\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 10)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                t->PopFromCallstack();
                return false;
            }
            return result != 1;
        };
        if (state == 0)
        {
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 8;
            }
        }
        if (state <= 1)
        {
            if (!gate(1))
                return;
            Node* const trig = ParamNode(node, 0x22c);
            if (trig)
                trig->TriggerGlobalScript(0x93, nullptr);
        }
        if (state <= 2)
        {
            if (!gate(2))
                return;
            SendScript(ParamNode(node, 0x230), -74, nullptr);
        }
        if (state <= 3)
        {
            if (!gate(3))
                return;
            t->SetCurrentStackState(4);
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            t->SetSleepTime(rf * 5.0f, false);
            return;
        }
        if (state == 4 || state == 5)
        {
            if (!gate(5))
                return;
            ScriptThread::CurrentScriptNode = node;
            int mode = 2;
            Helper_5D88B0(t, &mode);
        }
        if (state >= 4 && state <= 6)
        {
            if (!gate(6))
                return;
            int riBuf[2] = { 0, 3 };
            if (tBuiltin)
                tBuiltin->Rand_integer(riBuf);
            float oneSeven = 1.7f;
            uint32_t buf[3] = { (uint32_t)(riBuf[0] + 8), *reinterpret_cast<uint32_t*>(&oneSeven), 0 };
            SendScript(ParamNode(node ? node->m_Parent : nullptr, 0x9c), -3, buf);
            if (!gate(7))
                return;
            t->SetCurrentStackState(8);
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            t->SetSleepTime(rf * 10.0f, false);
            return;
        }
        if (state == 7)
        {
            if (!gate(7))
                return;
            t->SetCurrentStackState(8);
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            t->SetSleepTime(rf * 10.0f, false);
            return;
        }
        if (state == 8 || state == 9)
        {
            if (!gate(9))
                return;
            if (node)
                node->TriggerGlobalScript(0x5e1, nullptr);
        }
        if (state >= 8)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(10);
                if (result == 1)
                    return;
            }
            t->PopFromCallstack();
            return;
        }
    }

    // Purpose: native 0x5D8E20 (registered handler, AddLocal x21):
    // jump table 0x5D8E5C, states 0..0x8D (slot words 0..26;
    // slots 23/25/26 are list(entity) words). State 0:
    // AdjustStackSize(0x1B) (0x48E6A0); ReturnNew (@0x4C8A50) the
    // slot23/25/26 lists; CurrentScriptNode = frame node; node
    // _86B4B0(0x62); params[0x1D4] = 7. Gate1, slots 0..5 = 0,
    // params[0x230] send -5 (0x869E60); gate2, slot6 = 0.
    // Params[0x1D0] == 1: worldpos (0x88CA80) of params[0x20C]
    // node, Cache params[0x28C] node send -13 {wp, 0}, gate3,
    // journal 0x5E -> params[0x1C4] = Cache[0x28C] node's
    // params[0x14], journal 0x61, params[0x1D0] = 1. Slots
    // 17/18/19 = 1.0f/0.2f/0.2f (word bits); parent params[0x24]
    // node property 0xD (0x869E80) -> slot20; nonzero: Cache
    // node _86B4B0(0x12E), Cache params[0x538] list element
    // slot21 = list[slot20]; nonzero: properties 0x24/0x25/0x26
    // on it * 0.01 -> slots 17/18/19 (int trunc). LAB_BF7
    // (states 0x8C/0x8D enter at gate0x8D): slot5 > 0 -> slot5 -=
    // 1; slot6 = 0; params[0x1C4] nonzero: worldpos of it,
    // params[0x22C] TriggerGlobalScript(0x5E4, {wp, wp.y+2,
    // Cache params[0x1DC] word}), gate4 (state 4 enters). Slot6
    // == 0: params[0x230] send -3, gate5 (state 5), Rand_number
    // -> slot22; >=0.9: params[0x230] send -22 (gate9, state 9);
    // >=0.75: params[0x240] send -52 {3,0,zero} (gate8, state 8);
    // >=0.25: send -52 {2,0,zero} (gate7, state 7); else send
    // -52 {1,0,zero} (gate6, state 6). Repeated Rand gates:
    // (rand >= 0.75 or slot5 != 0) and rand >= slot17 (float)
    // and rand < slot19 (float) -> LAB_B924 attack A; else
    // LAB_B613 attack B. Attack A (slot6 == 0, slot1 == 0):
    // parent GetUserType (@48F390) & ~0x100000 -> SetUserType
    // (@48F3A0); worldpos(node), QuadTreeQuery (@486950 on
    // tBuiltin, buf {out, wp, 5.0f, 0x100000, 1}); Delete slot26
    // list (@8718D0), slot26 = query out; gate0x17 (state 0x17);
    // parent usertype | 0x100000 set; slot26 count < 1 -> state
    // 0x1A, sleep 1.0; wp diff node-parent > 2: params[0x230]
    // send -22, gate0x18 (state 0x18), slot3 = slot26 list[0],
    // TriggerGlobalScript(0x5E4) wp+1y on params[0x22C], gate
    // 0x19 (state 0x19), slot1 = 1. Attack B (slot6 == 0,
    // slot0 == 0): wp(node), QuadTreeQuery radius 3.0f mask 1;
    // Delete slot25, slot25 = out; gate0x12 (state 0x12); count
    // < 1 -> state 0x15, sleep 1.0; params[0x230] send -22,
    // gate0x13 (state 0x13); wp(node) TriggerGlobalScript
    // (0x5E4) on params[0x22C], gate0x14 (state 0x14), slot0 = 1.
    // Attack C (LAB_B00D, states 0x10/0x11 enter at gate0x11):
    // slot6 == 0, slot2 == 0: wp(node), QuadTreeQuery radius
    // 10.0f mask 0x800000; Delete slot23, slot23 = out; gate0xA
    // (state 0xA), slot24 = -1. LAB_B0F4 loop (states 0xE/0xF
    // enter at gate0xF): slot24++; count <= slot24 -> state
    // 0x10, sleep 1.0; slot4 = list[slot24]; GetPos (@483620)
    // on slot4 node, ConvertFromWorldSpace wrapper (0x88C960)
    // on it, normalized dir.y >= -0.35 -> state 0xE, sleep
    // 0.1f; params[0x230] send -22, gate0xB (state 0xB); wp(node)
    // TriggerGlobalScript(0x5E4) on params[0x22C], gate0xC
    // (state 0xC); property 0xB1B on slot4 node, CallProperty
    // Setter (0x86A6C0) 0xF7 on it, slot2 = 1, params[0x22C]
    // TriggerGlobalScript(0x340, {30.0f}), gate0xD compound ->
    // LAB_B5A5 (state 0x10, sleep 1.0). After attacks: slot6 ==
    // 0 -> state 0x1C, sleep -1.0. LAB_9229 (states 0x1C/0x1D
    // enter at gate0x1D): Rand_number; rand < 0.1 or slot0/1/2
    // nonzero: node TriggerGlobalScript(0x93), gate0x1E (state
    // 0x1E), params[0x230] send -5, gate0x1F (state 0x1F),
    // send -3, gate0x20 (state 0x20), send -22, gate0x21 (state
    // 0x21); slot1 nonzero: send -4, gate0x22 (state 0x22),
    // journal params[0x230] 0x1A -> params[0xA8] = slot3, state
    // 0x23, sleep 0.2f. Slot0 == 0: LAB_A0C4: CurrentScriptNode
    // = node, journal 0x62, params[0x1D4] = 6, gate0x5E (state
    // 0x5E); slot0 nonzero -> state 0x5F, sleep rand*5+10;
    // slot2 nonzero -> slot5 = 2, journal params[0x230] 0x19 ->
    // params[0xA4] = 1 (bits), property 2 (0x869E80) on that
    // node -> params[0xAC/0xB0/0xB4], journal 0x1B, state 0x61,
    // sleep 0.2f; else params[0x240] send -52 {1,0,zero},
    // gate0x87 (state 0x87), state 0x88, sleep rand*15. Slot0
    // nonzero: journal params[0x230] 0x1A -> params[0xA8] =
    // slot3; params[0x240] send -52 {4, (float)slot3, zero};
    // gate0x39 compound (state 0x39) -> LAB_BEA5: state 0x3A,
    // sleep 0.2f. Else LAB_ABA6: state 0x8C, frame-wait tail.
    // States 0x23/0x24: gate0x24, node TriggerGlobalScript
    // (0x93); 0x25: gate0x25, params[0x230] send -5; 0x26:
    // gate0x26, send -53 (0xFFFFFFCB); 0x27: gate0x27 compound
    // -> LAB_94EE state 0x28 sleep 0.5f; 0x28: LAB_94EE. States
    // 0x29/0x2A: gate0x29, Helper_5D88B0 mode 3; 0x2A: gate0x2A,
    // parent params[0x9C] send -3 {rand+8, 1.0f, 0} (Rand_integer
    // bound from stack word 3); gate0x2B compound (state 0x2B)
    // -> LAB_95FC journal params[0x230] 0x1A, params[0xA8] = 0,
    // state 0x2C, sleep 0.5f. States 0x2D/0x2E: gate0x2D,
    // params[0x230] send -73 {(float)slot3}; gate0x2E compound.
    // States 0x30/0x31: gate0x30, send -4; gate0x31 compound ->
    // state 0x32 sleep 0.25f. States 0x33/0x34: gate0x33,
    // journal parent 2 -> parent params[0x18] = 17 (bits),
    // CallPropertySetter 0x2A8 on parent params[0x24] node,
    // property 0x372 on it -> TriggerGlobalScript(0x5E7) on
    // that node; gate0x34; property 0x372 again ->
    // TriggerGlobalScript(0x5E8); gate0x35 (state 0x35),
    // params[0x230] send -70; gate0x36 (state 0x36), send -3;
    // gate0x37 (state 0x37), journal node 0x7E -> params[0x24C]
    // = 3, journal 0x7F -> params[0x250] = 0, node
    // TriggerGlobalScript(0x5E9); gate0x38 compound -> LAB_A0C4.
    // States 0x3A/0x3B: gate0x3B, journal params[0x230] 0x1A ->
    // params[0xA8] = 0; rand < slot18 (float) -> state 0x3C
    // sleep 1.0; rand < slot19 (float) -> state 0x4A sleep 1.0;
    // else LAB_A0C4. States 0x3D/0x3E: gate0x3D, send -69;
    // gate0x3E compound -> state 0x3F sleep 1.0. States
    // 0x40/0x41: gate0x40, node TriggerGlobalScript(0x93);
    // gate0x41, send -5; gate0x42 compound -> state 0x43 sleep
    // 0.5f. States 0x44/0x45: gate0x44, send -76; gate0x45,
    // Helper_5D88B0 mode 1; gate0x46 compound -> state 0x47
    // sleep 3.0f. States 0x48/0x49: gate0x48, send -45; gate0x49
    // (LAB_A0AB var gate) -> LAB_A0C4. States 0x4B/0x4C:
    // gate0x4B, send -69; gate0x4C compound -> state 0x4D sleep
    // 1.0f. States 0x4E/0x4F: gate0x4E, node Trigger(0x93);
    // gate0x4F, send -5; gate0x50 compound -> state 0x51 sleep
    // 0.5f. States 0x52/0x53: gate0x52, send -76; gate0x53
    // compound -> state 0x54 sleep 1.0f. States 0x55/0x56:
    // gate0x55, send -53; gate0x56, Helper_5D88B0 mode 3;
    // gate0x57 (state 0x57), parent params[0x9C] send -3
    // {rand+8,1.0f,0}; gate0x58 compound -> state 0x59 sleep
    // 1.0f. States 0x5A/0x5B: gate0x5A, send -45; gate0x5B,
    // send -70; gate0x5C (state 0x5C), journal 0x7E/0x7F ->
    // params[0x24C] = 3, params[0x250] = 0, Trigger(0x5E9);
    // gate0x5D -> LAB_A0C4. States 0x5F/0x60: gate0x60, slot0 =
    // 0 -> LAB_AB1F. States 0x61/0x62: gate0x62, journal
    // params[0x230] 0x19 -> params[0xA4] = 0.0f; property 0x6A6
    // on it: 0 -> params[0x240] send -52 {1,0,zero}, gate99 ->
    // LAB_A353 state 100 sleep rand*5+5; 1 -> state 0x66 sleep
    // rand; 2 -> state 0x6F sleep rand+1; 3 -> node Trigger
    // (0x93), gate0x77 (state 0x77); 4 -> params[0x240] send -52
    // {5,0,property2 vec} fallthrough to case 0x81; else break
    // to after-switch. States 0x63/0x64: gate99 -> state 100,
    // LAB_A353 sleep rand*5+5. States 0x65/0x66: gate0x65 break.
    // States 0x67/0x68: gate0x67, send -54; gate0x68 compound
    // -> state 0x69 sleep rand*2+3. States 0x6A/0x6B: gate0x6A,
    // send -53; gate0x6B, Helper_5D88B0 mode 1; gate0x6C ->
    // state 0x6D, LAB_A353 sleep rand*2+2. States 0x6E/0x6F:
    // gate0x6E break. States 0x70/0x71: gate0x70, params[0x240]
    // send -55 {0.0f}; gate0x71 compound -> state 0x72 sleep
    // rand*5+12. States 0x73/0x74: gate0x73, send -56; gate0x74
    // compound -> state 0x75 sleep 1.5f. States 0x76/0x77:
    // gate0x76 break / gate0x77 send -5, gate0x78, state 0x79 ->
    // LAB_ABB0 frame-wait. States 0x7A/0x7B: gate0x7A,
    // Helper_5D88B0 mode 0; gate0x7B, parent params[0x9C] send
    // -3 {rand+8,1.7f,0}; gate0x7C (state 0x7C), worldpos(parent
    // params[0x68] node) journal 6 -> its params[0x3C..0x44];
    // gate0x7D (state 0x7D), journal 5 -> params[0x38] = slot4,
    // params[0x230] send -75; gate0x7E (state 0x7E), state 0x7F
    // -> LAB_A33B sleep rand*3+3. States 0x7F/0x80: LAB_A33B /
    // gate0x80 break. States 0x81/0x82: gate0x81, Helper_5D88B0
    // mode 1; gate0x82, state 0x83 -> LAB_A33B. States
    // 0x84/0x85: gate0x84 break / gate0x85. After-switch (break
    // cases): params[0x240] send -73 {(float)slot4}; gate0x85
    // (state 0x85), params[0x22C] TriggerGlobalScript(0x340,
    // {20.0f}); gate0x86 (state 0x86), slot2 = 0. LAB_AB1F:
    // params[0x230] send -22; gate0x8A (state 0x8A), journal
    // 0x62 -> params[0x1D4] = 7; gate0x8B compound (state 0x8B)
    // -> LAB_ABA6 state 0x8C frame-wait, or default pop. Gates
    // are PopFromStackAndSetCurrent (0x48E8F0) on a saved
    // callstack: -1 -> default pop (Delete slot23/25/26 lists
    // @8718D0, stack size -0x1B, PopFromCallstack @48E470),
    // 1 -> return. State >0x8D -> default pop.
    static void Proc_5D8E20(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5D8E20\n");
        DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
        const int elemSize65 = listType65 ? (int)listType65->Size : 0;
        auto listDeleteSlot = [&](int idx) {
            uint32_t w = (uint32_t)t->CurrentLocalSlot(idx);
            if (listType65)
            {
                listType65->Delete((char*)&w);
                t->CurrentLocalSlot(idx) = (int)w;
            }
        };
        auto popTail = [&]() {
            listDeleteSlot(23);
            listDeleteSlot(25);
            listDeleteSlot(26);
            for (int i = 0; i < 27; ++i)
                t->DecrementStackSize();
            t->PopFromCallstack();
        };
        const int state = t->CurrentStackState();
        if (state < 0 || state > 0x8d)
        {
            popTail();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        Node* const parent = node ? node->m_Parent : nullptr;
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                popTail();
                return false;
            }
            return result != 1;
        };
        auto gateCompound = [&](int gateIndex) -> int {
            if (!t->HasSavedCallStack())
                return 0;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                popTail();
                return -1;
            }
            return result;
        };
        auto slotFloat = [&](int i) -> float& {
            return *reinterpret_cast<float*>(&t->CurrentLocalSlot(i));
        };
        auto poll869 = [&](Node* target, int prop) -> uint32_t {
            uint32_t v = 0;
            if (target && target->m_ScriptEntity && target->m_ScriptEntity->Script)
                target->m_ScriptEntity->Script->GetEntityPropertyValue(target, prop, &v);
            return v;
        };
        auto poll86A = [&](Node* target, int prop) -> uint32_t {
            uint32_t v = 0;
            if (target && target->m_ScriptEntity)
                target->GetScriptEntityPropertyValue(prop, (uint8_t*)&v);
            return v;
        };
        auto listElemFromWord = [&](uint32_t listWord, int index, int elemSize) -> uint32_t {
            if (!listWord || elemSize <= 0)
                return 0;
            const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize * index * 4);
        };
        auto listCountFromWord = [&](uint32_t listWord, int elemSize) -> int {
            if (!listWord || elemSize <= 0)
                return 0;
            return (listWord >= 0x1000000) ? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size() / ((size_t)elemSize * 4)) : 0;
        };
        auto sleepState = [&](int nextState, float secs) {
            t->SetCurrentStackState(nextState);
            t->SetSleepTime(secs, false);
        };
        auto frameWaitTail = [&]() {
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
        };
        auto sleepRand353 = [&](float mul) {
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            t->SetSleepTime(rf * mul + mul, false);
        };
        auto send52 = [&](uint32_t code, Node* sendTarget) {
            Vector4f zeroVec;
            if (tBuiltin)
                tBuiltin->GetZeroVector(zeroVec);
            uint32_t buf[5] = { code, 0,
                                *reinterpret_cast<uint32_t*>(&zeroVec.x),
                                *reinterpret_cast<uint32_t*>(&zeroVec.y),
                                *reinterpret_cast<uint32_t*>(&zeroVec.z) };
            SendScript(sendTarget, -52, buf);
        };
        auto quadQuery = [&](int slotIdx, float radius, uint32_t mask, Node* wpNode) -> bool {
            uint32_t wp[3] = { 0, 0, 0 };
            WorldPos3(wpNode, wp);
            int query[7];
            query[0] = 0;
            query[1] = (int)wp[0];
            query[2] = (int)wp[1];
            query[3] = (int)wp[2];
            query[4] = *reinterpret_cast<int*>(&radius);
            query[5] = (int)mask;
            query[6] = 1;
            if (tBuiltin)
                tBuiltin->QuadTreeQuery(query);
            listDeleteSlot(slotIdx);
            t->CurrentLocalSlot(slotIdx) = query[0];
            return true;
        };
        auto trigger5E4 = [&]() {
            uint32_t wp[3] = { 0, 0, 0 };
            WorldPos3(node, wp);
            float wy = *reinterpret_cast<float*>(&wp[1]) + 2.0f;
            uint32_t buf[4] = { wp[0], *reinterpret_cast<uint32_t*>(&wy), wp[2], ParamWord(CacheScriptNode, 0x1dc) };
            Node* const trig = ParamNode(node, 0x22c);
            if (trig)
                trig->TriggerGlobalScript(0x5e4, buf);
        };
        // LAB_9229 post block and LAB_A0C4 block are defined as
        // lambdas below once their shared tails are in scope.
        auto labA0c4 = [&]() -> bool {
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 6;
            }
            if (!gate(0x5e))
                return false;
            if (t->CurrentLocalSlot(0) != 0)
            {
                float rf = 0.0f;
                if (tBuiltin)
                    tBuiltin->Rand_number(&rf);
                sleepState(0x5f, rf * 5.0f + 10.0f);
                return false;
            }
            if (t->CurrentLocalSlot(2) != 0)
            {
                t->CurrentLocalSlot(5) = 2;
                Node* const p230 = ParamNode(node, 0x230);
                if (p230)
                    p230->_86B4B0(0x19);
                if (p230 && p230->m_Parameters)
                    p230->m_Parameters[0xa4 / 4] = 1;
                uint32_t vec[3] = { 0, 0, 0 };
                {
                    uint32_t v = poll869(p230, 2);
                    vec[0] = v;
                }
                // Property 2 result vec words (869E80 fills a vec3).
                if (p230)
                    p230->_86B4B0(0x1b);
                if (p230 && p230->m_Parameters)
                {
                    p230->m_Parameters[0xac / 4] = vec[0];
                    p230->m_Parameters[0xb0 / 4] = vec[1];
                    p230->m_Parameters[0xb4 / 4] = vec[2];
                }
                sleepState(0x61, 0.2f);
                return false;
            }
            send52(1, ParamNode(node, 0x240));
            if (!gate(0x87))
                return false;
            {
                float rf = 0.0f;
                if (tBuiltin)
                    tBuiltin->Rand_number(&rf);
                sleepState(0x88, rf * 15.0f);
            }
            return false;
        };
        auto lab9229 = [&]() -> bool {
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            if (rf < 0.1f || t->CurrentLocalSlot(0) != 0 || t->CurrentLocalSlot(1) != 0 || t->CurrentLocalSlot(2) != 0)
            {
                if (node)
                    node->TriggerGlobalScript(0x93, nullptr);
                if (!gate(0x1e))
                    return false;
                SendScript(ParamNode(node, 0x230), -5, nullptr);
                if (!gate(0x1f))
                    return false;
                SendScript(ParamNode(node, 0x230), -3, nullptr);
                if (!gate(0x20))
                    return false;
                SendScript(ParamNode(node, 0x230), -22, nullptr);
                if (!gate(0x21))
                    return false;
                if (t->CurrentLocalSlot(1) != 0)
                {
                    SendScript(ParamNode(node, 0x230), -4, nullptr);
                    if (!gate(0x22))
                        return false;
                    Node* const p230 = ParamNode(node, 0x230);
                    if (p230)
                        p230->_86B4B0(0x1a);
                    if (p230 && p230->m_Parameters)
                        p230->m_Parameters[0xa8 / 4] = (uint32_t)t->CurrentLocalSlot(3);
                    sleepState(0x23, 0.2f);
                    return false;
                }
                if (t->CurrentLocalSlot(0) == 0)
                    return labA0c4();
                Node* const p230 = ParamNode(node, 0x230);
                if (p230)
                    p230->_86B4B0(0x1a);
                if (p230 && p230->m_Parameters)
                    p230->m_Parameters[0xa8 / 4] = (uint32_t)t->CurrentLocalSlot(3);
                {
                    Vector4f zeroVec;
                    if (tBuiltin)
                        tBuiltin->GetZeroVector(zeroVec);
                    float slot3f = (float)t->CurrentLocalSlot(3);
                    uint32_t buf[5] = { 4, *reinterpret_cast<uint32_t*>(&slot3f),
                                        *reinterpret_cast<uint32_t*>(&zeroVec.x),
                                        *reinterpret_cast<uint32_t*>(&zeroVec.y),
                                        *reinterpret_cast<uint32_t*>(&zeroVec.z) };
                    SendScript(ParamNode(node, 0x240), -52, buf);
                }
                const int gr = gateCompound(0x39);
                if (gr == 1 || gr == -1)
                    return false;
                sleepState(0x3a, 0.2f);
                return false;
            }
            t->SetCurrentStackState(0x8c);
            frameWaitTail();
            return false;
        };
        auto labAb1f = [&]() -> bool {
            SendScript(ParamNode(node, 0x230), -22, nullptr);
            if (!gate(0x8a))
                return false;
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 7;
            }
            const int gr = gateCompound(0x8b);
            if (gr == 1 || gr == -1)
                return false;
            t->SetCurrentStackState(0x8c);
            frameWaitTail();
            return false;
        };
        if (state == 0)
        {
            t->AdjustStackSize(0x1b);
            if (listType65)
            {
                listType65->ReturnNew(&t->CurrentLocalSlot(23));
                listType65->ReturnNew(&t->CurrentLocalSlot(25));
                listType65->ReturnNew(&t->CurrentLocalSlot(26));
            }
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 7;
            }
        }
        bool fellThrough = false;
        if (state <= 1)
        {
            if (!gate(1))
                return;
            for (int i = 0; i < 6; ++i)
                t->CurrentLocalSlot(i) = 0;
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            fellThrough = true;
        }
        if (state == 2 || fellThrough)
        {
            if (!fellThrough && !gate(2))
                return;
            t->CurrentLocalSlot(6) = 0;
            if (ParamWord(node, 0x1d0) == 1)
            {
                uint32_t wp[3] = { 0, 0, 0 };
                WorldPos3(ParamNode(node, 0x20c), wp);
                uint32_t buf[4] = { wp[0], wp[1], wp[2], 0 };
                SendScript(ParamNode(CacheScriptNode, 0x28c), -13, buf);
                if (!gate(3))
                    return;
                if (node)
                    node->_86B4B0(0x5e);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x1c4 / 4] = ParamWord(ParamNode(CacheScriptNode, 0x28c), 0x14);
                if (node)
                    node->_86B4B0(0x61);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x1d0 / 4] = 1;
            }
            slotFloat(17) = 1.0f;
            slotFloat(18) = 0.2f;
            slotFloat(19) = 0.2f;
            Node* const p24 = ParamNode(parent, 0x24);
            if (p24)
            {
                t->CurrentLocalSlot(20) = (int)poll869(p24, 0xd);
                if (slotFloat(20) != 0.0f)
                {
                    Node* const c538 = ParamNode(CacheScriptNode, 0x538);
                    if (c538)
                        c538->_86B4B0(0x12e);
                    const uint32_t elem = listElemFromWord(ParamWord(CacheScriptNode, 0x538), (int)slotFloat(20), elemSize65);
                    t->CurrentLocalSlot(21) = (int)elem;
                    if (elem != 0)
                    {
                        Node* const elemNode = (Node*)(uintptr_t)elem;
                        const uint32_t w24 = poll869(elemNode, 0x24);
                        const uint32_t w25 = poll869(elemNode, 0x25);
                        const uint32_t w26 = poll869(elemNode, 0x26);
                        float v24 = *reinterpret_cast<const float*>(&w24);
                        float v25 = *reinterpret_cast<const float*>(&w25);
                        float v26 = *reinterpret_cast<const float*>(&w26);
                        t->CurrentLocalSlot(17) = (int)(v24 * 0.01f);
                        t->CurrentLocalSlot(18) = (int)(v25 * 0.01f);
                        t->CurrentLocalSlot(19) = (int)(v26 * 0.01f);
                    }
                }
            }
            fellThrough = true;
        }
        auto labBf7 = [&]() -> bool {
            if (t->CurrentLocalSlot(5) > 0)
                t->CurrentLocalSlot(5) -= 1;
            t->CurrentLocalSlot(6) = 0;
            if (ParamWord(node, 0x1c4) != 0)
            {
                trigger5E4();
                if (!gate(4))
                    return false;
            }
            return true;
        };
        if (state == 0x8c || state == 0x8d)
        {
            if (!gate(0x8d))
                return;
            if (!labBf7())
                return;
        }
        else if (state == 4)
        {
            if (!gate(4))
                return;
        }
        else if (state <= 3 && fellThrough)
        {
            if (!labBf7())
                return;
        }
        else if (state == 5)
        {
            if (!gate(5))
                return;
        }
        else if (state >= 6 && state <= 9)
        {
            if (!gate(state))
                return;
        }
        auto labB0f4Loop = [&]() -> bool {
            while (true)
            {
                const int idx = t->CurrentLocalSlot(24) + 1;
                t->CurrentLocalSlot(24) = idx;
                if (listCountFromWord((uint32_t)t->CurrentLocalSlot(23), elemSize65) <= idx)
                {
                    sleepState(0x10, 1.0f);
                    return false;
                }
                const uint32_t elem = listElemFromWord((uint32_t)t->CurrentLocalSlot(23), idx, elemSize65);
                t->CurrentLocalSlot(4) = (int)elem;
                Node* const elemNode = (Node*)(uintptr_t)elem;
                Vector4f pos;
                if (elemNode)
                    elemNode->GetPos(pos);
                Vector4f outPos;
                if (elemNode)
                    elemNode->ConvertFromWorldSpace(outPos, pos);
                float dx = outPos.x, dy = outPos.y, dz = outPos.z;
                const float len2 = dx * dx + dy * dy + dz * dz;
                if (len2 != 0.0f)
                {
                    const float invLen = 1.0f / sqrtf(len2);
                    dx *= invLen;
                    dy *= invLen;
                    dz *= invLen;
                }
                if (-0.35f <= dz)
                {
                    sleepState(0xe, 0.1f);
                    return false;
                }
                SendScript(ParamNode(node, 0x230), -22, nullptr);
                if (!gate(0xb))
                    return false;
                trigger5E4();
                if (!gate(0xc))
                    return false;
                uint32_t temp = poll86A(elemNode, 0xb1b);
                if (elemNode)
                    elemNode->CallPropertySetter(0xf7, &temp);
                t->CurrentLocalSlot(2) = 1;
                {
                    float v30 = 30.0f;
                    uint32_t buf[1] = { *reinterpret_cast<uint32_t*>(&v30) };
                    if (elemNode)
                        elemNode->TriggerGlobalScript(0x340, buf);
                }
                const int gr = gateCompound(0xd);
                if (gr == 1 || gr == -1)
                    return false;
                sleepState(0x10, 1.0f);
                return false;
            }
        };
        auto labB00d = [&]() -> bool {
            if (t->CurrentLocalSlot(6) != 0)
            {
                lab9229();
                return false;
            }
            if (t->CurrentLocalSlot(2) != 0)
            {
                if (t->CurrentLocalSlot(6) == 0)
                    { sleepState(0x1c, -1.0f); }
                else
                    lab9229();
                return false;
            }
            if (!quadQuery(23, 10.0f, 0x800000, node))
                return false;
            if (!gate(0xa))
                return false;
            t->CurrentLocalSlot(24) = -1;
            return labB0f4Loop();
        };
        auto labB613 = [&]() -> bool {
            if (t->CurrentLocalSlot(6) != 0)
            {
                lab9229();
                return false;
            }
            if (t->CurrentLocalSlot(0) == 0)
            {
                if (!quadQuery(25, 3.0f, 0x440, node))
                    return false;
                if (!gate(0x12))
                    return false;
                if (listCountFromWord((uint32_t)t->CurrentLocalSlot(25), elemSize65) < 1)
                {
                    sleepState(0x15, 1.0f);
                    return false;
                }
                SendScript(ParamNode(node, 0x230), -22, nullptr);
                if (!gate(0x13))
                    return false;
                trigger5E4();
                if (!gate(0x14))
                    return false;
                t->CurrentLocalSlot(0) = 1;
            }
            if (t->CurrentLocalSlot(6) == 0)
            {
                sleepState(0x1c, -1.0f);
                return false;
            }
            lab9229();
            return false;
        };
        auto labB924 = [&]() -> bool {
            if (t->CurrentLocalSlot(6) != 0)
            {
                lab9229();
                return false;
            }
            if (t->CurrentLocalSlot(1) != 0)
            {
                if (t->CurrentLocalSlot(6) == 0)
                {
                    sleepState(0x1c, -1.0f);
                    return false;
                }
                lab9229();
                return false;
            }
            if (parent)
            {
                const int ut = parent->GetUserType();
                parent->SetUserType(ut & ~0x100000);
            }
            if (!quadQuery(26, 5.0f, 0x100000, node))
                return false;
            if (!gate(0x17))
                return false;
            if (parent)
            {
                const int ut = parent->GetUserType();
                parent->SetUserType(ut | 0x100000);
            }
            if (listCountFromWord((uint32_t)t->CurrentLocalSlot(26), elemSize65) < 1)
            {
                sleepState(0x1a, 1.0f);
                return false;
            }
            uint32_t wpA[3] = { 0, 0, 0 };
            uint32_t wpB[3] = { 0, 0, 0 };
            WorldPos3(node, wpA);
            WorldPos3(parent, wpB);
            const float dx = *reinterpret_cast<float*>(&wpA[0]) - *reinterpret_cast<float*>(&wpB[0]);
            const float dy = *reinterpret_cast<float*>(&wpA[1]) - *reinterpret_cast<float*>(&wpB[1]);
            const float dz = *reinterpret_cast<float*>(&wpA[2]) - *reinterpret_cast<float*>(&wpB[2]);
            if (2.0f < sqrtf(dx * dx + dy * dy + dz * dz))
            {
                SendScript(ParamNode(node, 0x230), -22, nullptr);
                if (!gate(0x18))
                    return false;
                t->CurrentLocalSlot(3) = (int)listElemFromWord((uint32_t)t->CurrentLocalSlot(26), 0, elemSize65);
                trigger5E4();
                if (!gate(0x19))
                    return false;
                t->CurrentLocalSlot(1) = 1;
            }
            if (t->CurrentLocalSlot(6) == 0)
            {
                sleepState(0x1c, -1.0f);
                return false;
            }
            lab9229();
            return false;
        };
        if (state == 0xa)
        {
            if (!gate(0xa))
                return;
            t->CurrentLocalSlot(24) = -1;
            labB0f4Loop();
            return;
        }
        if (state == 0xb)
        {
            if (!gate(0xb))
                return;
            trigger5E4();
            if (!gate(0xc))
                return;
            Node* const elemNode = (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(4);
            uint32_t temp = poll86A(elemNode, 0xb1b);
            if (elemNode)
                elemNode->CallPropertySetter(0xf7, &temp);
            t->CurrentLocalSlot(2) = 1;
            {
                float v30 = 30.0f;
                uint32_t buf[1] = { *reinterpret_cast<uint32_t*>(&v30) };
                if (elemNode)
                    elemNode->TriggerGlobalScript(0x340, buf);
            }
            if (gateCompound(0xd) != 0)
                return;
            sleepState(0x10, 1.0f);
            return;
        }
        if (state == 0xc)
        {
            if (!gate(0xc))
                return;
            Node* const elemNode = (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(4);
            uint32_t temp = poll86A(elemNode, 0xb1b);
            if (elemNode)
                elemNode->CallPropertySetter(0xf7, &temp);
            t->CurrentLocalSlot(2) = 1;
            {
                float v30 = 30.0f;
                uint32_t buf[1] = { *reinterpret_cast<uint32_t*>(&v30) };
                if (elemNode)
                    elemNode->TriggerGlobalScript(0x340, buf);
            }
            if (gateCompound(0xd) != 0)
                return;
            sleepState(0x10, 1.0f);
            return;
        }
        if (state == 0xd)
        {
            if (gateCompound(0xd) != 0)
                return;
            sleepState(0x10, 1.0f);
            return;
        }
        if (state == 0xe || state == 0xf)
        {
            if (!gate(0xf))
                return;
            labB0f4Loop();
            return;
        }
        if (state == 0x10 || state == 0x11)
        {
            if (!gate(0x11))
                return;
            labB00d();
            return;
        }
        if (state == 0x12)
        {
            if (!gate(0x12))
                return;
            if (listCountFromWord((uint32_t)t->CurrentLocalSlot(25), elemSize65) < 1)
            {
                sleepState(0x15, 1.0f);
                return;
            }
            SendScript(ParamNode(node, 0x230), -22, nullptr);
            if (!gate(0x13))
                return;
            trigger5E4();
            if (!gate(0x14))
                return;
            t->CurrentLocalSlot(0) = 1;
            if (t->CurrentLocalSlot(6) == 0)
            {
                sleepState(0x1c, -1.0f);
                return;
            }
            lab9229();
            return;
        }
        if (state == 0x13)
        {
            if (!gate(0x13))
                return;
            trigger5E4();
            if (!gate(0x14))
                return;
            t->CurrentLocalSlot(0) = 1;
            if (t->CurrentLocalSlot(6) == 0)
            {
                sleepState(0x1c, -1.0f);
                return;
            }
            lab9229();
            return;
        }
        if (state == 0x14)
        {
            if (!gate(0x14))
                return;
            t->CurrentLocalSlot(0) = 1;
            if (t->CurrentLocalSlot(6) == 0)
            {
                sleepState(0x1c, -1.0f);
                return;
            }
            lab9229();
            return;
        }
        if (state == 0x15 || state == 0x16)
        {
            if (!gate(0x16))
                return;
            labB613();
            return;
        }
        if (state == 0x17)
        {
            if (!gate(0x17))
                return;
            if (parent)
            {
                const int ut = parent->GetUserType();
                parent->SetUserType(ut | 0x100000);
            }
            if (listCountFromWord((uint32_t)t->CurrentLocalSlot(26), elemSize65) < 1)
            {
                sleepState(0x1a, 1.0f);
                return;
            }
            uint32_t wpA[3] = { 0, 0, 0 };
            uint32_t wpB[3] = { 0, 0, 0 };
            WorldPos3(node, wpA);
            WorldPos3(parent, wpB);
            const float dx = *reinterpret_cast<float*>(&wpA[0]) - *reinterpret_cast<float*>(&wpB[0]);
            const float dy = *reinterpret_cast<float*>(&wpA[1]) - *reinterpret_cast<float*>(&wpB[1]);
            const float dz = *reinterpret_cast<float*>(&wpA[2]) - *reinterpret_cast<float*>(&wpB[2]);
            if (2.0f < sqrtf(dx * dx + dy * dy + dz * dz))
            {
                SendScript(ParamNode(node, 0x230), -22, nullptr);
                if (!gate(0x18))
                    return;
                t->CurrentLocalSlot(3) = (int)listElemFromWord((uint32_t)t->CurrentLocalSlot(26), 0, elemSize65);
                trigger5E4();
                if (!gate(0x19))
                    return;
                t->CurrentLocalSlot(1) = 1;
            }
            if (t->CurrentLocalSlot(6) == 0)
            {
                sleepState(0x1c, -1.0f);
                return;
            }
            lab9229();
            return;
        }
        if (state == 0x18)
        {
            if (!gate(0x18))
                return;
            t->CurrentLocalSlot(3) = (int)listElemFromWord((uint32_t)t->CurrentLocalSlot(26), 0, elemSize65);
            trigger5E4();
            if (!gate(0x19))
                return;
            t->CurrentLocalSlot(1) = 1;
            if (t->CurrentLocalSlot(6) == 0)
            {
                sleepState(0x1c, -1.0f);
                return;
            }
            lab9229();
            return;
        }
        if (state == 0x19)
        {
            if (!gate(0x19))
                return;
            t->CurrentLocalSlot(1) = 1;
            if (t->CurrentLocalSlot(6) == 0)
            {
                sleepState(0x1c, -1.0f);
                return;
            }
            lab9229();
            return;
        }
        if (state == 0x1a || state == 0x1b)
        {
            if (!gate(0x1b))
                return;
            labB924();
            return;
        }
        if (state == 0x1c || state == 0x1d)
        {
            if (!gate(0x1d))
                return;
            lab9229();
            return;
        }
        if (state >= 0x1e)
        {
            Node* const p230dest = ParamNode(node, 0x230);
            Node* const p240dest = ParamNode(node, 0x240);
            auto sendGateSleep = [&](int gateIdx, int sendId, Node* dest, int nextState, float secs) -> bool {
                if (!gate(gateIdx))
                    return false;
                if (sendId != 0)
                    SendScript(dest, sendId, nullptr);
                sleepState(nextState, secs);
                return true;
            };
            auto compoundSleep = [&](int gateIdx, int nextState, float secs) {
                if (gateCompound(gateIdx) != 0)
                    return;
                sleepState(nextState, secs);
            };
            if (state >= 0x1e && state <= 0x21)
            {
                if (state == 0x1e && !gate(0x1e))
                    return;
                if (state <= 0x1e)
                    SendScript(p230dest, -5, nullptr);
                if (state == 0x1f && !gate(0x1f))
                    return;
                if (state <= 0x1f)
                    SendScript(p230dest, -3, nullptr);
                if (state == 0x20 && !gate(0x20))
                    return;
                if (state <= 0x20)
                    SendScript(p230dest, -22, nullptr);
                if (!gate(0x21))
                    return;
                if (t->CurrentLocalSlot(1) != 0)
                {
                    SendScript(p230dest, -4, nullptr);
                    if (!gate(0x22))
                        return;
                    Node* const p230 = ParamNode(node, 0x230);
                    if (p230)
                        p230->_86B4B0(0x1a);
                    if (p230 && p230->m_Parameters)
                        p230->m_Parameters[0xa8 / 4] = (uint32_t)t->CurrentLocalSlot(3);
                    sleepState(0x23, 0.2f);
                    return;
                }
                if (t->CurrentLocalSlot(0) == 0)
                {
                    labA0c4();
                    return;
                }
                {
                    Node* const p230 = ParamNode(node, 0x230);
                    if (p230)
                        p230->_86B4B0(0x1a);
                    if (p230 && p230->m_Parameters)
                        p230->m_Parameters[0xa8 / 4] = (uint32_t)t->CurrentLocalSlot(3);
                    Vector4f zeroVec;
                    if (tBuiltin)
                        tBuiltin->GetZeroVector(zeroVec);
                    float slot3f = (float)t->CurrentLocalSlot(3);
                    uint32_t buf[5] = { 4, *reinterpret_cast<uint32_t*>(&slot3f),
                                        *reinterpret_cast<uint32_t*>(&zeroVec.x),
                                        *reinterpret_cast<uint32_t*>(&zeroVec.y),
                                        *reinterpret_cast<uint32_t*>(&zeroVec.z) };
                    SendScript(p240dest, -52, buf);
                }
                if (gateCompound(0x39) != 0)
                    return;
                sleepState(0x3a, 0.2f);
                return;
            }
            if (state == 0x22)
            {
                if (!gate(0x22))
                    return;
                Node* const p230 = ParamNode(node, 0x230);
                if (p230)
                    p230->_86B4B0(0x1a);
                if (p230 && p230->m_Parameters)
                    p230->m_Parameters[0xa8 / 4] = (uint32_t)t->CurrentLocalSlot(3);
                sleepState(0x23, 0.2f);
                return;
            }
            if (state == 0x23 || state == 0x24)
            {
                if (!gate(0x24))
                    return;
                if (node)
                    node->TriggerGlobalScript(0x93, nullptr);
                if (!gate(0x25))
                    return;
                SendScript(p230dest, -5, nullptr);
                if (!gate(0x26))
                    return;
                SendScript(p230dest, -53, nullptr);
                if (gateCompound(0x27) != 0)
                    return;
                sleepState(0x28, 0.5f);
                return;
            }
            if (state == 0x25)
            {
                if (!gate(0x25))
                    return;
                SendScript(p230dest, -5, nullptr);
                if (!gate(0x26))
                    return;
                SendScript(p230dest, -53, nullptr);
                if (gateCompound(0x27) != 0)
                    return;
                sleepState(0x28, 0.5f);
                return;
            }
            if (state == 0x26)
            {
                if (!gate(0x26))
                    return;
                SendScript(p230dest, -53, nullptr);
                if (gateCompound(0x27) != 0)
                    return;
                sleepState(0x28, 0.5f);
                return;
            }
            if (state == 0x27)
            {
                if (gateCompound(0x27) != 0)
                    return;
                sleepState(0x28, 0.5f);
                return;
            }
            if (state == 0x28)
            {
                sleepState(0x28, 0.5f);
                return;
            }
            if (state == 0x29 || state == 0x2a)
            {
                if (!gate(0x29))
                    return;
                ScriptThread::CurrentScriptNode = node;
                int mode = 3;
                Helper_5D88B0(t, &mode);
                if (!gate(0x2a))
                    return;
                int riBuf[2] = { 4, 0 };
                // Native stack pair {bound-word 3 at slot, out}:
                // Rand_integer with bound 3 via riBuf idiom.
                riBuf[0] = 0;
                riBuf[1] = 3;
                if (tBuiltin)
                    tBuiltin->Rand_integer(riBuf);
                float one = 1.0f;
                uint32_t buf[3] = { (uint32_t)(riBuf[0] + 8), *reinterpret_cast<uint32_t*>(&one), 0 };
                SendScript(ParamNode(parent, 0x9c), -3, buf);
                if (gateCompound(0x2b) != 0)
                    return;
                Node* const p230 = ParamNode(node, 0x230);
                if (p230)
                    p230->_86B4B0(0x1a);
                if (p230 && p230->m_Parameters)
                    p230->m_Parameters[0xa8 / 4] = 0;
                sleepState(0x2c, 0.5f);
                return;
            }
            if (state == 0x2b)
            {
                if (gateCompound(0x2b) != 0)
                    return;
                Node* const p230 = ParamNode(node, 0x230);
                if (p230)
                    p230->_86B4B0(0x1a);
                if (p230 && p230->m_Parameters)
                    p230->m_Parameters[0xa8 / 4] = 0;
                sleepState(0x2c, 0.5f);
                return;
            }
            if (state == 0x2c)
            {
                if (!gate(0x2d))
                    return;
                uint32_t buf[1] = { (uint32_t)t->CurrentLocalSlot(3) };
                SendScript(p230dest, -73, buf);
                if (gateCompound(0x2e) != 0)
                    return;
                sleepState(0x2f, 0.5f);
                return;
            }
            if (state == 0x2d || state == 0x2e)
            {
                if (!gate(0x2d))
                    return;
                uint32_t buf[1] = { (uint32_t)t->CurrentLocalSlot(3) };
                SendScript(p230dest, -73, buf);
                if (gateCompound(0x2e) != 0)
                    return;
                sleepState(0x2f, 0.5f);
                return;
            }
            if (state == 0x2f)
            {
                sleepState(0x2f, 0.5f);
                return;
            }
            if (state == 0x30 || state == 0x31)
            {
                if (!gate(0x30))
                    return;
                SendScript(p230dest, -4, nullptr);
                if (gateCompound(0x31) != 0)
                    return;
                sleepState(0x32, 0.25f);
                return;
            }
            if (state == 0x32)
            {
                sleepState(0x32, 0.25f);
                return;
            }
            if (state == 0x33)
            {
                if (!gate(0x33))
                    return;
                if (parent)
                    parent->_86B4B0(2);
                if (parent && parent->m_Parameters)
                    parent->m_Parameters[0x18 / 4] = 17;
                Node* const p24 = ParamNode(parent, 0x24);
                {
                    uint32_t v17 = 17;
                    if (p24)
                        p24->CallPropertySetter(0x2a8, &v17);
                }
                const uint32_t r372 = poll86A(p24, 0x372);
                Node* const t372 = (Node*)(uintptr_t)r372;
                {
                    uint32_t buf[1] = { (uint32_t)(uintptr_t)parent };
                    if (t372)
                        t372->TriggerGlobalScript(0x5e7, buf);
                }
                if (!gate(0x34))
                    return;
                const uint32_t r372b = poll86A(p24, 0x372);
                Node* const t372b = (Node*)(uintptr_t)r372b;
                if (t372b)
                    t372b->TriggerGlobalScript(0x5e8, nullptr);
                if (!gate(0x35))
                    return;
                SendScript(p230dest, -70, nullptr);
                if (!gate(0x36))
                    return;
                SendScript(p230dest, -3, nullptr);
                if (!gate(0x37))
                    return;
                if (node)
                    node->_86B4B0(0x7e);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x24c / 4] = 3;
                if (node)
                    node->_86B4B0(0x7f);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x250 / 4] = 0;
                if (node)
                    node->TriggerGlobalScript(0x5e9, nullptr);
                if (!gate(0x38))
                    return;
                labA0c4();
                return;
            }
            if (state == 0x34)
            {
                if (!gate(0x34))
                    return;
                Node* const p24 = ParamNode(parent, 0x24);
                const uint32_t r372b = poll86A(p24, 0x372);
                Node* const t372b = (Node*)(uintptr_t)r372b;
                if (t372b)
                    t372b->TriggerGlobalScript(0x5e8, nullptr);
                if (!gate(0x35))
                    return;
                SendScript(p230dest, -70, nullptr);
                if (!gate(0x36))
                    return;
                SendScript(p230dest, -3, nullptr);
                if (!gate(0x37))
                    return;
                if (node)
                    node->_86B4B0(0x7e);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x24c / 4] = 3;
                if (node)
                    node->_86B4B0(0x7f);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x250 / 4] = 0;
                if (node)
                    node->TriggerGlobalScript(0x5e9, nullptr);
                if (!gate(0x38))
                    return;
                labA0c4();
                return;
            }
            if (state == 0x35 || state == 0x36 || state == 0x37 || state == 0x38)
            {
                if (state == 0x35)
                {
                    if (!gate(0x35))
                        return;
                    SendScript(p230dest, -70, nullptr);
                }
                if (state <= 0x36)
                {
                    if (state == 0x36 && !gate(0x36))
                        return;
                    SendScript(p230dest, -3, nullptr);
                }
                if (!gate(0x37))
                    return;
                if (node)
                    node->_86B4B0(0x7e);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x24c / 4] = 3;
                if (node)
                    node->_86B4B0(0x7f);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x250 / 4] = 0;
                if (node)
                    node->TriggerGlobalScript(0x5e9, nullptr);
                if (!gate(0x38))
                    return;
                labA0c4();
                return;
            }
            if (state == 0x39)
            {
                if (gateCompound(0x39) != 0)
                    return;
                sleepState(0x3a, 0.2f);
                return;
            }
            if (state == 0x3a)
            {
                sleepState(0x3a, 0.2f);
                return;
            }
            if (state == 0x3b)
            {
                if (!gate(0x3b))
                    return;
                Node* const p230 = ParamNode(node, 0x230);
                if (p230)
                    p230->_86B4B0(0x1a);
                if (p230 && p230->m_Parameters)
                    p230->m_Parameters[0xa8 / 4] = 0;
                float rf = 0.0f;
                if (tBuiltin)
                    tBuiltin->Rand_number(&rf);
                if (rf < slotFloat(18))
                {
                    sleepState(0x3c, 1.0f);
                    return;
                }
                float rf2 = 0.0f;
                if (tBuiltin)
                    tBuiltin->Rand_number(&rf2);
                if (rf2 < slotFloat(19))
                {
                    sleepState(0x4a, 1.0f);
                    return;
                }
                labA0c4();
                return;
            }
            if (state == 0x3c || state == 0x3d || state == 0x3e)
            {
                if (!gate(0x3d))
                    return;
                SendScript(p230dest, -69, nullptr);
                if (gateCompound(0x3e) != 0)
                    return;
                sleepState(0x3f, 1.0f);
                return;
            }
            if (state == 0x3f)
            {
                sleepState(0x3f, 1.0f);
                return;
            }
            if (state == 0x40 || state == 0x41)
            {
                if (!gate(0x40))
                    return;
                if (node)
                    node->TriggerGlobalScript(0x93, nullptr);
                if (!gate(0x41))
                    return;
                SendScript(p230dest, -5, nullptr);
                if (gateCompound(0x42) != 0)
                    return;
                sleepState(0x43, 0.5f);
                return;
            }
            if (state == 0x42)
            {
                if (gateCompound(0x42) != 0)
                    return;
                sleepState(0x43, 0.5f);
                return;
            }
            if (state == 0x43)
            {
                sleepState(0x43, 0.5f);
                return;
            }
            if (state == 0x44 || state == 0x45)
            {
                if (!gate(0x44))
                    return;
                SendScript(p230dest, -76, nullptr);
                if (!gate(0x45))
                    return;
                ScriptThread::CurrentScriptNode = node;
                int mode = 1;
                Helper_5D88B0(t, &mode);
                if (gateCompound(0x46) != 0)
                    return;
                sleepState(0x47, 3.0f);
                return;
            }
            if (state == 0x46)
            {
                if (gateCompound(0x46) != 0)
                    return;
                sleepState(0x47, 3.0f);
                return;
            }
            if (state == 0x47)
            {
                sleepState(0x47, 3.0f);
                return;
            }
            if (state == 0x48 || state == 0x49)
            {
                if (!gate(0x48))
                    return;
                SendScript(p230dest, -45, nullptr);
                if (!gate(0x49))
                    return;
                labA0c4();
                return;
            }
            if (state == 0x4a)
            {
                sleepState(0x3a, 0.2f);
                return;
            }
            if (state == 0x4b || state == 0x4c)
            {
                if (!gate(0x4b))
                    return;
                SendScript(p230dest, -69, nullptr);
                if (gateCompound(0x4c) != 0)
                    return;
                sleepState(0x4d, 1.0f);
                return;
            }
            if (state == 0x4d)
            {
                sleepState(0x4d, 1.0f);
                return;
            }
            if (state == 0x4e || state == 0x4f)
            {
                if (!gate(0x4e))
                    return;
                if (node)
                    node->TriggerGlobalScript(0x93, nullptr);
                if (!gate(0x4f))
                    return;
                SendScript(p230dest, -5, nullptr);
                if (gateCompound(0x50) != 0)
                    return;
                sleepState(0x51, 0.5f);
                return;
            }
            if (state == 0x50)
            {
                if (gateCompound(0x50) != 0)
                    return;
                sleepState(0x51, 0.5f);
                return;
            }
            if (state == 0x51)
            {
                sleepState(0x51, 0.5f);
                return;
            }
            if (state == 0x52 || state == 0x53)
            {
                if (!gate(0x52))
                    return;
                SendScript(p230dest, -76, nullptr);
                if (gateCompound(0x53) != 0)
                    return;
                sleepState(0x54, 1.0f);
                return;
            }
            if (state == 0x54)
            {
                sleepState(0x54, 1.0f);
                return;
            }
            if (state == 0x55 || state == 0x56 || state == 0x57 || state == 0x58)
            {
                if (state <= 0x56)
                {
                    if (!gate(state == 0x55 ? 0x55 : 0x56))
                        return;
                    if (state == 0x55)
                    {
                        SendScript(p230dest, -53, nullptr);
                        if (!gate(0x56))
                            return;
                    }
                    ScriptThread::CurrentScriptNode = node;
                    int mode = 3;
                    Helper_5D88B0(t, &mode);
                    if (!gate(0x57))
                        return;
                }
                if (state == 0x57 && !gate(0x57))
                    return;
                int riBuf[2] = { 0, 3 };
                if (tBuiltin)
                    tBuiltin->Rand_integer(riBuf);
                float one = 1.0f;
                uint32_t buf[3] = { (uint32_t)(riBuf[0] + 8), *reinterpret_cast<uint32_t*>(&one), 0 };
                SendScript(ParamNode(parent, 0x9c), -3, buf);
                if (gateCompound(0x58) != 0)
                    return;
                sleepState(0x59, 1.0f);
                return;
            }
            if (state == 0x59)
            {
                sleepState(0x59, 1.0f);
                return;
            }
            if (state == 0x5e)
            {
                labA0c4();
                return;
            }
            if (state >= 0x5a && state <= 0x5d)
            {
                if (state == 0x5a || state == 0x5b)
                {
                    if (!gate(state == 0x5a ? 0x5a : 0x5b))
                        return;
                    SendScript(p230dest, state == 0x5a ? -45 : -70, nullptr);
                }
                if (state == 0x5a || state == 0x5b)
                {
                    if (!gate(0x5c))
                        return;
                }
                if (state == 0x5c)
                {
                    if (!gate(0x5c))
                        return;
                }
                if (node)
                    node->_86B4B0(0x7e);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x24c / 4] = 3;
                if (node)
                    node->_86B4B0(0x7f);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x250 / 4] = 0;
                if (node)
                    node->TriggerGlobalScript(0x5e9, nullptr);
                if (state == 0x5d)
                {
                    if (!gate(0x5d))
                        return;
                }
                labA0c4();
                return;
            }
            if (state == 0x5f || state == 0x60)
            {
                if (!gate(0x60))
                    return;
                t->CurrentLocalSlot(0) = 0;
                labAb1f();
                return;
            }
            if (state == 0x61 || state == 0x62)
            {
                if (!gate(0x62))
                    return;
                Node* const p230 = ParamNode(node, 0x230);
                if (p230)
                    p230->_86B4B0(0x19);
                if (p230 && p230->m_Parameters)
                    p230->m_Parameters[0xa4 / 4] = 0;
                const uint32_t p6a6 = poll86A(p230, 0x6a6);
                if (p6a6 == 0)
                {
                    send52(1, p240dest);
                    if (!gate(99))
                        return;
                    t->SetCurrentStackState(100);
                    sleepRand353(5.0f);
                    return;
                }
                if (p6a6 == 1)
                {
                    float rf = 0.0f;
                    if (tBuiltin)
                        tBuiltin->Rand_number(&rf);
                    sleepState(0x66, rf);
                    return;
                }
                if (p6a6 == 2)
                {
                    float rf = 0.0f;
                    if (tBuiltin)
                        tBuiltin->Rand_number(&rf);
                    sleepState(0x6f, rf + 1.0f);
                    return;
                }
                if (p6a6 == 3)
                {
                    if (node)
                        node->TriggerGlobalScript(0x93, nullptr);
                    if (!gate(0x77))
                        return;
                    SendScript(p230dest, -5, nullptr);
                    if (!gate(0x78))
                        return;
                    t->SetCurrentStackState(0x79);
                    frameWaitTail();
                    return;
                }
                if (p6a6 == 4)
                {
                    Vector4f zeroVec;
                    if (tBuiltin)
                        tBuiltin->GetZeroVector(zeroVec);
                    uint32_t vec[3] = { *reinterpret_cast<uint32_t*>(&zeroVec.x), *reinterpret_cast<uint32_t*>(&zeroVec.y), *reinterpret_cast<uint32_t*>(&zeroVec.z) };
                    (void)vec;
                    uint32_t buf[5] = { 5, 0, vec[0], vec[1], vec[2] };
                    SendScript(p240dest, -52, buf);
                    // Fall through to case 0x81 tail below.
                    if (!gate(0x81))
                        return;
                    ScriptThread::CurrentScriptNode = node;
                    int mode = 1;
                    Helper_5D88B0(t, &mode);
                    if (!gate(0x82))
                        return;
                    t->SetCurrentStackState(0x83);
                    sleepRand353(3.0f);
                    return;
                }
                // After-switch tail.
                {
                    uint32_t buf[1] = { (uint32_t)t->CurrentLocalSlot(4) };
                    SendScript(p240dest, -73, buf);
                }
                if (!gate(0x85))
                    return;
                {
                    float v20 = 20.0f;
                    uint32_t buf[1] = { *reinterpret_cast<uint32_t*>(&v20) };
                    Node* const trig = ParamNode(node, 0x22c);
                    if (trig)
                        trig->TriggerGlobalScript(0x340, buf);
                }
                if (!gate(0x86))
                    return;
                t->CurrentLocalSlot(2) = 0;
                labAb1f();
                return;
            }
            if (state == 0x63 || state == 0x64)
            {
                if (!gate(99))
                    return;
                t->SetCurrentStackState(100);
                sleepRand353(5.0f);
                return;
            }
            if (state == 0x65 || state == 0x66)
            {
                if (gate(0x65))
                {
                    uint32_t buf[1] = { (uint32_t)t->CurrentLocalSlot(4) };
                    SendScript(p240dest, -73, buf);
                    if (!gate(0x85))
                        return;
                    float v20 = 20.0f;
                    uint32_t buf2[1] = { *reinterpret_cast<uint32_t*>(&v20) };
                    Node* const trig = ParamNode(node, 0x22c);
                    if (trig)
                        trig->TriggerGlobalScript(0x340, buf2);
                    if (!gate(0x86))
                        return;
                    t->CurrentLocalSlot(2) = 0;
                    labAb1f();
                }
                return;
            }
            if (state == 0x67 || state == 0x68)
            {
                if (!gate(0x67))
                    return;
                SendScript(p230dest, -54, nullptr);
                if (gateCompound(0x68) != 0)
                    return;
                float rf = 0.0f;
                if (tBuiltin)
                    tBuiltin->Rand_number(&rf);
                sleepState(0x69, rf * 2.0f + 3.0f);
                return;
            }
            if (state == 0x69)
            {
                float rf = 0.0f;
                if (tBuiltin)
                    tBuiltin->Rand_number(&rf);
                sleepState(0x69, rf * 2.0f + 3.0f);
                return;
            }
            if (state == 0x6a || state == 0x6b || state == 0x6c)
            {
                if (state <= 0x6a)
                {
                    if (!gate(0x6a))
                        return;
                    SendScript(p230dest, -53, nullptr);
                }
                if (!gate(0x6b))
                    return;
                ScriptThread::CurrentScriptNode = node;
                int mode = 1;
                Helper_5D88B0(t, &mode);
                if (!gate(0x6c))
                    return;
                t->SetCurrentStackState(0x6d);
                sleepRand353(2.0f);
                return;
            }
            if (state == 0x6d)
            {
                sleepRand353(2.0f);
                return;
            }
            if (state == 0x6e || state == 0x6f)
            {
                if (gate(0x6e))
                {
                    uint32_t buf[1] = { (uint32_t)t->CurrentLocalSlot(4) };
                    SendScript(p240dest, -73, buf);
                    if (!gate(0x85))
                        return;
                    float v20 = 20.0f;
                    uint32_t buf2[1] = { *reinterpret_cast<uint32_t*>(&v20) };
                    Node* const trig = ParamNode(node, 0x22c);
                    if (trig)
                        trig->TriggerGlobalScript(0x340, buf2);
                    if (!gate(0x86))
                        return;
                    t->CurrentLocalSlot(2) = 0;
                    labAb1f();
                }
                return;
            }
            if (state == 0x70 || state == 0x71)
            {
                if (!gate(0x70))
                    return;
                {
                    float zero = 0.0f;
                    uint32_t buf[1] = { *reinterpret_cast<uint32_t*>(&zero) };
                    SendScript(p240dest, -55, buf);
                }
                if (gateCompound(0x71) != 0)
                    return;
                float rf = 0.0f;
                if (tBuiltin)
                    tBuiltin->Rand_number(&rf);
                sleepState(0x72, rf * 5.0f + 12.0f);
                return;
            }
            if (state == 0x72)
            {
                float rf = 0.0f;
                if (tBuiltin)
                    tBuiltin->Rand_number(&rf);
                sleepState(0x72, rf * 5.0f + 12.0f);
                return;
            }
            if (state == 0x73 || state == 0x74)
            {
                if (!gate(0x73))
                    return;
                SendScript(p230dest, -56, nullptr);
                if (gateCompound(0x74) != 0)
                    return;
                sleepState(0x75, 1.5f);
                return;
            }
            if (state == 0x75)
            {
                sleepState(0x75, 1.5f);
                return;
            }
            if (state == 0x76)
            {
                if (gate(0x76))
                {
                    uint32_t buf[1] = { (uint32_t)t->CurrentLocalSlot(4) };
                    SendScript(p240dest, -73, buf);
                    if (!gate(0x85))
                        return;
                    float v20 = 20.0f;
                    uint32_t buf2[1] = { *reinterpret_cast<uint32_t*>(&v20) };
                    Node* const trig = ParamNode(node, 0x22c);
                    if (trig)
                        trig->TriggerGlobalScript(0x340, buf2);
                    if (!gate(0x86))
                        return;
                    t->CurrentLocalSlot(2) = 0;
                    labAb1f();
                }
                return;
            }
            if (state == 0x77)
            {
                if (!gate(0x77))
                    return;
                SendScript(p230dest, -5, nullptr);
                if (!gate(0x78))
                    return;
                t->SetCurrentStackState(0x79);
                frameWaitTail();
                return;
            }
            if (state == 0x78)
            {
                if (!gate(0x78))
                    return;
                t->SetCurrentStackState(0x79);
                frameWaitTail();
                return;
            }
            if (state == 0x79)
            {
                frameWaitTail();
                return;
            }
            if (state == 0x7a || state == 0x7b || state == 0x7c || state == 0x7d || state == 0x7e)
            {
                if (state <= 0x7a)
                {
                    if (!gate(0x7a))
                        return;
                    ScriptThread::CurrentScriptNode = node;
                    int mode = 0;
                    Helper_5D88B0(t, &mode);
                }
                if (state <= 0x7b)
                {
                    if (!gate(0x7b))
                        return;
                    int riBuf[2] = { 0, 3 };
                    if (tBuiltin)
                        tBuiltin->Rand_integer(riBuf);
                    float v17 = 1.7f;
                    uint32_t buf[3] = { (uint32_t)(riBuf[0] + 8), *reinterpret_cast<uint32_t*>(&v17), 0 };
                    SendScript(ParamNode(parent, 0x9c), -3, buf);
                }
                if (state <= 0x7c)
                {
                    if (!gate(0x7c))
                        return;
                    Node* const p68 = ParamNode(parent, 0x68);
                    uint32_t wp[3] = { 0, 0, 0 };
                    WorldPos3(p68, wp);
                    if (p68)
                        p68->_86B4B0(6);
                    if (p68 && p68->m_Parameters)
                    {
                        p68->m_Parameters[0x3c / 4] = wp[0];
                        p68->m_Parameters[0x40 / 4] = wp[1];
                        p68->m_Parameters[0x44 / 4] = wp[2];
                    }
                }
                if (state <= 0x7d)
                {
                    if (!gate(0x7d))
                        return;
                    Node* const p68 = ParamNode(parent, 0x68);
                    if (p68)
                        p68->_86B4B0(5);
                    if (p68 && p68->m_Parameters)
                        p68->m_Parameters[0x38 / 4] = (uint32_t)t->CurrentLocalSlot(4);
                    SendScript(p230dest, -75, nullptr);
                }
                if (!gate(0x7e))
                    return;
                t->SetCurrentStackState(0x7f);
                sleepRand353(3.0f);
                return;
            }
            if (state == 0x7f)
            {
                sleepRand353(3.0f);
                return;
            }
            if (state == 0x80)
            {
                if (gate(0x80))
                {
                    uint32_t buf[1] = { (uint32_t)t->CurrentLocalSlot(4) };
                    SendScript(p240dest, -73, buf);
                    if (!gate(0x85))
                        return;
                    float v20 = 20.0f;
                    uint32_t buf2[1] = { *reinterpret_cast<uint32_t*>(&v20) };
                    Node* const trig = ParamNode(node, 0x22c);
                    if (trig)
                        trig->TriggerGlobalScript(0x340, buf2);
                    if (!gate(0x86))
                        return;
                    t->CurrentLocalSlot(2) = 0;
                    labAb1f();
                }
                return;
            }
            if (state == 0x81 || state == 0x82)
            {
                if (state == 0x81)
                {
                    if (!gate(0x81))
                        return;
                    ScriptThread::CurrentScriptNode = node;
                    int mode = 1;
                    Helper_5D88B0(t, &mode);
                }
                if (!gate(0x82))
                    return;
                t->SetCurrentStackState(0x83);
                sleepRand353(3.0f);
                return;
            }
            if (state == 0x83)
            {
                sleepRand353(3.0f);
                return;
            }
            if (state == 0x84)
            {
                if (gate(0x84))
                {
                    uint32_t buf[1] = { (uint32_t)t->CurrentLocalSlot(4) };
                    SendScript(p240dest, -73, buf);
                    if (!gate(0x85))
                        return;
                    float v20 = 20.0f;
                    uint32_t buf2[1] = { *reinterpret_cast<uint32_t*>(&v20) };
                    Node* const trig = ParamNode(node, 0x22c);
                    if (trig)
                        trig->TriggerGlobalScript(0x340, buf2);
                    if (!gate(0x86))
                        return;
                    t->CurrentLocalSlot(2) = 0;
                    labAb1f();
                }
                return;
            }
            if (state == 0x85)
            {
                if (!gate(0x85))
                    return;
                float v20 = 20.0f;
                uint32_t buf[1] = { *reinterpret_cast<uint32_t*>(&v20) };
                Node* const trig = ParamNode(node, 0x22c);
                if (trig)
                    trig->TriggerGlobalScript(0x340, buf);
                if (!gate(0x86))
                    return;
                t->CurrentLocalSlot(2) = 0;
                labAb1f();
                return;
            }
            if (state == 0x86)
            {
                if (!gate(0x86))
                    return;
                t->CurrentLocalSlot(2) = 0;
                labAb1f();
                return;
            }
            if (state == 0x87)
            {
                if (!gate(0x87))
                    return;
                sleepRand353(15.0f);
                return;
            }
            if (state == 0x88)
            {
                sleepRand353(15.0f);
                return;
            }
            if (state == 0x89)
            {
                if (!gate(0x89))
                    return;
                labAb1f();
                return;
            }
            if (state == 0x8a)
            {
                ScriptThread::CurrentScriptNode = node;
                if (node)
                {
                    node->_86B4B0(0x62);
                    if (node->m_Parameters)
                        node->m_Parameters[0x1d4 / 4] = 7;
                }
                if (gateCompound(0x8b) != 0)
                    return;
                t->SetCurrentStackState(0x8c);
                frameWaitTail();
                return;
            }
            if (state == 0x8b)
            {
                if (gateCompound(0x8b) != 0)
                    return;
                t->SetCurrentStackState(0x8c);
                frameWaitTail();
                return;
            }
        }
        if (state < 0x1e || fellThrough)
        {
            if (t->CurrentLocalSlot(6) == 0)
            {
                SendScript(ParamNode(node, 0x230), -3, nullptr);
                if (state == 5 || fellThrough)
                {
                    if (!gate(5))
                        return;
                }
                float rf = 0.0f;
                if (tBuiltin)
                    tBuiltin->Rand_number(&rf);
                t->CurrentLocalSlot(22) = *reinterpret_cast<int*>(&rf);
                if (0.25f <= rf)
                {
                    if (0.75f <= rf)
                    {
                        if (0.9f <= rf)
                        {
                            SendScript(ParamNode(node, 0x240), -22, nullptr);
                            if (!gate(9))
                                return;
                        }
                        else
                        {
                            send52(3, ParamNode(node, 0x240));
                            if (!gate(8))
                                return;
                        }
                    }
                    else
                    {
                        send52(2, ParamNode(node, 0x240));
                        if (!gate(7))
                            return;
                    }
                }
                else
                {
                    send52(1, ParamNode(node, 0x240));
                    if (!gate(6))
                        return;
                }
                float rf2 = 0.0f;
                if (tBuiltin)
                    tBuiltin->Rand_number(&rf2);
                bool attackA = false;
                if (0.75f <= rf2 || t->CurrentLocalSlot(5) != 0)
                {
                    float rf3 = 0.0f;
                    if (tBuiltin)
                        tBuiltin->Rand_number(&rf3);
                    if (slotFloat(17) <= rf3)
                    {
                        float rf4 = 0.0f;
                        if (tBuiltin)
                            tBuiltin->Rand_number(&rf4);
                        if (rf4 < slotFloat(19))
                            attackA = true;
                    }
                }
                if (attackA)
                {
                    if (t->CurrentLocalSlot(6) != 0)
                    {
                        lab9229();
                        return;
                    }
                    if (t->CurrentLocalSlot(1) == 0)
                    {
                        if (parent)
                        {
                            const int ut = parent->GetUserType();
                            parent->SetUserType(ut & ~0x100000);
                        }
                        if (!quadQuery(26, 5.0f, 0x100000, node))
                            return;
                        if (!gate(0x17))
                            return;
                        if (parent)
                        {
                            const int ut = parent->GetUserType();
                            parent->SetUserType(ut | 0x100000);
                        }
                        if (listCountFromWord((uint32_t)t->CurrentLocalSlot(26), elemSize65) < 1)
                        {
                            sleepState(0x1a, 1.0f);
                            return;
                        }
                        uint32_t wpA[3] = { 0, 0, 0 };
                        uint32_t wpB[3] = { 0, 0, 0 };
                        WorldPos3(node, wpA);
                        WorldPos3(parent, wpB);
                        const float dx = *reinterpret_cast<float*>(&wpA[0]) - *reinterpret_cast<float*>(&wpB[0]);
                        const float dy = *reinterpret_cast<float*>(&wpA[1]) - *reinterpret_cast<float*>(&wpB[1]);
                        const float dz = *reinterpret_cast<float*>(&wpA[2]) - *reinterpret_cast<float*>(&wpB[2]);
                        if (2.0f < sqrtf(dx * dx + dy * dy + dz * dz))
                        {
                            SendScript(ParamNode(node, 0x230), -22, nullptr);
                            if (!gate(0x18))
                                return;
                            t->CurrentLocalSlot(3) = (int)listElemFromWord((uint32_t)t->CurrentLocalSlot(26), 0, elemSize65);
                            trigger5E4();
                            if (!gate(0x19))
                                return;
                            t->CurrentLocalSlot(1) = 1;
                        }
                    }
                }
                else
                {
                    // LAB_B613 attack B (states 0x15/0x16 entered via gate0x16 below in the entry chain are handled here too).
                    if (t->CurrentLocalSlot(6) != 0)
                    {
                        lab9229();
                        return;
                    }
                    if (t->CurrentLocalSlot(0) == 0)
                    {
                        if (!quadQuery(25, 3.0f, 0x440, node))
                            return;
                        if (!gate(0x12))
                            return;
                        if (listCountFromWord((uint32_t)t->CurrentLocalSlot(25), elemSize65) < 1)
                        {
                            sleepState(0x15, 1.0f);
                            return;
                        }
                        SendScript(ParamNode(node, 0x230), -22, nullptr);
                        if (!gate(0x13))
                            return;
                        trigger5E4();
                        if (!gate(0x14))
                            return;
                        t->CurrentLocalSlot(0) = 1;
                    }
                }
                if (t->CurrentLocalSlot(6) == 0)
                {
                    sleepState(0x1c, -1.0f);
                    return;
                }
            }
            lab9229();
            return;
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DC360 (registered handler, AddLocal x5): jump table
    // 0x5DCAC8, states 0..20: [0]=0x5DC397, [1]=0x5DC3BC gate1,
    // [2]=0x5DC3ED gate2, [3]=0x5DC45F gate3, [4]=0x5DC49E gate4,
    // [5]=0x5DC687 gate5, [6]=[7]=0x5DC6E0 gate7, [8]=0x5DC7D2 gate8,
    // [9]=0x5DC8BA gate9, [10]=0x5DC8F5 gate10, [11]=[12]=0x5DCA02
    // gate12, [13]=[14]=0x5DCA30 gate14, [15]=[16]=0x5DCA3B gate16,
    // [17]=[18]=0x5DCA5D gate18, [19]=[20]=0x5DCA97 gate20; state >20
    // -> pop.
    // state 0: AdjustStackSize(7) (0x48E6A0); CurrentScriptNode =
    //   frame node; node _86B4B0(0x62); params[0x1D4] = 4;
    //   fall through to gate1 (idx 1).
    // gate1, then params[0x234] send -21 (0x869E60); gate2 (idx 2;
    //   state 2 enters at gate2); then params[0x230] node
    //   _86B4B0(0x1A), params[0xA8] = 0, _86B4B0(0x19), params[0xA4] = 0,
    //   parent send -14 with buf = {0} (0x869E60, the reused stack
    //   slot); gate3 (idx 3; state 3 enters at gate3). params[0x1DC]
    //   == 0 -> jump to the params[0x1E8] block below (skipping the
    //   send/convert block and the frame-wait tail).
    // params[0x240] send -22; gate4 (idx 4; state 4 enters at gate4);
    //   dir = node ConvertDirectionToWorldSpace (0x88C9C0, args
    //   in = {0.0f, 1.0f, -2.6f ([0x9bfbf0])}) out xyz;
    //   CacheScriptNode _86B4B0(0xF6); poll = property 0x191
    //   (0x86A6A0) on Cache params[0x458] list ([65]) element 4;
    //   slots 4..6 = ((dir * pollFloat) * 2.0f ([0x9B363C]))
    //   component-wise; gate5 (idx 5; state 5 enters at gate5).
    //   Frame-wait tail: state = 6, [thread+0x30] = frame+1.
    // States 6/7 enter gate7 (idx 7), then node _86B4B0(0x64);
    //   params[0x1DC] = 0. params[0x24C] == 1: idx0 =
    //   (params[0x2C] - params[0x30]) * 4.0f ([0x9B355C]). Else node
    //   _86B4B0(0x84), params[0x264] = 10.0f ([0x9B3BA8]), idx0 = 0.0f.
    //   Common: out = node ConvertToWorldSpace (0x88C900 wrapper ->
    //   0x88BDE0 ConvertToWorldSpace, args in = {0.0f, 1.5f
    //   ([0x9B74F4]), 0.5f ([0x9B37C8])}) xyz; parent send -2 with
    //   buf = {idx0, parent, parent, params[0x23C] node
    //   params[0x254], slot4, slot5, slot6, out.x, out.y, out.z, 1}
    //   (0x869E60); gates 8/9 (states 8/9 enter there) fall through.
    // params[0x1E8] != 0 -> params[0x238] send -13; gate10 (idx 10;
    //   state 10 enters at gate10). Then: params[0xB8] == 1 ->
    //   state = 19, PushToCallStack(Proc_5CB960, 0, node, dummy)
    //   (0x48E700), return. Else parent params[0x14] == 9 and Cache
    //   params[0x28C] != 0 -> state = 11, PushToCallStack(
    //   Proc_5D8E20, 0, node, dummy), return. Else node _86B4B0(0x50);
    //   count = params[0x18C] list byte count ([list+8] / list [65]
    //   Size [DataType+0x24]); count > 0 -> state = 13,
    //   PushToCallStack(Proc_5C9EC0, 0, node, dummy), return; else
    //   state = 15, PushToCallStack(Proc_5C9FE0, 0, node, dummy),
    //   return. States 11/12 enter gate12 (idx 12; no saved callstack
    //   -> pop, result 1 -> return, otherwise pop). States 13/14,
    //   15/16, 17/18 enter gates 14/16/18 and fall through to the
    //   sleep tail: state = 17, SetSleepTime(-1.0f, false) (0x48F2E0).
    //   States 19/20 enter gate20 (idx 20; -> pop except result 1).
    //   Gates: -1 -> pop, 1 -> return.
    static void Proc_5DC360(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5DC360\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 20)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                t->PopFromCallstack();
                return false;
            }
            return result != 1;
        };
        auto sleepTail = [&]() {
            t->SetCurrentStackState(17);
            t->SetSleepTime(-1.0f, false);
        };
        if (state == 11 || state == 12)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(12);
                if (result == 1)
                    return;
            }
            t->PopFromCallstack();
            return;
        }
        if (state >= 13 && state <= 18)
        {
            const int gateIndex = (state <= 14) ? 14 : (state <= 16) ? 16 : 18;
            if (!gate(gateIndex))
                return;
            sleepTail();
            return;
        }
        if (state >= 19)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(20);
                if (result == 1)
                    return;
            }
            t->PopFromCallstack();
            return;
        }
        if (state == 0)
        {
            t->AdjustStackSize(7);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 4;
            }
        }
        bool toParams1E8 = false;
        bool doConvert = (state == 4);
        if (state <= 3)
        {
            if (state <= 1)
            {
                if (!gate(1))
                    return;
                SendScript(ParamNode(node, 0x234), -21, nullptr);
            }
            if (state <= 2)
            {
                if (!gate(2))
                    return;
                Node* const dst = ParamNode(node, 0x230);
                if (dst)
                {
                    dst->_86B4B0(0x1a);
                    if (dst->m_Parameters)
                        dst->m_Parameters[0xa8 / 4] = 0;
                    dst->_86B4B0(0x19);
                    if (dst->m_Parameters)
                        dst->m_Parameters[0xa4 / 4] = 0;
                }
                uint32_t buf[1] = { 0 };
                SendScript(node ? node->m_Parent : nullptr, -14, buf);
            }
            if (!gate(3))
                return;
            if (node && ParamWord(node, 0x1dc) != 0)
                doConvert = true;
            else
                toParams1E8 = true;
        }
        if (doConvert)
        {
            if (state <= 3)
                SendScript(ParamNode(node, 0x240), -22, nullptr);
            if (!gate(4))
                return;
            float inDir[3] = { 0.0f, 1.0f, -2.6f };
            uint32_t convBuf[6] = { 0, 0, 0,
                                    *reinterpret_cast<uint32_t*>(&inDir[0]),
                                    *reinterpret_cast<uint32_t*>(&inDir[1]),
                                    *reinterpret_cast<uint32_t*>(&inDir[2]) };
            if (node)
                node->ConvertDirectionToWorldSpace((int*)convBuf);
            if (CacheScriptNode)
                CacheScriptNode->_86B4B0(0xf6);
            DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
            const int elemSize65 = listType65 ? (int)listType65->Size : 0;
            const uint32_t listWord = ParamWord(CacheScriptNode, 0x458);
            Node* elem4 = nullptr;
            if (listWord && elemSize65 > 0)
            {
                const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
                if (data)
                    elem4 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)data + elemSize65 * 4);
            }
            int poll = 0;
            if (elem4 && elem4->m_ScriptEntity)
                elem4->GetScriptEntityPropertyValue(0x191, (uint8_t*)&poll);
            const float pollF = *reinterpret_cast<float*>(&poll);
            for (int i = 0; i < 3; ++i)
            {
                const float dirF = *reinterpret_cast<float*>(&convBuf[i]);
                float v = dirF * pollF;
                v = v * 2.0f;
                *reinterpret_cast<float*>(&t->CurrentLocalSlot(4 + i)) = v;
            }
        }
        if (state == 5 || doConvert)
        {
            if (!gate(5))
                return;
            t->SetCurrentStackState(6);
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
            return;
        }
        if (state == 6 || state == 7)
        {
            if (!gate(7))
                return;
            if (node)
                node->_86B4B0(0x64);
            const bool isOne = node && ParamWord(node, 0x24c) == 1;
            if (node && node->m_Parameters)
                node->m_Parameters[0x1dc / 4] = 0;
            float idx0f;
            if (isOne)
            {
                idx0f = (ParamFloat(node, 0x2c) - ParamFloat(node, 0x30)) * 4.0f;
            }
            else
            {
                if (node)
                {
                    node->_86B4B0(0x84);
                    if (node->m_Parameters)
                        *reinterpret_cast<float*>(&node->m_Parameters[0x264 / 4]) = 10.0f;
                }
                idx0f = 0.0f;
            }
            Node* const parent = node ? node->m_Parent : nullptr;
            Vector4f inPos(0.0f, 1.5f, 0.5f, 0.0f);
            Vector4f outPos;
            if (node)
                node->ConvertToWorldSpace(outPos, inPos);
            uint32_t sendBuf[11];
            sendBuf[0] = *reinterpret_cast<uint32_t*>(&idx0f);
            sendBuf[1] = (uint32_t)(uintptr_t)parent;
            sendBuf[2] = (uint32_t)(uintptr_t)parent;
            sendBuf[3] = ParamWord(ParamNode(node, 0x23c), 0x254);
            for (int i = 0; i < 3; ++i)
                sendBuf[4 + i] = (uint32_t)t->CurrentLocalSlot(4 + i);
            sendBuf[7] = *reinterpret_cast<uint32_t*>(&outPos.x);
            sendBuf[8] = *reinterpret_cast<uint32_t*>(&outPos.y);
            sendBuf[9] = *reinterpret_cast<uint32_t*>(&outPos.z);
            sendBuf[10] = 1;
            SendScript(parent, -2, sendBuf);
            if (!gate(isOne ? 8 : 9))
                return;
            toParams1E8 = true;
        }
        if (state == 8 || state == 9)
        {
            if (!gate(state))
                return;
            toParams1E8 = true;
        }
        if (state == 10)
        {
            if (!gate(10))
                return;
            toParams1E8 = true;
        }
        else if (toParams1E8 && node && ParamWord(node, 0x1e8) != 0)
        {
            SendScript(ParamNode(node, 0x238), -13, nullptr);
            if (!gate(10))
                return;
        }
        if (!toParams1E8 && state != 10)
            return;
        if (node && ParamWord(node, 0xb8) == 1)
        {
            t->SetCurrentStackState(19);
            t->PushToCallStack(&Proc_5CB960, 0, node, nullptr);
            return;
        }
        if (node && ParentParamWord(node, 0x14) == 9 && ParamWord(CacheScriptNode, 0x28c) != 0)
        {
            t->SetCurrentStackState(11);
            t->PushToCallStack(&Proc_5D8E20, 0, node, nullptr);
            return;
        }
        if (node)
            node->_86B4B0(0x50);
        const uint32_t listWord18c = ParamWord(node, 0x18c);
        DataType* const listType65b = (DataType*)GlobalScriptsArray[65];
        const int elemSize65b = listType65b ? (int)listType65b->Size : 0;
        int count = 0;
        if (listWord18c && elemSize65b > 0)
            count = (listWord18c >= 0x1000000 && elemSize65b > 0) ? (int)(((const std::vector<char>*)(uintptr_t)listWord18c)->size() / ((size_t)elemSize65b * 4)) : 0;
        if (count > 0)
        {
            t->SetCurrentStackState(13);
            t->PushToCallStack(&Proc_5C9EC0, 0, node, nullptr);
        }
        else
        {
            t->SetCurrentStackState(15);
            t->PushToCallStack(&Proc_5C9FE0, 0, node, nullptr);
        }
    }

    // Native 0x5DCBD0 (registered handler, AddLocal x7): jump table
    // 0x5DD594, states 0..22: [0]=0x5DCC09 init, [1]=0x5DCC43 gate1,
    // [2]=0x5DCD9F gate2, [3]=0x5DD0DE gate3, [4]=0x5DD10C gate4,
    // [5]=0x5DD15B gate5 and [7]=0x5DD20D gate7, [8]=0x5DD397 gate8,
    // [9]=0x5DD3AB gate9, [10]=0x5DD3C6 gate10, [11]=0x5DD3F6 gate11,
    // [12]=0x5DD406 gate12 (gates 5,7,8,9,10,11,12 share the gate at
    // 0x5DD40D with the index pushed by the caller), [6]=0x5DD1C7
    // gate6, [13]=0x5DD431 gate13 (own gate, falls to the tail block),
    // [14]=0x5DD499 gate14, [15]=0x5DD4C7 gate15, [16]=0x5DD50C
    // gate16, [17]=0x5DD548 gate17, [18]=[19]=0x5DCDCB gate19,
    // [20]=0x5DCE4B gate20, [21]=0x5DCE89 gate21, [22]=0x5DCED8
    // gate22; state >22 -> pop. Slots: slot1 flag, slot2 zeroed at
    // gate1/at gate19, slot3 flag, slot4 float countdown, slot6 rand.
    // state 0: AdjustStackSize(7) (0x48E6A0); CurrentScriptNode =
    //   frame node; node _86B4B0(0x62); params[0x1D4] = 0x11;
    //   fall through to gate1 (idx 1).
    // gate1, then slot2 = 0, slot3 = 0, slot4 = 0.0f; slot6 =
    //   Rand_number (0x484FA0 on tBuiltin); slot1 = slot6 >
    //   params[0x74] (float) * 0.01f ([0x9B342C]) ? 1 : 0 (comiss/jbe,
    //   so slot1 = 0 when slot6 <= the product or unordered). Branch on
    //   the params[0x234] node's params[0x8] word: != 0 -> params[0x230]
    //   node _86B4B0(0x19), params[0xA4] = 0, _86B4B0(0x1A),
    //   params[0xA8] = that word; == 0 -> _86B4B0(0x19), params[0xA4] = 1,
    //   _86B4B0(0x1A), params[0xA8] = 0, _86B4B0(0x1B), and copy the
    //   triple params[0x234] params[0x28..0x30] -> params[0x230]
    //   params[0xAC..0xB4]. Parent send -14 with buf = {0} (0x869E60);
    //   gate2 (idx 2; state 2 enters at gate2) -> main tail (0x5DCEF8).
    // Main tail: params[0x238] node params[0x98] (float) != 0.0f
    //   (ucomiss/lahf/jp, taken iff not equal incl. NaN) -> tail block;
    //   else if params[0x230] node params[0xA4] == 0 -> block D below;
    //   else len = |worldpos(parent) (0x88CA80) - params[0x230] triple
    //   params[0xAC..0xB4]| (x87 sqrt of the squared components):
    //   1.0f ([0x9B33EC]) <= len (comiss/jbe incl. unordered) -> near
    //   block: slot1 == 1 -> params[0x230] send -4, gate7,
    //   tail block; else len2 = len again, len2 > 10.0f ([0x9B3BA8]) ->
    //   send -70 (gate8) else send -4 (gate9), tail block. Far
    //   (len < 1.0f): slot3 != 0 -> params[0x230] _86B4B0(0x19),
    //   params[0xA4] = 0, params[0x22C] TriggerGlobalScript(0x93,
    //   nullptr) (0x86A340), gate3 (idx 3; state 3 enters at gate3),
    //   params[0x230] send -5, gate4 (idx 4; state 4 enters at gate4),
    //   params[0x238] node _86B4B0(0x18), its params[0x9C] = 0,
    //   StoreMethodInformation(Proc_5DCBD0, -1, nullptr, node, nullptr)
    //   (0x48CDF0), gate5 (idx 5; state 5 enters at gate5), tail block.
    //   slot3 == 0 -> slot3 = 1, params[0x230] params[0xAC..0xB4] =
    //   worldpos(params[0x234] node's params[0x34] node) (0x88CA80)
    //   journaled with _86B4B0(0x1B), gate6 (idx 6; state 6 enters at
    //   gate6), slot4 = 4.0f ([0x9B355C]), tail block.
    // Block D (params[0xA4] == 0): slot1 == 1 -> params[0x230] send -4,
    //   gate10 (idx 10), tail block. Else params[0x234] params[0x8] == 0
    //   -> send -4, gate13 (idx 13; state 13 enters at gate13), tail
    //   block. Else params[0x234] params[0x10] (float) > 100.0f
    //   ([0x9B39C0]) -> send -70, gate11 (idx 11), tail block; else
    //   send -4, gate12 (idx 12), tail block.
    // Tail block (0x5DD451): params[0x230] params[0xA8] == 0 -> sleep
    //   tail. Else params[0xFC]^2 > params[0x234] params[0x10] (float,
    //   comiss/jbe) -> params[0x22C] TriggerGlobalScript(0x93,
    //   nullptr); gate14 (idx 14; state 14 enters at gate14);
    //   params[0x230] send -5; gate15 (idx 15; state 15 enters at
    //   gate15); StoreMethodInformation(Proc_5DCBD0, -1, saved, node,
    //   nullptr) (0x48CDF0) with saved = &Proc_5D5E00 when
    //   params[0xAC] == 0 else &Proc_5CFF40; gates 16/17 (states 16/17
    //   enter at gates 16/17). Sleep tail: state = 18,
    //   SetSleepTime(0.15f, false) (0x48F2E0, bits 0x3E19999A).
    // States 18/19 enter gate19 (idx 19) at 0x5DCDCB, then slot2 = 0;
    //   slot3 == 0 or slot4 (float) not > 0.0f (comiss/jbe) -> main
    //   tail. Else slot4 -= 0.15f ([0x9BE2A4]) (stored first);
    //   new slot4 not < 0.0f -> main tail. Else params[0x230] node
    //   _86B4B0(0x19), params[0xA4] = 0, params[0x22C]
    //   TriggerGlobalScript(0x93, nullptr), gate20 (idx 20; state 20
    //   enters at gate20), params[0x230] send -5, gate21 (idx 21; state
    //   21 enters at gate21), params[0x238] node _86B4B0(0x18), its
    //   params[0x9C] = 0, StoreMethodInformation(Proc_5DCBD0, -1,
    //   nullptr, node, nullptr), gate22 (idx 22; state 22 enters at
    //   gate22) -> main tail. Gates: -1 -> pop, 1 -> return.
    static void Proc_5DCBD0(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5DCBD0\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 22)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        Node* const parent = node ? node->m_Parent : nullptr;
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                t->PopFromCallstack();
                return false;
            }
            return result != 1;
        };
        auto slotFloat = [&](int i) -> float& {
            return *reinterpret_cast<float*>(&t->CurrentLocalSlot(i));
        };
        auto sleepTail = [&]() {
            t->SetCurrentStackState(18);
            t->SetSleepTime(0.15f, false);
        };
        auto journalStoreSelf = [&]() {
            Node* const p238 = ParamNode(node, 0x238);
            if (p238)
            {
                p238->_86B4B0(0x18);
                if (p238->m_Parameters)
                    p238->m_Parameters[0x9c / 4] = 0;
            }
            t->StoreMethodInformation(&Proc_5DCBD0, -1, nullptr, node, nullptr);
        };
        auto tailStoreSleep = [&]() -> bool {
            if (node && ParamWord(node, 0xac) == 0)
            {
                t->StoreMethodInformation(&Proc_5DCBD0, -1, &Proc_5D5E00, node, nullptr);
                if (!gate(16))
                    return false;
            }
            else
            {
                t->StoreMethodInformation(&Proc_5DCBD0, -1, &Proc_5CFF40, node, nullptr);
                if (!gate(17))
                    return false;
            }
            sleepTail();
            return true;
        };
        auto tailSendStore = [&]() -> bool {
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!gate(15))
                return false;
            return tailStoreSleep();
        };
        auto tailTrigger = [&]() -> bool {
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
            if (!gate(14))
                return false;
            return tailSendStore();
        };
        auto tailDistance = [&]() -> bool {
            Node* const p230 = ParamNode(node, 0x230);
            if (ParamWord(p230, 0xa8) == 0)
            {
                sleepTail();
                return true;
            }
            const float fc = ParamFloat(node, 0xfc);
            if (!(fc * fc > ParamFloat(ParamNode(node, 0x234), 0x10)))
            {
                sleepTail();
                return true;
            }
            return tailTrigger();
        };
        auto distLen = [&]() -> float {
            Node* const p230 = ParamNode(node, 0x230);
            uint32_t pos[3] = { 0, 0, 0 };
            WorldPos3(parent, pos);
            float d[3];
            for (int i = 0; i < 3; ++i)
                d[i] = *reinterpret_cast<float*>(&pos[i]) - ParamFloat(p230, 0xac + 4 * i);
            const double sq = (double)d[2] * d[2] + (double)d[1] * d[1] + (double)d[0] * d[0];
            return (float)std::sqrt(sq);
        };
        auto afterGate4Far = [&]() -> bool {
            journalStoreSelf();
            if (!gate(5))
                return false;
            return tailDistance();
        };
        auto afterGate3Far = [&]() -> bool {
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!gate(4))
                return false;
            return afterGate4Far();
        };
        auto mainTail = [&]() -> bool {
            if (ParamFloat(ParamNode(node, 0x238), 0x98) != 0.0f)
                return tailDistance();
            Node* const p230 = ParamNode(node, 0x230);
            if (ParamWord(p230, 0xa4) == 0)
            {
                if (t->CurrentLocalSlot(1) == 1)
                {
                    SendScript(p230, -4, nullptr);
                    if (!gate(10))
                        return false;
                    return tailDistance();
                }
                Node* const p234 = ParamNode(node, 0x234);
                if (ParamWord(p234, 0x8) == 0)
                {
                    SendScript(p230, -4, nullptr);
                    if (!gate(13))
                        return false;
                    return tailDistance();
                }
                if (!(ParamFloat(p234, 0x10) > 100.0f))
                {
                    SendScript(p230, -4, nullptr);
                    if (!gate(12))
                        return false;
                    return tailDistance();
                }
                SendScript(p230, -70, nullptr);
                if (!gate(11))
                    return false;
                return tailDistance();
            }
            const float len = distLen();
            if (len < 1.0f)
            {
                if (t->CurrentLocalSlot(3) != 0)
                {
                    if (p230)
                    {
                        p230->_86B4B0(0x19);
                        if (p230->m_Parameters)
                            p230->m_Parameters[0xa4 / 4] = 0;
                    }
                    Node* const target = ParamNode(node, 0x22c);
                    if (target)
                        target->TriggerGlobalScript(0x93, nullptr);
                    if (!gate(3))
                        return false;
                    return afterGate3Far();
                }
                t->CurrentLocalSlot(3) = 1;
                Node* const wpNode = ParamNode(ParamNode(node, 0x234), 0x34);
                uint32_t pos[3] = { 0, 0, 0 };
                WorldPos3(wpNode, pos);
                if (p230)
                {
                    p230->_86B4B0(0x1b);
                    if (p230->m_Parameters)
                    {
                        for (int i = 0; i < 3; ++i)
                            p230->m_Parameters[(0xac + 4 * i) / 4] = pos[i];
                    }
                }
                if (!gate(6))
                    return false;
                slotFloat(4) = 4.0f;
                return tailDistance();
            }
            if (t->CurrentLocalSlot(1) == 1)
            {
                SendScript(p230, -4, nullptr);
                if (!gate(7))
                    return false;
                return tailDistance();
            }
            const float len2 = distLen();
            if (!(len2 > 10.0f))
            {
                SendScript(p230, -4, nullptr);
                if (!gate(9))
                    return false;
                return tailDistance();
            }
            SendScript(p230, -70, nullptr);
            if (!gate(8))
                return false;
            return tailDistance();
        };
        auto afterGate21 = [&]() -> bool {
            journalStoreSelf();
            if (!gate(22))
                return false;
            return mainTail();
        };
        auto gate20Flow = [&]() -> bool {
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!gate(21))
                return false;
            return afterGate21();
        };
        if (state >= 18)
        {
            if (state <= 19)
            {
                if (!gate(19))
                    return;
                t->CurrentLocalSlot(2) = 0;
                if (t->CurrentLocalSlot(3) == 0 || !(slotFloat(4) > 0.0f))
                {
                    mainTail();
                    return;
                }
                const float nf = slotFloat(4) - 0.15f;
                slotFloat(4) = nf;
                if (!(nf < 0.0f))
                {
                    mainTail();
                    return;
                }
                Node* const dst = ParamNode(node, 0x230);
                if (dst)
                {
                    dst->_86B4B0(0x19);
                    if (dst->m_Parameters)
                        dst->m_Parameters[0xa4 / 4] = 0;
                }
                Node* const target = ParamNode(node, 0x22c);
                if (target)
                    target->TriggerGlobalScript(0x93, nullptr);
                if (!gate(20))
                    return;
                gate20Flow();
                return;
            }
            if (state == 20)
            {
                if (!gate(20))
                    return;
                gate20Flow();
                return;
            }
            if (state == 21)
            {
                if (!gate(21))
                    return;
                afterGate21();
                return;
            }
            if (!gate(22))
                return;
            mainTail();
            return;
        }
        if (state == 3)
        {
            if (!gate(3))
                return;
            afterGate3Far();
            return;
        }
        if (state == 4)
        {
            if (!gate(4))
                return;
            afterGate4Far();
            return;
        }
        if (state == 5)
        {
            if (!gate(5))
                return;
            tailDistance();
            return;
        }
        if (state == 6)
        {
            if (!gate(6))
                return;
            slotFloat(4) = 4.0f;
            tailDistance();
            return;
        }
        if (state >= 7 && state <= 13)
        {
            if (!gate(state))
                return;
            tailDistance();
            return;
        }
        if (state == 14)
        {
            if (!gate(14))
                return;
            tailSendStore();
            return;
        }
        if (state == 15)
        {
            if (!gate(15))
                return;
            tailStoreSleep();
            return;
        }
        if (state == 16)
        {
            if (!gate(16))
                return;
            sleepTail();
            return;
        }
        if (state == 17)
        {
            if (!gate(17))
                return;
            sleepTail();
            return;
        }
        if (state == 0)
        {
            t->AdjustStackSize(7);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0x11;
            }
        }
        if (state <= 1)
        {
            if (!gate(1))
                return;
            t->CurrentLocalSlot(2) = 0;
            t->CurrentLocalSlot(3) = 0;
            slotFloat(4) = 0.0f;
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            slotFloat(6) = rf;
            t->CurrentLocalSlot(1) = (rf > ParamFloat(node, 0x74) * 0.01f) ? 1 : 0;
            Node* const dst = ParamNode(node, 0x230);
            Node* const p234 = ParamNode(node, 0x234);
            if (ParamWord(p234, 0x8) != 0)
            {
                if (dst)
                {
                    dst->_86B4B0(0x19);
                    if (dst->m_Parameters)
                        dst->m_Parameters[0xa4 / 4] = 0;
                    dst->_86B4B0(0x1a);
                    if (dst->m_Parameters)
                        dst->m_Parameters[0xa8 / 4] = ParamWord(p234, 0x8);
                }
            }
            else if (dst)
            {
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 1;
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
                dst->_86B4B0(0x1b);
                if (dst->m_Parameters)
                {
                    for (int i = 0; i < 3; ++i)
                        dst->m_Parameters[(0xac + 4 * i) / 4] = ParamWord(p234, 0x28 + 4 * i);
                }
            }
            uint32_t sendBuf[1] = { 0 };
            SendScript(parent, -14, sendBuf);
        }
        if (!gate(2))
            return;
        mainTail();
    }

    // Native 0x5DDA80 (registered handler, AddLocal x6): jump table
    // 0x5DDEB8, states 0..14: [0]=0x5DDAB5, [1]=0x5DDAF0 gate1,
    // [2]=0x5DDB48 gate2, [3]=0x5DDBE7 gate3, [4]=0x5DDC09 gate4,
    // [5]=0x5DDC34 gate5, [6]=0x5DDC7D gate6, [7]=0x5DDD02 gate7,
    // [8]=0x5DDD33 gate8, [9]=0x5DDD78 gate9, [10]=0x5DDDA3 gate10,
    // [11]=0x5DDE3A gate11, [12]=0x5DDE6B gate12,
    // [13]=[14]=0x5DDCA1 gate14; state >14 -> pop.
    // state 0: AdjustStackSize(6) (0x48E6A0); CurrentScriptNode =
    //   frame node; node _86B4B0(0x62); params[0x1D4] = 0x12;
    //   fall through to gate1 (idx 1).
    // gate1, then node _86B4B0(0x70); params[0x214] = 0; if
    //   params[0xAC] != 0: StoreMethodInformation(Proc_5DDA80, -1,
    //   &Proc_5DCBD0, node, nullptr) (0x48CDF0) and gate2 (idx 2;
    //   state 2 enters at gate2) -- a zero params[0xAC] skips gate2.
    // Rand block (states <= 2): slot2 = 100.0f ([0x9B39C0]) -
    //   (params[0x74] + params[0x78], floats); slot3 =
    //   Rand_number (0x484FA0 on tBuiltin) * 100.0f when slot2 > 0.0f
    //   ([0x9B3490], comiss/jbe incl. unordered), else
    //   (params[0x74] + params[0x78]) * Rand_number. Branch sends on
    //   params[0x230] (0x869E60, args null): -70 (gate3) when
    //   params[0x74] >= slot3 (comiss/jb), else -69 (gate4) when
    //   params[0x78] + params[0x74] >= slot3, else -4 (gate5);
    //   states 3/4/5 enter at gates 3/4/5. Then parent send -14 with
    //   buf = {1}; gate6 (idx 6; state 6 enters at gate6).
    // Distance block (states <= 6, or 13/14 after gate14):
    //   params[0x234] node params[0x8] == 0 ->
    //   StoreMethodInformation(Proc_5DDA80, -1, nullptr, node,
    //   nullptr) (0x48CDF0) + gate12 (state 12 enters at gate12) ->
    //   sleep tail. Else params[0xFC]^2 > that node's params[0x10]
    //   (float, comiss/jbe) -> params[0x22C] TriggerGlobalScript(0x93)
    //   (0x86A340); gate7 (idx 7; state 7 enters at gate7); params[0x230]
    //   send -5; gate8 (idx 8; state 8 enters at gate8); then
    //   StoreMethodInformation(Proc_5DDA80, -1, saved, node, nullptr)
    //   with saved = &Proc_5D5E00 when params[0xAC] == 0 else
    //   &Proc_5CFF40, gates 9/10 (states 9/10 enter there).
    //   Otherwise slot4 = 1, cleared to 0 when that node's
    //   params[0x10] > params[0xBC]^2; slot4 == 0 -> sleep tail.
    //   Else slot5 = Rand_number; params[0x7C] * 0.01f ([0x9B342C])
    //   <= slot5 (comiss/jbe) -> sleep tail; else slot1 = 1,
    //   params[0x230] send -39, gate11 (idx 11; state 11 enters at
    //   gate11). Sleep tail: state = 13, SetSleepTime(0.1f, false)
    //   (0x48F2E0). Gates: -1 -> pop, 1 -> return.
    static void Proc_5DDA80(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5DDA80\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 14)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                t->PopFromCallstack();
                return false;
            }
            return result != 1;
        };
        auto sleepTail = [&]() {
            t->SetCurrentStackState(13);
            t->SetSleepTime(0.1f, false);
        };
        if (state >= 9 && state <= 12)
        {
            if (!gate(state))
                return;
            sleepTail();
            return;
        }
        if (state == 0)
        {
            t->AdjustStackSize(6);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0x12;
            }
        }
        if (state <= 2)
        {
            if (state <= 1)
            {
                if (!gate(1))
                    return;
                if (node)
                {
                    node->_86B4B0(0x70);
                    if (node->m_Parameters)
                        node->m_Parameters[0x214 / 4] = 0;
                }
                if (node && ParamWord(node, 0xac) != 0)
                {
                    t->StoreMethodInformation(&Proc_5DDA80, -1, &Proc_5DCBD0, node, nullptr);
                    if (!gate(2))
                        return;
                }
            }
            else if (!gate(2))
            {
                return;
            }
            const float sum74_78 = ParamFloat(node, 0x74) + ParamFloat(node, 0x78);
            const float slot2val = 100.0f - sum74_78;
            *reinterpret_cast<float*>(&t->CurrentLocalSlot(2)) = slot2val;
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            const float slot3val = (slot2val > 0.0f) ? rf * 100.0f : sum74_78 * rf;
            *reinterpret_cast<float*>(&t->CurrentLocalSlot(3)) = slot3val;
            int branchGate;
            if (!(ParamFloat(node, 0x74) < slot3val))
            {
                SendScript(ParamNode(node, 0x230), -70, nullptr);
                branchGate = 3;
            }
            else if (!(sum74_78 < slot3val))
            {
                SendScript(ParamNode(node, 0x230), -69, nullptr);
                branchGate = 4;
            }
            else
            {
                SendScript(ParamNode(node, 0x230), -4, nullptr);
                branchGate = 5;
            }
            if (!gate(branchGate))
                return;
        }
        else if (state >= 3 && state <= 5)
        {
            if (!gate(state))
                return;
        }
        if (state <= 5)
        {
            uint32_t buf[1] = { 1 };
            SendScript(node ? node->m_Parent : nullptr, -14, buf);
        }
        if (state <= 6)
        {
            if (!gate(6))
                return;
        }
        if (state >= 13)
        {
            if (!gate(14))
                return;
        }
        bool viaDistance = false;
        bool viaFalloff = false;
        if (state <= 6 || state >= 13)
        {
            Node* const p234 = ParamNode(node, 0x234);
            if (ParamWord(p234, 0x8) == 0)
            {
                t->StoreMethodInformation(&Proc_5DDA80, -1, nullptr, node, nullptr);
                if (!gate(12))
                    return;
                sleepTail();
                return;
            }
            const float f = ParamFloat(node, 0xfc);
            if (f * f > ParamFloat(p234, 0x10))
            {
                viaDistance = true;
            }
            else
            {
                viaFalloff = true;
            }
        }
        if (viaFalloff)
        {
            t->CurrentLocalSlot(4) = 1;
            Node* const p234 = ParamNode(node, 0x234);
            if (ParamWord(p234, 0x8) != 0)
            {
                const float bc = ParamFloat(node, 0xbc);
                if (ParamFloat(p234, 0x10) > bc * bc)
                    t->CurrentLocalSlot(4) = 0;
            }
            if (t->CurrentLocalSlot(4) == 0)
            {
                sleepTail();
                return;
            }
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            *reinterpret_cast<float*>(&t->CurrentLocalSlot(5)) = rf;
            if (!(ParamFloat(node, 0x7c) * 0.01f > rf))
            {
                sleepTail();
                return;
            }
            t->CurrentLocalSlot(1) = 1;
            SendScript(ParamNode(node, 0x230), -39, nullptr);
            if (!gate(11))
                return;
            sleepTail();
            return;
        }
        if (viaDistance || state == 7 || state == 8)
        {
            if (viaDistance)
            {
                Node* const target = ParamNode(node, 0x22c);
                if (target)
                    target->TriggerGlobalScript(0x93, nullptr);
            }
            if (state != 8)
            {
                if (!gate(7))
                    return;
                SendScript(ParamNode(node, 0x230), -5, nullptr);
            }
            if (!gate(8))
                return;
            const bool acZero = node && ParamWord(node, 0xac) == 0;
            if (acZero)
            {
                t->StoreMethodInformation(&Proc_5DDA80, -1, &Proc_5D5E00, node, nullptr);
                if (!gate(9))
                    return;
            }
            else
            {
                if (node)
                    t->StoreMethodInformation(&Proc_5DDA80, -1, &Proc_5CFF40, node, nullptr);
                if (!gate(10))
                    return;
            }
            sleepTail();
        }
    }

    // Native 0x5DE530 (registered handler, AddLocal x3): jump table
    // 0x5DF3F4, states 0..56: [0]=0x5DE567 init, [1]=0x5DE5A4 gate1,
    // [2]=[3]=0x5DE630 gate3, [4]=0x5DE66B gate4, [5]=0x5DE6E2 gate5,
    // [6]=0x5DE83F gate6, [7]=0x5DE897 gate7, [8]=0x5DE8E0 gate8,
    // [9]=[10]=0x5DE971 gate10, [11]=0x5DE9A6 gate11,
    // [12]=0x5DE9D7 gate12, [13]=pop tail, [14]=0x5DEB1D gate14,
    // [15]=[16]=0x5DEB84 gate16, [17]=0x5DEBC2 gate17,
    // [18]=[19]=0x5DEC17 gate19, [20]=0x5DED10 gate20,
    // [21]=[22]=0x5DEEBE gate22, [23]=0x5DED86 gate23,
    // [24]=[25]=0x5DEEEC gate25, [26]=0x5DEF43 gate26,
    // [27]=0x5DEF8E gate27, [28]=[29]=0x5DEFBC gate29,
    // [30]=0x5DEE75 gate30, [31]=[32]=0x5DEFEA gate32,
    // [33]=0x5DF041 gate33, [34]=0x5DF088 gate34, [35]=pop tail,
    // [36]=[37]=0x5DF1E5 gate37, [38]=pop tail,
    // [39]=[40]=0x5DF1F4 gate40, [41]=pop tail,
    // [42]=[43]=0x5DF203 gate43, [44]=pop tail,
    // [45]=[46]=0x5DF212 gate46, [47]=[48]=0x5DF265 gate48,
    // [49]=pop tail, [50]=[51]=0x5DF28B gate51,
    // [52]=[53]=0x5DF2F3 gate53, [54]=0x5DF340 gate54,
    // [55]=0x5DF392 gate55, [56]=0x5DF3C4 gate56 terminal; state >56
    // -> pop. Slots (AdjustStackSize(3)): 0, 1, 2.
    // state 0: AdjustStackSize(3) (0x48E6A0); CurrentScriptNode =
    //   frame node; node _86B4B0(0x62); params[0x1D4] = 0xD;
    //   fall through to gate1 (idx 1).
    // gate1: Cache params[0x254] node params[0xCC] == 0 -> slot0 block;
    //   parent params[0x18] == 0xD -> slot0 block; else frame-wait
    //   tail state 2 ([thread+0x30] = frame+1).
    // Slot0 block (0x5DE68D; states 2/3 enter at gate3, then
    //   StoreMethodInformation(&Proc_5DE530, -1, &Proc_5DC360, node,
    //   nullptr) (0x48CDF0) and gate4 (idx 4)): slot0 = 1;
    //   params[0x238] node params[0x20] == 0 -> slot0 = 0, jmp slot0
    //   check below. Else that node send -20 (0x869E60) with buf = {0}
    //   (callee-filled); slot0 = (buf[0] == 0 && params[0xAC] == 0).
    // gate5 (idx 5; state 5 enters at gate5). Slot0 check (0x5DE704):
    //   slot0 != 0 -> parent params[0x28] node _86B4B0(0x1C), its
    //   params[0x78] = Cache params[0x274] node params[0x4]. Then
    //   params[0x230] journals _86B4B0(0x19)/params[0xA4] = 0,
    //   _86B4B0(0x1A)/params[0xA8] = 0, _86B4B0(0x1C)/params[0xB8] = 0,
    //   _86B4B0(0x1D)/params[0xBC] = 0. Parent params[0x18] == 0xD or
    //   params[0x28] == 4 -> params[0x1E8] block. Else Cache params[0x4]
    //   compare: < params[0x25C] (signed jl) -> that block (ebp = 0).
    //   Else node _86B4B0(0x82), params[0x25C] = value + 0xBB8;
    //   params[0x1E8] != 0 -> node _86B4B0(0x67), params[0x1E8] = 0,
    //   params[0x238] send -37 (0xFFFFFFDB); gate6 (idx 6; state 6
    //   enters at gate6). params[0x234] node params[0x8] != 0 and its
    //   params[0x10] (float) > 64.0f ([0x9BF250]; comiss/jbe) ->
    //   StoreMethodInformation(&Proc_5DE530, -1, &Proc_5CCC60, node,
    //   nullptr); gate7 (idx 7; state 7 enters at gate7). -> 1E8 block.
    // params[0x1E8] block (0x5DE8BB): params[0x1E8] != 0 -> node
    //   _86B4B0(0x67), params[0x238] send -37 (args null),
    //   params[0x1E8] = 0; gate8 (idx 8; state 8 enters at gate8).
    //   Node _86B4B0(0x50); PerformOperation(3) clear (vtable+0x44 on
    //   GlobalScriptsArray[65], native params &temp{params[0x18C]}
    //   adapted to repo pointer-array {&listWord}); params[0xCC] (float)
    //   != 0.0f (ucomiss/lahf/test 0x44/jnp: equal only skips) ->
    //   state = 9, PushToCallStack(Proc_5CCF40, 0, node, nullptr)
    //   (0x48E700), return.
    // gate10 block (states 9/10): gate10 (idx 10). params[0x22C]
    //   TriggerGlobalScript(0x93, nullptr) (0x86A340); gate11 (idx 11);
    //   params[0x230] send -81 (0xFFFFFFAF); gate12 (idx 12; state 12
    //   enters at gate12). params[0x238] node params[0x20] == 0 ->
    //   defaults: node _86B4B0(0x22)/params[0xAC] = 1, _86B4B0(0x9)/
    //   params[0x48] = 0.0f, _86B4B0(0xA)/params[0x4C] = 0.5f
    //   ([0x9B37C8]), _86B4B0(0x1C)/params[0x50] = 1.5f ([0x9B74F4]),
    //   _86B4B0(0x1D)/params[0x94] = 0.0f, _86B4B0(0x1E)/params[0x98] =
    //   0.0f, _86B4B0(0x14)/params[0x9C] = 0.0f, _86B4B0(0x15)/
    //   params[0x74] = 25.0f ([0x9BDF00]), _86B4B0(0x16)/params[0x78] =
    //   0.0f, _86B4B0(0x36)/params[0x7C] = 0.0f, _86B4B0(0x17)/
    //   params[0xFC] = 1.5f, params[0x80] = 0.0f (no journal).
    // params[0x234] send -24 (0xFFFFFFE8); gate14 (idx 14; state 14
    //   enters at gate14); CurrentScriptNode = node;
    //   Helper_5C98C0 trampoline (0x5C98C0 -> Helper_5C98C6) out == 1 ->
    //   state = 15, PushToCallStack(Proc_5D1170, 0, node, nullptr), ret.
    // gate16 block (states 15/16): gate16 (idx 16). Params[0x120] == 1
    //   -> params[0x230] send -45 (0xFFFFFFD3); gate17 (idx 17; state 17
    //   enters at gate17); node _86B4B0(0x3D), params[0x120] = 0;
    //   sleep tail state = 18, SetSleepTime(1.0f (bits 0x3F800000),
    //   false) (0x48F2E0). Else (gate19 idx 19; states 18/19 enter at
    //   gate19) compare block: !(params[0x100] >= params[0x2C] -
    //   params[0x30]) (comiss/jb incl. unordered) -> F0AA block below;
    //   params[0x1B0] != 0 -> F0AA; params[0x220] == 0 -> F0AA.
    //   Params[0x234] node params[0x8] == 0 -> word0 block: params[0x1AC]
    //   == 0 -> F0AA; CurrentScriptNode = node; Helper_5C9950 out != 0
    //   -> F0AA; params[0x28] == 4 -> node _86B4B0(0x87),
    //   params[0x270] = 0.0f, state = 28, PushToCallStack(Proc_5CDE40,
    //   0, node, nullptr), ret; else Cache params[0x254] node
    //   params[0x1C] send -4 with buf = {11, params[0xD0]}; gate30
    //   (idx 30; state 30 enters at gate30); state = 31, Push(CD150), ret.
    //   Word != 0: its params[0x10] (float) > 25.0f ([0x9BDF00]; comiss/ja,
    //   incl. at equality via the params[0x10C] check) or params[0x10C]
    //   == 1 -> params[0x1AC] check / Helper_5C9950 as above, then
    //   params[0x28] == 4 -> send -4 block + gate20 (idx 20; state 20),
    //   node _86B4B0(0x87), params[0x270] = 0.0f, state = 21, Push(CDE40);
    //   else send -4, gate23 (idx 23; state 23), state = 24, Push(CD150).
    //   Params[0x10C] != 1 (and float not > 25) -> slot1 = 1 -> F0AA.
    // gate22 block (states 21/22): gate22 (idx 22) -> EF65 block:
    //   parent params[0x18] == 0xD -> F0AA; else
    //   StoreMethodInformation(&Proc_5DE530, -1, &Proc_5DC360, node,
    //   nullptr); gate27 (idx 27; state 27) -> F0AA.
    // gate25 block (states 24/25): gate25 (idx 25); node _86B4B0(0x59),
    //   params[0x1B0] = 1, params[0x22C] TriggerGlobalScript(0x93,
    //   nullptr); gate26 (idx 26; state 26) -> EF65 block.
    // gate29 block (states 28/29): gate29 (idx 29) -> DF063 block:
    //   parent params[0x18] == 0xD -> F0AA; else Store DC360 above;
    //   gate34 (idx 34; state 34) -> F0AA. Gate32 block (states 31/32):
    //   gate32 (idx 32); same _86B4B0(0x59)/Trigger93 block; gate33
    //   (idx 33; state 33) -> DF063 block.
    // F0AA block (0x5DF0AA): slot2 = 0; parent params[0x24] node != 0 ->
    //   property 0x283 (0x86A6A0) on it != 0 -> slot2 = 1. Flag =
    //   (params[0xAC] == 0 || slot2 != 0). Params[0xF0] != 0 && flag ->
    //   state = 36, PushToCallStack(Proc_5CA840, 0, node, nullptr), ret.
    //   Params[0xD8] == 2 -> state = 50, Push(CA840), ret. Else
    //   params[0x234] node params[0x10] (float) > params[0xFC]^2
    //   (comiss/jbe) -> state = 39, PushToCallStack(Proc_5DCBD0, 0, node,
    //   nullptr), ret. Else params[0xAC] == 0 -> state = 45, Push(CA840),
    //   ret; else state = 42, Push(DCBD0), ret.
    // gate46 block (states 45/46): gate46 (idx 46); params[0x1D4] ==
    //   0x11 -> F2AD block; else state = 47, Push(DCBD0), ret.
    // F2AD block (gate37/40/43/48/51 entries): parent params[0x18] ==
    //   0xD -> frame-wait tail state 52; else final store block.
    // gate53 block (states 52/53): gate53 (idx 53); parent params[0x28]
    //   send -10 with buf = {params[0x38], params[0x3C]} (floats);
    //   gate54 (idx 54; state 54); that node's params[0x28] == 0 ->
    //   final store; else StoreMethodInformation(&Proc_5DE530, -1,
    //   &Proc_5DE530, node, nullptr); gate55 (idx 55; state 55) ->
    //   final store block: Store DC360 above; gate56 terminal
    //   (result 1 -> ret, otherwise incl. no saved -> pop).
    // Gates: -1 -> pop, 1 -> return.
    static void Proc_5DE530(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5DE530\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 56)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        Node* const parent = node ? node->m_Parent : nullptr;
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                t->PopFromCallstack();
                return false;
            }
            return result != 1;
        };
        auto frameTail = [&](int tailState) {
            t->SetCurrentStackState(tailState);
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
        };
        auto pushProc = [&](void (*proc)(ScriptThread*), int tailState) {
            t->SetCurrentStackState(tailState);
            t->PushToCallStack(proc, 0, node, nullptr);
        };
        auto storeDC360 = [&]() {
            t->StoreMethodInformation(&Proc_5DE530, -1, &Proc_5DC360, node, nullptr);
        };
        auto finalStore = [&]() {
            storeDC360();
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(56);
                if (result == 1)
                    return;
            }
            t->PopFromCallstack();
        };
        auto blockF0AA = [&]() {
            t->CurrentLocalSlot(2) = 0;
            Node* const p24 = ParamNode(parent, 0x24);
            if (p24)
            {
                int out283 = 0;
                if (p24->m_ScriptEntity)
                    p24->GetScriptEntityPropertyValue(0x283, (uint8_t*)&out283);
                if (out283 != 0)
                    t->CurrentLocalSlot(2) = 1;
            }
            const bool flag = (ParamWord(node, 0xac) == 0) || (t->CurrentLocalSlot(2) != 0);
            if (ParamWord(node, 0xf0) != 0 && flag)
            {
                pushProc(&Proc_5CA840, 36);
                return;
            }
            if (ParamWord(node, 0xd8) == 2)
            {
                pushProc(&Proc_5CA840, 50);
                return;
            }
            const float fc = ParamFloat(node, 0xfc);
            if (ParamFloat(ParamNode(node, 0x234), 0x10) > fc * fc)
            {
                pushProc(&Proc_5DCBD0, 39);
                return;
            }
            if (ParamWord(node, 0xac) == 0)
            {
                pushProc(&Proc_5CA840, 45);
                return;
            }
            pushProc(&Proc_5DCBD0, 42);
        };
        auto blockF2AD = [&]() {
            if (ParentParamWord(node, 0x18) == 0xd)
            {
                frameTail(52);
                return;
            }
            finalStore();
        };
        auto blockDF063 = [&]() {
            if (ParentParamWord(node, 0x18) == 0xd)
            {
                blockF0AA();
                return;
            }
            storeDC360();
            if (!gate(34))
                return;
            blockF0AA();
        };
        auto blockEF65 = [&]() {
            if (ParentParamWord(node, 0x18) == 0xd)
            {
                blockF0AA();
                return;
            }
            storeDC360();
            if (!gate(27))
                return;
            blockF0AA();
        };
        auto trigger93Block = [&](int gateIndex) -> bool {
            if (node)
            {
                node->_86B4B0(0x59);
                if (node->m_Parameters)
                    node->m_Parameters[0x1b0 / 4] = 1;
            }
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
            return gate(gateIndex);
        };
        auto blockDCA3 = [&]() {
            if (ParamWord(node, 0x1ac) == 0)
            {
                blockF0AA();
                return;
            }
            ScriptThread::CurrentScriptNode = node;
            uint32_t out = 1;
            Helper_5C9950(t, &out);
            if (out != 0)
            {
                blockF0AA();
                return;
            }
            uint32_t buf[2] = { 0xb, ParamWord(node, 0xd0) };
            SendScript((Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
            if (ParamWord(node, 0x28) == 4)
            {
                if (!gate(20))
                    return;
                if (node)
                {
                    node->_86B4B0(0x87);
                    if (node->m_Parameters)
                        *reinterpret_cast<float*>(&node->m_Parameters[0x270 / 4]) = 0.0f;
                }
                pushProc(&Proc_5CDE40, 21);
                return;
            }
            if (!gate(23))
                return;
            pushProc(&Proc_5CD150, 24);
        };
        auto blockDEDCF = [&]() {
            if (ParamWord(node, 0x1ac) == 0)
            {
                blockF0AA();
                return;
            }
            ScriptThread::CurrentScriptNode = node;
            uint32_t out = 1;
            Helper_5C9950(t, &out);
            if (out != 0)
            {
                blockF0AA();
                return;
            }
            if (ParamWord(node, 0x28) == 4)
            {
                if (node)
                {
                    node->_86B4B0(0x87);
                    if (node->m_Parameters)
                        *reinterpret_cast<float*>(&node->m_Parameters[0x270 / 4]) = 0.0f;
                }
                pushProc(&Proc_5CDE40, 28);
                return;
            }
            uint32_t buf[2] = { 0xb, ParamWord(node, 0xd0) };
            SendScript((Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
            if (!gate(30))
                return;
            pushProc(&Proc_5CD150, 31);
        };
        auto blockC39 = [&]() {
            const float diff = ParamFloat(node, 0x2c) - ParamFloat(node, 0x30);
            if (!(ParamFloat(node, 0x100) >= diff) || ParamWord(node, 0x1b0) != 0 || ParamWord(node, 0x220) == 0)
            {
                blockF0AA();
                return;
            }
            Node* const p234 = ParamNode(node, 0x234);
            if (ParamWord(p234, 0x8) == 0)
            {
                blockDEDCF();
                return;
            }
            if (ParamFloat(p234, 0x10) > 25.0f)
            {
                blockDCA3();
                return;
            }
            if (ParamWord(node, 0x10c) != 1)
            {
                t->CurrentLocalSlot(1) = 1;
                blockF0AA();
                return;
            }
            blockDCA3();
        };
        auto blockBA6 = [&]() {
            if (ParamWord(node, 0x120) == 1)
            {
                SendScript(ParamNode(node, 0x230), -45, nullptr);
                if (!gate(17))
                    return;
                if (node)
                {
                    node->_86B4B0(0x3d);
                    if (node->m_Parameters)
                        node->m_Parameters[0x120 / 4] = 0;
                }
                t->SetCurrentStackState(18);
                t->SetSleepTime(1.0f, false);
                return;
            }
            blockC39();
        };
        auto blockAFE = [&]() {
            SendScript(ParamNode(node, 0x234), -24, nullptr);
            if (!gate(14))
                return;
            ScriptThread::CurrentScriptNode = node;
            uint32_t out = 0;
            Helper_5C98C6(t, &out);
            if (out == 1)
            {
                pushProc(&Proc_5D1170, 15);
                return;
            }
            blockBA6();
        };
        auto block995 = [&]() {
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
            if (!gate(11))
                return;
            SendScript(ParamNode(node, 0x230), -81, nullptr);
            if (!gate(12))
                return;
            if (ParamWord(ParamNode(node, 0x238), 0x20) == 0 && node)
            {
                struct DefRow { uint32_t marker; int off; uint32_t bits; };
                float halfF = 0.5f, oneHalfF = 1.5f, f25 = 25.0f;
                const DefRow rows[] = {
                    { 0x22, 0xac, 1 }, { 0x9, 0x48, 0 }, { 0xa, 0x4c, *reinterpret_cast<uint32_t*>(&halfF) },
                    { 0x1c, 0x50, *reinterpret_cast<uint32_t*>(&oneHalfF) }, { 0x1d, 0x94, 0 }, { 0x1e, 0x98, 0 },
                    { 0x14, 0x9c, 0 }, { 0x15, 0x74, *reinterpret_cast<uint32_t*>(&f25) },
                    { 0x16, 0x78, 0 }, { 0x36, 0x7c, 0 }, { 0x17, 0xfc, *reinterpret_cast<uint32_t*>(&oneHalfF) },
                };
                for (const DefRow& row : rows)
                {
                    node->_86B4B0(row.marker);
                    if (node->m_Parameters)
                        node->m_Parameters[row.off / 4] = row.bits;
                }
                if (node->m_Parameters)
                    *reinterpret_cast<float*>(&node->m_Parameters[0x80 / 4]) = 0.0f;
            }
            blockAFE();
        };
        auto block904 = [&]() {
            if (node)
                node->_86B4B0(0x50);
            {
                uint32_t listWord = ParamWord(node, 0x18c);
                int* pp[1] = { (int*)&listWord };
                DataType* const listType = (DataType*)GlobalScriptsArray[65];
                if (listType)
                    listType->PerformOperation(3, pp);
            }
            if (ParamFloat(node, 0xcc) == 0.0f)
            {
                block995();
                return;
            }
            pushProc(&Proc_5CCF40, 9);
        };
        auto block8BB = [&]() {
            if (ParamWord(node, 0x1e8) != 0)
            {
                if (node)
                    node->_86B4B0(0x67);
                SendScript(ParamNode(node, 0x238), -37, nullptr);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x1e8 / 4] = 0;
                if (!gate(8))
                    return;
            }
            block904();
        };
        auto block861 = [&]() {
            Node* const p234 = ParamNode(node, 0x234);
            if (ParamWord(p234, 0x8) != 0 && ParamFloat(p234, 0x10) > 64.0f)
            {
                t->StoreMethodInformation(&Proc_5DE530, -1, &Proc_5CCC60, node, nullptr);
                if (!gate(7))
                    return;
            }
            block8BB();
        };
        auto block704 = [&]() {
            if (t->CurrentLocalSlot(0) != 0)
            {
                Node* const parent28 = ParamNode(parent, 0x28);
                const uint32_t v = ParamWord(ParamNode(CacheScriptNode, 0x274), 0x4);
                if (parent28)
                {
                    parent28->_86B4B0(0x1c);
                    if (parent28->m_Parameters)
                        parent28->m_Parameters[0x78 / 4] = v;
                }
            }
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 0;
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
                dst->_86B4B0(0x1c);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xb8 / 4] = 0;
                dst->_86B4B0(0x1d);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xbc / 4] = 0;
            }
            if (ParentParamWord(node, 0x18) == 0xd || ParamWord(node, 0x28) == 4)
            {
                block8BB();
                return;
            }
            const int cacheVal = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 0x4);
            if (cacheVal < (int)ParamWord(node, 0x25c))
            {
                block8BB();
                return;
            }
            if (node)
            {
                node->_86B4B0(0x82);
                if (node->m_Parameters)
                    node->m_Parameters[0x25c / 4] = (uint32_t)(cacheVal + 0xbb8);
            }
            if (ParamWord(node, 0x1e8) != 0)
            {
                if (node)
                    node->_86B4B0(0x67);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x1e8 / 4] = 0;
                SendScript(ParamNode(node, 0x238), -37, nullptr);
                if (!gate(6))
                    return;
            }
            block861();
        };
        auto block68D = [&]() {
            t->CurrentLocalSlot(0) = 1;
            Node* const target = ParamNode(ParamNode(node, 0x238), 0x20);
            if (!target)
            {
                t->CurrentLocalSlot(0) = 0;
                block704();
                return;
            }
            uint32_t buf[1] = { 0 };
            SendScript(target, -20, buf);
            t->CurrentLocalSlot(0) = (buf[0] == 0 && ParamWord(node, 0xac) == 0) ? 1 : 0;
            block704();
        };
        if (state == 56)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(56);
                if (result == 1)
                    return;
            }
            t->PopFromCallstack();
            return;
        }
        if (state == 55)
        {
            if (!gate(55))
                return;
            finalStore();
            return;
        }
        if (state == 54)
        {
            if (!gate(54))
                return;
            Node* const target = ParamNode(parent, 0x28);
            if (ParamWord(target, 0x28) == 0)
            {
                finalStore();
                return;
            }
            t->StoreMethodInformation(&Proc_5DE530, -1, &Proc_5DE530, node, nullptr);
            if (!gate(55))
                return;
            finalStore();
            return;
        }
        if (state == 52 || state == 53)
        {
            if (!gate(53))
                return;
            uint32_t buf[2] = { ParamWord(node, 0x38), ParamWord(node, 0x3c) };
            SendScript(ParamNode(parent, 0x28), -10, buf);
            if (!gate(54))
                return;
            if (ParamWord(ParamNode(parent, 0x28), 0x28) == 0)
            {
                finalStore();
                return;
            }
            t->StoreMethodInformation(&Proc_5DE530, -1, &Proc_5DE530, node, nullptr);
            if (!gate(55))
                return;
            finalStore();
            return;
        }
        if (state == 50 || state == 51)
        {
            if (!gate(51))
                return;
            blockF2AD();
            return;
        }
        if (state == 49 || state == 44 || state == 41 || state == 38 || state == 35 || state == 13)
        {
            t->PopFromCallstack();
            return;
        }
        if (state == 47 || state == 48)
        {
            if (!gate(48))
                return;
            blockF2AD();
            return;
        }
        if (state == 45 || state == 46)
        {
            if (!gate(46))
                return;
            if (ParamWord(node, 0x1d4) == 0x11)
            {
                blockF2AD();
                return;
            }
            pushProc(&Proc_5DCBD0, 47);
            return;
        }
        if (state == 42 || state == 43)
        {
            if (!gate(43))
                return;
            blockF2AD();
            return;
        }
        if (state == 39 || state == 40)
        {
            if (!gate(40))
                return;
            blockF2AD();
            return;
        }
        if (state == 36 || state == 37)
        {
            if (!gate(37))
                return;
            blockF2AD();
            return;
        }
        if (state == 34)
        {
            if (!gate(34))
                return;
            blockF0AA();
            return;
        }
        if (state == 33)
        {
            if (!gate(33))
                return;
            blockDF063();
            return;
        }
        if (state == 31 || state == 32)
        {
            if (!gate(32))
                return;
            if (trigger93Block(33))
                blockDF063();
            return;
        }
        if (state == 30)
        {
            if (!gate(30))
                return;
            pushProc(&Proc_5CD150, 31);
            return;
        }
        if (state == 28 || state == 29)
        {
            if (!gate(29))
                return;
            blockDF063();
            return;
        }
        if (state == 27)
        {
            if (!gate(27))
                return;
            blockF0AA();
            return;
        }
        if (state == 26)
        {
            if (!gate(26))
                return;
            blockEF65();
            return;
        }
        if (state == 24 || state == 25)
        {
            if (!gate(25))
                return;
            if (trigger93Block(26))
                blockEF65();
            return;
        }
        if (state == 23)
        {
            if (!gate(23))
                return;
            pushProc(&Proc_5CD150, 24);
            return;
        }
        if (state == 21 || state == 22)
        {
            if (!gate(22))
                return;
            blockEF65();
            return;
        }
        if (state == 20)
        {
            if (!gate(20))
                return;
            if (node)
            {
                node->_86B4B0(0x87);
                if (node->m_Parameters)
                    *reinterpret_cast<float*>(&node->m_Parameters[0x270 / 4]) = 0.0f;
            }
            pushProc(&Proc_5CDE40, 21);
            return;
        }
        if (state == 18 || state == 19)
        {
            if (!gate(19))
                return;
            blockC39();
            return;
        }
        if (state == 17)
        {
            if (!gate(17))
                return;
            if (node)
            {
                node->_86B4B0(0x3d);
                if (node->m_Parameters)
                    node->m_Parameters[0x120 / 4] = 0;
            }
            t->SetCurrentStackState(18);
            t->SetSleepTime(1.0f, false);
            return;
        }
        if (state == 15 || state == 16)
        {
            if (!gate(16))
                return;
            blockBA6();
            return;
        }
        if (state == 14)
        {
            if (!gate(14))
                return;
            ScriptThread::CurrentScriptNode = node;
            uint32_t out = 0;
            Helper_5C98C6(t, &out);
            if (out == 1)
            {
                pushProc(&Proc_5D1170, 15);
                return;
            }
            blockBA6();
            return;
        }
        if (state == 12)
        {
            if (!gate(12))
                return;
            if (ParamWord(ParamNode(node, 0x238), 0x20) == 0 && node)
            {
                struct DefRow { uint32_t marker; int off; uint32_t bits; };
                float halfF = 0.5f, oneHalfF = 1.5f, f25 = 25.0f;
                const DefRow rows[] = {
                    { 0x22, 0xac, 1 }, { 0x9, 0x48, 0 }, { 0xa, 0x4c, *reinterpret_cast<uint32_t*>(&halfF) },
                    { 0x1c, 0x50, *reinterpret_cast<uint32_t*>(&oneHalfF) }, { 0x1d, 0x94, 0 }, { 0x1e, 0x98, 0 },
                    { 0x14, 0x9c, 0 }, { 0x15, 0x74, *reinterpret_cast<uint32_t*>(&f25) },
                    { 0x16, 0x78, 0 }, { 0x36, 0x7c, 0 }, { 0x17, 0xfc, *reinterpret_cast<uint32_t*>(&oneHalfF) },
                };
                for (const DefRow& row : rows)
                {
                    node->_86B4B0(row.marker);
                    if (node->m_Parameters)
                        node->m_Parameters[row.off / 4] = row.bits;
                }
                if (node->m_Parameters)
                    *reinterpret_cast<float*>(&node->m_Parameters[0x80 / 4]) = 0.0f;
            }
            blockAFE();
            return;
        }
        if (state == 11)
        {
            if (!gate(11))
                return;
            SendScript(ParamNode(node, 0x230), -81, nullptr);
            if (!gate(12))
                return;
            if (ParamWord(ParamNode(node, 0x238), 0x20) == 0 && node)
            {
                struct DefRow { uint32_t marker; int off; uint32_t bits; };
                float halfF = 0.5f, oneHalfF = 1.5f, f25 = 25.0f;
                const DefRow rows[] = {
                    { 0x22, 0xac, 1 }, { 0x9, 0x48, 0 }, { 0xa, 0x4c, *reinterpret_cast<uint32_t*>(&halfF) },
                    { 0x1c, 0x50, *reinterpret_cast<uint32_t*>(&oneHalfF) }, { 0x1d, 0x94, 0 }, { 0x1e, 0x98, 0 },
                    { 0x14, 0x9c, 0 }, { 0x15, 0x74, *reinterpret_cast<uint32_t*>(&f25) },
                    { 0x16, 0x78, 0 }, { 0x36, 0x7c, 0 }, { 0x17, 0xfc, *reinterpret_cast<uint32_t*>(&oneHalfF) },
                };
                for (const DefRow& row : rows)
                {
                    node->_86B4B0(row.marker);
                    if (node->m_Parameters)
                        node->m_Parameters[row.off / 4] = row.bits;
                }
                if (node->m_Parameters)
                    *reinterpret_cast<float*>(&node->m_Parameters[0x80 / 4]) = 0.0f;
            }
            blockAFE();
            return;
        }
        if (state == 9 || state == 10)
        {
            if (!gate(10))
                return;
            block995();
            return;
        }
        if (state == 8)
        {
            if (!gate(8))
                return;
            block904();
            return;
        }
        if (state == 7)
        {
            if (!gate(7))
                return;
            block8BB();
            return;
        }
        if (state == 6)
        {
            if (!gate(6))
                return;
            block861();
            return;
        }
        if (state == 5)
        {
            if (!gate(5))
                return;
            block704();
            return;
        }
        if (state == 4)
        {
            if (!gate(4))
                return;
            block68D();
            return;
        }
        if (state == 2 || state == 3)
        {
            if (!gate(3))
                return;
            storeDC360();
            if (!gate(4))
                return;
            block68D();
            return;
        }
        if (state == 0)
        {
            t->AdjustStackSize(3);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0xd;
            }
        }
        if (!gate(1))
            return;
        if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0xcc) == 0 || ParentParamWord(node, 0x18) == 0xd)
        {
            block68D();
            return;
        }
        frameTail(2);
    }

    // Native 0x5DF660 (saved-method target (AddLocal only), AddLocal
    // x10): jump table 0x5E03BC, states 0..26: [0]=0x5DF69B init,
    // [1]=0x5DF6DC gate1, [2]=0x5DF755 gate2, [3]=0x5DF881 gate3,
    // [4]=0x5DF8C2 gate4, [5]=0x5DF903 gate5, [6]=0x5DF944 gate6,
    // [7]=0x5DF99B gate7, [8]=[9]=0x5DF9F3 gate9, [10]=0x5DFA84 gate10,
    // [11]=[12]=0x5DFAC6 gate12, [13]=0x5DFB32 gate13,
    // [14]=0x5DFCA1, [15]=0x5DFD82, [16]=0x5DFE68, [17]=0x5DFF49
    // (shared-gate entries: no saved callstack -> sendRand block
    // 0x5E0083, else push idx jmp shared gate 0x5DFF56),
    // [18]=0x5E0061 gate18, [19]=0x5E00EC gate19, [20]=0x5E01DD gate20,
    // [21]=0x5E0228 gate21, [22]=0x5E0297 gate22, [23]=0x5E0117 gate23,
    // [24]=[25]=0x5E034C gate25, [26]=0x5E037F gate26; state >26 ->
    // pop tail. Slots (AdjustStackSize(0xA)): 0 list(entity) value,
    // 1 elem node, 2 counter, 3 loop counter, 4 flag, 5 switch value,
    // 6 count, 7 rand index, 8, 9 loop index. The pop tail
    // (0x5E0399) is ListType::Delete (0x8718D0) on slot0 (ecx =
    // GlobalScriptsArray[65] type, push locals base) then
    // PopFromCallstack (0x48E470); gate result 1 -> plain ret tail.
    // state 0: AdjustStackSize(0xA) (0x48E6A0); slot0 =
    //   ReturnNew (0x4C8A50) on GlobalScriptsArray[65] list(entity);
    //   CurrentScriptNode = frame node; node _86B4B0(0x62);
    //   params[0x1D4] = 0x19; fall through to gate1 (idx 1).
    // gate1, then PerformOperation(3) clear (vtable+0x44 on
    //   GlobalScriptsArray[65], native params &temp{slot0} adapted to
    //   repo pointer-array {&listWord}); slot1 = slot2 = 0; parent
    //   send -16 (0x869E60) with buf = {15.0f ([0x9BEE9C])}.
    // gate2 (idx 2; state 2 enters at gate2): parent params[0x28] node
    //   params[0x28] == 0 -> Store block below. Else slot3 = -1 and
    //   loop: that node _86B4B0(0x14); slot3++; count = [params[0x58]
    //   list +8] / elemSize [65]; slot3 >= count -> exit; else
    //   slot1 = list element slot3, PerformOperation(9) push (same
    //   vcall idiom, native params {elem, slot0} adapted to
    //   {(intptr)elem, &listWord}). Exit: node _86B4B0(0x5C),
    //   params[0x1BC] = 1, params[0x230] _86B4B0(0x19)/params[0xA4] = 0,
    //   _86B4B0(0x1A)/params[0xA8] = 0, params[0x230] send -5.
    // gate3: params[0x238] send -2. gate4: params[0x234] send -2.
    // gate5: params[0x240] send -56 (0xFFFFFFC7). gate6: params[0x240]
    //   send -58 (0xFFFFFFC6) with buf = {parent params[0x28] node
    //   params[0x2C]}. gate7: frame-wait tail state 8.
    // gate9 (states 8/9): slot4 = Rand_number (0x484FA0 on tBuiltin)
    //   > 0.7f ([0x9B3B98]; comiss/jbe) ? 1 : 0; parent params[0x9C]
    //   send -3 with buf = {0, 0.5f ([0x9B37C8]), 0}. gate10: sleep
    //   tail state 11, SetSleepTime(0.5f (bits 0x3F000000), false).
    // gate12 (states 11/12): parent params[0x9C] send -3 with buf =
    //   {5, 0.5f, 0}. gate13 (idx 13; state 13 enters at gate13):
    //   poll0 = property 0 (0x869E80 GetEntityPropertyValue thunk) on
    //   Cache params[0x278] node; that node's params[0x20] node
    //   _86B4B0(0); index = property 0x2AB (0x86A6A0) on params[0xD0]
    //   node; slot5 = first integer element of
    //   list(list(integer)) (GlobalScriptsArray[58] type [0xA3B88C]
    //   Size stride) element index of the poll0 list value; slot5 != 4
    //   -> loop block below. Else params[0xD4] switch:
    //   {0,1,0x1B} -> Cache params[0x490] list block (journal 0x104,
    //   gate14); {2,3} -> Cache params[0x484] (0x101, gate15);
    //   {5,0x18,0xF} -> Cache params[0x49C] (0x107, gate16);
    //   {9,0x1E} -> Cache params[0x4A8] (0x10A, gate17); 0x16 -> Cache
    //   params[0x4B4] (0x10D, gate18 inline); {4,0xB,0x1C,0x1D} ->
    //   slot8 = 2 -> sendRand block; other -> sendRand block.
    //   Cache list block: Cache _86B4B0(marker); slot6 = count of the
    //   list ([list+8]/elemSize [65]); slot6 <= 0 -> sendRand block;
    //   slot7 = Rand_integer (0x484F80, buf[1] = slot6); slot7 < 0 ->
    //   sendRand block; target = Cache params[0x254] node params[0x3C];
    //   Cache _86B4B0(marker) again; target send -15 (0x869E60) with
    //   buf = {list[slot7], parent}; gate -> sendRand block.
    // sendRand block (0x5E0083): ri = Rand_integer (buf[1] = 3) + 8;
    //   parent params[0x9C] send -3 with buf = {ri, 1.0f ([0x9B33EC]), 0};
    //   gate19 (idx 19; state 19 enters at gate19); slot9 = -1 -> loop.
    // Loop (0x5E0157; states 20/21/22/23 loop gates below enter the
    //   loopback): slot9++; count = [slot0 list +8]/elemSize [65];
    //   slot9 >= count -> sleep exit. Else slot1 = slot0 list[slot9];
    //   slot1 == 0 -> loopback. slot4 != 0: poll = property 0x372
    //   (0x86A6A0) on slot1; poll node TriggerGlobalScript(0x4D9,
    //   buf = {parent}) (0x86A340); gate20 (no saved -> loopback;
    //   result 1 -> ret, -1 -> pop tail, else params[0x240] send -59
    //   (0xFFFFFFC5) buf = {slot1}, gate21 likewise) -> loopback.
    //   slot4 == 0: poll 0x372 on slot1; poll node
    //   TriggerGlobalScript(0x5FB, buf = {parent}); gate22; params[0x240]
    //   send -60 (0xFFFFFFC4) buf = {slot1}; gate23 (no saved ->
    //   loopback) -> loopback.
    // Loopback (0x5E0139): slot2++; slot2 > (slot4 == 0 ? 3 : 2) ->
    //   sleep exit, else loop body.
    // Sleep exit (0x5E02E7): PerformOperation(3) clear on slot0 (above
    //   idiom); state = 24, sleep 1.5s inline (flags Sleeping set,
    //   SleepRealTime clear, deadline GetSceneTime (0x48CD00) + 0x5DC;
    //   ported as SetSleepTime(1.5f, false) (0x48F2E0)).
    // Store block (0x5E0366; gate2 zero case and states 24/25 via
    //   gate25): StoreMethodInformation(&Proc_5DF660, -1,
    //   &Proc_5DC360, node, nullptr) (0x48CDF0); gate26 terminal:
    //   result 1 -> plain ret, otherwise (incl. no saved) pop tail.
    // Gates: -1 -> pop tail (Delete + pop), 1 -> return.
    static void Proc_5DF660(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5DF660\n");
        auto popTail = [&]() {
            DataType* const listType = (DataType*)GlobalScriptsArray[65];
            if (listType)
                listType->Delete((char*)&t->CurrentLocalSlot(0));
            t->PopFromCallstack();
        };
        const int state = t->CurrentStackState();
        if (state < 0 || state > 26)
        {
            popTail();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        Node* const parent = node ? node->m_Parent : nullptr;
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                popTail();
                return false;
            }
            return result != 1;
        };
        // Loop gates 20/21/23: -1 = return (plain ret or pop tail done),
        // 0 = no saved callstack (skip to loopback), 1 = saved result
        // was neither -1 nor 1 (fall through).
        auto loopGate = [&](int gateIndex) -> int {
            if (!t->HasSavedCallStack())
                return 0;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                popTail();
                return -1;
            }
            return (result == 1) ? -1 : 1;
        };
        auto slotFloat = [&](int i) -> float& {
            return *reinterpret_cast<float*>(&t->CurrentLocalSlot(i));
        };
        DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
        const int elemSize65 = listType65 ? (int)listType65->Size : 0;
        auto listElemFromWord = [&](uint32_t listWord, int index, int elemSize) -> uint32_t {
            if (!listWord || elemSize <= 0)
                return 0;
            const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize * index * 4);
        };
        auto listCountFromWord = [&](uint32_t listWord, int elemSize) -> int {
            if (!listWord || elemSize <= 0)
                return 0;
            return (listWord >= 0x1000000) ? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size() / ((size_t)elemSize * 4)) : 0;
        };
        auto clearSlot0 = [&]() {
            uint32_t listWord = (uint32_t)t->CurrentLocalSlot(0);
            int* pp[1] = { (int*)&listWord };
            if (listType65)
                listType65->PerformOperation(3, pp);
        };
        auto pushSlot0 = [&](uint32_t elemWord) {
            uint32_t listWord = (uint32_t)t->CurrentLocalSlot(0);
            int* pp[2] = { (int*)(intptr_t)elemWord, (int*)&listWord };
            if (listType65)
                listType65->PerformOperation(9, pp);
        };
        auto storeBlock = [&]() {
            t->StoreMethodInformation(&Proc_5DF660, -1, &Proc_5DC360, node, nullptr);
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(26);
                if (result == 1)
                    return;
            }
            popTail();
        };
        // Sleep exit + loop, defined first for the lambdas below.
        auto sleepExit = [&]() {
            clearSlot0();
            t->SetCurrentStackState(24);
            t->SetSleepTime(1.5f, false);
        };
        auto loopBody = [&]() -> bool {
            while (true)
            {
                t->CurrentLocalSlot(9) += 1;
                const int count = listCountFromWord((uint32_t)t->CurrentLocalSlot(0), elemSize65);
                if (t->CurrentLocalSlot(9) >= count)
                {
                    sleepExit();
                    return true;
                }
                const uint32_t elem = listElemFromWord((uint32_t)t->CurrentLocalSlot(0), t->CurrentLocalSlot(9), elemSize65);
                t->CurrentLocalSlot(1) = (int)elem;
                Node* const elemNode = (Node*)(uintptr_t)elem;
                if (elemNode && t->CurrentLocalSlot(4) != 0)
                {
                    int pollBits = 0;
                    if (elemNode->m_ScriptEntity)
                        elemNode->GetScriptEntityPropertyValue(0x372, (uint8_t*)&pollBits);
                    Node* const pollNode = (Node*)(uintptr_t)(uint32_t)pollBits;
                    uint32_t trigBuf[1] = { (uint32_t)(uintptr_t)parent };
                    if (pollNode)
                        pollNode->TriggerGlobalScript(0x4d9, trigBuf);
                    const int g20 = loopGate(20);
                    if (g20 < 0)
                        return true;
                    if (g20 == 1)
                    {
                        uint32_t sendBuf[1] = { elem };
                        SendScript(ParamNode(node, 0x240), -59, sendBuf);
                        if (loopGate(21) < 0)
                            return true;
                    }
                }
                else if (elemNode)
                {
                    int pollBits = 0;
                    if (elemNode->m_ScriptEntity)
                        elemNode->GetScriptEntityPropertyValue(0x372, (uint8_t*)&pollBits);
                    Node* const pollNode = (Node*)(uintptr_t)(uint32_t)pollBits;
                    uint32_t trigBuf[1] = { (uint32_t)(uintptr_t)parent };
                    if (pollNode)
                        pollNode->TriggerGlobalScript(0x5fb, trigBuf);
                    if (!gate(22))
                        return true;
                    uint32_t sendBuf[1] = { elem };
                    SendScript(ParamNode(node, 0x240), -60, sendBuf);
                    if (loopGate(23) < 0)
                        return true;
                }
                t->CurrentLocalSlot(2) += 1;
                if (t->CurrentLocalSlot(2) > (t->CurrentLocalSlot(4) == 0 ? 3 : 2))
                {
                    sleepExit();
                    return true;
                }
            }
        };
        auto sendRandBlock = [&]() -> bool {
            int riBuf[2] = { 0, 3 };
            if (tBuiltin)
                tBuiltin->Rand_integer(riBuf);
            float oneF = 1.0f;
            uint32_t buf[3] = { (uint32_t)(riBuf[0] + 8), *reinterpret_cast<uint32_t*>(&oneF), 0 };
            SendScript(ParamNode(parent, 0x9c), -3, buf);
            if (!gate(19))
                return false;
            t->CurrentLocalSlot(9) = -1;
            return loopBody();
        };
        auto cacheListBlock = [&](int listOff, uint32_t marker, int gateIndex) -> bool {
            if (CacheScriptNode)
                CacheScriptNode->_86B4B0(marker);
            const uint32_t listWord = ParamWord(CacheScriptNode, listOff);
            const int count = listCountFromWord(listWord, elemSize65);
            t->CurrentLocalSlot(6) = count;
            if (count <= 0)
                return true;
            int riBuf[2] = { 0, count };
            if (tBuiltin)
                tBuiltin->Rand_integer(riBuf);
            const int ri = riBuf[0];
            t->CurrentLocalSlot(7) = ri;
            if (ri < 0)
                return true;
            Node* const target = (Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x3c);
            if (CacheScriptNode)
                CacheScriptNode->_86B4B0(marker);
            const uint32_t elem = listElemFromWord(listWord, ri, elemSize65);
            uint32_t buf[2] = { elem, (uint32_t)(uintptr_t)parent };
            SendScript(target, -15, buf);
            if (!gate(gateIndex))
                return false;
            return true;
        };
        auto gate13Block = [&]() {
            Node* const target278 = ParamNode(CacheScriptNode, 0x278);
            int poll0 = 0;
            if (target278 && target278->m_ScriptEntity && target278->m_ScriptEntity->Script)
                target278->m_ScriptEntity->Script->GetEntityPropertyValue(target278, 0, &poll0);
            Node* const target2 = (Node*)(uintptr_t)ParamWord(target278, 0x20);
            if (target2)
                target2->_86B4B0(0);
            int index = 0;
            Node* const pD0 = ParamNode(node, 0xd0);
            if (pD0 && pD0->m_ScriptEntity)
                pD0->GetScriptEntityPropertyValue(0x2ab, (uint8_t*)&index);
            DataType* const outerType = (DataType*)GlobalScriptsArray[58];
            const int outerElemSize = outerType ? (int)outerType->Size : 0;
            const uint32_t innerList = listElemFromWord((uint32_t)poll0, index, outerElemSize);
            uint32_t first = 0;
            if (innerList)
            {
                const char* const data = (innerList >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)innerList)->data() : nullptr;
                if (data)
                    first = *(const uint32_t*)data;
            }
            t->CurrentLocalSlot(5) = (int)first;
            if (first != 4)
            {
                t->CurrentLocalSlot(9) = -1;
                loopBody();
                return;
            }
            const uint32_t pD4 = ParamWord(node, 0xd4);
            if (pD4 == 0 || pD4 == 1 || pD4 == 0x1b)
            {
                if (cacheListBlock(0x490, 0x104, 14))
                    sendRandBlock();
                return;
            }
            if (pD4 == 2 || pD4 == 3)
            {
                if (cacheListBlock(0x484, 0x101, 15))
                    sendRandBlock();
                return;
            }
            if (pD4 == 5 || pD4 == 0x18 || pD4 == 0xf)
            {
                if (cacheListBlock(0x49c, 0x107, 16))
                    sendRandBlock();
                return;
            }
            if (pD4 == 9 || pD4 == 0x1e)
            {
                if (cacheListBlock(0x4a8, 0x10a, 17))
                    sendRandBlock();
                return;
            }
            if (pD4 == 0x16)
            {
                if (cacheListBlock(0x4b4, 0x10d, 18))
                    sendRandBlock();
                return;
            }
            if (pD4 == 4 || pD4 == 0xb || pD4 == 0x1c || pD4 == 0x1d)
                t->CurrentLocalSlot(8) = 2;
            sendRandBlock();
        };
        auto gate12Block = [&]() {
            if (!gate(12))
                return;
            float halfF = 0.5f;
            uint32_t buf[3] = { 5, *reinterpret_cast<uint32_t*>(&halfF), 0 };
            SendScript(ParamNode(parent, 0x9c), -3, buf);
            if (!gate(13))
                return;
            gate13Block();
        };
        if (state == 26)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(26);
                if (result == 1)
                    return;
            }
            popTail();
            return;
        }
        if (state == 24 || state == 25)
        {
            if (!gate(25))
                return;
            storeBlock();
            return;
        }
        if (state == 23)
        {
            if (loopGate(23) < 0)
                return;
            t->CurrentLocalSlot(2) += 1;
            if (t->CurrentLocalSlot(2) > (t->CurrentLocalSlot(4) == 0 ? 3 : 2))
            {
                sleepExit();
                return;
            }
            loopBody();
            return;
        }
        if (state == 22)
        {
            if (!gate(22))
                return;
            {
                uint32_t sendBuf[1] = { (uint32_t)t->CurrentLocalSlot(1) };
                SendScript(ParamNode(node, 0x240), -60, sendBuf);
            }
            if (loopGate(23) < 0)
                return;
            t->CurrentLocalSlot(2) += 1;
            if (t->CurrentLocalSlot(2) > (t->CurrentLocalSlot(4) == 0 ? 3 : 2))
            {
                sleepExit();
                return;
            }
            loopBody();
            return;
        }
        if (state == 21)
        {
            if (loopGate(21) < 0)
                return;
            t->CurrentLocalSlot(2) += 1;
            if (t->CurrentLocalSlot(2) > (t->CurrentLocalSlot(4) == 0 ? 3 : 2))
            {
                sleepExit();
                return;
            }
            loopBody();
            return;
        }
        if (state == 20)
        {
            const int g20 = loopGate(20);
            if (g20 < 0)
                return;
            if (g20 == 1)
            {
                uint32_t sendBuf[1] = { (uint32_t)t->CurrentLocalSlot(1) };
                SendScript(ParamNode(node, 0x240), -59, sendBuf);
                if (loopGate(21) < 0)
                    return;
            }
            t->CurrentLocalSlot(2) += 1;
            if (t->CurrentLocalSlot(2) > (t->CurrentLocalSlot(4) == 0 ? 3 : 2))
            {
                sleepExit();
                return;
            }
            loopBody();
            return;
        }
        if (state == 19)
        {
            if (!gate(19))
                return;
            t->CurrentLocalSlot(9) = -1;
            loopBody();
            return;
        }
        if (state >= 14 && state <= 18)
        {
            if (!gate(state))
                return;
            sendRandBlock();
            return;
        }
        if (state == 13)
        {
            if (!gate(13))
                return;
            gate13Block();
            return;
        }
        if (state == 11 || state == 12)
        {
            gate12Block();
            return;
        }
        if (state == 10)
        {
            if (!gate(10))
                return;
            t->SetCurrentStackState(11);
            t->SetSleepTime(0.5f, false);
            return;
        }
        if (state == 8 || state == 9)
        {
            if (!gate(9))
                return;
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            t->CurrentLocalSlot(4) = (rf > 0.7f) ? 1 : 0;
            float halfF = 0.5f;
            uint32_t buf[3] = { 0, *reinterpret_cast<uint32_t*>(&halfF), 0 };
            SendScript(ParamNode(parent, 0x9c), -3, buf);
            if (!gate(10))
                return;
            t->SetCurrentStackState(11);
            t->SetSleepTime(0.5f, false);
            return;
        }
        if (state == 7)
        {
            if (!gate(7))
                return;
            t->SetCurrentStackState(8);
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
            return;
        }
        if (state == 0)
        {
            t->AdjustStackSize(0xa);
            if (listType65)
                listType65->ReturnNew(&t->CurrentLocalSlot(0));
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0x19;
            }
        }
        if (state <= 1)
        {
            if (!gate(1))
                return;
            clearSlot0();
            t->CurrentLocalSlot(1) = 0;
            t->CurrentLocalSlot(2) = 0;
            float fifteenF = 15.0f;
            uint32_t buf[1] = { *reinterpret_cast<uint32_t*>(&fifteenF) };
            SendScript(parent, -16, buf);
        }
        if (!gate(2))
            return;
        if (ParamWord(ParamNode(parent, 0x28), 0x28) == 0)
        {
            storeBlock();
            return;
        }
        t->CurrentLocalSlot(3) = -1;
        while (true)
        {
            Node* const parent28 = ParamNode(parent, 0x28);
            if (parent28)
                parent28->_86B4B0(0x14);
            t->CurrentLocalSlot(3) += 1;
            const uint32_t listWord = ParamWord(parent28, 0x58);
            const int count = listCountFromWord(listWord, elemSize65);
            if (t->CurrentLocalSlot(3) >= count)
                break;
            const uint32_t elem = listElemFromWord(listWord, t->CurrentLocalSlot(3), elemSize65);
            t->CurrentLocalSlot(1) = (int)elem;
            pushSlot0(elem);
        }
        if (node)
            node->_86B4B0(0x5c);
        if (node && node->m_Parameters)
            node->m_Parameters[0x1bc / 4] = 1;
        {
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 0;
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
                SendScript(dst, -5, nullptr);
            }
        }
        if (!gate(3))
            return;
        SendScript(ParamNode(node, 0x238), -2, nullptr);
        if (!gate(4))
            return;
        SendScript(ParamNode(node, 0x234), -2, nullptr);
        if (!gate(5))
            return;
        SendScript(ParamNode(node, 0x240), -56, nullptr);
        if (!gate(6))
            return;
        {
            uint32_t buf[1] = { ParamWord(ParamNode(parent, 0x28), 0x2c) };
            SendScript(ParamNode(node, 0x240), -58, buf);
        }
        if (!gate(7))
            return;
        t->SetCurrentStackState(8);
        t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
    }

    // Native 0x5E0430 (registered handler, AddLocal x8): jump table
    // 0x5E1B80, states 0..44: [0]=0x5E046B init, [1]=0x5E04A0 gate1,
    // [2]=0x5E0643 gate2, [3]=0x5E0678 gate3, [4]=0x5E06AD gate4,
    // [5]=0x5E06E2 gate5, [6]=0x5E0717 gate6, [7]=[8]=0x5E076F gate8,
    // [9]=0x5E07E8 gate9, [10]=[11]=0x5E082A gate11,
    // [12]=[13]=0x5E086F gate12, [14]=0x5E08B1 gate14,
    // [15]=0x5E09EF gate15, [16]=0x5E0A9E shared gate16,
    // [17]=0x5E0B2D gate17, [18]=0x5E0C70 gate19,
    // [19]=0x5E0D1F shared gate20, [20]=[21]=0x5E0DAE gate21,
    // [22]=0x5E0E5D gate21 (duplicate), [23]=0x5E0E68 shared gate22,
    // [24]=0x5E0FD2 gate24, [25]=0x5E1047 gate25, [26]=0x5E108E gate26,
    // [27]=0x5E1214 gate27, [28]=0x5E13AD gate28, [29]=0x5E13F2 gate29,
    // [30]=[31]=0x5E14A1 gate31, [32]=0x5E14CF gate32,
    // [33]=0x5E1537 gate33, [34]=0x5E16D0 gate34, [35]=0x5E1715 gate35,
    // [36]=[37]=0x5E17C4 gate37, [38]=0x5E180B gate38,
    // [39]=0x5E18EB shared gate39, [40]=0x5E1AA5 gate40,
    // [41]=0x5E1ADA gate41, [42]=[43]=0x5E1B5C gate43 terminal,
    // [44]=0x5E1B2D gate44 terminal; state >44 -> pop.
    // Slots (AdjustStackSize(0xA)): 0 flag, 1..3 vec, 4 switch value,
    // 5 count, 6 rand index, 7, 8 theta float, 9 push counter.
    // state 0: AdjustStackSize(0xA) (0x48E6A0); CurrentScriptNode =
    //   frame node; node _86B4B0(0x62); params[0x1D4] = 0x1A;
    //   fall through to gate1 (idx 1).
    // gate1: slot0 = 1; slots 1..3 = worldpos(params[0x1C0] node)
    //   (0x88CA80) - worldpos(parent) (0x88CA80). gate2: params[0x230]
    //   send -5. gate3: params[0x238] send -2. gate4: params[0x234]
    //   send -2. gate5: params[0x240] send -56 (0xFFFFFFC7). gate6:
    //   frame-wait tail state 7 ([thread+0x30] = frame+1).
    // gate8 (states 7/8): poll0 = property 0 (0x869E80) on params[0x1C0]
    //   node == 0xE -> send240 block below. Else parent params[0x9C]
    //   send -3 buf = {5, 0.8f ([0x9B3B80]), 0}; gate9 (idx 9; state 9);
    //   sleep tail state 10, SetSleepTime(0.25f, false) (0x48F2E0).
    // gate11 (states 10/11): params[0x240] send -58 (0xFFFFFFC6) buf =
    //   {params[0x1C0]}. gate12 (states 12/13): sleep tail state 13,
    //   SetSleepTime(0.75f, false).
    // gate14 (state 14): poll0 = property 0 (0x869E80) on Cache
    //   params[0x278] node params[0x20] node (journal _86B4B0(0) on it);
    //   slot4 = first integer of GlobalScriptsArray[58]
    //   list(list(integer)) element index of property 0x2AB (0x86A6A0)
    //   on params[0xD0] node (as in Proc_5DF660); slot4 != 4 ->
    //   send240 block. Rand_number; !(0.5f > rf) (comiss/jbe) ->
    //   send240 block. Else params[0xD4] switch (Cache-list blocks as
    //   in Proc_5E1CE0 but gates/buf0: Cache _86B4B0(marker); slot5 =
    //   count; parent params[0x9C] send -3 buf = {buf0, 2.0f, 0};
    //   gateA; slot5 <= 0 -> sendRand; slot6 = Rand_integer(slot5);
    //   < 0 -> sendRand; Cache _86B4B0(marker); Cache params[0x254]
    //   node params[0x3C] send -15 buf = {list[slot6], parent}; gateB
    //   -> sendRand block):
    //   {0,1,0x1B}: 0x494/0x105/gate15/gate16(shared)/buf0=0.
    //   {2,3}: 0x488/0x102/gate17/gate18(shared)/buf0=3.
    //   {5,0x18,0xF}: 0x4A0/0x108/gate19/gate20(shared)/buf0=5.
    //   {9,0x1E}: 0x4AC/0x10B/gate21/gate22(shared)/buf0=6.
    //   0x16: 0x4B8/0x10E/gate23/gate24(inline)/buf0=6.
    //   {4,0xB,0x1C,0x1D}: slot7 = 2 -> sendRand; other -> sendRand.
    // sendRand block (0x5E0FF4): ri = Rand_integer(3); parent
    //   params[0x9C] send -3 buf = {ri+8, 1.0f, 0}; gate25 (idx 25;
    //   state 25) -> send240 block.
    // send240 block (0x5E106D): params[0x240] send -22 (0xFFFFFFEA).
    // gate26 (idx 26; state 26): params[0x230] _86B4B0(0x19)/
    //   params[0xA4] = 1, _86B4B0(0x1A)/params[0xA8] = 0; poll0 =
    //   property 0 on params[0x1C0] node == 0xE -> parent params[0x9C]
    //   send -3 buf = {3, 3.0f ([0x9B3798]), 1}, jmp gate32 block.
    //   Else slot8 = Rand_number * 2.0f * pi; params[0x1C0] node
    //   ConvertToWorldSpace (0x88C900 wrapper -> 0x88BDE0, in =
    //   {Helper_465AA0(slot8) * 10.0f, 0, Helper_4659A0(slot8) * 10.0f});
    //   params[0x230] _86B4B0(0x1B)/params[0xAC..0xB4] = out.
    // gate27 (idx 27; state 27): slots 1..3 = params[0x230]
    //   params[0xAC..0xB4] - worldpos(parent). gate28 (idx 28; state
    //   28): params[0x230] send -4. gate29 (idx 29; state 29): state =
    //   30; SetSleepTime(sqrt(slot1^2 + slot3^2 + slot2^2) (x87)
    //   * 0.15f ([0x9BE2A4]), false) (0x48F2E0).
    // gate31 block (states 30/31): gate31 (idx 31) -> 17E6 block.
    // gate32 block (0x5E14CF; poll==0xE path jumps here): gate32
    //   (idx 32); params[0x230] _86B4B0(0x1B), params[0xAC..0xB4] =
    //   worldpos(params[0x1C0] node). gate33 (idx 33; state 33):
    //   slots 1..3 = params[0xAC..0xB4] - worldpos(parent). gate34:
    //   params[0x230] send -70 (0xFFFFFFBA). gate35 (idx 35; state 35):
    //   state = 36; SetSleepTime(sqrt(slot3^2 + slot2^2 + slot1^2)
    //   (x87) * 0.25f ([0x9B6AE0]), false).
    // 17E6 block (gate37 idx 37; states 36/37): params[0x238] send -2;
    //   gate38 (idx 38; state 38); params[0x230] _86B4B0(0x1A)/
    //   params[0xA8] = 0, _86B4B0(0x19)/params[0xA4] = 0; slot9 = 0;
    //   11x loop: node _86B4B0(0x72); PerformOperation(9) push 0 onto
    //   params[0x21C] list(integer) (GlobalScriptsArray[216] vcall,
    //   repo pointer-array adaptation as in Proc_5E1CE0); poll0 =
    //   property 0 on params[0x1C0] node != 0xE ->
    //   StoreMethodInformation(&Proc_5E0430, -1, &Proc_5DC360, node,
    //   nullptr); gate39 terminal (shared gate: result 1 -> ret,
    //   otherwise incl. no saved -> pop).
    // Dist block (0x5E18FD): posA = worldpos(params[0x1C0] node);
    //   posB = worldpos(parent); poll16 = property 0x10 (0x869E80) on
    //   params[0x1C0] node (float word at [esp+0x34]); len =
    //   sqrt(((d2^2 + d1^2) + d0^2)) (x87) of d = posA - posB;
    //   !(poll16 >= len) (fcomip/jb incl. unordered) -> store block;
    //   slot0 == 0 -> store block. Else params[0x230] send -5; gate40
    //   (idx 40; state 40); params[0x230] send -76 (0xFFFFFFB4);
    //   gate41 (idx 41; state 41); sleep tail state = 42,
    //   SetSleepTime(-1.0f (bits 0xBF800000), false).
    // Store block (0x5E1B14): Store DC360 above; gate44 terminal
    //   (result 1 -> ret, otherwise incl. no saved -> pop).
    // Gates: -1 -> pop, 1 -> return.
    static void Proc_5E0430(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5E0430\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 44)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        Node* const parent = node ? node->m_Parent : nullptr;
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                t->PopFromCallstack();
                return false;
            }
            return result != 1;
        };
        auto terminalGate = [&](int gateIndex) {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(gateIndex);
                if (result == 1)
                    return;
            }
            t->PopFromCallstack();
        };
        auto slotFloat = [&](int i) -> float& {
            return *reinterpret_cast<float*>(&t->CurrentLocalSlot(i));
        };
        auto frameTail = [&](int tailState) {
            t->SetCurrentStackState(tailState);
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
        };
        auto sleepTail = [&](int tailState, float seconds) {
            t->SetCurrentStackState(tailState);
            t->SetSleepTime(seconds, false);
        };
        DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
        const int elemSize65 = listType65 ? (int)listType65->Size : 0;
        auto listElemFromWord = [&](uint32_t listWord, int index, int elemSize) -> uint32_t {
            if (!listWord || elemSize <= 0)
                return 0;
            const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize * index * 4);
        };
        auto listCountFromWord = [&](uint32_t listWord) -> int {
            if (!listWord || elemSize65 <= 0)
                return 0;
            return (listWord >= 0x1000000) ? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size() / ((size_t)elemSize65 * 4)) : 0;
        };
        auto pollEntityProp0 = [&](Node* target) -> int {
            int v = 0;
            if (target && target->m_ScriptEntity && target->m_ScriptEntity->Script)
                target->m_ScriptEntity->Script->GetEntityPropertyValue(target, 0, &v);
            return v;
        };
        auto block17E6 = [&]() {
            SendScript(ParamNode(node, 0x238), -2, nullptr);
            if (!gate(38))
                return;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 0;
            }
            t->CurrentLocalSlot(9) = 0;
            while (true)
            {
                if (node)
                    node->_86B4B0(0x72);
                uint32_t listWord = ParamWord(node, 0x21c);
                int* pp[2] = { (int*)(intptr_t)0, (int*)&listWord };
                DataType* const listType = (DataType*)GlobalScriptsArray[216];
                if (listType)
                    listType->PerformOperation(9, pp);
                t->CurrentLocalSlot(9) += 1;
                if (t->CurrentLocalSlot(9) > 10)
                    break;
            }
            if (pollEntityProp0(ParamNode(node, 0x1c0)) != 0xe)
            {
                t->StoreMethodInformation(&Proc_5E0430, -1, &Proc_5DC360, node, nullptr);
                terminalGate(39);
                return;
            }
            uint32_t posA[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(node, 0x1c0), posA);
            uint32_t posB[3] = { 0, 0, 0 };
            WorldPos3(parent, posB);
            int poll16 = 0;
            Node* const p1C0 = ParamNode(node, 0x1c0);
            if (p1C0 && p1C0->m_ScriptEntity && p1C0->m_ScriptEntity->Script)
                p1C0->m_ScriptEntity->Script->GetEntityPropertyValue(p1C0, 0x10, &poll16);
            float d[3];
            for (int i = 0; i < 3; ++i)
                d[i] = *reinterpret_cast<float*>(&posA[i]) - *reinterpret_cast<float*>(&posB[i]);
            const double dd0 = d[0], dd1 = d[1], dd2 = d[2];
            const double len = std::sqrt(dd2 * dd2 + dd1 * dd1 + dd0 * dd0);
            const float pollF = *reinterpret_cast<float*>(&poll16);
            if (!(pollF >= (float)len) || t->CurrentLocalSlot(0) == 0)
            {
                t->StoreMethodInformation(&Proc_5E0430, -1, &Proc_5DC360, node, nullptr);
                terminalGate(44);
                return;
            }
            SendScript(dst, -5, nullptr);
            if (!gate(40))
                return;
            SendScript(dst, -76, nullptr);
            if (!gate(41))
                return;
            sleepTail(42, -1.0f);
        };
        auto blockGate35Sleep = [&]() {
            const double d1 = slotFloat(1), d2 = slotFloat(2), d3 = slotFloat(3);
            const double len = std::sqrt(d3 * d3 + d2 * d2 + d1 * d1);
            t->SetCurrentStackState(36);
            t->SetSleepTime((float)(len * (double)0.25f), false);
        };
        auto blockGate33 = [&]() {
            Node* const dst = ParamNode(node, 0x230);
            uint32_t ac[3] = { ParamWord(dst, 0xac), ParamWord(dst, 0xb0), ParamWord(dst, 0xb4) };
            uint32_t posP[3] = { 0, 0, 0 };
            WorldPos3(parent, posP);
            for (int i = 0; i < 3; ++i)
                slotFloat(1 + i) = *reinterpret_cast<float*>(&ac[i]) - *reinterpret_cast<float*>(&posP[i]);
            if (!gate(34))
                return;
            SendScript(dst, -70, nullptr);
            if (!gate(35))
                return;
            blockGate35Sleep();
        };
        auto blockGate32 = [&]() {
            if (!gate(32))
                return;
            uint32_t posA[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(node, 0x1c0), posA);
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1b);
                if (dst->m_Parameters)
                    for (int i = 0; i < 3; ++i)
                        dst->m_Parameters[(0xac / 4) + i] = posA[i];
            }
            if (!gate(33))
                return;
            blockGate33();
        };
        auto blockGate29Sleep = [&]() {
            const double d1 = slotFloat(1), d2 = slotFloat(2), d3 = slotFloat(3);
            const double len = std::sqrt(d1 * d1 + d3 * d3 + d2 * d2);
            t->SetCurrentStackState(30);
            t->SetSleepTime((float)(len * (double)0.15f), false);
        };
        auto blockGate27 = [&]() {
            Node* const dst = ParamNode(node, 0x230);
            uint32_t ac[3] = { ParamWord(dst, 0xac), ParamWord(dst, 0xb0), ParamWord(dst, 0xb4) };
            uint32_t posP[3] = { 0, 0, 0 };
            WorldPos3(parent, posP);
            for (int i = 0; i < 3; ++i)
                slotFloat(1 + i) = *reinterpret_cast<float*>(&ac[i]) - *reinterpret_cast<float*>(&posP[i]);
            if (!gate(28))
                return;
            SendScript(dst, -4, nullptr);
            if (!gate(29))
                return;
            blockGate29Sleep();
        };
        auto blockAfterGate26 = [&]() {
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 1;
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
            }
            Node* const p1C0 = ParamNode(node, 0x1c0);
            if (pollEntityProp0(p1C0) == 0xe)
            {
                float threeF = 3.0f;
                uint32_t buf[3] = { 3, *reinterpret_cast<uint32_t*>(&threeF), 1 };
                SendScript(ParamNode(parent, 0x9c), -3, buf);
                blockGate32();
                return;
            }
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            const float theta = rf * 2.0f * 3.1415927f;
            slotFloat(8) = theta;
            const float sinV = Helper_465AA0(theta) * 10.0f;
            const float cosV = Helper_4659A0(theta) * 10.0f;
            Vector4f inPos(sinV, 0.0f, cosV, 0.0f);
            Vector4f outPos;
            if (p1C0)
                p1C0->ConvertToWorldSpace(outPos, inPos);
            if (dst)
            {
                dst->_86B4B0(0x1b);
                if (dst->m_Parameters)
                {
                    dst->m_Parameters[0xac / 4] = *reinterpret_cast<uint32_t*>(&outPos.x);
                    dst->m_Parameters[0xb0 / 4] = *reinterpret_cast<uint32_t*>(&outPos.y);
                    dst->m_Parameters[0xb4 / 4] = *reinterpret_cast<uint32_t*>(&outPos.z);
                }
            }
            if (!gate(27))
                return;
            blockGate27();
        };
        auto block1069 = [&]() {
            SendScript(ParamNode(node, 0x240), -22, nullptr);
            if (!gate(26))
                return;
            blockAfterGate26();
        };
        auto sendRandBlock = [&]() -> bool {
            int riBuf[2] = { 0, 3 };
            if (tBuiltin)
                tBuiltin->Rand_integer(riBuf);
            float oneF = 1.0f;
            uint32_t buf[3] = { (uint32_t)(riBuf[0] + 8), *reinterpret_cast<uint32_t*>(&oneF), 0 };
            SendScript(ParamNode(parent, 0x9c), -3, buf);
            if (!gate(25))
                return false;
            block1069();
            return true;
        };
        auto cacheTail = [&](int listOff, uint32_t marker, int gateAfter) {
            if (t->CurrentLocalSlot(5) <= 0)
            {
                sendRandBlock();
                return;
            }
            int riBuf[2] = { 0, t->CurrentLocalSlot(5) };
            if (tBuiltin)
                tBuiltin->Rand_integer(riBuf);
            const int ri = riBuf[0];
            t->CurrentLocalSlot(6) = ri;
            if (ri < 0)
            {
                sendRandBlock();
                return;
            }
            Node* const target = (Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x3c);
            if (CacheScriptNode)
                CacheScriptNode->_86B4B0(marker);
            const uint32_t elem = listElemFromWord(ParamWord(CacheScriptNode, listOff), ri, elemSize65);
            uint32_t buf[2] = { elem, (uint32_t)(uintptr_t)parent };
            SendScript(target, -15, buf);
            if (!gate(gateAfter))
                return;
            sendRandBlock();
        };
        auto cacheListBlock = [&](int listOff, uint32_t marker, uint32_t buf0, int gateIdx, int gateAfter) {
            if (CacheScriptNode)
                CacheScriptNode->_86B4B0(marker);
            const int count = listCountFromWord(ParamWord(CacheScriptNode, listOff));
            t->CurrentLocalSlot(5) = count;
            float twoF = 2.0f;
            uint32_t buf[3] = { buf0, *reinterpret_cast<uint32_t*>(&twoF), 0 };
            SendScript(ParamNode(parent, 0x9c), -3, buf);
            if (!gate(gateIdx))
                return;
            cacheTail(listOff, marker, gateAfter);
        };
        auto blockGate14 = [&]() {
            Node* const target278 = ParamNode(CacheScriptNode, 0x278);
            Node* const target2 = ParamNode(target278, 0x20);
            const int poll0 = pollEntityProp0(target2);
            if (target2)
                target2->_86B4B0(0);
            int index = 0;
            Node* const pD0 = ParamNode(node, 0xd0);
            if (pD0 && pD0->m_ScriptEntity)
                pD0->GetScriptEntityPropertyValue(0x2ab, (uint8_t*)&index);
            DataType* const outerType = (DataType*)GlobalScriptsArray[58];
            const int outerElemSize = outerType ? (int)outerType->Size : 0;
            const uint32_t innerList = listElemFromWord((uint32_t)poll0, index, outerElemSize);
            uint32_t first = 0;
            if (innerList)
            {
                const char* const data = (innerList >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)innerList)->data() : nullptr;
                if (data)
                    first = *(const uint32_t*)data;
            }
            t->CurrentLocalSlot(4) = (int)first;
            if (first != 4)
            {
                block1069();
                return;
            }
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            if (!(0.5f > rf))
            {
                block1069();
                return;
            }
            const uint32_t pD4 = ParamWord(node, 0xd4);
            if (pD4 == 0 || pD4 == 1 || pD4 == 0x1b)
            {
                cacheListBlock(0x494, 0x105, 0, 15, 16);
                return;
            }
            if (pD4 == 2 || pD4 == 3)
            {
                cacheListBlock(0x488, 0x102, 3, 17, 18);
                return;
            }
            if (pD4 == 5 || pD4 == 0x18 || pD4 == 0xf)
            {
                cacheListBlock(0x4a0, 0x108, 5, 19, 20);
                return;
            }
            if (pD4 == 9 || pD4 == 0x1e)
            {
                cacheListBlock(0x4ac, 0x10b, 6, 21, 22);
                return;
            }
            if (pD4 == 0x16)
            {
                cacheListBlock(0x4b8, 0x10e, 6, 23, 24);
                return;
            }
            if (pD4 == 4 || pD4 == 0xb || pD4 == 0x1c || pD4 == 0x1d)
                t->CurrentLocalSlot(7) = 2;
            sendRandBlock();
        };
        if (state == 44)
        {
            terminalGate(44);
            return;
        }
        if (state == 42 || state == 43)
        {
            terminalGate(43);
            return;
        }
        if (state == 41)
        {
            if (!gate(41))
                return;
            sleepTail(42, -1.0f);
            return;
        }
        if (state == 40)
        {
            if (!gate(40))
                return;
            SendScript(ParamNode(node, 0x230), -76, nullptr);
            if (!gate(41))
                return;
            sleepTail(42, -1.0f);
            return;
        }
        if (state == 39)
        {
            terminalGate(39);
            return;
        }
        if (state == 38)
        {
            if (!gate(38))
                return;
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 0;
            }
            t->CurrentLocalSlot(9) = 0;
            while (true)
            {
                if (node)
                    node->_86B4B0(0x72);
                uint32_t listWord = ParamWord(node, 0x21c);
                int* pp[2] = { (int*)(intptr_t)0, (int*)&listWord };
                DataType* const listType = (DataType*)GlobalScriptsArray[216];
                if (listType)
                    listType->PerformOperation(9, pp);
                t->CurrentLocalSlot(9) += 1;
                if (t->CurrentLocalSlot(9) > 10)
                    break;
            }
            if (pollEntityProp0(ParamNode(node, 0x1c0)) != 0xe)
            {
                t->StoreMethodInformation(&Proc_5E0430, -1, &Proc_5DC360, node, nullptr);
                terminalGate(39);
                return;
            }
            uint32_t posA[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(node, 0x1c0), posA);
            uint32_t posB[3] = { 0, 0, 0 };
            WorldPos3(parent, posB);
            int poll16 = 0;
            Node* const p1C0 = ParamNode(node, 0x1c0);
            if (p1C0 && p1C0->m_ScriptEntity && p1C0->m_ScriptEntity->Script)
                p1C0->m_ScriptEntity->Script->GetEntityPropertyValue(p1C0, 0x10, &poll16);
            float d[3];
            for (int i = 0; i < 3; ++i)
                d[i] = *reinterpret_cast<float*>(&posA[i]) - *reinterpret_cast<float*>(&posB[i]);
            const double dd0 = d[0], dd1 = d[1], dd2 = d[2];
            const double len = std::sqrt(dd2 * dd2 + dd1 * dd1 + dd0 * dd0);
            const float pollF = *reinterpret_cast<float*>(&poll16);
            if (!(pollF >= (float)len) || t->CurrentLocalSlot(0) == 0)
            {
                t->StoreMethodInformation(&Proc_5E0430, -1, &Proc_5DC360, node, nullptr);
                terminalGate(44);
                return;
            }
            SendScript(dst, -5, nullptr);
            if (!gate(40))
                return;
            SendScript(dst, -76, nullptr);
            if (!gate(41))
                return;
            sleepTail(42, -1.0f);
            return;
        }
        if (state == 36 || state == 37)
        {
            if (!gate(37))
                return;
            block17E6();
            return;
        }
        if (state == 35)
        {
            if (!gate(35))
                return;
            blockGate35Sleep();
            return;
        }
        if (state == 34)
        {
            if (!gate(34))
                return;
            SendScript(ParamNode(node, 0x230), -70, nullptr);
            if (!gate(35))
                return;
            blockGate35Sleep();
            return;
        }
        if (state == 33)
        {
            if (!gate(33))
                return;
            blockGate33();
            return;
        }
        if (state == 32)
        {
            if (!gate(32))
                return;
            uint32_t posA[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(node, 0x1c0), posA);
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1b);
                if (dst->m_Parameters)
                    for (int i = 0; i < 3; ++i)
                        dst->m_Parameters[(0xac / 4) + i] = posA[i];
            }
            if (!gate(33))
                return;
            blockGate33();
            return;
        }
        if (state == 30 || state == 31)
        {
            if (!gate(31))
                return;
            block17E6();
            return;
        }
        if (state == 29)
        {
            if (!gate(29))
                return;
            blockGate29Sleep();
            return;
        }
        if (state == 28)
        {
            if (!gate(28))
                return;
            SendScript(ParamNode(node, 0x230), -4, nullptr);
            if (!gate(29))
                return;
            blockGate29Sleep();
            return;
        }
        if (state == 27)
        {
            if (!gate(27))
                return;
            blockGate27();
            return;
        }
        if (state == 26)
        {
            if (!gate(26))
                return;
            blockAfterGate26();
            return;
        }
        if (state == 25)
        {
            if (!gate(25))
                return;
            block1069();
            return;
        }
        if (state == 24)
        {
            if (!gate(24))
                return;
            sendRandBlock();
            return;
        }
        if (state == 23)
        {
            if (!gate(22))
                return;
            sendRandBlock();
            return;
        }
        if (state == 20 || state == 21 || state == 22)
        {
            if (!gate(21))
                return;
            cacheTail(0x4ac, 0x10b, 22);
            return;
        }
        if (state == 19)
        {
            if (!gate(20))
                return;
            sendRandBlock();
            return;
        }
        if (state == 18)
        {
            if (!gate(19))
                return;
            cacheTail(0x4a0, 0x108, 20);
            return;
        }
        if (state == 17)
        {
            if (!gate(17))
                return;
            cacheTail(0x488, 0x102, 18);
            return;
        }
        if (state == 16)
        {
            if (!gate(16))
                return;
            sendRandBlock();
            return;
        }
        if (state == 15)
        {
            if (!gate(15))
                return;
            cacheTail(0x494, 0x105, 16);
            return;
        }
        if (state == 14)
        {
            if (!gate(14))
                return;
            blockGate14();
            return;
        }
        if (state == 12 || state == 13)
        {
            if (!gate(12))
                return;
            sleepTail(13, 0.75f);
            return;
        }
        if (state == 10 || state == 11)
        {
            if (!gate(11))
                return;
            uint32_t buf[1] = { ParamWord(node, 0x1c0) };
            SendScript(ParamNode(node, 0x240), -58, buf);
            if (!gate(12))
                return;
            sleepTail(13, 0.75f);
            return;
        }
        if (state == 9)
        {
            if (!gate(9))
                return;
            sleepTail(10, 0.25f);
            return;
        }
        if (state == 7 || state == 8)
        {
            if (!gate(8))
                return;
            if (pollEntityProp0(ParamNode(node, 0x1c0)) == 0xe)
            {
                block1069();
                return;
            }
            float f08 = 0.8f;
            uint32_t buf[3] = { 5, *reinterpret_cast<uint32_t*>(&f08), 0 };
            SendScript(ParamNode(parent, 0x9c), -3, buf);
            if (!gate(9))
                return;
            sleepTail(10, 0.25f);
            return;
        }
        if (state == 0)
        {
            t->AdjustStackSize(0xa);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0x1a;
            }
        }
        if (state <= 1)
        {
            if (!gate(1))
                return;
            t->CurrentLocalSlot(0) = 1;
            uint32_t posA[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(node, 0x1c0), posA);
            uint32_t posB[3] = { 0, 0, 0 };
            WorldPos3(parent, posB);
            for (int i = 0; i < 3; ++i)
                slotFloat(1 + i) = *reinterpret_cast<float*>(&posA[i]) - *reinterpret_cast<float*>(&posB[i]);
        }
        if (state <= 2)
        {
            if (!gate(2))
                return;
            SendScript(ParamNode(node, 0x230), -5, nullptr);
        }
        if (state <= 3)
        {
            if (!gate(3))
                return;
            SendScript(ParamNode(node, 0x238), -2, nullptr);
        }
        if (state <= 4)
        {
            if (!gate(4))
                return;
            SendScript(ParamNode(node, 0x234), -2, nullptr);
        }
        if (state <= 5)
        {
            if (!gate(5))
                return;
            SendScript(ParamNode(node, 0x240), -56, nullptr);
        }
        if (!gate(6))
            return;
        frameTail(7);
    }

    // Native 0x5E1CE0 (registered handler, AddLocal x7): jump table
    // 0x5E310C, states 0..36: [0]=0x5E1D17 init, [1]=0x5E1D3C gate1,
    // [2]=0x5E1D8E gate2, [3]=0x5E1DBF gate3, [4]=0x5E1DF0 gate4,
    // [5]=0x5E1E21 gate5, [6]=0x5E1E52 gate6, [7]=[8]=0x5E1EAB gate8,
    // [9]=[10]=0x5E1EED gate10, [11]=0x5E1F2E gate11,
    // [12]=[13]=0x5E1F70 gate13, [14]=0x5E2108 gate14,
    // [15]=0x5E2149 gate15, [16]=0x5E2296 gate16,
    // [17]=0x5E2428 gate17, [18]=0x5E2742 gate18, [19]=0x5E2783 gate19,
    // [20]=[21]=0x5E2835 gate21, [22]=[24]=0x5E2A44 gate24,
    // [23]=0x5E2AF6 shared gate25 entry, [25]=[26]=0x5E2B8E gate26,
    // [27]=0x5E2C40 shared gate27 entry, [28]=0x5E2CD3 gate28,
    // [29]=0x5E2D85 shared gate29 entry, [30]=[31]=0x5E2E4F gate30,
    // [32]=0x5E2F86 gate32, [33]=[34]=0x5E2FEC gate34,
    // [35]=0x5E302D gate35, [36]=0x5E30DA gate36 terminal; state >36
    // -> pop. Slots (AdjustStackSize(9)): 0..2 vec, 3 theta float,
    // 4 sleep-budget float, 5 count, 6 rand index, 7, 8 push counter.
    // state 0: AdjustStackSize(9) (0x48E6A0); CurrentScriptNode =
    //   frame node; node _86B4B0(0x62); params[0x1D4] = 0x1B;
    //   fall through to gate1 (idx 1).
    // gate1: parent params[0x9C] send -3 (0x869E60) buf = {0, 0.5f
    //   ([0x9B37C8]), 0}. gate2: params[0x230] send -5. gate3:
    //   params[0x238] send -2. gate4: params[0x234] send -2. gate5:
    //   params[0x240] send -56 (0xFFFFFFC7). gate6: frame-wait tail
    //   state 7. gate8 (states 7/8): sleep tail state 9,
    //   SetSleepTime(0.25f (bits 0x3E800000), false) (0x48F2E0).
    // gate10 (states 9/10): params[0x240] send -58 (0xFFFFFFC6) buf =
    //   {params[0x1C0]}. gate11: sleep tail state 12,
    //   SetSleepTime(0.75f (bits 0x3F400000), false).
    // gate13 (states 12/13): slots 0..2 = worldpos(params[0x1C0] node)
    //   (0x88CA80) - worldpos(parent) (0x88CA80). gate14: params[0x240]
    //   send -22 (0xFFFFFFEA). gate15 (idx 15; state 15): params[0x230]
    //   _86B4B0(0x19)/params[0xA4] = 1, _86B4B0(0x1A)/params[0xA8] = 0.
    //   Params[0x234] node params[0x8] == 0 -> norm block below.
    //   Else slot3 = Rand_number (0x484FA0 on tBuiltin) * 2.0f
    //   ([0x9B363C]) * pi ([0x9BFB94]); out = that node's
    //   params[0x8] node ConvertToWorldSpace (0x88C900 wrapper ->
    //   0x88BDE0, in = {Helper_465AA0(slot3) * 10.0f ([0x9B3BA8]), 0,
    //   Helper_4659A0(slot3) * 10.0f}); params[0x230] _86B4B0(0x1B),
    //   params[0xAC..0xB4] = out. gate16 (idx 16; state 16): slots
    //   0..2 = params[0x230] params[0xAC..0xB4] - worldpos(parent).
    //   gate17 (idx 17; state 17; no saved -> send230 block below).
    // Norm block (0x5E2456): vec = slots 0..2; sq = ((v0*v0 + v2*v2) +
    //   v1*v1); sq != 0.0f (ucomiss/lahf/test 0x44/jp incl. NaN) ->
    //   vec normalized in the x87. params[0x230] _86B4B0(0x1B),
    //   params[0xAC..0xB4] = worldpos(parent) - vec * 10.0f. gate18
    //   (idx 18; state 18) -> send230 block.
    // Send230 block (0x5E2764): params[0x230] send -4. gate19 (idx 19;
    //   state 19): slot4 = sqrt(slot0^2 + slot2^2 + slot1^2) (x87)
    //   * 0.15f ([0x9BE2A4]); state = 20, SetSleepTime(2.0f (bits
    //   0x40000000), false) (0x48F2E0) -- slot4 is the later budget.
    // gate21 (states 20/21): Rand_number; !(0.5f ([0x9B37C8]) > rf)
    //   (comiss/jbe) -> budget block below. Else params[0xD4] switch
    //   (Cache-list blocks: Cache _86B4B0(marker); slot5 = count of
    //   Cache list ([list+8]/elemSize [65]); parent params[0x9C] send
    //   -3 buf = {buf0, 2.0f, 0}; gateA; slot5 <= 0 -> sendRand block;
    //   slot6 = Rand_integer (0x484F80, buf[1] = slot5); < 0 -> sendRand;
    //   Cache _86B4B0(marker) again; Cache params[0x254] node
    //   params[0x3C] send -15 buf = {list[slot6], parent}; gateB ->
    //   sendRand block):
    //   {0,1,0x1B}: params[0x494], 0x105, gate22/gate23(shared), buf0=0.
    //   {2,3}: params[0x488], 0x102, gate24/gate25(shared), buf0=3.
    //   {5,0x18,0xF}: params[0x4A0], 0x108, gate26/gate27(shared), buf0=5.
    //   {9,0x1E}: params[0x4AC], 0x10B, gate28/gate29(shared), buf0=6.
    //   0x16: params[0x4B8], 0x10E, gate30/gate31, buf0=3.
    //   {4,0xB,0x1C,0x1D}: slot7 = 2 -> sendRand block; other -> sendRand.
    // sendRand block (0x5E2F23): ri = Rand_integer (buf[1] = 3); parent
    //   params[0x9C] send -3 buf = {ri+8, 1.0f ([0x9B33EC]), 0}; gate32
    //   (idx 32; state 32) -> budget block.
    // Budget block (0x5E2FA8): slot4 - 2.0f > 0.0f (comiss/jbe) ->
    //   state = 33, SetSleepTime(slot4 - 2.0f, false), ret. Else
    //   (gate34 idx 34; states 33/34): params[0x238] send -2; gate35
    //   (idx 35; state 35); slot8 = 0; loop 11x (slot8 0..10, inc then
    //   compare <= 10): node _86B4B0(0x72); PerformOperation(9) push
    //   (vtable+0x44 on GlobalScriptsArray[216] list(integer), native
    //   params {0, params[0x21C]} adapted to repo pointer-array
    //   {(intptr)0, &listWord}). Params[0x230] _86B4B0(0x19)/
    //   params[0xA4] = 0; StoreMethodInformation(&Proc_5E1CE0, -1,
    //   &Proc_5DC360, node, nullptr) (0x48CDF0); gate36 terminal:
    //   result 1 -> ret, otherwise (incl. no saved) -> pop.
    // Gates: -1 -> pop, 1 -> return.
    static void Proc_5E1CE0(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5E1CE0\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 36)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        Node* const parent = node ? node->m_Parent : nullptr;
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                t->PopFromCallstack();
                return false;
            }
            return result != 1;
        };
        auto slotFloat = [&](int i) -> float& {
            return *reinterpret_cast<float*>(&t->CurrentLocalSlot(i));
        };
        auto frameTail = [&](int tailState) {
            t->SetCurrentStackState(tailState);
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
        };
        auto sleepTail = [&](int tailState, float seconds) {
            t->SetCurrentStackState(tailState);
            t->SetSleepTime(seconds, false);
        };
        DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
        const int elemSize65 = listType65 ? (int)listType65->Size : 0;
        auto listElemFromWord = [&](uint32_t listWord, int index) -> uint32_t {
            if (!listWord || elemSize65 <= 0)
                return 0;
            const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize65 * index * 4);
        };
        auto listCountFromWord = [&](uint32_t listWord) -> int {
            if (!listWord || elemSize65 <= 0)
                return 0;
            return (listWord >= 0x1000000) ? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size() / ((size_t)elemSize65 * 4)) : 0;
        };
        auto loopPushBlock = [&]() {
            t->CurrentLocalSlot(8) = 0;
            while (true)
            {
                if (node)
                    node->_86B4B0(0x72);
                uint32_t listWord = ParamWord(node, 0x21c);
                int* pp[2] = { (int*)(intptr_t)0, (int*)&listWord };
                DataType* const listType = (DataType*)GlobalScriptsArray[216];
                if (listType)
                    listType->PerformOperation(9, pp);
                t->CurrentLocalSlot(8) += 1;
                if (t->CurrentLocalSlot(8) > 10)
                    break;
            }
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 0;
            }
            t->StoreMethodInformation(&Proc_5E1CE0, -1, &Proc_5DC360, node, nullptr);
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(36);
                if (result == 1)
                    return;
            }
            t->PopFromCallstack();
        };
        auto block300E = [&]() {
            SendScript(ParamNode(node, 0x238), -2, nullptr);
            if (!gate(35))
                return;
            loopPushBlock();
        };
        auto budgetBlock = [&]() {
            if (slotFloat(4) - 2.0f > 0.0f)
            {
                t->SetCurrentStackState(33);
                t->SetSleepTime(slotFloat(4) - 2.0f, false);
                return;
            }
            block300E();
        };
        auto sendRandBlock = [&]() -> bool {
            int riBuf[2] = { 0, 3 };
            if (tBuiltin)
                tBuiltin->Rand_integer(riBuf);
            float oneF = 1.0f;
            uint32_t buf[3] = { (uint32_t)(riBuf[0] + 8), *reinterpret_cast<uint32_t*>(&oneF), 0 };
            SendScript(ParamNode(parent, 0x9c), -3, buf);
            if (!gate(32))
                return false;
            budgetBlock();
            return true;
        };
        auto cacheTail = [&](int listOff, uint32_t marker, int gateAfter) {
            if (t->CurrentLocalSlot(5) <= 0)
            {
                sendRandBlock();
                return;
            }
            int riBuf[2] = { 0, t->CurrentLocalSlot(5) };
            if (tBuiltin)
                tBuiltin->Rand_integer(riBuf);
            const int ri = riBuf[0];
            t->CurrentLocalSlot(6) = ri;
            if (ri < 0)
            {
                sendRandBlock();
                return;
            }
            Node* const target = (Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x3c);
            if (CacheScriptNode)
                CacheScriptNode->_86B4B0(marker);
            const uint32_t elem = listElemFromWord(ParamWord(CacheScriptNode, listOff), ri);
            uint32_t buf[2] = { elem, (uint32_t)(uintptr_t)parent };
            SendScript(target, -15, buf);
            if (!gate(gateAfter))
                return;
            sendRandBlock();
        };
        auto cacheListBlock = [&](int listOff, uint32_t marker, int gateIdx, uint32_t buf0, int gateAfter) {
            if (CacheScriptNode)
                CacheScriptNode->_86B4B0(marker);
            const int count = listCountFromWord(ParamWord(CacheScriptNode, listOff));
            t->CurrentLocalSlot(5) = count;
            float twoF = 2.0f;
            uint32_t buf[3] = { buf0, *reinterpret_cast<uint32_t*>(&twoF), 0 };
            SendScript(ParamNode(parent, 0x9c), -3, buf);
            if (!gate(gateIdx))
                return;
            cacheTail(listOff, marker, gateAfter);
        };
        auto block27A5 = [&]() {
            const double d0 = slotFloat(0), d1 = slotFloat(1), d2 = slotFloat(2);
            const double len = std::sqrt(d0 * d0 + d2 * d2 + d1 * d1);
            slotFloat(4) = (float)(len * (double)0.15f);
            sleepTail(20, 2.0f);
        };
        auto block2764 = [&]() {
            SendScript(ParamNode(node, 0x230), -4, nullptr);
            if (!gate(19))
                return;
            block27A5();
        };
        auto block22B8 = [&]() {
            Node* const dst = ParamNode(node, 0x230);
            uint32_t ac[3] = { ParamWord(dst, 0xac), ParamWord(dst, 0xb0), ParamWord(dst, 0xb4) };
            uint32_t posP[3] = { 0, 0, 0 };
            WorldPos3(parent, posP);
            for (int i = 0; i < 3; ++i)
                slotFloat(i) = *reinterpret_cast<float*>(&ac[i]) - *reinterpret_cast<float*>(&posP[i]);
            if (!gate(17))
                return;
            block2764();
        };
        auto block2456 = [&]() {
            uint32_t posP[3] = { 0, 0, 0 };
            WorldPos3(parent, posP);
            float vec[3] = { slotFloat(0), slotFloat(1), slotFloat(2) };
            const float sq = vec[0] * vec[0] + vec[2] * vec[2] + vec[1] * vec[1];
            if (sq != 0.0f)
            {
                const double d0 = vec[0], d1 = vec[1], d2 = vec[2];
                const double sqd = d0 * d0 + d2 * d2 + d1 * d1;
                const double inv = 1.0 / std::sqrt(sqd);
                vec[0] = (float)(d0 * inv);
                vec[1] = (float)(d1 * inv);
                vec[2] = (float)(d2 * inv);
            }
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1b);
                if (dst->m_Parameters)
                    for (int i = 0; i < 3; ++i)
                    {
                        float v = *reinterpret_cast<float*>(&posP[i]) - vec[i] * 10.0f;
                        dst->m_Parameters[(0xac / 4) + i] = *reinterpret_cast<uint32_t*>(&v);
                    }
            }
            if (!gate(18))
                return;
            block2764();
        };
        auto blockGate15 = [&]() {
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 1;
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
            }
            Node* const p234 = ParamNode(node, 0x234);
            Node* const target8 = ParamNode(p234, 0x8);
            if (!target8)
            {
                block2456();
                return;
            }
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            const float theta = rf * 2.0f * 3.1415927f;
            slotFloat(3) = theta;
            const float sinV = Helper_465AA0(theta) * 10.0f;
            const float cosV = Helper_4659A0(theta) * 10.0f;
            Vector4f inPos(sinV, 0.0f, cosV, 0.0f);
            Vector4f outPos;
            target8->ConvertToWorldSpace(outPos, inPos);
            if (dst)
            {
                dst->_86B4B0(0x1b);
                if (dst->m_Parameters)
                {
                    dst->m_Parameters[0xac / 4] = *reinterpret_cast<uint32_t*>(&outPos.x);
                    dst->m_Parameters[0xb0 / 4] = *reinterpret_cast<uint32_t*>(&outPos.y);
                    dst->m_Parameters[0xb4 / 4] = *reinterpret_cast<uint32_t*>(&outPos.z);
                }
            }
            if (!gate(16))
                return;
            block22B8();
        };
        auto blockGate21 = [&]() {
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            if (!(0.5f > rf))
            {
                budgetBlock();
                return;
            }
            const uint32_t pD4 = ParamWord(node, 0xd4);
            if (pD4 == 0 || pD4 == 1 || pD4 == 0x1b)
            {
                cacheListBlock(0x494, 0x105, 22, 0, 23);
                return;
            }
            if (pD4 == 2 || pD4 == 3)
            {
                cacheListBlock(0x488, 0x102, 24, 3, 25);
                return;
            }
            if (pD4 == 5 || pD4 == 0x18 || pD4 == 0xf)
            {
                cacheListBlock(0x4a0, 0x108, 26, 5, 27);
                return;
            }
            if (pD4 == 9 || pD4 == 0x1e)
            {
                cacheListBlock(0x4ac, 0x10b, 28, 6, 29);
                return;
            }
            if (pD4 == 0x16)
            {
                cacheListBlock(0x4b8, 0x10e, 30, 3, 31);
                return;
            }
            if (pD4 == 4 || pD4 == 0xb || pD4 == 0x1c || pD4 == 0x1d)
                t->CurrentLocalSlot(7) = 2;
            sendRandBlock();
        };
        if (state == 36)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(36);
                if (result == 1)
                    return;
            }
            t->PopFromCallstack();
            return;
        }
        if (state == 35)
        {
            if (!gate(35))
                return;
            loopPushBlock();
            return;
        }
        if (state == 33 || state == 34)
        {
            if (!gate(34))
                return;
            block300E();
            return;
        }
        if (state == 32)
        {
            if (!gate(32))
                return;
            budgetBlock();
            return;
        }
        if (state == 30 || state == 31)
        {
            if (!gate(30))
                return;
            cacheTail(0x4b8, 0x10e, 31);
            return;
        }
        if (state == 29)
        {
            if (!gate(29))
                return;
            sendRandBlock();
            return;
        }
        if (state == 28)
        {
            if (!gate(28))
                return;
            cacheTail(0x4ac, 0x10b, 29);
            return;
        }
        if (state == 27)
        {
            if (!gate(27))
                return;
            sendRandBlock();
            return;
        }
        if (state == 25 || state == 26)
        {
            if (!gate(26))
                return;
            cacheTail(0x4a0, 0x108, 27);
            return;
        }
        if (state == 23)
        {
            if (!gate(25))
                return;
            sendRandBlock();
            return;
        }
        if (state == 22 || state == 24)
        {
            if (!gate(24))
                return;
            cacheTail(0x488, 0x102, 25);
            return;
        }
        if (state == 20 || state == 21)
        {
            if (!gate(21))
                return;
            blockGate21();
            return;
        }
        if (state == 19)
        {
            if (!gate(19))
                return;
            block27A5();
            return;
        }
        if (state == 18)
        {
            if (!gate(18))
                return;
            block2764();
            return;
        }
        if (state == 17)
        {
            if (!gate(17))
                return;
            block2764();
            return;
        }
        if (state == 16)
        {
            if (!gate(16))
                return;
            block22B8();
            return;
        }
        if (state == 15)
        {
            if (!gate(15))
                return;
            blockGate15();
            return;
        }
        if (state == 14)
        {
            if (!gate(14))
                return;
            SendScript(ParamNode(node, 0x240), -22, nullptr);
            if (!gate(15))
                return;
            blockGate15();
            return;
        }
        if (state == 12 || state == 13)
        {
            if (!gate(13))
                return;
            uint32_t posA[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(node, 0x1c0), posA);
            uint32_t posB[3] = { 0, 0, 0 };
            WorldPos3(parent, posB);
            for (int i = 0; i < 3; ++i)
                slotFloat(i) = *reinterpret_cast<float*>(&posA[i]) - *reinterpret_cast<float*>(&posB[i]);
            if (!gate(14))
                return;
            SendScript(ParamNode(node, 0x240), -22, nullptr);
            if (!gate(15))
                return;
            blockGate15();
            return;
        }
        if (state == 11)
        {
            if (!gate(11))
                return;
            sleepTail(12, 0.75f);
            return;
        }
        if (state == 9 || state == 10)
        {
            if (!gate(10))
                return;
            uint32_t buf[1] = { ParamWord(node, 0x1c0) };
            SendScript(ParamNode(node, 0x240), -58, buf);
            if (!gate(11))
                return;
            sleepTail(12, 0.75f);
            return;
        }
        if (state == 7 || state == 8)
        {
            if (!gate(8))
                return;
            sleepTail(9, 0.25f);
            return;
        }
        if (state == 0)
        {
            t->AdjustStackSize(9);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0x1b;
            }
        }
        if (state <= 1)
        {
            if (!gate(1))
                return;
            float halfF = 0.5f;
            uint32_t buf[3] = { 0, *reinterpret_cast<uint32_t*>(&halfF), 0 };
            SendScript(ParamNode(parent, 0x9c), -3, buf);
        }
        if (state <= 2)
        {
            if (!gate(2))
                return;
            SendScript(ParamNode(node, 0x230), -5, nullptr);
        }
        if (state <= 3)
        {
            if (!gate(3))
                return;
            SendScript(ParamNode(node, 0x238), -2, nullptr);
        }
        if (state <= 4)
        {
            if (!gate(4))
                return;
            SendScript(ParamNode(node, 0x234), -2, nullptr);
        }
        if (state <= 5)
        {
            if (!gate(5))
                return;
            SendScript(ParamNode(node, 0x240), -56, nullptr);
        }
        if (!gate(6))
            return;
        frameTail(7);
    }

    // Native 0x5E3210 (registered handler, AddLocal x28): jump table
    // 0x5E3350, states 0..6: [0]=0x5E3232, [1]=0x5E3259 gate1,
    // [2]=0x5E32AE gate2, [3]=[4]=0x5E32EC gate4, [5]=[6]=0x5E330A
    // gate6; state >6 -> pop.
    // state 0: AdjustStackSize(0x22) (0x48E6A0); CurrentScriptNode =
    //   frame node; node _86B4B0(0x62); params[0x1D4] = 1;
    //   fall through to gate1 (idx 1).
    // gate1, then: params[0x23C] node _86B4B0(0x63), its
    //   params[0x2B4] = 1 (no second journal); parent ([node+0x40])
    //   send -14 with buf = {0} (0x869E60); gate2 (idx 2; state 2
    //   enters at gate2), then state = 3 and
    //   PushToCallStack(Proc_5DC360, 0, node, dummy) (0x48E700).
    // States 3/4 enter gate4 (idx 4) and states 5/6 gate6 (idx 6),
    //   then the sleep tail directly. Sleep tail: state = 5,
    //   SetSleepTime(-1.0f, false) (0x48F2E0). Gates: -1 -> pop,
    //   1 -> return.
    static void Proc_5E3210(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5E3210\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 6)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        if (state == 0)
        {
            t->AdjustStackSize(0x22);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 1;
            }
        }
        if (state <= 1)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(1);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            Node* const dst = ParamNode(node, 0x23c);
            if (dst)
            {
                dst->_86B4B0(0x63);
                if (dst->m_Parameters)
                    dst->m_Parameters[0x2b4 / 4] = 1;
            }
            uint32_t buf[1] = { 0 };
            SendScript(node ? node->m_Parent : nullptr, -14, buf);
        }
        if (state <= 2)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(2);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            t->SetCurrentStackState(3);
            t->PushToCallStack(&Proc_5DC360, 0, node, nullptr);
            return;
        }
        if (state <= 4)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(4);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
        }
        else
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(6);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
        }
        t->SetCurrentStackState(5);
        t->SetSleepTime(-1.0f, false);
    }

    // Native 0x5E5A20 (saved-method target (AddLocal only), AddLocal x1):
    // jump table 0x5E5B54, states 0..6: [0]=0x5E5A42, [1]=0x5E5A54
    // gate1, [2]=0x5E5A98 gate2, [3]=0x5E5AC5 gate3,
    // [4]=[5]=0x5E5AFB gate5, [6]=0x5E5B2E gate6; state >6 -> pop.
    // No AdjustStackSize and no CurrentScriptNode store in any state.
    // state 0: params[0x22C] node TriggerGlobalScript(0x93, nullptr)
    //   (0x86A340); fall through to gate1 (idx 1).
    // gate1, then: buf = {params[0x23C] node params[0x38]};
    //   params[0x230] send -73 (0x869E60, args=&buf); gate2 (idx 2;
    //   state 2 enters at gate2), then params[0x230] send -69; gate3
    //   (idx 3; state 3 enters at gate3). Sleep tail: state = 4,
    //   SetSleepTime(1.0f, false) (0x48F2E0). States 4/5 enter gate5
    //   (idx 5), then StoreMethodInformation(Proc_5E5A20, -1,
    //   &Proc_5D8E20, node, nullptr) (0x48CDF0); gate6 (idx 6; state 6
    //   enters at gate6) and otherwise pop. Gates: -1 -> pop,
    //   1 -> return.
    static void Proc_5E5A20(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5E5A20\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 6)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        if (state <= 0)
        {
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
        }
        if (state <= 1)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(1);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            uint32_t buf[1] = { ParamWord(ParamNode(node, 0x23c), 0x38) };
            SendScript(ParamNode(node, 0x230), -73, buf);
        }
        if (state <= 2)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(2);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            SendScript(ParamNode(node, 0x230), -69, nullptr);
        }
        if (state <= 3)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(3);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            t->SetCurrentStackState(4);
            t->SetSleepTime(1.0f, false);
            return;
        }
        if (state <= 5)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(5);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            t->StoreMethodInformation(&Proc_5E5A20, -1, &Proc_5D8E20, node, nullptr);
        }
        if (t->HasSavedCallStack())
        {
            const int result = t->PopFromStackAndSetCurrent(6);
            if (result == -1)
            {
                t->PopFromCallstack();
                return;
            }
            if (result == 1)
                return;
        }
        t->PopFromCallstack();
    }

    // Native 0x5E5B70 (registered handler, AddLocal x4): jump table
    // 0x5E5D4C, states 0..10: [0]=0x5E5B92, [1]=0x5E5BB9 gate1,
    // [2]=0x5E5BED gate2, [3]=0x5E5C1A gate3, [4]=0x5E5C47 gate4,
    // [5]=[6]=0x5E5C81 gate6, [7]=0x5E5CAE gate7,
    // [8]=[9]=0x5E5CE4 gate9, [10]=0x5E5D1B gate10; state >10 -> pop.
    // state 0: AdjustStackSize(0xA) (0x48E6A0); CurrentScriptNode =
    //   frame node; node _86B4B0(0x62); params[0x1D4] = 8;
    //   fall through to gate1 (idx 1).
    // gate1, then params[0x22C] node TriggerGlobalScript(0x93, nullptr)
    //   (0x86A340); gate2 (idx 2; state 2 enters at gate2), then
    //   params[0x230] send -3 (0x869E60); gate3 (idx 3; state 3 enters
    //   at gate3), then params[0x230] send -75; gate4 (idx 4; state 4
    //   enters at gate4). Sleep tail A: state = 5,
    //   SetSleepTime(-1.0f, false) (0x48F2E0). States 5/6 enter gate6
    //   (idx 6), then params[0x230] send -69; gate7 (idx 7; state 7
    //   enters at gate7). Sleep tail B: state = 8,
    //   SetSleepTime(1.0f, false) (0x48F2E0). States 8/9 enter gate9
    //   (idx 9), then StoreMethodInformation(Proc_5E5B70, -1,
    //   &Proc_5D8E20, node, nullptr) (0x48CDF0); gate10 (idx 10;
    //   state 10 enters at gate10) and otherwise pop. Gates: -1 ->
    //   pop, 1 -> return.
    static void Proc_5E5B70(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5E5B70\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 10)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        if (state == 0)
        {
            t->AdjustStackSize(0xa);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 8;
            }
        }
        if (state <= 1)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(1);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
        }
        if (state <= 2)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(2);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            SendScript(ParamNode(node, 0x230), -3, nullptr);
        }
        if (state <= 3)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(3);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            SendScript(ParamNode(node, 0x230), -75, nullptr);
        }
        if (state <= 4)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(4);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            t->SetCurrentStackState(5);
            t->SetSleepTime(-1.0f, false);
            return;
        }
        if (state <= 6)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(6);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            SendScript(ParamNode(node, 0x230), -69, nullptr);
        }
        if (state <= 7)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(7);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            t->SetCurrentStackState(8);
            t->SetSleepTime(1.0f, false);
            return;
        }
        if (state <= 9)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(9);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            t->StoreMethodInformation(&Proc_5E5B70, -1, &Proc_5D8E20, node, nullptr);
        }
        if (t->HasSavedCallStack())
        {
            const int result = t->PopFromStackAndSetCurrent(10);
            if (result == -1)
            {
                t->PopFromCallstack();
                return;
            }
            if (result == 1)
                return;
        }
        t->PopFromCallstack();
    }

    // Purpose: native 0x5E6E30 (registered handler, AddLocal x2):
    // jump table 0x5E6E60, states 0..0x17. State 0: AdjustStackSize
    // (2) (0x48E6A0); CurrentScriptNode = frame node; node
    // _86B4B0(0x62); params[0x1D4] = 0x18; fall through to gate1.
    // Gate1, then slot0 (float) = 0; params[0x24C] == 0 ->
    // StoreMethodInformation(Proc_5E6E30, -1, &Proc_5DE530, node,
    // nullptr) (0x48CDF0), gate2 (state 2 enters at gate2); the
    // gate2 path and fallthrough call Helper_5D88B0(thread, &mode)
    // with mode = 5 under the frame node. Gate3 (state 3 enters at
    // gate3), then Rand_integer (0x484F80, bound 3) and send -3
    // (0x869E60) to the parent params[0x9C] node with buf
    // {rand + 8, 1.7f, 0}. Gate4, then node _86B4B0(0x7E),
    // params[0x24C] = 3, send -36 (0x869E60) to params[0x230] with
    // buf {0, 0}. Gate5, then send -3 to the parent params[0x9C]
    // node with buf {4, 2.0f, 0}. Gate6; params[0x250] != 0 ->
    // params[0x240] send -12, gate7 (state 7 enters at gate7).
    // Cache params[0x28C] == 0 -> StoreMethodInformation(5E6E30,
    // -1, &Proc_5D1170, node, nullptr), gate0x17 (state 0x17 enters
    // there), then pop. Else params[0x24C] != 3 -> worldpos
    // (0x88CA80) of params[0x20C] node, send -13 to the Cache
    // params[0x28C] node with buf {wp.x, wp.y, wp.z, 1}, gate0xF
    // (state 0xF enters at gate0xF), node _86B4B0(0x5E),
    // params[0x1C4] = Cache params[0x28C] node's params[0x14], then
    // the LAB_7363 tail below. Else (params[0x24C] == 3): params
    // [0x22C] node TriggerGlobalScript(0x93) (0x86A340), gate8,
    // params[0x230] send -70, gate9, then state = 10,
    // SetSleepTime(-1.0f, false) (0x48F2E0). States 8/9 enter at
    // gate8 (with the send -70) / gate9, then the same sleep tail.
    // States 0xA/0xB enter gate0xB, states 0xC/0xD gate0xD, both
    // falling into the countdown: slot0 (float) > 0 -> slot0 -=
    // Scene::TimePassed (0xA3DCC4), state = 0xC, frame-wait tail
    // ([thread+0x30] = sync ? TotalFrames : NewFrameNumber, + 1);
    // else slot0 = 0, params[0x230] send -70, gate0xE (state 0xE
    // enters at gate0xE), then state = 10, SetSleepTime(-1.0f).
    // LAB_7363 tail: params[0x1C4] == 0 ->
    // StoreMethodInformation(5E6E30, -1, &Proc_5D1170, node),
    // gate0x12 (state 0x12 enters at gate0x12); else params[0x230]
    // send -81, gate0x10 (state 0x10 enters at gate0x10), worldpos
    // of params[0x1C4] node, params[0x22C] node
    // TriggerGlobalScript(0x5E4, {wp.x, wp.y + 2.0f, wp.z, Cache
    // params[0x1E4] word}), gate0x11 (state 0x11 enters at
    // gate0x11); then state = 0x13, SetSleepTime(-1.0f). States
    // 0x13/0x14: gate0x14, state = 0x15, frame-wait tail. States
    // 0x15/0x16: gate0x16, then the LAB_7363 tail. Gates are
    // PopFromStackAndSetCurrent (0x48E8F0) on a saved callstack
    // ([thread+0x3C]): -1 -> default pop (stack size -2, then
    // PopFromCallstack 0x48E470), 1 -> return. State >0x17 -> the
    // default pop.
    static void Proc_5E6E30(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5E6E30\n");
        auto popTail = [&]() {
            t->DecrementStackSize();
            t->DecrementStackSize();
            t->PopFromCallstack();
        };
        const int state = t->CurrentStackState();
        if (state < 0 || state > 0x17)
        {
            popTail();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        auto gate = [&](int gateIndex) -> bool {
            if (!t->HasSavedCallStack())
                return true;
            const int result = t->PopFromStackAndSetCurrent(gateIndex);
            if (result == -1)
            {
                popTail();
                return false;
            }
            return result != 1;
        };
        auto frameWait = [&](int nextState) {
            t->SetCurrentStackState(nextState);
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
        };
        auto sleep10Tail = [&]() {
            t->SetCurrentStackState(10);
            t->SetSleepTime(-1.0f, false);
        };
        auto posTrigger = [&]() {
            uint32_t wp[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(node, 0x1c4), wp);
            float wy = *reinterpret_cast<float*>(&wp[1]) + 2.0f;
            uint32_t buf[4] = { wp[0], *reinterpret_cast<uint32_t*>(&wy), wp[2], ParamWord(CacheScriptNode, 0x1e4) };
            Node* const trig = ParamNode(node, 0x22c);
            if (trig)
                trig->TriggerGlobalScript(0x5e4, buf);
        };
        auto tail7363 = [&]() {
            if (ParamWord(node, 0x1c4) == 0)
            {
                t->StoreMethodInformation(&Proc_5E6E30, -1, &Proc_5D1170, node, nullptr);
                if (!gate(0x12))
                    return;
            }
            else
            {
                SendScript(ParamNode(node, 0x230), -81, nullptr);
                if (!gate(0x10))
                    return;
                posTrigger();
                if (!gate(0x11))
                    return;
            }
            t->SetCurrentStackState(0x13);
            t->SetSleepTime(-1.0f, false);
        };
        if (state == 0)
        {
            t->AdjustStackSize(2);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0x18;
            }
        }
        if (state <= 2)
        {
            if (state <= 1)
            {
                if (!gate(1))
                    return;
                t->CurrentLocalSlot(0) = 0;
                if (ParamWord(node, 0x24c) == 0)
                {
                    t->StoreMethodInformation(&Proc_5E6E30, -1, &Proc_5DE530, node, nullptr);
                    if (!gate(2))
                        return;
                }
            }
            else if (!gate(2))
                return;
            ScriptThread::CurrentScriptNode = node;
            int mode = 5;
            Helper_5D88B0(t, &mode);
        }
        if (state <= 3)
        {
            if (!gate(3))
                return;
            int riBuf[2] = { 0, 3 };
            if (tBuiltin)
                tBuiltin->Rand_integer(riBuf);
            float oneSeven = 1.7f;
            uint32_t buf[3] = { (uint32_t)(riBuf[0] + 8), *reinterpret_cast<uint32_t*>(&oneSeven), 0 };
            SendScript(ParamNode(node ? node->m_Parent : nullptr, 0x9c), -3, buf);
        }
        if (state <= 4)
        {
            if (!gate(4))
                return;
            if (node)
            {
                node->_86B4B0(0x7e);
                if (node->m_Parameters)
                    node->m_Parameters[0x24c / 4] = 3;
            }
            uint32_t buf[2] = { 0, 0 };
            SendScript(ParamNode(node, 0x230), -36, buf);
        }
        if (state <= 5)
        {
            if (!gate(5))
                return;
            float two = 2.0f;
            uint32_t buf[3] = { 4, *reinterpret_cast<uint32_t*>(&two), 0 };
            SendScript(ParamNode(node ? node->m_Parent : nullptr, 0x9c), -3, buf);
        }
        if (state <= 6)
        {
            if (!gate(6))
                return;
            if (ParamWord(node, 0x250) != 0)
            {
                SendScript(ParamNode(node, 0x240), -12, nullptr);
                if (!gate(7))
                    return;
            }
        }
        if (state <= 7)
        {
            if (state == 7)
            {
                if (!gate(7))
                    return;
            }
            if (ParamWord(CacheScriptNode, 0x28c) == 0)
            {
                t->StoreMethodInformation(&Proc_5E6E30, -1, &Proc_5D1170, node, nullptr);
                if (t->HasSavedCallStack())
                {
                    const int result = t->PopFromStackAndSetCurrent(0x17);
                    if (result == 1)
                        return;
                }
                popTail();
                return;
            }
            if (ParamWord(node, 0x24c) != 3)
            {
                uint32_t wp[3] = { 0, 0, 0 };
                WorldPos3(ParamNode(node, 0x20c), wp);
                uint32_t buf[4] = { wp[0], wp[1], wp[2], 1 };
                SendScript(ParamNode(CacheScriptNode, 0x28c), -13, buf);
                if (!gate(0xf))
                    return;
                if (node)
                    node->_86B4B0(0x5e);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x1c4 / 4] = ParamWord(ParamNode(CacheScriptNode, 0x28c), 0x14);
                tail7363();
                return;
            }
            Node* const trig = ParamNode(node, 0x22c);
            if (trig)
                trig->TriggerGlobalScript(0x93, nullptr);
            if (!gate(8))
                return;
            SendScript(ParamNode(node, 0x230), -70, nullptr);
            if (!gate(9))
                return;
            sleep10Tail();
            return;
        }
        if (state == 8)
        {
            if (!gate(8))
                return;
            SendScript(ParamNode(node, 0x230), -70, nullptr);
            if (!gate(9))
                return;
            sleep10Tail();
            return;
        }
        if (state == 9)
        {
            if (!gate(9))
                return;
            sleep10Tail();
            return;
        }
        if (state >= 0xa && state <= 0xd)
        {
            if (!gate(state <= 0xb ? 0xb : 0xd))
                return;
            float& slot0 = *reinterpret_cast<float*>(&t->CurrentLocalSlot(0));
            if (0.0f < slot0)
            {
                slot0 -= Scene::TimePassed;
                frameWait(0xc);
                return;
            }
            slot0 = 0.0f;
            SendScript(ParamNode(node, 0x230), -70, nullptr);
            if (!gate(0xe))
                return;
            sleep10Tail();
            return;
        }
        if (state == 0xe)
        {
            if (!gate(0xe))
                return;
            sleep10Tail();
            return;
        }
        if (state == 0xf)
        {
            if (!gate(0xf))
                return;
            if (node)
                node->_86B4B0(0x5e);
            if (node && node->m_Parameters)
                node->m_Parameters[0x1c4 / 4] = ParamWord(ParamNode(CacheScriptNode, 0x28c), 0x14);
            tail7363();
            return;
        }
        if (state == 0x10)
        {
            if (!gate(0x10))
                return;
            posTrigger();
            if (!gate(0x11))
                return;
            t->SetCurrentStackState(0x13);
            t->SetSleepTime(-1.0f, false);
            return;
        }
        if (state == 0x11)
        {
            if (!gate(0x11))
                return;
            t->SetCurrentStackState(0x13);
            t->SetSleepTime(-1.0f, false);
            return;
        }
        if (state == 0x12)
        {
            if (!gate(0x12))
                return;
            t->SetCurrentStackState(0x13);
            t->SetSleepTime(-1.0f, false);
            return;
        }
        if (state == 0x13 || state == 0x14)
        {
            if (!gate(0x14))
                return;
            frameWait(0x15);
            return;
        }
        if (state == 0x15 || state == 0x16)
        {
            if (!gate(0x16))
                return;
            tail7363();
            return;
        }
        if (state == 0x17)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(0x17);
                if (result == 1)
                    return;
            }
            popTail();
            return;
        }
    }

    // Native 0x5E79B0 (registered handler, AddLocal x4): jump table
    // 0x5E7B4C, states 0..9: [0]=0x5E79CE, [1]=0x5E79F5 gate1,
    // [2]=[3]=0x5E7A49 gate3, [4]=[5]=0x5E7A72 gate5,
    // [6]=[7]=0x5E7AAB gate7, [8]=[9]=0x5E7AF1 gate9; state >9 -> pop.
    // state 0: AdjustStackSize(4) (0x48E6A0); CurrentScriptNode =
    //   frame node; node _86B4B0(0x62); params[0x1D4] = 0;
    //   fall through to gate1 (idx 1).
    // gate1, then node SetScriptPriority(1) (0x4A0C40); frame-wait
    //   tail: state = 2, [thread+0x30] = frame+1. States 2/3 enter
    //   gate3 (idx 3) and states 8/9 gate9 (idx 9); both fall through
    //   to: node SetScriptPriority(2), state = 4,
    //   PushToCallStack(Proc_5E3210, 0, node, dummy) (0x48E700).
    // States 4/5 enter gate5 (idx 5). Sleep tail: state = 6,
    //   SetSleepTime(-1.0f, false) (0x48F2E0). States 6/7 enter gate7
    //   (idx 7). Frame-wait tail: state = 8. Gates: -1 -> pop,
    //   1 -> return.
    static void Proc_5E79B0(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5E79B0\n");
        const int state = t->CurrentStackState();
        if (state < 0 || state > 9)
        {
            t->PopFromCallstack();
            return;
        }
        Node* const node = t->CurrentCallStackNode();
        if (state == 0)
        {
            t->AdjustStackSize(4);
            ScriptThread::CurrentScriptNode = node;
            if (node)
            {
                node->_86B4B0(0x62);
                if (node->m_Parameters)
                    node->m_Parameters[0x1d4 / 4] = 0;
            }
        }
        if (state <= 1)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(1);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            if (node)
                node->SetScriptPriority(1);
            t->SetCurrentStackState(2);
            t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
            return;
        }
        if (state == 2 || state == 3 || state == 8 || state == 9)
        {
            if (t->HasSavedCallStack())
            {
                const int gateIndex = (state <= 3) ? 3 : 9;
                const int result = t->PopFromStackAndSetCurrent(gateIndex);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            if (node)
                node->SetScriptPriority(2);
            t->SetCurrentStackState(4);
            t->PushToCallStack(&Proc_5E3210, 0, node, nullptr);
            return;
        }
        if (state <= 5)
        {
            if (t->HasSavedCallStack())
            {
                const int result = t->PopFromStackAndSetCurrent(5);
                if (result == -1)
                {
                    t->PopFromCallstack();
                    return;
                }
                if (result == 1)
                    return;
            }
            t->SetCurrentStackState(6);
            t->SetSleepTime(-1.0f, false);
            return;
        }
        if (t->HasSavedCallStack())
        {
            const int result = t->PopFromStackAndSetCurrent(7);
            if (result == -1)
            {
                t->PopFromCallstack();
                return;
            }
            if (result == 1)
                return;
        }
        t->SetCurrentStackState(8);
        t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
    }

    // Native 0x5E8270: StoreMethodInformation(Proc_5C9C90, -1, &Proc_5E79B0,
    // CurrentScriptNode, nullptr) via 0x48CDF0, then
    // DecreaseStateMessageCount (method id 0x11E).
    static void State_5E8270(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E8270\n");
        t->StoreMethodInformation(&Proc_5C9C90, -1, &Proc_5E79B0,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E7B80: StoreMethodInformation(Proc_5E79B0, -1, &Proc_5C9C90,
    // CurrentScriptNode, nullptr) via 0x48CDF0, then
    // DecreaseStateMessageCount (method id 0x11F).
    static void State_5E7B80(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E7B80\n");
        t->StoreMethodInformation(&Proc_5E79B0, -1, &Proc_5C9C90,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CA9E0: v = CacheScriptNode params[0x274] node
    // params[0x4]; node _86B4B0(0x82); params[0x25C]=v;
    // StoreMethodInformation(Proc_5C90F0, 0, &Proc_5C9C90, node,
    // nullptr) via 0x48CE10; then DecreaseStateMessageCount
    // (method id 0x13A, handler Proc_5C90F0).
    static void State_5CA9E0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CA9E0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const cacheChild = ParamNode(CacheScriptNode, 0x274);
        const uint32_t v = ParamWord(cacheChild, 0x4);
        if (node)
        {
            node->_86B4B0(0x82);
            if (node->m_Parameters)
                node->m_Parameters[0x25c / 4] = v;
        }
        t->StoreMethodInformation(&Proc_5C90F0, 0, &Proc_5C9C90, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5C9160 (method id 0x13C, handler Proc_5C90F0; objdump
    // 0x5C9160-0x5C9732, observed): ebx = CurrentScriptNode at entry
    // (old node), edi = its params. 18 per-word blocks in native
    // order -- tmp[1] = params[off]; CurrentScriptNode =
    // CommonScriptNode ([0xA3B590]); ClearNodePairIfTaggedForUnload
    // (0x629490); old node _86B4B0(marker); params[off] = tmp[0];
    // bail to the tail when [thread+0x3C] != 0 -- then 3 list blocks
    // at 0x188/0x18C/0x190 (markers 0x4F/0x50/0x51 journaled before
    // and after the helper, tmp[0] = 0 first):
    // FilterListPairEraseTaggedForUnload (0x62F310);
    // ListType::Delete (0x8718D0) on the params slot;
    // params[off] = tmp[0]; same bail except after the last block.
    // Every store to [0xA3B75C] writes CommonScriptNode and the
    // epilogue is only the DecreaseStateMessageCount (0x48CD50)
    // tail: native never restores the old node, so
    // CurrentScriptNode is left as CommonScriptNode here too.
    // Null guards are port-side.
    static void State_5C9160(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5C9160\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        auto clearWord = [&](int byteOffset, const uint32_t marker) -> bool
        {
            uint32_t tmp[2] = { 0, ParamWord(node, byteOffset) };
            ScriptThread::CurrentScriptNode = CommonScriptNode;
            ScriptThread::ClearNodePairIfTaggedForUnload(t, tmp);
            if (node)
                node->_86B4B0(marker);
            if (node && node->m_Parameters)
                node->m_Parameters[byteOffset / 4] = tmp[0];
            return !t->HasSavedCallStack();
        };
        auto clearList = [&](int byteOffset, const uint32_t marker) -> bool
        {
            uint32_t tmp[2] = { 0, ParamWord(node, byteOffset) };
            if (node)
                node->_86B4B0(marker);
            ScriptThread::CurrentScriptNode = CommonScriptNode;
            ScriptThread::FilterListPairEraseTaggedForUnload(t, tmp);
            if (node)
                node->_86B4B0(marker);
            DataType* const listType = (DataType*)GlobalScriptsArray[65];
            if (listType && node && node->m_Parameters)
                listType->Delete((char*)&node->m_Parameters[byteOffset / 4]);
            if (node && node->m_Parameters)
                node->m_Parameters[byteOffset / 4] = tmp[0];
            return !t->HasSavedCallStack();
        };

        if (!clearWord(0x194, 0x52)) goto tail;
        if (!clearWord(0x1a0, 0x55)) goto tail;
        if (!clearWord(0x14c, 0x44)) goto tail;
        if (!clearWord(0x150, 0x45)) goto tail;
        if (!clearWord(0x154, 0x46)) goto tail;
        if (!clearWord(0x174, 0x4a)) goto tail;
        if (!clearWord(0x178, 0x4b)) goto tail;
        if (!clearWord(0xd0, 0x2b)) goto tail;
        if (!clearWord(0x1c8, 0x5f)) goto tail;
        if (!clearWord(0x1c4, 0x5e)) goto tail;
        if (!clearWord(0x200, 0x6b)) goto tail;
        if (!clearWord(0x34, 0x4)) goto tail;
        if (!clearWord(0x1f0, 0x69)) goto tail;
        if (!clearWord(0x1a4, 0x56)) goto tail;
        if (!clearWord(0x1a8, 0x57)) goto tail;
        if (!clearWord(0x1ac, 0x58)) goto tail;
        if (!clearWord(0x1b8, 0x5b)) goto tail;
        if (!clearWord(0x1c0, 0x5d)) goto tail;
        if (!clearList(0x188, 0x4f)) goto tail;
        if (!clearList(0x18c, 0x50)) goto tail;
        clearList(0x190, 0x51);
    tail:
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E7CA0-0x5E7D50 (method id 0x17A, handler
    // Proc_5DC360): if parent params[0x14]==9: node _86B4B0(0x7F),
    // params[0x250]=1, StoreMethodInformation(Proc_5DC360, -1,
    // &Proc_5E6E30, node, nullptr) via 0x48CDF0. Else:
    // pos=worldpos(*args node) (0x88CA80); node _86B4B0(0x3B),
    // params[0x110..0x118]=pos; if [thread+0x3C]==0 and parent
    // params[0x14]!=8, StoreMethodInformation(Proc_5DC360, -1,
    // &Proc_5DE530, node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount. No CurrentScriptNode store.
    static void State_5E7CA0(ScriptThread* t, void* args)
    {
        Trace("[character_sentry_ai] state 0x5E7CA0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node && ParentParamWord(node, 0x14) == 9)
        {
            node->_86B4B0(0x7f);
            if (node->m_Parameters)
                node->m_Parameters[0x250 / 4] = 1;
            t->StoreMethodInformation(&Proc_5DC360, -1, &Proc_5E6E30, node, nullptr);
        }
        else
        {
            uint32_t pos[3] = { 0, 0, 0 };
            WorldPos3((Node*)(uintptr_t)ArgWord(args), pos);
            if (node)
            {
                node->_86B4B0(0x3b);
                if (node->m_Parameters)
                    for (int i = 0; i < 3; ++i)
                        node->m_Parameters[(0x110 / 4) + i] = pos[i];
            }
            if (!t->HasSavedCallStack() && node && ParentParamWord(node, 0x14) != 8)
                t->StoreMethodInformation(&Proc_5DC360, -1, &Proc_5DE530, node, nullptr);
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E34F0: StoreMethodInformation(Proc_5E3210, -1, &Proc_5E3210,
    // CurrentScriptNode, nullptr) via 0x48CDF0, then
    // DecreaseStateMessageCount (method id 0x183).
    static void State_5E34F0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E34F0\n");
        t->StoreMethodInformation(&Proc_5E3210, -1, &Proc_5E3210,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E5980: node _86B4B0(0x6A); params[0x1F4..0x1FC]=
    // *args words 0..2; if params[0x108]==0,
    // StoreMethodInformation(Proc_5E3210, 0, &Proc_5D1E00, node,
    // nullptr) via 0x48CE10; then DecreaseStateMessageCount
    // (method id 0x18C, handler Proc_5E3210).
    static void State_5E5980(ScriptThread* t, void* args)
    {
        Trace("[character_sentry_ai] state 0x5E5980\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
        {
            node->_86B4B0(0x6a);
            if (node->m_Parameters && args)
                for (int i = 0; i < 3; ++i)
                    node->m_Parameters[(0x1f4 / 4) + i] = ((const uint32_t*)args)[i];
        }
        if (node && ParamWord(node, 0x108) == 0)
        t->StoreMethodInformation(&Proc_5E3210, 0, &Proc_5D1E00, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E59E0: if params[0x264] (float) <= 0.0f,
    // StoreMethodInformation(Proc_5CAA40, -1, &Proc_5DC360,
    // CurrentScriptNode, nullptr) via 0x48CDF0 (comiss 0.0f vs
    // params[0x264], jb skips; NaN also skips); then
    // DecreaseStateMessageCount (method id 0x193, handler
    // Proc_5CAA40).
    static void State_5E59E0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E59E0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node && ParamFloat(node, 0x264) <= 0.0f)
        t->StoreMethodInformation(&Proc_5CAA40, -1, &Proc_5DC360, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5C9E90: StoreMethodInformation(Proc_5C9D30, -1, nullptr,
    // CurrentScriptNode, nullptr) via 0x48CDF0, then
    // DecreaseStateMessageCount (method id 0x193).
    static void State_5C9E90(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5C9E90\n");
        t->StoreMethodInformation(&Proc_5C9D30, -1, nullptr,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E6C40: if *args!=0, pos=worldpos(*args node)
    // (0x88CA80) else pos=worldpos(node); node _86B4B0(0x3B);
    // params[0x110..0x118]=pos; if [thread+0x3C]==0 and
    // parent params[0x14]!=8, StoreMethodInformation(
    // Proc_5DC360, -1, &Proc_5DE530, node, nullptr) via
    // 0x48CDF0; then DecreaseStateMessageCount (method id
    // 0x19F, handler Proc_5DC360).
    static void State_5E6C40(ScriptThread* t, void* args)
    {
        Trace("[character_sentry_ai] state 0x5E6C40\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        const uint32_t argNodeWord = ArgWord(args);
        Node* const posNode = argNodeWord ? (Node*)(uintptr_t)argNodeWord : node;
        uint32_t pos[3] = { 0, 0, 0 };
        WorldPos3(posNode, pos);
        if (node)
        {
            node->_86B4B0(0x3b);
            if (node->m_Parameters)
                for (int i = 0; i < 3; ++i)
                    node->m_Parameters[(0x110 / 4) + i] = pos[i];
        }
        if (!t->HasSavedCallStack() && node && ParentParamWord(node, 0x14) != 8)
        t->StoreMethodInformation(&Proc_5DC360, -1, &Proc_5DE530, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E3370: buf={*args}; params[0x234] send -10
    // (0x869E60, args=&buf); if [thread+0x3C]==0,
    // StoreMethodInformation(Proc_5E3210, 0, &Proc_5CA6E0, node,
    // nullptr) via 0x48CE10; then DecreaseStateMessageCount
    // (method id 0x233, handler Proc_5E3210).
    static void State_5E3370(ScriptThread* t, void* args)
    {
        Trace("[character_sentry_ai] state 0x5E3370\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        uint32_t buf = ArgWord(args);
        SendScript(ParamNode(node, 0x234), -10, &buf);
        if (!t->HasSavedCallStack())
        t->StoreMethodInformation(&Proc_5E3210, 0, &Proc_5CA6E0, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CACE0: node->_86B4B0(0x25); params[0xB8]=1
    // (0x86A340-journaled write), then DecreaseStateMessageCount
    // (method id 0x238, handler Proc_5E79B0).
    static void State_5CACE0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CACE0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
        {
            node->_86B4B0(0x25);
            if (node->m_Parameters)
                node->m_Parameters[0xb8 / 4] = 1;
        }
        t->DecreaseStateMessageCount();
    }

    // Purpose: native 0x5E7BE0 (method id 0x242, handler
    // Proc_5E79B0): paired state that initializes the sentry from
    // *args. Node _86B4B0(0x2B), params[0xD0] = *args; local slot 3
    // = 0 ([thread stack base + CurrentLocalOffset*4 + 0xC]);
    // CurrentScriptNode re-stored to the entry node;
    // Helper_5D4190(thread, &flag) with flag starting as the
    // thread pointer; when the helper leaves it nonzero,
    // StoreMethodInformation(Proc_5E79B0, 0, &Proc_5E3210, node,
    // nullptr) via 0x48CE10; then tail
    // DecreaseStateMessageCount (0x48CD50).
    static void State_5E7BE0(ScriptThread* t, void* args)
    {
        Trace("[character_sentry_ai] state 0x5E7BE0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
        {
            node->_86B4B0(0x2b);
            if (node->m_Parameters)
                node->m_Parameters[0xd0 / 4] = ArgWord(args);
        }
        t->CurrentLocalSlot(3) = 0;
        ScriptThread::CurrentScriptNode = node;
        int flag = (int)(uintptr_t)t;
        Helper_5D4190(t, &flag);
        if (flag != 0)
            t->StoreMethodInformation(&Proc_5E79B0, 0, &Proc_5E3210, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CB7B0: local slot 33 (at CurrentLocalOffset+33) = 2,
    // then DecreaseStateMessageCount (method id 0x252,
    // handler Proc_5E3210).
    static void State_5CB7B0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CB7B0\n");
        t->CurrentLocalSlot(33) = 2;
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DDA30: params[0x23C] node _86B4B0(0x18),
    // its params[0x9C]=0; StoreMethodInformation(Proc_5DCBD0,
    // -1, nullptr, node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x27B, handler
    // Proc_5DCBD0).
    static void State_5DDA30(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DDA30\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const dst = ParamNode(node, 0x23c);
        if (dst)
        {
            dst->_86B4B0(0x18);
            if (dst->m_Parameters)
                dst->m_Parameters[0x9c / 4] = 0;
        }
        t->StoreMethodInformation(&Proc_5DCBD0, -1, nullptr, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DE0C0: StoreMethodInformation(Proc_5DDA80, -1, nullptr,
    // CurrentScriptNode, nullptr) via 0x48CDF0, then
    // DecreaseStateMessageCount (method id 0x27B).
    static void State_5DE0C0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DE0C0\n");
        t->StoreMethodInformation(&Proc_5DDA80, -1, nullptr,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D0700: StoreMethodInformation(Proc_5CFF40, -1, nullptr,
    // CurrentScriptNode, nullptr) via 0x48CDF0, then
    // DecreaseStateMessageCount (method id 0x27B).
    static void State_5D0700(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D0700\n");
        t->StoreMethodInformation(&Proc_5CFF40, -1, nullptr,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DF580: if parent params[0x18]==0xD skip all;
    // params[0x238] send -2 (0x869E60); if [thread+0x3C]==0,
    // params[0x234] send -21; if still none,
    // StoreMethodInformation(Proc_5DE530, -1, &Proc_5DC360,
    // node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x291, handler
    // Proc_5DE530).
    static void State_5DF580(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DF580\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node && ParentParamWord(node, 0x18) != 0xd)
        {
            SendScript(ParamNode(node, 0x238), -2, nullptr);
            if (!t->HasSavedCallStack())
            {
                SendScript(ParamNode(node, 0x234), -21, nullptr);
                if (!t->HasSavedCallStack())
        t->StoreMethodInformation(&Proc_5DE530, -1, &Proc_5DC360, node, nullptr);
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CF870: local slot 1 (at CurrentLocalOffset+1) = 0,
    // then DecreaseStateMessageCount (method id 0x296,
    // handler Proc_5DDA80).
    static void State_5CF870(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CF870\n");
        t->CurrentLocalSlot(1) = 0;
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CF8D0: local slot 4 (at CurrentLocalOffset+4) = 0,
    // then DecreaseStateMessageCount (method id 0x296,
    // handler Proc_5D5E00).
    static void State_5CF8D0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CF8D0\n");
        t->CurrentLocalSlot(4) = 0;
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D1150: local slot 0 (at CurrentLocalOffset+0) = 0,
    // then DecreaseStateMessageCount (method id 0x296,
    // handler Proc_5D0890).
    static void State_5D1150(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D1150\n");
        t->CurrentLocalSlot(0) = 0;
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E3400: StoreMethodInformation(Proc_5E3210, 0, &Proc_5CAA40,
    // CurrentScriptNode, nullptr) via 0x48CE10 (phase 0 wrapper; the
    // [0xA3B7BC] dummy is passed null), then DecreaseStateMessageCount
    // (method id 0x2FA, handler Proc_5E3210).
    static void State_5E3400(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E3400\n");
        t->StoreMethodInformation(&Proc_5E3210, 0, &Proc_5CAA40,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E6B60: node _86B4B0(0x2D); params[0xD8]=0; if
    // parent params[0x14]!=8, StoreMethodInformation(Proc_5DC360,
    // -1, &Proc_5DE530, node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x2FB, handler
    // Proc_5DC360).
    static void State_5E6B60(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E6B60\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
        {
            node->_86B4B0(0x2d);
            if (node->m_Parameters)
                node->m_Parameters[0xd8 / 4] = 0;
        }
        if (node && ParentParamWord(node, 0x14) != 8)
        t->StoreMethodInformation(&Proc_5DC360, -1, &Proc_5DE530, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DF4E0: StoreMethodInformation(Proc_5DE530, 0, &Proc_5D1170,
    // CurrentScriptNode, nullptr) via 0x48CE10 (phase 0 wrapper; the
    // [0xA3B7BC] dummy is passed null), then DecreaseStateMessageCount
    // (method id 0x2FB, handler Proc_5DE530).
    static void State_5DF4E0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DF4E0\n");
        t->StoreMethodInformation(&Proc_5DE530, 0, &Proc_5D1170,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D5910-0x5D5BF8 (script-local helper, not registered;
    // called by State_5D5C00 with (thread, 0); the second argument
    // is unused native): node = CurrentScriptNode at entry (never
    // re-stored here), src = its params[0xD0] node. Bit 1 of the
    // raw word at [src+0x6C] selects the Cache list: set -> Cache
    // params[0x3A8] (Cache _86B4B0(0xCA), index = params[0x28]);
    // clear -> Cache params[0x470] (Cache _86B4B0(0xFC), index =
    // src property 0x285 via 0x86A6A0). target = list[index] via
    // [[list+4]+4 + index*elemSize] (list(entity) type [0xA3B8A8],
    // State_5D0730 idiom); a null target returns at once. Then
    // float polls 0x1444/45/46/4D/4E/4F/50/51/52/56/57/58 on target
    // (0x86A6A0) are stored to node params[0x48/4C/50/70/74/78/7C/
    // 80/84/94/98/9C], each store preceded by its node _86B4B0
    // marker (9/A/B/13/14/15/16/17/18/1C/1D/1E). Tail: src property
    // 2 via 0x869E80 (GetEntityPropertyValue); if that word is
    // zero, node _86B4B0(0x22) and params[0xAC]=1, else the word
    // is re-read and params[0xAC] is set to 1 iff
    // ([word+0x114] & 0xF8)==0x70, else 0 (journal 0x22 either
    // way, before the store). If params[0xAC] is then nonzero,
    // node _86B4B0(9) and params[0x48]=0.0f. The raw
    // [ptr+0x6C]/[ptr+0x114] reads and null guards are port-side
    // (native dereferences unchecked).
    static void Helper_5D5910(ScriptThread*, int)
    {
        Trace("[character_sentry_ai] helper 0x5D5910\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const src = ParamNode(node, 0xd0);
        Node* const cache = CacheScriptNode;
        DataType* const listType = (DataType*)GlobalScriptsArray[65];
        const int elemSize = listType ? (int)listType->Size : 0;
        auto listElem = [&](uint32_t listWord, int index) -> uint32_t
        {
            if (!listWord || elemSize <= 0)
                return 0;
            const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize * index * 4);
        };
        const uint32_t srcField6C = src ? *(const uint32_t*)((const char*)src + 0x6c) : 0;
        uint32_t targetWord = 0;
        if ((srcField6C >> 1) & 1)
        {
            const uint32_t listWord = ParamWord(cache, 0x3a8);
            if (cache)
                cache->_86B4B0(0xca);
            targetWord = listElem(listWord, (int)ParamWord(node, 0x28));
        }
        else
        {
            const uint32_t listWord = ParamWord(cache, 0x470);
            if (cache)
                cache->_86B4B0(0xfc);
            int index = 0;
            if (src)
                src->GetScriptEntityPropertyValue(0x285, (uint8_t*)&index);
            targetWord = listElem(listWord, index);
        }
        Node* const target = (Node*)(uintptr_t)targetWord;
        if (!target)
            return;
        struct PollRow { int prop; uint32_t marker; int off; };
        static const PollRow rows[] = {
            { 0x1444, 0x9, 0x48 }, { 0x1445, 0xa, 0x4c },
            { 0x1446, 0xb, 0x50 }, { 0x144d, 0x13, 0x70 },
            { 0x144e, 0x14, 0x74 }, { 0x144f, 0x15, 0x78 },
            { 0x1450, 0x16, 0x7c }, { 0x1451, 0x17, 0x80 },
            { 0x1452, 0x18, 0x84 }, { 0x1456, 0x1c, 0x94 },
            { 0x1457, 0x1d, 0x98 }, { 0x1458, 0x1e, 0x9c },
        };
        float temp = 0.0f;
        for (const PollRow& row : rows)
        {
            target->GetScriptEntityPropertyValue(row.prop, (uint8_t*)&temp);
            if (node)
            {
                node->_86B4B0(row.marker);
                if (node->m_Parameters)
                    *reinterpret_cast<float*>(&node->m_Parameters[row.off / 4]) = temp;
            }
        }
        int prop2 = 0;
        auto readProp2 = [&]()
        {
            if (src && src->m_ScriptEntity && src->m_ScriptEntity->Script)
                src->m_ScriptEntity->Script->GetEntityPropertyValue(src, 2, &prop2);
        };
        readProp2();
        uint32_t acValue = 0;
        if (prop2 == 0)
        {
            acValue = 1;
        }
        else
        {
            readProp2();
            Node* const prop2Node = (Node*)(uintptr_t)(uint32_t)prop2;
            const uint32_t field114 = prop2Node ? *(const uint32_t*)((const char*)prop2Node + 0x114) : 0;
            acValue = ((field114 & 0xf8) == 0x70) ? 1 : 0;
        }
        if (node)
        {
            node->_86B4B0(0x22);
            if (node->m_Parameters)
                node->m_Parameters[0xac / 4] = acValue;
            if (ParamWord(node, 0xac) != 0)
            {
                node->_86B4B0(0x9);
                if (node->m_Parameters)
                    *reinterpret_cast<float*>(&node->m_Parameters[0x48 / 4]) = 0.0f;
            }
        }
    }

    // Native 0x5D5C00 (method id 0x331, handler Proc_5E79B0):
    // node _86B4B0(0x2B); params[0xD0]=*args; CurrentScriptNode
    // re-stored to the entry node; Helper_5D5910(thread, 0); then
    // tail DecreaseStateMessageCount (0x48CD50).
    static void State_5D5C00(ScriptThread* t, void* args)
    {
        Trace("[character_sentry_ai] state 0x5D5C00\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
        {
            node->_86B4B0(0x2b);
            if (node->m_Parameters)
                node->m_Parameters[0xd0 / 4] = ArgWord(args);
        }
        ScriptThread::CurrentScriptNode = node;
        Helper_5D5910(t, 0);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E3520: StoreMethodInformation(Proc_5E3210, -1, &Proc_5E3210,
    // CurrentScriptNode, nullptr) via 0x48CDF0, then
    // DecreaseStateMessageCount (method id 0x35F).
    static void State_5E3520(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E3520\n");
        t->StoreMethodInformation(&Proc_5E3210, -1, &Proc_5E3210,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E6D00: node _86B4B0(0x5D); params[0x1C0]=*args;
    // StoreMethodInformation(Proc_5DC360, -1, &Proc_5E0430,
    // node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x4D9, handler
    // Proc_5DC360).
    static void State_5E6D00(ScriptThread* t, void* args)
    {
        Trace("[character_sentry_ai] state 0x5E6D00\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
        {
            node->_86B4B0(0x5d);
            if (node->m_Parameters)
                node->m_Parameters[0x1c0 / 4] = ArgWord(args);
        }
        t->StoreMethodInformation(&Proc_5DC360, -1, &Proc_5E0430, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E78F0: if params[0xDC]==0: node _86B4B0(0x5D),
    // params[0x1C0]=*args, StoreMethodInformation(Proc_5DE530,
    // -1, &Proc_5E0430, node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x4D9, handler
    // Proc_5DE530).
    static void State_5E78F0(ScriptThread* t, void* args)
    {
        Trace("[character_sentry_ai] state 0x5E78F0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node && ParamWord(node, 0xdc) == 0)
        {
            node->_86B4B0(0x5d);
            if (node->m_Parameters)
                node->m_Parameters[0x1c0 / 4] = ArgWord(args);
        t->StoreMethodInformation(&Proc_5DE530, -1, &Proc_5E0430, node, nullptr);
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D1D50: local slot 0 (at CurrentLocalOffset+0) = 0,
    // then DecreaseStateMessageCount (method id 0x4DF,
    // handler Proc_5E0430).
    static void State_5D1D50(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D1D50\n");
        t->CurrentLocalSlot(0) = 0;
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CB180-0x5CB7A1 (method id 0x524, handler
    // Proc_5E3210): if params[0xE4]!=0 -> Decrease tail. slot25=0,
    // slot26=parent of the *args node. Ancestor walk (3 tries):
    // HasPropertyId (0x86A130, ga={out,Cache params[0xCC]}) on
    // slot26; on a nonzero result slot25=slot26, else slot26 moves
    // to its parent. If slot25!=0, property 0 (0x869E80) on it: !=1
    // clears slot25. args+4 float < 0.7f ([0x9B3B98], comiss/jb
    // incl. unordered) -> lower branch below. Main branch:
    // scene=GetScene (0x88C570) on node; scene
    // TriggerScript(0x49,0x4E,trigBuf={0,0}) (0x86A2B0);
    // slot27=trigBuf[0]; gate [thread+0x3C]. Cache _86B4B0(0xF8)
    // + list ([65]) Cache params[0x460] membership of slot27 at
    // indices 1,2,3 (marker repeats per miss; all miss -> tail).
    // slot25==0 -> tail; slot25 == Cache params[0x258] node
    // params[0x24] -> tail. Poll 0x372 (0x86A6A0) on slot25 node;
    // that node TriggerGlobalScript(0x123, buf={0}) (0x86A340,
    // buf0 callee-filled); buf0==0 -> tail. params[0x230] node
    // _86B4B0(6); property 4 on params[0x230] params[0x28]
    // list[4] (0x869E80); ==slot25 -> tail. Rand_number
    // (0x484FA0): !(0.06f ([0x9BF984]) > rf) -> tail (comiss/jbe).
    // Cache _86B4B0(0x115); slot28=count of Cache params[0x4D4]
    // list ([list+8]/elemSize [65]); <=0 -> tail.
    // Rand_integer (0x484F80); slot29=ri. Cache _86B4B0(0x115)
    // again; send -15 (0x869E60) to Cache params[0x254] node
    // params[0x3C] with buf={list[ri], *args}; Decrease.
    // Lower branch (args+4 float < 0.7f incl. unordered):
    // Rand_number: !(0.5f ([0x9B37C8]) > rf) -> tail (comiss/jbe).
    // slot30=(args+8 float>0.0f ? 1.0f : -1.0f ([0x9B3364])),
    // slot31=slot32=0.0f. arg node ConvertDirectionToWorldSpace
    // (0x88C9C0, buf in=slots30..32) -> slots30..32; gate.
    // parent ConvertDirectionFromWorldSpace (0x88CA20) likewise;
    // gate. On slots30(x)..32(z): z > 0.707107f ([0x9BE92C],
    // comiss/jbe incl.) -> send -39 on params[0x230]; else
    // -0.707107f ([0x9BE930]) > z -> -40; else !(x > 0.0f)
    // (comiss/jbe incl.) -> -41; else -42 (all 0x869E60, args
    // null; the pre-pushed 0/recycled buf slot is the null arg).
    // Then Decrease. No CurrentScriptNode store.
    static void State_5CB180(ScriptThread* t, void* args)
    {
        Trace("[character_sentry_ai] state 0x5CB180\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        auto argFloat = [&](int off) -> float {
            if (!args)
                return 0.0f;
            const uint32_t bits = *reinterpret_cast<const uint32_t*>((const char*)args + off);
            return *reinterpret_cast<const float*>(&bits);
        };
        if (ParamWord(node, 0xe4) != 0)
        {
            t->DecreaseStateMessageCount();
            return;
        }
        Node* const argNode = (Node*)(uintptr_t)ArgWord(args);
        Node* cur = argNode ? argNode->m_Parent : nullptr;
        t->CurrentLocalSlot(25) = 0;
        t->CurrentLocalSlot(26) = (int)(uintptr_t)cur;
        const uint32_t propId = ParamWord(CacheScriptNode, 0xcc);
        for (int attempt = 0; attempt < 3; ++attempt)
        {
            int ga[2] = { 0, (int)propId };
            if (cur && cur->m_ScriptEntity)
                cur->HasPropertyId(ga);
            if (ga[0] != 0)
            {
                t->CurrentLocalSlot(25) = (int)(uintptr_t)cur;
                break;
            }
            if (attempt < 2)
            {
                cur = cur ? cur->m_Parent : nullptr;
                t->CurrentLocalSlot(26) = (int)(uintptr_t)cur;
            }
        }
        Node* slot25Node = (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(25);
        if (slot25Node)
        {
            int prop0 = 0;
            if (slot25Node->m_ScriptEntity && slot25Node->m_ScriptEntity->Script)
                slot25Node->m_ScriptEntity->Script->GetEntityPropertyValue(slot25Node, 0, &prop0);
            if (prop0 != 1)
            {
                t->CurrentLocalSlot(25) = 0;
                slot25Node = nullptr;
            }
        }
        const float argF1 = argFloat(4);
        if (!(argF1 >= 0.7f))
        {
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            if (!(0.5f > rf))
            {
                t->DecreaseStateMessageCount();
                return;
            }
            auto slotF = [&](int i) -> float& {
                return *reinterpret_cast<float*>(&t->CurrentLocalSlot(i));
            };
            slotF(30) = (argFloat(8) > 0.0f) ? 1.0f : -1.0f;
            slotF(31) = 0.0f;
            slotF(32) = 0.0f;
            uint32_t conv[6] = { 0, 0, 0,
                                 *reinterpret_cast<uint32_t*>(&t->CurrentLocalSlot(30)),
                                 *reinterpret_cast<uint32_t*>(&t->CurrentLocalSlot(31)),
                                 *reinterpret_cast<uint32_t*>(&t->CurrentLocalSlot(32)) };
            if (argNode)
                argNode->ConvertDirectionToWorldSpace((int*)conv);
            for (int i = 0; i < 3; ++i)
                t->CurrentLocalSlot(30 + i) = (int)conv[i];
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            Node* const parent = node ? node->m_Parent : nullptr;
            uint32_t conv2[6] = { 0, 0, 0,
                                  *reinterpret_cast<uint32_t*>(&t->CurrentLocalSlot(30)),
                                  *reinterpret_cast<uint32_t*>(&t->CurrentLocalSlot(31)),
                                  *reinterpret_cast<uint32_t*>(&t->CurrentLocalSlot(32)) };
            if (parent)
                parent->ConvertDirectionFromWorldSpace((int*)conv2);
            for (int i = 0; i < 3; ++i)
                t->CurrentLocalSlot(30 + i) = (int)conv2[i];
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            const float dx = slotF(30);
            const float dz = slotF(32);
            int sendId;
            if (dz > 0.707107f)
                sendId = -39;
            else if (-0.707107f > dz)
                sendId = -40;
            else if (!(dx > 0.0f))
                sendId = -41;
            else
                sendId = -42;
            SendScript(ParamNode(node, 0x230), sendId, nullptr);
            t->DecreaseStateMessageCount();
            return;
        }
        Node* const sceneNode = node ? static_cast<Node*>(node->GetScene()) : nullptr;
        uint32_t trigBuf[2] = { 0, 0 };
        if (sceneNode)
            sceneNode->TriggerScript(0x49, 0x4e, (const uint8_t*)trigBuf);
        t->CurrentLocalSlot(27) = (int)trigBuf[0];
        if (t->HasSavedCallStack())
        {
            t->DecreaseStateMessageCount();
            return;
        }
        Node* const cache = CacheScriptNode;
        DataType* const listType = (DataType*)GlobalScriptsArray[65];
        const int elemSize = listType ? (int)listType->Size : 0;
        auto listElem = [&](uint32_t listWord, int index) -> uint32_t {
            if (!listWord || elemSize <= 0 || index < 0)
                return 0;
            const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize * index * 4);
        };
        const uint32_t list460 = ParamWord(cache, 0x460);
        if (cache)
            cache->_86B4B0(0xf8);
        if (listElem(list460, 1) != trigBuf[0])
        {
            if (cache)
                cache->_86B4B0(0xf8);
            if (listElem(list460, 2) != trigBuf[0])
            {
                if (cache)
                    cache->_86B4B0(0xf8);
                if (listElem(list460, 3) != trigBuf[0])
                {
                    t->DecreaseStateMessageCount();
                    return;
                }
            }
        }
        slot25Node = (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(25);
        if (!slot25Node)
        {
            t->DecreaseStateMessageCount();
            return;
        }
        if ((uint32_t)(uintptr_t)slot25Node == ParamWord(ParamNode(cache, 0x258), 0x24))
        {
            t->DecreaseStateMessageCount();
            return;
        }
        int poll372 = 0;
        if (slot25Node->m_ScriptEntity)
            slot25Node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&poll372);
        Node* const pollNode = (Node*)(uintptr_t)(uint32_t)poll372;
        uint32_t trigBuf2[1] = { 0 };
        if (pollNode)
            pollNode->TriggerGlobalScript(0x123, trigBuf2);
        if (trigBuf2[0] == 0)
        {
            t->DecreaseStateMessageCount();
            return;
        }
        Node* const p230 = ParamNode(node, 0x230);
        if (p230)
            p230->_86B4B0(6);
        Node* const elem4 = (Node*)(uintptr_t)listElem(ParamWord(p230, 0x28), 4);
        int prop4 = 0;
        if (elem4 && elem4->m_ScriptEntity && elem4->m_ScriptEntity->Script)
            elem4->m_ScriptEntity->Script->GetEntityPropertyValue(elem4, 4, &prop4);
        if ((uint32_t)(uintptr_t)slot25Node == (uint32_t)prop4)
        {
            t->DecreaseStateMessageCount();
            return;
        }
        float rf = 0.0f;
        if (tBuiltin)
            tBuiltin->Rand_number(&rf);
        if (!(0.06f > rf))
        {
            t->DecreaseStateMessageCount();
            return;
        }
        if (cache)
            cache->_86B4B0(0x115);
        const uint32_t list4D4 = ParamWord(cache, 0x4d4);
        int count = 0;
        if (list4D4 && elemSize > 0)
            count = (list4D4 >= 0x1000000 && elemSize > 0) ? (int)(((const std::vector<char>*)(uintptr_t)list4D4)->size() / ((size_t)elemSize * 4)) : 0;
        t->CurrentLocalSlot(28) = count;
        if (count <= 0)
        {
            t->DecreaseStateMessageCount();
            return;
        }
        int ri = 0;
        if (tBuiltin)
            tBuiltin->Rand_integer(&ri);
        t->CurrentLocalSlot(29) = ri;
        Node* const sendTarget = ParamNode(ParamNode(cache, 0x254), 0x3c);
        if (cache)
            cache->_86B4B0(0x115);
        uint32_t sendBuf[2] = { listElem(list4D4, ri), ArgWord(args) };
        SendScript(sendTarget, -15, sendBuf);
        t->DecreaseStateMessageCount();
    }

    // Purpose: native 0x5E3580 (method id 0x534, handler
    // Proc_5E3210): large paired sentry state (locals: slot3 =
    // params[0x17C] word, slot4 = params[0x238] params[0x20] node's
    // params[0x14] check word, slots 4..6 = worldpos(parent) +
    // normalized convert direction, slot7 = Cache[0x274] check,
    // slot8 = nested-list check word, slots 13..16 = walk state,
    // slot18 = aggression ratio, slot19 = LAB_58CE latch, slots
    // 20..24 = recoil vector). Node _86B4B0(0x71), params[0x218]
    // = 0; slot3 = params[0x17C]; journal 0x4C, params[0x17C] = 0.
    // Parent params[0x48] node's params[0x6C] in {7,6,19} ->
    // journal 0x49, params[0x170] = 0. Params[0x238] node's
    // params[0x28] and params[0x20] nonzero: slot4 = that node's
    // params[0x14]; 11/18 -> slot16 = 1, 19 -> flag 1, 17 ->
    // continue, else skip to LAB_3ACB. Worldpos(parent) and
    // ConvertToWorldSpace wrapper (0x88C900) of wp+{1,0,0} give a
    // normalized direction; slots 4..6 = wp + dir; saved
    // callstack ([thread+0x3C]) -> Decrease tail. Params[0x238]
    // params[0x40] node TriggerGlobalScript(0x4F5, {slots4..6})
    // and (0x4E9); saved -> tail. LAB_3ACB: HasPropertyId
    // (0x86A130, Cache params[0xCC]) on params[0x150] node ->
    // flag; nonzero and params[0x14C] nonzero: second
    // HasPropertyId on params[0x14C] node nonzero and property
    // 0 (0x869E80) on it zero: property 1 == 3 -> slot7 = 1
    // unless params[0x238] params[0x20] node is 0; params[0x20]
    // node send -20 {slot16}; slot7 = (result word == 0 and
    // params[0xAC] == 0); saved -> tail. Slot7 nonzero: journal
    // Cache params[0x274] node 0x1C, parent params[0x28] node's
    // params[0x78] = that node's params[0x4] float. Nested list
    // check: property 0x2A8 on params[0x14C] node indexes the
    // GlobalScriptsArray[58] outer list from poll0 result on
    // params[0x150] node, then GlobalScriptsArray[216] inner at
    // slot16 -> slot8 (8 remapped to 1). Slot8 == 1: Rand_number
    // < 0.5 -> property 0x372 node TriggerGlobalScript(0x5DA);
    // saved -> tail. Slot8 == 2: the parent params[0x24]/[0x28]
    // weapon block (sends -16/-13/-12/-14 to the params[0x244]
    // node and parent params[0x28] node, property 0x2AB/0x2A8
    // polls on params[0x14C]/params[0xD0] nodes, the
    // parent[0x28] params[0x58] list walk with property 5/0x2AB
    // matches sending -14, journal 2 -> parent params[0x18],
    // FUN_51D250(1)/FUN_5A1E00(1) calls on the 0x12/0x17 checks).
    // LAB_420E: parent params[0x24] node property 0x2AF == 13
    // and params[0x14C] == Common params[0x84] word: Cache
    // params[0x274] node's params[0x4] word more than 1000 past
    // params[0x254] -> journal 0x80 on that node, params[0x254]
    // = word, params[0x258] (600) round-robin send -15 to the
    // Cache params[0x254]->params[0x3C] node with buf
    // {Cache params[0x830/0x834/0x838], parent}, journal 0x81
    // increment (reset past 2). Params[0x14C] nonzero: journal
    // 0x43, params[0x148] (float) *= (== Common word ?
    // Cache params[0x2B0] node's params[0x9C] float : 0.25f).
    // Params[0x154] (float) == params[0x23C] params[0x250]
    // (float): params[0xC8] word 1 -> *0.5, 0 -> journal only,
    // 2 -> *1.5, 3 -> = params[0x2C] (all journal 0x43). Slot14:
    // params[0x14C] == Common word and Common84 params[0x6C]
    // node's params[0x20] node's params[0x14] == 15 -> 1.
    // Slot14 == 0: parent params[0xD8] list walk (slot13,
    // journal parent 0x30): element property 7/1, 0xA73 in
    // {16,18} or 19/22 -> set params[0x148] = 0 (journal 0x43),
    // params[0x218] = 1 (journal 0x71), TriggerGlobalScript
    // (0x2E5, params[0x158..0x160] vec); Rand >= 0.3 or parent
    // params[0x18] == 0x12 advances. Slot3 == 0 variants route
    // to LAB_4851: Cache params[0xA8] != 2 -> params[0x1EC] = 1
    // (journal 0x68) else 0. Params[0x154] == params[0x23C]
    // params[0x254]/[600] floats -> params[0x1EC] = 1/2 (journal
    // 0x68). Parent params[0x14] (float) != 8: Rand -> slot17;
    // parent params[0x9C] send -3 {5 or 4, 1.0f, 0} by 0.7;
    // saved -> tail. Journal 3, params[0x30] += params[0x148].
    // Cache params[0x398] node property 0 > 1: Helper_5C9820;
    // zero and params[0x23C] params[0x294] (float) == 0:
    // slot18 = params[0x30]/params[0x2C] (clamped to 2.0);
    // > 0.5: Cache params[0x254]->params[0x58] send -6 with the
    // params[0x23C] 2A4/1CC vecs, normalized params[0x158] dir,
    // (slot18-0.5)*2.5, 5, params[0x1F0] word; saved -> tail.
    // Journal 0xDC; slot18 > 0.9 and Cache params[0x3F0] list
    // element (byte offset Size*0x2C4) nonzero -> journal 0xDC,
    // that node's TriggerGlobalScript(0xF7, {parent params
    // [0x50] word}); saved -> tail. Params[0xD0] node nonzero:
    // its TriggerGlobalScript(0x17B); saved -> tail.
    // Params[0x2C] <= params[0x30] (floats): journal 0x4A,
    // params[0x174] = params[0x150]; journal 0x4B, params[0x178]
    // = params[0x14C]; StoreMethodInformation(Proc_5E3210, -1,
    // &Proc_5D6B70, node, nullptr) (0x48CDF0); Decrease; return.
    // Slot19 = 0. Params[0x23C] params[0x318] != params[0x150]:
    // params[0x170] in {1,2} and HasPropertyId (Cache CC) on
    // params[0x150] node nonzero and property 0 on it != 8 and
    // |params[0x158..0x160]|^2 > 4 and parent params[0x14] != 8:
    // params[0xF4] in {1,3} with property 0 != 1 selects slot16/
    // flag words (property 0 == 2 or 0x17); slots 20..22 =
    // vec*0.3 (slot21 floored at 1.0); add into params[0x23C]
    // params[0x108..0x110] (journal 0x23), clamp y to 13, clamp
    // length to 18 (slot24 = length); journal 6,
    // AddScriptProperty(0xF, params[0x150]) on node, journal
    // 0x73 -> params[0x318] = params[0x150]; params[0x1F0] node
    // _86A250(0x3A) then (0x44); saved -> tail. Property 0 == 0
    // on params[0x150] node: property 0x698, AddScriptProperty
    // (0x73, parent word) on node, properties 0x698/0x69B,
    // TriggerScript(0x3A,0x3A,{parent}) and (0x44,0xAE) on the
    // 1F0 node; saved -> tail. Params[0x230] send -71; saved ->
    // tail; slot19 = 1. LAB_58CE: slot19 == 0: params[0xE8] == 1
    // -> journal 0x3C, params[0x11C] += params[0x148]; reaching
    // params[0xEC] (float, strictly greater set) -> journal
    // 0x3C, params[0x11C] = 0, params[0x230] send -53; saved ->
    // tail. Still 0 -> Decrease tail. Else
    // StoreMethodInformation(Proc_5E3210, 0, &Proc_5CA6E0, node,
    // nullptr) (0x48CE10); Decrease tail.
    static void State_5E3580(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E3580\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const parent = node ? node->m_Parent : nullptr;
        auto bail = [&]() -> bool {
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return true;
            }
            return false;
        };
        auto slotFloat = [&](int i) -> float& {
            return *reinterpret_cast<float*>(&t->CurrentLocalSlot(i));
        };
        auto poll869 = [&](Node* target, int prop) -> uint32_t {
            uint32_t v = 0;
            if (target && target->m_ScriptEntity && target->m_ScriptEntity->Script)
                target->m_ScriptEntity->Script->GetEntityPropertyValue(target, prop, &v);
            return v;
        };
        auto poll86A = [&](Node* target, int prop) -> uint32_t {
            uint32_t v = 0;
            if (target && target->m_ScriptEntity)
                target->GetScriptEntityPropertyValue(prop, (uint8_t*)&v);
            return v;
        };
        DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
        const int elemSize65 = listType65 ? (int)listType65->Size : 0;
        DataType* const outerType58 = (DataType*)GlobalScriptsArray[58];
        const int elemSize58 = outerType58 ? (int)outerType58->Size : 0;
        DataType* const listType216 = (DataType*)GlobalScriptsArray[216];
        const int elemSize216 = listType216 ? (int)listType216->Size : 0;
        auto listElemFromWord = [&](uint32_t listWord, int index, int elemSize) -> uint32_t {
            if (!listWord || elemSize <= 0)
                return 0;
            const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize * index * 4);
        };
        auto listCountFromWord = [&](uint32_t listWord, int elemSize) -> int {
            if (!listWord || elemSize <= 0)
                return 0;
            return (listWord >= 0x1000000) ? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size() / ((size_t)elemSize * 4)) : 0;
        };
        if (node)
            node->_86B4B0(0x71);
        if (node && node->m_Parameters)
            node->m_Parameters[0x218 / 4] = 0;
        t->CurrentLocalSlot(3) = (int)ParamWord(node, 0x17c);
        if (node)
            node->_86B4B0(0x4c);
        if (node && node->m_Parameters)
            node->m_Parameters[0x17c / 4] = 0;
        {
            const uint32_t p48_6c = ParamWord(ParamNode(parent, 0x48), 0x6c);
            if (p48_6c == 7 || p48_6c == 6 || p48_6c == 19)
            {
                if (node)
                    node->_86B4B0(0x49);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x170 / 4] = 0;
            }
        }
        Node* const n238 = ParamNode(node, 0x238);
        bool skipTo3acb = true;
        if (ParamWord(n238, 0x28) != 0 && ParamWord(n238, 0x20) != 0)
        {
            const uint32_t slot4word = ParamWord(ParamNode(n238, 0x20), 0x14);
            t->CurrentLocalSlot(4) = (int)slot4word;
            bool flag128 = false;
            if (slot4word == 0xb || slot4word == 0x12)
            {
                t->CurrentLocalSlot(8) = 0;
                flag128 = true;
            }
            else
            {
                t->CurrentLocalSlot(8) = 0;
                if (slot4word == 0x13)
                    flag128 = true;
                else if (slot4word != 0x11)
                    flag128 = false;
                else
                    flag128 = true;
            }
            if (slot4word == 0xb || slot4word == 0x12 || slot4word == 0x13 || slot4word == 0x11)
            {
                Vector4f inPos;
                WorldPos3(parent, (uint32_t*)&inPos.x);
                Vector4f convIn(inPos.x, inPos.y, inPos.z, 1.0f);
                Vector4f convOut;
                if (parent)
                    parent->ConvertToWorldSpace(convOut, convIn);
                float dirx = convOut.x, diry = convOut.y, dirz = convOut.z;
                const float len2 = dirx * dirx + diry * diry + dirz * dirz;
                if (len2 != 0.0f)
                {
                    const float invLen = 1.0f / sqrtf(len2);
                    dirx = convOut.x * invLen;
                    diry = convOut.y * invLen;
                    dirz = convOut.z * invLen;
                }
                slotFloat(4) = inPos.x + dirx;
                slotFloat(5) = inPos.y + diry;
                slotFloat(6) = inPos.z + dirz;
                (void)flag128;
                if (bail())
                    return;
                uint32_t trigBuf[3];
                trigBuf[0] = (uint32_t)t->CurrentLocalSlot(4);
                trigBuf[1] = (uint32_t)t->CurrentLocalSlot(5);
                trigBuf[2] = (uint32_t)t->CurrentLocalSlot(6);
                Node* const trigNode = ParamNode(n238, 0x40);
                if (trigNode)
                    trigNode->TriggerGlobalScript(0x4f5, trigBuf);
                if (bail())
                    return;
                if (trigNode)
                    trigNode->TriggerGlobalScript(0x4e9, nullptr);
                if (bail())
                    return;
                skipTo3acb = false;
            }
        }
        (void)skipTo3acb;
        {
            int ga1[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
            Node* const n150 = ParamNode(node, 0x150);
            if (n150 && n150->m_ScriptEntity)
                n150->HasPropertyId(ga1);
            if (ga1[0] != 0 && ParamWord(node, 0x14c) != 0)
            {
                Node* const n14c = ParamNode(node, 0x14c);
                int ga2[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
                if (n14c && n14c->m_ScriptEntity)
                    n14c->HasPropertyId(ga2);
                if (ga2[0] != 0 && poll869(n14c, 0) == 0)
                {
                    if (poll869(n14c, 1) == 3)
                    {
                        slotFloat(7) = 1.0f;
                        Node* const n238_20 = ParamNode(n238, 0x20);
                        if (n238_20 == nullptr)
                        {
                            slotFloat(7) = 0.0f;
                            t->CurrentLocalSlot(8) = 0;
                        }
                        else
                        {
                            uint32_t sendBuf[2] = { (uint32_t)t->CurrentLocalSlot(8), ParamWord(n238_20, 0x20) };
                            SendScript(n238_20, -20, sendBuf);
                            slotFloat(7) = (sendBuf[0] == 0 && ParamWord(node, 0xac) == 0) ? 1.0f : 0.0f;
                            if (bail())
                                return;
                        }
                        if (slotFloat(7) != 0.0f)
                        {
                            Node* const c274 = ParamNode(CacheScriptNode, 0x274);
                            if (c274)
                                c274->_86B4B0(0x1c);
                            Node* const p28 = ParamNode(parent, 0x28);
                            if (p28 && p28->m_Parameters)
                                *reinterpret_cast<float*>(&p28->m_Parameters[0x78 / 4]) = ParamFloat(c274, 4);
                        }
                    }
                    const int idx58 = (int)poll86A(n150, 0x285);
                    const uint32_t innerList = listElemFromWord(poll869(n150, 0), idx58, elemSize58);
                    uint32_t slot8word = listElemFromWord(innerList, t->CurrentLocalSlot(8), elemSize216);
                    if (slot8word == 8)
                        slot8word = 1;
                    t->CurrentLocalSlot(8) = (int)slot8word;
                    if (slot8word == 1)
                    {
                        float rf = 0.0f;
                        if (tBuiltin)
                            tBuiltin->Rand_number(&rf);
                        if (rf < 0.5f)
                        {
                            const uint32_t t372 = poll86A(n14c, 0x372);
                            Node* const t372n = (Node*)(uintptr_t)t372;
                            if (t372n)
                                t372n->TriggerGlobalScript(0x5da, nullptr);
                            if (bail())
                                return;
                        }
                    }
                    else if (slot8word == 2)
                    {
                        Node* const srcNode = ParamNode(node, 0xd0);
                        const uint32_t src94 = srcNode ? *(const uint32_t*)((const char*)srcNode + 0x94) : 0;
                        bool goto420e = false;
                        if (((src94 >> 23) & 1) == 0)
                        {
                            const uint32_t pbc = ParamWord(parent, 0x18);
                            const uint32_t p94 = poll86A(srcNode, 0x2ab);
                            const uint32_t p90 = poll86A(srcNode, 0x2ab);
                            if (pbc == 6 && p94 != 3 && p90 != 6)
                            {
                                if (parent)
                                    ((character_sentry_ai*)(void*)parent)->SetUsingSecretFaction_51D250(true);
                            }
                            if (pbc == 6 || pbc == 8)
                                goto420e = true;
                        }
                        if (!goto420e)
                        {
                            float ten = 10.0f;
                            uint32_t buf10[1] = { *reinterpret_cast<uint32_t*>(&ten) };
                            SendScript(ParamNode(parent, 0x28), -16, buf10);
                            if (bail())
                                return;
                            if (((src94 >> 23) & 1) != 0)
                            {
                                const uint32_t v2ab = poll86A(srcNode, 0x2ab);
                                if (parent)
                                    parent->_86B4B0(2);
                                if (parent && parent->m_Parameters)
                                    *reinterpret_cast<float*>(&parent->m_Parameters[0x18 / 4]) = *reinterpret_cast<const float*>(&v2ab);
                            }
                            uint32_t buf13[2] = { ParamWord(parent, 0x18), 0 };
                            SendScript(ParamNode(node, 0x244), -13, buf13);
                            t->CurrentLocalSlot(9) = (int)buf13[0];
                            if (bail())
                                return;
                            Node* const p28node = ParamNode(parent, 0x28);
                            if (ParamWord(p28node, 0x28) != 0)
                            {
                                t->CurrentLocalSlot(12) = -1;
                                const uint32_t list58 = ParamWord(p28node, 0x58);
                                if (p28node)
                                    p28node->_86B4B0(0x14);
                                t->CurrentLocalSlot(12) += 1;
                                if (t->CurrentLocalSlot(12) < listCountFromWord(list58, elemSize65))
                                {
                                    do {
                                        t->CurrentLocalSlot(10) = (int)listElemFromWord(list58, t->CurrentLocalSlot(12), elemSize65);
                                        Node* const slot10node = (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(10);
                                        {
                                            const uint32_t pv = poll86A(slot10node, 0x2a8);
                                            slotFloat(11) = *reinterpret_cast<const float*>(&pv);
                                        }
                                        if (poll869(slot10node, 5) != 0)
                                        {
                                            poll869(slot10node, 5);
                                            const uint32_t pv2 = poll86A(slot10node, 0x2ab);
                                            slotFloat(11) = *reinterpret_cast<const float*>(&pv2);
                                        }
                                        if (slotFloat(11) == ParamFloat(parent, 0x18))
                                        {
                                            uint32_t propVal = (uint32_t)t->CurrentLocalSlot(9);
                                            if (slot10node)
                                                slot10node->CallPropertySetter(0x2a8, &propVal);
                                            poll869(slot10node, 5);
                                            if (slot10node)
                                                ((character_sentry_ai*)(void*)slot10node)->SetUsingModifiedFaction_5A1E00(true);
                                            uint32_t buf14[1] = { (uint32_t)t->CurrentLocalSlot(9) };
                                            SendScript(ParamNode(node, 0x244), -14, buf14);
                                            if (bail())
                                                return;
                                        }
                                        if (p28node)
                                            p28node->_86B4B0(0x14);
                                        t->CurrentLocalSlot(12) += 1;
                                    } while (t->CurrentLocalSlot(12) < listCountFromWord(list58, elemSize65));
                                }
                            }
                            {
                                uint32_t buf12[3] = { (uint32_t)t->CurrentLocalSlot(9), poll86A(ParamNode(node, 0x14c), 0x2a8), 4 };
                                SendScript(ParamNode(node, 0x244), -12, buf12);
                            }
                            if (bail())
                                return;
                            if (ParamWord(node, 0x14c) == ParamWord(CommonScriptNode, 0x84) && ParamWord(parent, 0x14) != 8)
                            {
                                uint32_t buf12b[3] = { poll86A(ParamNode(node, 0x14c), 0x2a8), (uint32_t)t->CurrentLocalSlot(9), 4 };
                                SendScript(ParamNode(node, 0x244), -12, buf12b);
                                if (bail())
                                    return;
                            }
                            {
                                uint32_t buf14[1] = { (uint32_t)t->CurrentLocalSlot(9) };
                                SendScript(ParamNode(node, 0x244), -14, buf14);
                            }
                            if (bail())
                                return;
                            if (parent)
                                parent->_86B4B0(2);
                            if (parent && parent->m_Parameters)
                                parent->m_Parameters[0x18 / 4] = (uint32_t)t->CurrentLocalSlot(9);
                            if (parent)
                                ((character_sentry_ai*)(void*)parent)->SetUsingModifiedFaction_5A1E00(true);
                        }
                    }
                }
            }
        }
        // LAB_420E
        {
            Node* const parent24 = ParamNode(parent, 0x24);
            if (parent24)
            {
                if (poll86A(parent24, 0x2af) == 13 && ParamWord(node, 0x14c) == ParamWord(CommonScriptNode, 0x84))
                {
                    Node* const c274 = ParamNode(CacheScriptNode, 0x274);
                    const uint32_t word274 = ParamWord(c274, 4);
                    if ((int)word274 - (int)ParamWord(node, 0x254) > 1000)
                    {
                        if (c274)
                            c274->_86B4B0(0x80);
                        const uint32_t roundRobin = ParamWord(node, 600);
                        if (node && node->m_Parameters)
                            *reinterpret_cast<float*>(&node->m_Parameters[0x254 / 4]) = *reinterpret_cast<const float*>(&word274);
                        if (roundRobin == 0 || roundRobin == 1 || roundRobin == 2)
                        {
                            const int cacheOff = 0x830 + (int)roundRobin * 4;
                            uint32_t buf[2] = { ParamWord(CacheScriptNode, cacheOff), (uint32_t)(uintptr_t)parent };
                            SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -15, buf);
                            if (bail())
                                return;
                        }
                        if (node)
                            node->_86B4B0(0x81);
                        const uint32_t nextRR = roundRobin + 1;
                        if (node && node->m_Parameters)
                            node->m_Parameters[600 / 4] = nextRR;
                        if (nextRR > 2)
                        {
                            if (node)
                                node->_86B4B0(0x81);
                            if (node && node->m_Parameters)
                                node->m_Parameters[600 / 4] = 0;
                        }
                    }
                }
            }
        }
        if (ParamWord(node, 0x14c) != 0)
        {
            float f148;
            if (ParamWord(node, 0x14c) == ParamWord(CommonScriptNode, 0x84))
            {
                if (node)
                    node->_86B4B0(0x43);
                f148 = ParamFloat(node, 0x148) * ParamFloat(ParamNode(CacheScriptNode, 0x2b0), 0x9c);
            }
            else
            {
                if (node)
                    node->_86B4B0(0x43);
                f148 = ParamFloat(node, 0x148) * 0.25f;
            }
            if (node && node->m_Parameters)
                *reinterpret_cast<float*>(&node->m_Parameters[0x148 / 4]) = f148;
        }
        if (ParamFloat(node, 0x154) == ParamFloat(ParamNode(node, 0x23c), 0x250))
        {
            const uint32_t modeC8 = ParamWord(node, 200);
            if (modeC8 == 1)
            {
                if (node)
                    node->_86B4B0(0x43);
                if (node && node->m_Parameters)
                    *reinterpret_cast<float*>(&node->m_Parameters[0x148 / 4]) = ParamFloat(node, 0x148) * 0.5f;
            }
            else if (modeC8 == 0)
            {
                if (node)
                    node->_86B4B0(0x43);
            }
            else if (modeC8 == 2)
            {
                if (node)
                    node->_86B4B0(0x43);
                if (node && node->m_Parameters)
                    *reinterpret_cast<float*>(&node->m_Parameters[0x148 / 4]) = ParamFloat(node, 0x148) * 1.5f;
            }
            else if (modeC8 == 3)
            {
                if (node)
                    node->_86B4B0(0x43);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x148 / 4] = ParamWord(node, 0x2c);
            }
            t->CurrentLocalSlot(14) = 0;
            if (ParamWord(node, 0x14c) == ParamWord(CommonScriptNode, 0x84))
            {
                Node* const c84_6c = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x6c);
                Node* const c84_20 = ParamNode(c84_6c, 0x20);
                if (c84_20 && ParamWord(c84_20, 0x14) == 15)
                    t->CurrentLocalSlot(14) = 1;
            }
            bool brokeWalk = false;
            if (t->CurrentLocalSlot(14) == 0)
            {
                t->CurrentLocalSlot(13) = 0;
                const uint32_t listD8 = ParamWord(parent, 0xd8);
                if (parent)
                    parent->_86B4B0(0x30);
                if (t->CurrentLocalSlot(13) <= listCountFromWord(listD8, elemSize65) - 1)
                {
                    while (true)
                    {
                        if (parent)
                            parent->_86B4B0(0x30);
                        const uint32_t elem = listElemFromWord(listD8, t->CurrentLocalSlot(13), elemSize65);
                        t->CurrentLocalSlot(15) = (int)elem;
                        Node* const elemNode = (Node*)(uintptr_t)elem;
                        bool advance = true;
                        if (elem != 0)
                        {
                            poll869(elemNode, 7);
                            if (poll869(elemNode, 1) == 0)
                            {
                                poll869(elemNode, 7);
                                const uint32_t vA73 = poll86A(elemNode, 0xa73);
                                t->CurrentLocalSlot(16) = (int)vA73;
                                float vecBuf[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
                                bool doTrigger = false;
                                if (vA73 == 16 || vA73 == 18)
                                {
                                    t->CurrentLocalSlot(8) = 1;
                                    if (node)
                                        node->_86B4B0(0x43);
                                    if (node && node->m_Parameters)
                                        node->m_Parameters[0x148 / 4] = 0;
                                    if (node)
                                        node->_86B4B0(0x71);
                                    if (node && node->m_Parameters)
                                        node->m_Parameters[0x218 / 4] = 1;
                                    if (t->CurrentLocalSlot(3) == 0)
                                    {
                                        brokeWalk = true;
                                        break;
                                    }
                                    Node* const p48 = ParamNode(parent, 0x48);
                                    if (p48)
                                        p48->_86B4B0(6);
                                    vecBuf[0] = ParamFloat(node, 0x158);
                                    vecBuf[1] = ParamFloat(node, 0x15c);
                                    vecBuf[2] = ParamFloat(node, 0x160);
                                    doTrigger = true;
                                }
                                else if (vA73 == 19)
                                {
                                    t->CurrentLocalSlot(8) = 1;
                                    if (node)
                                        node->_86B4B0(0x43);
                                    if (node && node->m_Parameters)
                                        node->m_Parameters[0x148 / 4] = 0;
                                    if (node)
                                        node->_86B4B0(0x71);
                                    if (node && node->m_Parameters)
                                        node->m_Parameters[0x218 / 4] = 1;
                                    if (t->CurrentLocalSlot(3) == 0)
                                    {
                                        brokeWalk = true;
                                        break;
                                    }
                                    Node* const p48 = ParamNode(parent, 0x48);
                                    if (p48)
                                        p48->_86B4B0(6);
                                    vecBuf[0] = ParamFloat(node, 0x158);
                                    vecBuf[1] = ParamFloat(node, 0x15c);
                                    vecBuf[2] = ParamFloat(node, 0x160);
                                    doTrigger = true;
                                }
                                else if (vA73 == 22)
                                {
                                    if (node)
                                        node->_86B4B0(0x43);
                                    if (node && node->m_Parameters)
                                        node->m_Parameters[0x148 / 4] = 0;
                                    if (node)
                                        node->_86B4B0(0x71);
                                    if (node && node->m_Parameters)
                                        node->m_Parameters[0x218 / 4] = 1;
                                    if (t->CurrentLocalSlot(3) == 0)
                                    {
                                        brokeWalk = true;
                                        break;
                                    }
                                    Node* const p48 = ParamNode(parent, 0x48);
                                    if (p48)
                                        p48->_86B4B0(6);
                                    vecBuf[0] = ParamFloat(node, 0x158);
                                    vecBuf[1] = ParamFloat(node, 0x15c);
                                    vecBuf[2] = ParamFloat(node, 0x160);
                                    doTrigger = true;
                                }
                                else
                                {
                                    t->CurrentLocalSlot(8) = 0;
                                    float rf = 0.0f;
                                    if (tBuiltin)
                                        tBuiltin->Rand_number(&rf);
                                    if (0.3f <= rf || ParamWord(parent, 0x18) == 0x12)
                                    {
                                        advance = true;
                                    }
                                    else
                                    {
                                        Node* const p48 = ParamNode(parent, 0x48);
                                        if (p48)
                                            p48->_86B4B0(6);
                                        vecBuf[0] = ParamFloat(node, 0x158);
                                        vecBuf[1] = ParamFloat(node, 0x15c);
                                        vecBuf[2] = ParamFloat(node, 0x160);
                                        doTrigger = true;
                                    }
                                }
                                if (doTrigger)
                                {
                                    if (elemNode)
                                        elemNode->TriggerGlobalScript(0x2e5, vecBuf);
                                    if (bail())
                                        return;
                                    brokeWalk = true;
                                    break;
                                }
                            }
                        }
                        if (advance && !brokeWalk)
                        {
                            t->CurrentLocalSlot(13) += 1;
                            if (parent)
                                parent->_86B4B0(0x30);
                            if (!(t->CurrentLocalSlot(13) <= listCountFromWord(listD8, elemSize65) - 1))
                                break;
                        }
                    }
                }
            }
            if (t->CurrentLocalSlot(3) == 0 && ParamWord(CacheScriptNode, 0xa8) != 2)
            {
                if (node)
                    node->_86B4B0(0x68);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x1ec / 4] = 1;
            }
            else
            {
                if (node)
                    node->_86B4B0(0x68);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x1ec / 4] = 0;
            }
            if (ParamFloat(node, 0x154) == ParamFloat(ParamNode(node, 0x23c), 0x254))
            {
                if (node)
                    node->_86B4B0(0x68);
                if (node && node->m_Parameters)
                    node->m_Parameters[0x1ec / 4] = 1;
            }
            if (ParamFloat(node, 0x154) == ParamFloat(ParamNode(node, 0x23c), 600))
            {
                if (node)
                    node->_86B4B0(0x68);
                if (node && node->m_Parameters)
                    node->m_Parameters[600 / 4] = 2;
            }
        }
        if (ParamFloat(parent, 0x14) != 8.0f)
        {
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            slotFloat(17) = rf;
            uint32_t buf3[3];
            if (0.7f <= rf)
            {
                float one = 1.0f;
                buf3[0] = 5;
                buf3[1] = *reinterpret_cast<uint32_t*>(&one);
                buf3[2] = 0;
            }
            else
            {
                float one = 1.0f;
                buf3[0] = 4;
                buf3[1] = *reinterpret_cast<uint32_t*>(&one);
                buf3[2] = 0;
            }
            SendScript(ParamNode(parent, 0x9c), -3, buf3);
            if (bail())
                return;
            if (node)
                node->_86B4B0(3);
            if (node && node->m_Parameters)
                *reinterpret_cast<float*>(&node->m_Parameters[0x30 / 4]) = ParamFloat(node, 0x148) + ParamFloat(node, 0x30);
            Node* const cache398 = ParamNode(CacheScriptNode, 0x398);
            if ((int)poll869(cache398, 0) > 1)
            {
                ScriptThread::CurrentScriptNode = node;
                int hOut = 0;
                Helper_5C9820(t, &hOut);
                if (hOut == 0 && ParamFloat(ParamNode(node, 0x23c), 0x294) == 0.0f)
                {
                    float ratio = ParamFloat(node, 0x30) / ParamFloat(node, 0x2c);
                    if (2.0f < ratio)
                        ratio = 2.0f;
                    slotFloat(18) = ratio;
                    if (0.5f < slotFloat(18))
                    {
                        Node* const n23c2 = ParamNode(node, 0x23c);
                        float dirx = ParamFloat(node, 0x158);
                        float diry = ParamFloat(node, 0x15c);
                        float dirz = ParamFloat(node, 0x160);
                        const float len2 = dirx * dirx + diry * diry + dirz * dirz;
                        if (len2 != 0.0f)
                        {
                            const float invLen = 1.0f / sqrtf(len2);
                            dirx *= invLen;
                            diry *= invLen;
                            dirz *= invLen;
                        }
                        const float scale = (slotFloat(18) - 0.5f) * 2.5f;
                        uint32_t buf[13];
                        buf[0] = ParamWord(n23c2, 0x2a4);
                        buf[1] = ParamWord(n23c2, 0x2a8);
                        buf[2] = ParamWord(n23c2, 0x2ac);
                        buf[3] = ParamWord(n23c2, 0x1cc);
                        buf[4] = ParamWord(n23c2, 0x1d0);
                        buf[5] = ParamWord(n23c2, 0x1d4);
                        buf[6] = *reinterpret_cast<uint32_t*>(&dirx);
                        buf[7] = *reinterpret_cast<uint32_t*>(&diry);
                        buf[8] = *reinterpret_cast<uint32_t*>(&dirz);
                        buf[9] = *reinterpret_cast<const uint32_t*>(&scale);
                        buf[10] = 5;
                        buf[11] = ParamWord(n23c2, 0x1f0);
                        buf[12] = 0;
                        SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x58), -6, buf);
                        if (bail())
                            return;
                    }
                    if (node)
                        node->_86B4B0(0xdc);
                    if (0.9f < slotFloat(18))
                    {
                        const uint32_t elem177 = listElemFromWord(ParamWord(CacheScriptNode, 0x3f0), 177, elemSize65);
                        if (elem177 != 0)
                        {
                            if (node)
                                node->_86B4B0(0xdc);
                            uint32_t trigBuf[1] = { ParamWord(parent, 0x50) };
                            Node* const elemNode177 = (Node*)(uintptr_t)elem177;
                            elemNode177->TriggerGlobalScript(0xf7, trigBuf);
                            if (bail())
                                return;
                        }
                    }
                }
            }
        }
        if (ParamWord(node, 0xd0) != 0)
        {
            Node* const srcD0 = ParamNode(node, 0xd0);
            if (srcD0)
                srcD0->TriggerGlobalScript(0x17b, nullptr);
            if (bail())
                return;
        }
        if (ParamFloat(node, 0x2c) <= ParamFloat(node, 0x30))
        {
            if (node)
                node->_86B4B0(0x4a);
            if (node && node->m_Parameters)
                node->m_Parameters[0x174 / 4] = ParamWord(node, 0x150);
            if (node)
                node->_86B4B0(0x4b);
            if (node && node->m_Parameters)
                node->m_Parameters[0x178 / 4] = ParamWord(node, 0x14c);
            t->StoreMethodInformation(&Proc_5E3210, -1, &Proc_5D6B70, node, nullptr);
            t->DecreaseStateMessageCount();
            return;
        }
        t->CurrentLocalSlot(19) = 0;
        if (ParamWord(ParamNode(node, 0x23c), 0x318) != ParamWord(node, 0x150))
        {
            if (ParamWord(node, 0x170) == 1 || ParamWord(node, 0x170) == 2)
            {
                Node* const n150 = ParamNode(node, 0x150);
                int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
                if (n150 && n150->m_ScriptEntity)
                    n150->HasPropertyId(ga);
                if (ga[0] != 0 && poll869(n150, 0) != 8 && ParamFloat(parent, 0x14) != 8.0f)
                {
                    const float vx = ParamFloat(node, 0x158);
                    const float vy = ParamFloat(node, 0x15c);
                    const float vz = ParamFloat(node, 0x160);
                    if (4.0f < vx * vx + vy * vy + vz * vz)
                    {
                        bool go = false;
                        if ((ParamWord(node, 0xf4) == 1 || ParamWord(node, 0xf4) == 3) && poll869(n150, 0) != 1)
                        {
                            if (poll869(n150, 0) == 2)
                                go = true;
                            else if (poll869(n150, 0) == 0x17)
                                go = true;
                        }
                        else
                            go = true;
                        if (go)
                        {
                            slotFloat(20) = vx * 0.3f;
                            slotFloat(21) = vy * 0.3f;
                            slotFloat(22) = vz * 0.3f;
                            if (slotFloat(21) < 1.0f)
                                slotFloat(21) = 1.0f;
                            t->CurrentLocalSlot(23) = 0;
                            Node* const p23c = ParamNode(node, 0x23c);
                            float sums[3];
                            for (int i = 0; i < 3; ++i)
                                sums[i] = slotFloat(20 + i) + ParamFloat(p23c, 0x108 + 4 * i);
                            if (p23c)
                                p23c->_86B4B0(0x23);
                            if (p23c && p23c->m_Parameters)
                            {
                                for (int i = 0; i < 3; ++i)
                                    *reinterpret_cast<float*>(&p23c->m_Parameters[(0x108 + 4 * i) / 4]) = sums[i];
                            }
                            if (ParamFloat(p23c, 0x10c) > 13.0f)
                            {
                                if (p23c)
                                    p23c->_86B4B0(0x23);
                                if (p23c && p23c->m_Parameters)
                                    *reinterpret_cast<float*>(&p23c->m_Parameters[0x10c / 4]) = 13.0f;
                            }
                            float cur[3];
                            for (int i = 0; i < 3; ++i)
                                cur[i] = ParamFloat(p23c, 0x108 + 4 * i);
                            const float len = sqrtf(cur[0] * cur[0] + cur[1] * cur[1] + cur[2] * cur[2]);
                            slotFloat(24) = len;
                            if (18.0f < len)
                            {
                                const float invLen = 1.0f / len;
                                if (p23c)
                                    p23c->_86B4B0(0x23);
                                if (p23c && p23c->m_Parameters)
                                {
                                    for (int i = 0; i < 3; ++i)
                                    {
                                        const float v = cur[i] * invLen * 18.0f;
                                        *reinterpret_cast<float*>(&p23c->m_Parameters[(0x108 + 4 * i) / 4]) = v;
                                    }
                                }
                            }
                            if (node)
                                node->_86B4B0(6);
                            {
                                const float v150 = ParamFloat(node, 0x150);
                                uint32_t vbits = *reinterpret_cast<const uint32_t*>(&v150);
                                if (node)
                                    node->AddScriptProperty(0xf, &vbits);
                            }
                            if (node)
                                node->_86B4B0(0x73);
                            if (p23c && p23c->m_Parameters)
                                p23c->m_Parameters[0x318 / 4] = ParamWord(node, 0x150);
                            Node* const obj1F0 = ParamNode(p23c, 0x1f0);
                            {
                                uint32_t buf[1] = { ParamWord(node, 0x150) };
                                if (obj1F0)
                                    obj1F0->_86A250(0x3a, buf);
                            }
                            if (bail())
                                return;
                            if (obj1F0)
                                obj1F0->_86A250(0x44, nullptr);
                            if (bail())
                                return;
                            if (poll869(n150, 0) == 0)
                            {
                                poll86A(n150, 0x698);
                                {
                                    uint32_t pv = (uint32_t)(uintptr_t)parent;
                                    float pf = *reinterpret_cast<float*>(&pv);
                                    uint32_t pb = *reinterpret_cast<uint32_t*>(&pf);
                                    if (node)
                                        node->AddScriptProperty(0x73, &pb);
                                }
                                poll86A(n150, 0x698);
                                poll86A(n150, 0x69b);
                                {
                                    uint32_t buf[1] = { (uint32_t)(uintptr_t)parent };
                                    if (obj1F0)
                                        obj1F0->TriggerScript(0x3a, 0x3a, (const uint8_t*)buf);
                                }
                                if (bail())
                                    return;
                                poll86A(n150, 0x698);
                                poll86A(n150, 0x69b);
                                if (obj1F0)
                                    obj1F0->TriggerScript(0x44, 0xae, nullptr);
                                if (bail())
                                    return;
                            }
                            SendScript(ParamNode(node, 0x230), -71, nullptr);
                            if (bail())
                                return;
                            t->CurrentLocalSlot(19) = 1;
                        }
                    }
                }
            }
        }
        // LAB_58CE
        if (t->CurrentLocalSlot(19) == 0)
        {
            if (ParamWord(node, 0xe8) == 1)
            {
                if (node)
                    node->_86B4B0(0x3c);
                const float nv = ParamFloat(node, 0x148) + ParamFloat(node, 0x11c);
                if (node && node->m_Parameters)
                    *reinterpret_cast<float*>(&node->m_Parameters[0x11c / 4]) = nv;
                if (ParamFloat(node, 0xec) <= nv && nv != ParamFloat(node, 0xec))
                {
                    if (node)
                        node->_86B4B0(0x3c);
                    if (node && node->m_Parameters)
                        node->m_Parameters[0x11c / 4] = 0;
                    SendScript(ParamNode(node, 0x230), -53, nullptr);
                    if (bail())
                        return;
                }
            }
            if (t->CurrentLocalSlot(19) == 0)
            {
                t->DecreaseStateMessageCount();
                return;
            }
        }
        t->StoreMethodInformation(&Proc_5E3210, 0, &Proc_5CA6E0, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DCB20: params[0x234] send -2 (0x869E60); if
    // [thread+0x3C]==0, StoreMethodInformation(Proc_5CA6E0, -1,
    // &Proc_5DC360, node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x534, handler
    // Proc_5CA6E0).
    static void State_5DCB20(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DCB20\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        SendScript(ParamNode(node, 0x234), -2, nullptr);
        if (!t->HasSavedCallStack())
        t->StoreMethodInformation(&Proc_5CA6E0, -1, &Proc_5DC360, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D1DB0: local slot 0 (float at CurrentLocalOffset) +=
    // CurrentScriptNode params[0x148] (float); clear Sleeping, set
    // [thread+0x30]=-1; then DecreaseStateMessageCount (method id
    // 0x534, handler Proc_5D6B70).
    static void State_5D1DB0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D1DB0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        int& slot = t->CurrentLocalSlot(0);
        float& slotF = *reinterpret_cast<float*>(&slot);
        if (node && node->m_Parameters)
        {
            const uint32_t bits = node->m_Parameters[0x148 / 4];
            slotF += *reinterpret_cast<const float*>(&bits);
        }
        t->ClearSleepingAndFrameWait();
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CCC30: if params[0x1E8] node != 0, params[0x238] node
    // send -13 (0x869E60 thunk -> _48A7E0(node, -13, nullptr)); then
    // DecreaseStateMessageCount (method id 0x57D, handler Proc_5DC360).
    static void State_5CCC30(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CCC30\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (ParamNode(node, 0x1e8))
            SendScript(ParamNode(node, 0x238), -13, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CB020: slot0 = params[0x238] params[0x20] (node);
    // if params[0xF8]==1 or slot0==0 skip. Poll property 0x291
    // (0x86A6A0) on slot0 node: 0 -> marker 0x36 +
    // params[0xFC]=1000.0f ([0x9B3954]); 1/2/3 -> poll
    // 0xF5D/0xC7C/0xA2C, marker 0x36, params[0xFC]=that float;
    // other -> nothing; then DecreaseStateMessageCount
    // (method id 0x584, handler Proc_5E3210).
    static void State_5CB020(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CB020\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const target = (Node*)(uintptr_t)ParamWord(ParamNode(node, 0x238), 0x20);
        t->CurrentLocalSlot(0) = (int)(uintptr_t)target;
        if (node && ParamWord(node, 0xf8) != 1 && target)
        {
            int v = 0;
            target->GetScriptEntityPropertyValue(0x291, (uint8_t*)&v);
            if (v == 0)
            {
                node->_86B4B0(0x36);
                if (node->m_Parameters)
                    *reinterpret_cast<float*>(&node->m_Parameters[0xfc / 4]) = 1000.0f;
            }
            else
            {
                int prop = 0;
                target->GetScriptEntityPropertyValue(0x291, (uint8_t*)&v);
                if (v == 1)
                    prop = 0xf5d;
                else if (v == 2)
                    prop = 0xc7c;
                else
                {
                    target->GetScriptEntityPropertyValue(0x291, (uint8_t*)&v);
                    if (v == 3)
                        prop = 0xa2c;
                }
                if (prop != 0)
                {
                    float fv = 0.0f;
                    target->GetScriptEntityPropertyValue(prop, (uint8_t*)&fv);
                    node->_86B4B0(0x36);
                    if (node->m_Parameters)
                        *reinterpret_cast<float*>(&node->m_Parameters[0xfc / 4]) = fv;
                }
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x465AA0 (callee-free leaf, float arg -> float in ST0;
    // script-local per file convention -- TOD1/Math.h has no sin/cos
    // and BuiltinType::Sin/Cos (@487C10/@487C30) are double libm, not
    // this float polynomial): sinf. sign = (0 <= x) ? 1 : -1 via
    // comiss/jbe (NaN -> 1); ax = fabs(x) (x87); ax > [0x9B6FC0]
    // (210828720.0f) -> return 0.0f. q = trunc(ax * [0xA0ACE8]
    // (1/pi) + [0x9B37C8] (0.5f)) via cvttss2si; q odd flips sign.
    // r = ax - q * [0x9B6F88] (pi); |r| < [0x9B6F9C] (0.0001726...f,
    // lower bound [0x9B6FBC]) -> sign * r. Else sign * r * poly(r^2)
    // with coefficients [0x9B6FB8]/[0x9B6FB4]/[0x9B6FB0]/[0x9B6FAC]/
    // [0x9B33EC] (1.0f) in the order coded.
    static float Helper_465AA0(float x)
    {
        int sign = (x < 0.0f) ? -1 : 1;
        const float ax = (x < 0.0f) ? -x : x;
        if (ax > 210828720.0f)
            return 0.0f;
        const float scaled = ax * 0.31830987334251404f + 0.5f;
        const int q = (scaled == scaled) ? (int)scaled : (-2147483647 - 1);
        if (q & 1)
            sign = -sign;
        const float r = ax - (float)q * 3.1415927410125732f;
        if (r > -0.0001726334885461256f && r < 0.0001726334885461256f)
            return (float)sign * r;
        const float r2 = r * r;
        float p = r2 * 2.6019031338364584e-06f;
        p = p - 0.00019807417993433774f;
        p = p * r2;
        p = p + 0.008333025500178337f;
        p = p * r2;
        p = p - 0.16666656732559204f;
        p = p * r2;
        p = p + 1.0f;
        p = p * r;
        return (float)sign * p;
    }

    // Native 0x4659A0 (callee-free leaf): identical to 0x465AA0 except
    // xmm0 starts as [0xA0ACE0] (pi/2) + x, i.e. cosf(x).
    static float Helper_4659A0(float x)
    {
        return Helper_465AA0(x + 1.5707963705062866f);
    }

    // Native 0x5CFA80-0x5CFE2C (method id 0x587, handler Proc_5D5E00):
    // locals[0..3] = params[0x23C] node params[0xB0..0xBC] (no journal,
    // copied before the gate). If 4.0f ([0x9B355C]) > params[0x234]
    // node params[0x10] (float; comiss/jbe to the Decrease tail, NaN
    // skips): theta = (Rand_number (0x484FA0 on tBuiltin [0xA3B578])
    // - 0.5f ([0x9B37C8])) * pi ([0x9BFB94]) * 1.3f ([0x9B4A84]);
    // slot9 = theta; h = theta * -0.5f ([0x9B3B50]); C = Helper_4659A0(h),
    // S = Helper_465AA0(h); q = params[0x23C] params[0xDC..0xEC];
    // out = q * (0, S, 0, C) component-wise (q0*C - q2*S,
    // q1*C + q3*S, q2*C + q0*S, q3*C - q1*S); params[0x23C] node
    // _86B4B0(0x1E), its params[0xDC..] = out; reload; _86B4B0(0x1B),
    // its params[0xB0..] = reload; reload params[0xDC..]; parent
    // SetWorldOrient(Orientation(reload)) via 0x88E660 wrapper; then
    // DecreaseStateMessageCount. No CurrentScriptNode store.
    static void State_5CFA80(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CFA80\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const dst = ParamNode(node, 0x23c);
        for (int i = 0; i < 4; ++i)
            t->CurrentLocalSlot(i) = (int)ParamWord(dst, 0xb0 + 4 * i);
        if (4.0f > ParamFloat(ParamNode(node, 0x234), 0x10))
        {
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            const float theta = (rf - 0.5f) * 3.1415927f * 1.3f;
            *reinterpret_cast<float*>(&t->CurrentLocalSlot(9)) = theta;
            const float h = theta * -0.5f;
            const float c = Helper_4659A0(h);
            const float s = Helper_465AA0(h);
            float q[4];
            for (int i = 0; i < 4; ++i)
                q[i] = ParamFloat(dst, 0xdc + 4 * i);
            float outF[4] = { q[0] * c - q[2] * s, q[1] * c + q[3] * s,
                              q[2] * c + q[0] * s, q[3] * c - q[1] * s };
            uint32_t out[4];
            for (int i = 0; i < 4; ++i)
                out[i] = *reinterpret_cast<uint32_t*>(&outF[i]);
            if (dst)
            {
                dst->_86B4B0(0x1e);
                if (dst->m_Parameters)
                    for (int i = 0; i < 4; ++i)
                        dst->m_Parameters[(0xdc / 4) + i] = out[i];
                if (dst->m_Parameters)
                    for (int i = 0; i < 4; ++i)
                        out[i] = dst->m_Parameters[(0xdc / 4) + i];
                dst->_86B4B0(0x1b);
                if (dst->m_Parameters)
                    for (int i = 0; i < 4; ++i)
                        dst->m_Parameters[(0xb0 / 4) + i] = out[i];
                if (dst->m_Parameters)
                    for (int i = 0; i < 4; ++i)
                        out[i] = dst->m_Parameters[(0xdc / 4) + i];
            }
            Node* const parent = node ? node->m_Parent : nullptr;
            if (parent)
            {
                float f[4];
                for (int i = 0; i < 4; ++i)
                    f[i] = *reinterpret_cast<float*>(&out[i]);
                Orientation orient(f[0], f[1], f[2], f[3]);
                parent->SetWorldOrient(orient);
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D0350-0x5D06FD (method id 0x587, handler Proc_5CFF40):
    // identical to State_5CFA80 except the opening copy targets
    // locals[1..4] (lea slot1) instead of locals[0..3]; slot9,
    // markers, gate and quaternion tail are unchanged. No
    // CurrentScriptNode store.
    static void State_5D0350(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D0350\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const dst = ParamNode(node, 0x23c);
        for (int i = 0; i < 4; ++i)
            t->CurrentLocalSlot(1 + i) = (int)ParamWord(dst, 0xb0 + 4 * i);
        if (4.0f > ParamFloat(ParamNode(node, 0x234), 0x10))
        {
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            const float theta = (rf - 0.5f) * 3.1415927f * 1.3f;
            *reinterpret_cast<float*>(&t->CurrentLocalSlot(9)) = theta;
            const float h = theta * -0.5f;
            const float c = Helper_4659A0(h);
            const float s = Helper_465AA0(h);
            float q[4];
            for (int i = 0; i < 4; ++i)
                q[i] = ParamFloat(dst, 0xdc + 4 * i);
            float outF[4] = { q[0] * c - q[2] * s, q[1] * c + q[3] * s,
                              q[2] * c + q[0] * s, q[3] * c - q[1] * s };
            uint32_t out[4];
            for (int i = 0; i < 4; ++i)
                out[i] = *reinterpret_cast<uint32_t*>(&outF[i]);
            if (dst)
            {
                dst->_86B4B0(0x1e);
                if (dst->m_Parameters)
                    for (int i = 0; i < 4; ++i)
                        dst->m_Parameters[(0xdc / 4) + i] = out[i];
                if (dst->m_Parameters)
                    for (int i = 0; i < 4; ++i)
                        out[i] = dst->m_Parameters[(0xdc / 4) + i];
                dst->_86B4B0(0x1b);
                if (dst->m_Parameters)
                    for (int i = 0; i < 4; ++i)
                        dst->m_Parameters[(0xb0 / 4) + i] = out[i];
                if (dst->m_Parameters)
                    for (int i = 0; i < 4; ++i)
                        out[i] = dst->m_Parameters[(0xdc / 4) + i];
            }
            Node* const parent = node ? node->m_Parent : nullptr;
            if (parent)
            {
                float f[4];
                for (int i = 0; i < 4; ++i)
                    f[i] = *reinterpret_cast<float*>(&out[i]);
                Orientation orient(f[0], f[1], f[2], f[3]);
                parent->SetWorldOrient(orient);
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CFE30: v=local slots 0..3; params[0x23C] node
    // _86B4B0(0x1E), its params[0xDC..0xEC]=v; reload;
    // _86B4B0(0x1B), params[0xB0..0xBC]=v; reload; parent
    // SetWorldOrient(Orientation(v)) via 0x88E660 wrapper;
    // then DecreaseStateMessageCount (method id 0x589,
    // handler Proc_5D5E00).
    static void State_5CFE30(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CFE30\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const dst = ParamNode(node, 0x23c);
        uint32_t v[4];
        for (int i = 0; i < 4; ++i)
            v[i] = (uint32_t)t->CurrentLocalSlot(i);
        if (dst)
        {
            dst->_86B4B0(0x1e);
            if (dst->m_Parameters)
                for (int i = 0; i < 4; ++i)
                    dst->m_Parameters[(0xdc / 4) + i] = v[i];
            if (dst->m_Parameters)
                for (int i = 0; i < 4; ++i)
                    v[i] = dst->m_Parameters[(0xdc / 4) + i];
            dst->_86B4B0(0x1b);
            if (dst->m_Parameters)
                for (int i = 0; i < 4; ++i)
                    dst->m_Parameters[(0xb0 / 4) + i] = v[i];
            if (dst->m_Parameters)
                for (int i = 0; i < 4; ++i)
                    v[i] = dst->m_Parameters[(0xdc / 4) + i];
        }
        Node* const parent = node ? node->m_Parent : nullptr;
        if (parent)
        {
            float f[4];
            for (int i = 0; i < 4; ++i)
                f[i] = *reinterpret_cast<float*>(&v[i]);
            Orientation orient(f[0], f[1], f[2], f[3]);
            parent->SetWorldOrient(orient);
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DE360: v=local slots 1..4; params[0x23C] node
    // _86B4B0(0x1E) -> params[0xDC..]=v; _86B4B0(0x1B) ->
    // params[0xB0..]=v; parent SetWorldOrient(Orientation(v))
    // via 0x88E660; if [thread+0x3C]==0, saved =
    // params[0xD8]==2 ? Proc_5CA840 : Proc_5DCBD0,
    // StoreMethodInformation(Proc_5CFF40, -1, saved, node,
    // nullptr) via 0x48CDF0; then DecreaseStateMessageCount
    // (method id 0x589, handler Proc_5CFF40).
    static void State_5DE360(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DE360\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const dst = ParamNode(node, 0x23c);
        uint32_t v[4];
        for (int i = 0; i < 4; ++i)
            v[i] = (uint32_t)t->CurrentLocalSlot(1 + i);
        if (dst)
        {
            dst->_86B4B0(0x1e);
            if (dst->m_Parameters)
                for (int i = 0; i < 4; ++i)
                    dst->m_Parameters[(0xdc / 4) + i] = v[i];
            if (dst->m_Parameters)
                for (int i = 0; i < 4; ++i)
                    v[i] = dst->m_Parameters[(0xdc / 4) + i];
            dst->_86B4B0(0x1b);
            if (dst->m_Parameters)
                for (int i = 0; i < 4; ++i)
                    dst->m_Parameters[(0xb0 / 4) + i] = v[i];
            if (dst->m_Parameters)
                for (int i = 0; i < 4; ++i)
                    v[i] = dst->m_Parameters[(0xdc / 4) + i];
        }
        Node* const parent = node ? node->m_Parent : nullptr;
        if (parent)
        {
            float f[4];
            for (int i = 0; i < 4; ++i)
                f[i] = *reinterpret_cast<float*>(&v[i]);
            Orientation orient(f[0], f[1], f[2], f[3]);
            parent->SetWorldOrient(orient);
        }
        if (!t->HasSavedCallStack() && node)
        {
            void (*savedProc)(ScriptThread*) =
                (ParamWord(node, 0xd8) == 2) ? &Proc_5CA840 : &Proc_5DCBD0;
        t->StoreMethodInformation(&Proc_5CFF40, -1, savedProc, node, nullptr);
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D0730: slot0=1; if params[0x234] params[8] !=
    // CommonScriptNode params[0x84] skip. rf=Rand_number
    // (0x484FA0 on tBuiltin [0xA3B578]); if 0.1f ([0x9B38F4])
    // <= rf skip. kind=params[0xD4]; if kind in {4,0xB,0x16,
    // 0x1C,0x1D}: slot10=2, Decrease, return. Else Cache
    // _86B4B0(0x100); count = Cache params[0x480] list byte
    // count ([list+8] / list(entity) Size [0xA3B8A8]+0x24);
    // slot11=count; if count<=0 skip. ri=Rand_integer
    // (0x484F80); slot12=ri; if ri>=0: target=Cache
    // params[0x254] params[0x3C] node; Cache _86B4B0(0x100);
    // elem=list[ri] via [[list+4]+4 + ri*elemSize]; buf=
    // {elem, parent}; send -15 (0x869E60). Then
    // DecreaseStateMessageCount (method id 0x58B, handler
    // Proc_5CFF40).
    static void State_5D0730(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D0730\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        t->CurrentLocalSlot(0) = 1;
        Node* const src = ParamNode(node, 0x234);
        if (ParamWord(src, 0x8) == ParamWord(CommonScriptNode, 0x84))
        {
            float rf = 0.0f;
            if (tBuiltin)
                tBuiltin->Rand_number(&rf);
            if (0.1f > rf)
            {
                const uint32_t kind = ParamWord(node, 0xd4);
                if (kind == 4 || kind == 0xb || kind == 0x16 || kind == 0x1c || kind == 0x1d)
                {
                    t->CurrentLocalSlot(10) = 2;
                }
                else
                {
                    Node* const cache = CacheScriptNode;
                    if (cache)
                        cache->_86B4B0(0x100);
                    const uint32_t listWord = ParamWord(cache, 0x480);
                    DataType* const listType = (DataType*)GlobalScriptsArray[65];
                    const int elemSize = listType ? (int)listType->Size : 0;
                    int count = 0;
                    if (listWord && elemSize > 0)
                        count = (listWord >= 0x1000000 && elemSize > 0) ? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size() / ((size_t)elemSize * 4)) : 0;
                    t->CurrentLocalSlot(11) = count;
                    if (count > 0)
                    {
                        int ri = 0;
                        if (tBuiltin)
                            tBuiltin->Rand_integer(&ri);
                        t->CurrentLocalSlot(12) = ri;
                        if (ri >= 0)
                        {
                            Node* const tgt = ParamNode(CacheParamNode(0x254), 0x3c);
                            if (cache)
                                cache->_86B4B0(0x100);
                            uint32_t elem = 0;
                            if (listWord && elemSize > 0)
                            {
                                const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
                                if (data)
                                    elem = *(const uint32_t*)((const char*)data + elemSize * ri);
                            }
                            uint32_t buf[2] = { elem, (uint32_t)(uintptr_t)(node ? node->m_Parent : nullptr) };
                            SendScript(tgt, -15, buf);
                        }
                    }
                }
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CB130: node->_86B4B0(0x6F); params[0x210]=*args,
    // then DecreaseStateMessageCount (method id 0x5A6,
    // handler Proc_5E3210).
    static void State_5CB130(ScriptThread* t, void* args)
    {
        Trace("[character_sentry_ai] state 0x5CB130\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
        {
            node->_86B4B0(0x6f);
            if (node->m_Parameters)
                node->m_Parameters[0x210 / 4] = ArgWord(args);
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D02C0: params[0x22C] TriggerGlobalScript(0x93);
    // if [thread+0x3C]==0, params[0x230] send -5 (0x869E60);
    // if still none: params[0x230] _86B4B0(0x1A), params[0xA8]=0,
    // _86B4B0(0x19), params[0xA4]=0; then
    // DecreaseStateMessageCount (method id 0x5AE, handler
    // Proc_5CFF40).
    static void State_5D02C0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D02C0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const target = ParamNode(node, 0x22c);
        if (target)
            target->TriggerGlobalScript(0x93, nullptr);
        if (!t->HasSavedCallStack())
        {
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!t->HasSavedCallStack())
            {
                Node* const dst = ParamNode(node, 0x230);
                if (dst)
                {
                    dst->_86B4B0(0x1a);
                    if (dst->m_Parameters)
                        dst->m_Parameters[0xa8 / 4] = 0;
                    dst->_86B4B0(0x19);
                    if (dst->m_Parameters)
                        dst->m_Parameters[0xa4 / 4] = 0;
                }
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E33D0: StoreMethodInformation(Proc_5E3210, 0, &Proc_5CA6E0,
    // CurrentScriptNode, nullptr) via 0x48CE10 (phase 0 wrapper; the
    // [0xA3B7BC] dummy is passed null), then DecreaseStateMessageCount
    // (method id 0x5B2, handler Proc_5E3210).
    static void State_5E33D0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E33D0\n");
        t->StoreMethodInformation(&Proc_5E3210, 0, &Proc_5CA6E0,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DF510: if parent params[0x18]==0xD skip all;
    // params[0x238] send -2 (0x869E60); if [thread+0x3C]==0,
    // params[0x234] send -21; if still none,
    // StoreMethodInformation(Proc_5DE530, -1, &Proc_5DC360,
    // node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x5DA, handler
    // Proc_5DE530).
    static void State_5DF510(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DF510\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node && ParentParamWord(node, 0x18) != 0xd)
        {
            SendScript(ParamNode(node, 0x238), -2, nullptr);
            if (!t->HasSavedCallStack())
            {
                SendScript(ParamNode(node, 0x234), -21, nullptr);
                if (!t->HasSavedCallStack())
        t->StoreMethodInformation(&Proc_5DE530, -1, &Proc_5DC360, node, nullptr);
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E6AE0: if parent params[0x14] != 8 (ParentParamWord(node, 0x14) != 8),
    // StoreMethodInformation(Proc_5DC360, -1, &Proc_5DE530,
    // CurrentScriptNode, nullptr) via 0x48CDF0 ([node+0x40] is
    // m_Parent); then DecreaseStateMessageCount (method id
    // 0x5DE, handler Proc_5DC360).
    static void State_5E6AE0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E6AE0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node && ParentParamWord(node, 0x14) != 8)
        t->StoreMethodInformation(&Proc_5DC360, -1, &Proc_5DE530, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DC2B0: StoreMethodInformation(Proc_5D8E20, -1,
    // &Proc_5D8E20, CurrentScriptNode, nullptr) via 0x48CDF0
    // (method id 0x5E1, handler Proc_5D8E20).
    static void State_5DC2B0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DC2B0\n");
        t->StoreMethodInformation(&Proc_5D8E20, -1, &Proc_5D8E20, ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x62E140-0x62E176 (script-local helper, (thread,
    // targetSlot) cdecl; thread arg unused): node =
    // CurrentScriptNode ([0xA3B75C]); target = *targetSlot (Node*).
    // If target == node params[0x84] return; if node params[0x88]
    // !=0 return; if target==0 return. Else target
    // SetFlags((flags & 0xFFE)|1) via the 0x500BE0 thunk
    // (mov eax,[ecx]; jmp [eax+0x10] -- Node vtable slot 4,
    // SetFlags @88EC20; the +0x28 word read is m_Flags). Pair of
    // the @62E115 helper in init_cache.h (VmCall44F946, clears
    // Disable via flags & 0xFFE through the same thunk); this one
    // sets Disable (bit 0) and adds the params[0x84] equality bail.
    static void Helper_62E140(ScriptThread*, int* targetSlot)
    {
        Trace("[character_sentry_ai] helper 0x62E140\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (!node || !node->m_Parameters)
            return;
        Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
        if ((uint32_t)(uintptr_t)target == ParamWord(node, 0x84))
            return;
        if (ParamWord(node, 0x88) != 0)
            return;
        if (!target)
            return;
        target->SetFlags((int)((target->m_Flags.m_Flags & 0xffe) | 1));
    }

    // Shared body of State_5E63E0/State_5E5D80 (native 0x5E63E0 /
    // 0x5E5D80, method id 0x5E2; identical except the thread-local
    // base: L0 at slots 7..9 vs 0..2): dst=params[0x23C] node;
    // v38=dst params[0x38] node; v38==0 -> Decrease tail.
    // flags=[v38+0x28]&0xFFF (m_Flags); bit1 (Dynamic) set ->
    // StoreMethodInformation(proc, -1, handler, node, nullptr)
    // via 0x48CDF0; Decrease. L0=slots[base..base+2] =
    // dst params[0x3C..0x44]. wp=worldpos(parent params[0x50]
    // node) (0x88CA80). L1=slots[base+3..base+5] =
    // wp + (0,1,0) ([0x9B70B4..BC]) * 0.3f ([0x9B74EC]);
    // gate [thread+0x3C] -> Decrease. slot[base+1]=slot[base+4]
    // (L0y=L1y); obj=dst params[0x1F0] node: float[obj+0xF0]=0.0f
    // (raw derived-object field, port-side guard); gate.
    // D=slots[base+6..base+8] = L0-L1 (component-wise; L0y was
    // overwritten above). buf (stack, callee-filled word0):
    // {0.0f-bits,-1,L1[0..2],D*1.5f ([0x9B74F4])+L1}; obj
    // _86A250(0x47,buf) (Node method @86A250, unchecked
    // ScriptsList index dispatch -- see Node.h). buf0==0 ->
    // tail StoreMethodInformation(proc,-1,handler,...), Decrease.
    // float[obj+0x8C]!=0.0f (ucomiss/lahf idiom, NaN counts as
    // !=) -> StoreMethodInformation(proc,0,&Proc_5D8B80,node,
    // nullptr) via 0x48CE10; Decrease. slot[base+9]=1.
    // p24node=parent params[0x24] node: if !=0, poll 0x289
    // (0x86A6A0) on it; ==1 -> slot[base+9]=0,
    // CurrentScriptNode=CommonScriptNode ([0xA3B590]),
    // Helper_62E140(t,&p24word), gate -> Decrease. slot==0 ->
    // Decrease, else tail StoreMethodInformation(proc,-1,
    // handler,node,nullptr) via 0x48CDF0; Decrease.
    // CurrentScriptNode is left as CommonScriptNode after the
    // helper call, as native (no restore in either epilogue).
    static void State_5E5D80Impl(ScriptThread* t, int base,
                                 void (*proc)(ScriptThread*),
                                 void (*handler)(ScriptThread*))
    {
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const dst = ParamNode(node, 0x23c);
        Node* const v38 = ParamNode(dst, 0x38);
        if (!v38)
        {
            t->DecreaseStateMessageCount();
            return;
        }
        if ((v38->m_Flags.m_Flags & 0xfff) & 0x2)
        {
            t->StoreMethodInformation(proc, -1, handler, node, nullptr);
            t->DecreaseStateMessageCount();
            return;
        }
        for (int i = 0; i < 3; ++i)
            t->CurrentLocalSlot(base + i) = (int)ParamWord(dst, 0x3c + 4 * i);
        Node* const parent = node ? node->m_Parent : nullptr;
        uint32_t wpBits[3] = { 0, 0, 0 };
        WorldPos3(ParamNode(parent, 0x50), wpBits);
        float l1[3];
        for (int i = 0; i < 3; ++i)
        {
            const float unit = (i == 1) ? 1.0f : 0.0f;
            float v = *reinterpret_cast<float*>(&wpBits[i]) + unit * 0.3f;
            l1[i] = v;
            *reinterpret_cast<float*>(&t->CurrentLocalSlot(base + 3 + i)) = v;
        }
        if (t->HasSavedCallStack())
        {
            t->DecreaseStateMessageCount();
            return;
        }
        t->CurrentLocalSlot(base + 1) = t->CurrentLocalSlot(base + 4);
        Node* const obj = ParamNode(dst, 0x1f0);
        if (obj)
            *reinterpret_cast<float*>((char*)obj + 0xf0) = 0.0f;
        if (t->HasSavedCallStack())
        {
            t->DecreaseStateMessageCount();
            return;
        }
        auto slotFloat = [&](int i) -> float {
            const uint32_t bits = (uint32_t)t->CurrentLocalSlot(i);
            return *reinterpret_cast<const float*>(&bits);
        };
        auto setSlotFloat = [&](int i, float v) {
            t->CurrentLocalSlot(i) = (int)*reinterpret_cast<uint32_t*>(&v);
        };
        float diff[3];
        for (int i = 0; i < 3; ++i)
        {
            diff[i] = slotFloat(base + i) - l1[i];
            setSlotFloat(base + 6 + i, diff[i]);
        }
        uint32_t buf[8];
        buf[0] = 0;
        buf[1] = 0xffffffff;
        for (int i = 0; i < 3; ++i)
            buf[2 + i] = (uint32_t)t->CurrentLocalSlot(base + 3 + i);
        for (int i = 0; i < 3; ++i)
        {
            float v = diff[i] * 1.5f + l1[i];
            buf[5 + i] = *reinterpret_cast<uint32_t*>(&v);
        }
        if (obj)
            obj->_86A250(0x47, buf);
        if (buf[0] == 0)
        {
            t->StoreMethodInformation(proc, -1, handler, node, nullptr);
            t->DecreaseStateMessageCount();
            return;
        }
        const float field8c = obj ? *reinterpret_cast<const float*>((const char*)obj + 0x8c) : 0.0f;
        if (field8c != 0.0f)
        {
            t->StoreMethodInformation(proc, 0, &Proc_5D8B80, node, nullptr);
            t->DecreaseStateMessageCount();
            return;
        }
        t->CurrentLocalSlot(base + 9) = 1;
        Node* const p24 = ParamNode(parent, 0x24);
        if (p24)
        {
            int poll = 0;
            if (p24->m_ScriptEntity)
                p24->GetScriptEntityPropertyValue(0x289, (uint8_t*)&poll);
            if (poll == 1)
            {
                t->CurrentLocalSlot(base + 9) = 0;
                int targetWord = (int)(uintptr_t)p24;
                ScriptThread::CurrentScriptNode = CommonScriptNode;
                Helper_62E140(t, &targetWord);
                if (t->HasSavedCallStack())
                {
                    t->DecreaseStateMessageCount();
                    return;
                }
            }
        }
        if (t->CurrentLocalSlot(base + 9) == 0)
        {
            t->DecreaseStateMessageCount();
            return;
        }
        t->StoreMethodInformation(proc, -1, handler, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E63E0-0x5E6A4E (method id 0x5E2, handler
    // Proc_5D8E20): State_5E5D80Impl with L0 at slots 7..9,
    // proc=Proc_5D8E20, tail handler=Proc_5E5B70.
    static void State_5E63E0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E63E0\n");
        State_5E5D80Impl(t, 7, &Proc_5D8E20, &Proc_5E5B70);
    }

    // Native 0x5E5D80-0x5E63DC (method id 0x5E2, handler
    // Proc_5E5B70): State_5E5D80Impl with L0 at slots 0..2,
    // proc=handler=Proc_5E5B70.
    static void State_5E5D80(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E5D80\n");
        State_5E5D80Impl(t, 0, &Proc_5E5B70, &Proc_5E5B70);
    }

    // Native 0x5CCB10: local slot 1 = 0.0f; params[0x230] send -5
    // (0x869E60); if [thread+0x3C]==0: params[0x230] markers
    // 0x1A/0x19/0x1C/0x1D with params[0xA8/A4/B8/BC]=0, send -69;
    // if still none local slot 0 = 0; then
    // DecreaseStateMessageCount (method id 0x5E2, handler
    // Proc_5CB960).
    static void State_5CCB10(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CCB10\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        t->CurrentLocalSlot(1) = 0;
        SendScript(ParamNode(node, 0x230), -5, nullptr);
        if (!t->HasSavedCallStack())
        {
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                const int marks[4] = { 0x1a, 0x19, 0x1c, 0x1d };
                const int offs[4] = { 0xa8, 0xa4, 0xb8, 0xbc };
                for (int i = 0; i < 4; ++i)
                {
                    dst->_86B4B0(marks[i]);
                    if (dst->m_Parameters)
                        dst->m_Parameters[offs[i] / 4] = 0;
                }
            }
            SendScript(ParamNode(node, 0x230), -69, nullptr);
            if (!t->HasSavedCallStack())
                t->CurrentLocalSlot(0) = 0;
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CDC60: slot0++; if slot0<=1 and params[0x23C]
    // params[0x98] (float) != 0.0f ([0x9B3490], ucomiss/lahf
    // equality idiom; NaN counts as !=) and params[0x284]!=0:
    // params[0x23C] _86B4B0(0x18), params[0x9C]=1, slot1=
    // 0.15f, Decrease, return. Else: params[0x22C] trigger
    // 0x93 (0x86A340); if [thread+0x3C]==0, params[0x230] send
    // -5; if still none: params[0x23C] _86B4B0(0x18),
    // params[0x9C]=0, _86B4B0(0x59), params[0x284]=1, slot2=1.0f;
    // then DecreaseStateMessageCount (method id 0x5E2,
    // handler Proc_5CD150).
    static void State_5CDC60(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CDC60\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        const int count = t->CurrentLocalSlot(0) + 1;
        t->CurrentLocalSlot(0) = count;
        Node* const dst = ParamNode(node, 0x23c);
        if (count <= 1 && dst && ParamFloat(dst, 0x98) != 0.0f &&
            ParamWord(dst, 0x284) != 0)
        {
            dst->_86B4B0(0x18);
            if (dst->m_Parameters)
                dst->m_Parameters[0x9c / 4] = 1;
            *reinterpret_cast<float*>(&t->CurrentLocalSlot(1)) = 0.15f;
            t->DecreaseStateMessageCount();
            return;
        }
        Node* const trigTarget = ParamNode(node, 0x22c);
        if (trigTarget)
            trigTarget->TriggerGlobalScript(0x93, nullptr);
        if (!t->HasSavedCallStack())
        {
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!t->HasSavedCallStack() && dst)
            {
                dst->_86B4B0(0x18);
                if (dst->m_Parameters)
                    dst->m_Parameters[0x9c / 4] = 0;
                dst->_86B4B0(0x59);
                if (dst->m_Parameters)
                    dst->m_Parameters[0x284 / 4] = 1;
                *reinterpret_cast<float*>(&t->CurrentLocalSlot(2)) = 1.0f;
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CF5D0: slot0++; if slot0<=1 and params[0x23C]
    // params[0x98] (float) != 0.0f ([0x9B3490], ucomiss/lahf
    // equality idiom; NaN counts as !=) and params[0x284]!=0:
    // params[0x23C] _86B4B0(0x18), params[0x9C]=1, slot1=
    // 0.2f, Decrease, return. Else: params[0x22C] trigger
    // 0x93 (0x86A340); if [thread+0x3C]==0, params[0x230] send
    // -5; if still none: params[0x23C] _86B4B0(0x18),
    // params[0x9C]=0, _86B4B0(0x59), params[0x284]=1, slot2=2.0f;
    // then DecreaseStateMessageCount (method id 0x5E2,
    // handler Proc_5CDE40).
    static void State_5CF5D0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CF5D0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        const int count = t->CurrentLocalSlot(0) + 1;
        t->CurrentLocalSlot(0) = count;
        Node* const dst = ParamNode(node, 0x23c);
        if (count <= 1 && dst && ParamFloat(dst, 0x98) != 0.0f &&
            ParamWord(dst, 0x284) != 0)
        {
            dst->_86B4B0(0x18);
            if (dst->m_Parameters)
                dst->m_Parameters[0x9c / 4] = 1;
            *reinterpret_cast<float*>(&t->CurrentLocalSlot(1)) = 0.2f;
            t->DecreaseStateMessageCount();
            return;
        }
        Node* const trigTarget = ParamNode(node, 0x22c);
        if (trigTarget)
            trigTarget->TriggerGlobalScript(0x93, nullptr);
        if (!t->HasSavedCallStack())
        {
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!t->HasSavedCallStack() && dst)
            {
                dst->_86B4B0(0x18);
                if (dst->m_Parameters)
                    dst->m_Parameters[0x9c / 4] = 0;
                dst->_86B4B0(0x59);
                if (dst->m_Parameters)
                    dst->m_Parameters[0x284 / 4] = 1;
                *reinterpret_cast<float*>(&t->CurrentLocalSlot(2)) = 2.0f;
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DD5F0-0x5DD865 (method id 0x5E2, handler
    // Proc_5DCBD0): f=params[0xFC] (float); if f*f >
    // params[0x234]-node params[0x10] (float, comiss/jbe):
    // params[0x22C] TriggerGlobalScript(0x93) (0x86A340); if
    // [thread+0x3C]==0, params[0x230] send -5 (0x869E60); if still
    // none, StoreMethodInformation(Proc_5DCBD0, -1, saved, node,
    // nullptr) via 0x48CDF0 with saved = params[0xAC]==0 ?
    // Proc_5D5E00 : Proc_5CFF40; bail to the tail if the store set
    // [thread+0x3C]. Then (slot2 incremented in both sub-branches):
    // if parent params[0x18]==0xD: slot2<=1 and params[0x23C]node
    // params[0x98] (float) != 0.0f ([0x9B3490] ucomiss/lahf idiom;
    // NaN counts as !=) and params[0x284]!=0: marker 0x18,
    // params[0x9C]=1; else marker 0x59, params[0x284]=1, send -40
    // to params[0x230]. Else: same slot2/float/0x284 test: true ->
    // marker 0x18, params[0x9C]=1, slot5=0; false -> trigger 0x93,
    // gated send -5, then marker 0x18/params[0x9C]=0, marker
    // 0x59/params[0x284]=1, StoreMethodInformation(Proc_5DCBD0,
    // -1, nullptr, node, nullptr). Then DecreaseStateMessageCount.
    // No CurrentScriptNode store.
    static void State_5DD5F0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DD5F0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        const float f = ParamFloat(node, 0xfc);
        if (f * f > ParamFloat(ParamNode(node, 0x234), 0x10))
        {
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            void (*savedProc)(ScriptThread*) =
                (node && ParamWord(node, 0xac) == 0) ? &Proc_5D5E00 : &Proc_5CFF40;
            t->StoreMethodInformation(&Proc_5DCBD0, -1, savedProc, node, nullptr);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
        }
        Node* const dst = ParamNode(node, 0x23c);
        const int count = t->CurrentLocalSlot(2) + 1;
        t->CurrentLocalSlot(2) = count;
        const bool dstReady = count <= 1 && dst && ParamFloat(dst, 0x98) != 0.0f &&
                              ParamWord(dst, 0x284) != 0;
        if (node && ParentParamWord(node, 0x18) == 0xd)
        {
            if (dstReady)
            {
                dst->_86B4B0(0x18);
                if (dst->m_Parameters)
                    dst->m_Parameters[0x9c / 4] = 1;
            }
            else
            {
                if (dst)
                {
                    dst->_86B4B0(0x59);
                    if (dst->m_Parameters)
                        dst->m_Parameters[0x284 / 4] = 1;
                }
                SendScript(ParamNode(node, 0x230), -40, nullptr);
            }
        }
        else if (dstReady)
        {
            dst->_86B4B0(0x18);
            if (dst->m_Parameters)
                dst->m_Parameters[0x9c / 4] = 1;
            t->CurrentLocalSlot(5) = 0;
        }
        else
        {
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            if (dst)
            {
                dst->_86B4B0(0x18);
                if (dst->m_Parameters)
                    dst->m_Parameters[0x9c / 4] = 0;
                dst->_86B4B0(0x59);
                if (dst->m_Parameters)
                    dst->m_Parameters[0x284 / 4] = 1;
            }
            t->StoreMethodInformation(&Proc_5DCBD0, -1, nullptr, node, nullptr);
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DE0F0: params[0x22C] TriggerGlobalScript(0x93);
    // if [thread+0x3C]==0, params[0x230] send -5 (0x869E60);
    // if still none: saved = params[0xAC]==0 ? Proc_5D5E00 :
    // Proc_5CFF40; StoreMethodInformation(Proc_5DDA80, -1, saved,
    // node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x5E2, handler
    // Proc_5DDA80).
    static void State_5DE0F0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DE0F0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const target = ParamNode(node, 0x22c);
        if (target)
            target->TriggerGlobalScript(0x93, nullptr);
        if (!t->HasSavedCallStack())
        {
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!t->HasSavedCallStack())
            {
                void (*savedProc)(ScriptThread*) =
                    (node && ParamWord(node, 0xac) == 0) ? &Proc_5D5E00 : &Proc_5CFF40;
        t->StoreMethodInformation(&Proc_5DDA80, -1, savedProc, node, nullptr);
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5C9740: params[0x22C] node TriggerGlobalScript(0x93,
    // nullptr) (0x86A340); if [thread+0x3C]==0, params[0x230]
    // send -5 (0x869E60); then DecreaseStateMessageCount
    // (method id 0x5E2, handler Proc_5CA840).
    static void State_5C9740(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5C9740\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const target = ParamNode(node, 0x22c);
        if (target)
            target->TriggerGlobalScript(0x93, nullptr);
        if (!t->HasSavedCallStack())
            SendScript(ParamNode(node, 0x230), -5, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CF8F0: params[0x22C] TriggerGlobalScript(0x93);
    // if [thread+0x3C]==0, params[0x230] send -5 (0x869E60);
    // if still none: 6x { node _86B4B0(0x72); PerformOperation
    // (type [0xA3BB04]=GlobalScriptsArray[216] list(integer),
    // vtable+0x44) -- op 3 with {params[0x21C]}, then op 9
    // with {0, params[0x21C]} five times }; then
    // DecreaseStateMessageCount (method id 0x5E2, handler
    // Proc_5D5E00).
    static void State_5CF8F0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CF8F0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const target = ParamNode(node, 0x22c);
        if (target)
            target->TriggerGlobalScript(0x93, nullptr);
        if (!t->HasSavedCallStack())
        {
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!t->HasSavedCallStack())
            {
                DataType* const listType = (DataType*)GlobalScriptsArray[216];
                if (node && node->m_Parameters)
                {
                    //  Repo ListType::PerformOperation dereferences
                    //  p[0]/p[1] (native uses the handle word
                    //  directly), so pass the address of the
                    //  params+0x21C handle word, as in the other
                    //  script ports -- not the handle word itself.
                    uint32_t* const handle = &node->m_Parameters[0x21c / sizeof(uint32_t)];
                    int* pp1[1] = { (int*)handle };
                    node->_86B4B0(0x72);
                    if (listType && *handle)
                        listType->PerformOperation(3, pp1);
                    for (int i = 0; i < 5; ++i)
                    {
                        int* pp2[2] = { nullptr, (int*)handle };
                        node->_86B4B0(0x72);
                        if (listType && *handle)
                            listType->PerformOperation(9, pp2);
                    }
                }
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D10F0: params[0x230] node send -5 (0x869E60 thunk
    // -> Scriptbaked::_48A7E0(node, -5, nullptr)), then
    // DecreaseStateMessageCount (method id 0x5E2, handler Proc_5D0890).
    static void State_5D10F0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D10F0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        SendScript(ParamNode(node, 0x230), -5, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DE4A0: params[0x230] send -5 (0x869E60); if
    // [thread+0x3C]==0, params[0x240] send -22; if still none:
    // node _86B4B0(0x7E), params[0x24C]=1, _86B4B0(0x64),
    // params[0x1DC]=1, StoreMethodInformation(Proc_5D1170, -1,
    // &Proc_5DC360, node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x5E2, handler
    // Proc_5D1170).
    static void State_5DE4A0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DE4A0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        SendScript(ParamNode(node, 0x230), -5, nullptr);
        if (!t->HasSavedCallStack())
        {
            SendScript(ParamNode(node, 0x240), -22, nullptr);
            if (!t->HasSavedCallStack())
            {
                if (node)
                {
                    node->_86B4B0(0x7e);
                    if (node->m_Parameters)
                        node->m_Parameters[0x24c / 4] = 1;
                    node->_86B4B0(0x64);
                    if (node->m_Parameters)
                        node->m_Parameters[0x1dc / 4] = 1;
                }
        t->StoreMethodInformation(&Proc_5D1170, -1, &Proc_5DC360, node, nullptr);
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E75A0: slot1 = params[0x24C]; if slot1!=0 skip
    // the trigger/send/store block. Else: params[0x22C]
    // TriggerGlobalScript(0x93, nullptr) (args is the reused
    // push 0), gated sends -5 (params[0x230]) and -22
    // (params[0x240]), each aborted by a [thread+0x3C] gate,
    // then StoreMethodInformation(Proc_5E6E30, -1,
    // &Proc_5DC360, node, nullptr) via 0x48CDF0. Then:
    // if slot1==3 and slot0 (float)==0.0f (ucomiss/lahf/jp
    // parity idiom: jp taken iff not equal): slot0=0.2f
    // ([0x9B3B90]), send -3, gated send -4, wake, Decrease.
    // Else if slot1==3 (slot0 != 0 or NaN): gated send -5,
    // gated send -22, marker 0x64, params[0x1DC]=1, same
    // Store. Else (slot1!=3): trigger 0x93, gated sends -5,
    // -22, marker 0x64, params[0x1DC]=1, same Store. Then
    // DecreaseStateMessageCount (method id 0x5E2, handler
    // Proc_5E6E30). Saved-callstack gates checked after each send.
    static void State_5E75A0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E75A0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        const uint32_t slot1v = ParamWord(node, 0x24c);
        t->CurrentLocalSlot(1) = (int)slot1v;
        if (slot1v == 0)
        {
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            SendScript(ParamNode(node, 0x240), -22, nullptr);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
        t->StoreMethodInformation(&Proc_5E6E30, -1, &Proc_5DC360, node, nullptr);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
        }
        if (slot1v != 3)
        {
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            SendScript(ParamNode(node, 0x240), -22, nullptr);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            if (node)
            {
                node->_86B4B0(0x64);
                if (node->m_Parameters)
                    node->m_Parameters[0x1dc / 4] = 1;
            }
        t->StoreMethodInformation(&Proc_5E6E30, -1, &Proc_5DC360, node, nullptr);
        }
        else
        {
            float& slotF = *reinterpret_cast<float*>(&t->CurrentLocalSlot(0));
            if (slotF == 0.0f)
            {
                slotF = 0.2f;
                SendScript(ParamNode(node, 0x230), -3, nullptr);
                if (t->HasSavedCallStack())
                {
                    t->DecreaseStateMessageCount();
                    return;
                }
                SendScript(ParamNode(node, 0x230), -4, nullptr);
                if (t->HasSavedCallStack())
                {
                    t->DecreaseStateMessageCount();
                    return;
                }
                t->ClearSleepingAndFrameWait();
            }
            else
            {
                SendScript(ParamNode(node, 0x230), -5, nullptr);
                if (t->HasSavedCallStack())
                {
                    t->DecreaseStateMessageCount();
                    return;
                }
                SendScript(ParamNode(node, 0x240), -22, nullptr);
                if (t->HasSavedCallStack())
                {
                    t->DecreaseStateMessageCount();
                    return;
                }
                if (node)
                {
                    node->_86B4B0(0x64);
                    if (node->m_Parameters)
                        node->m_Parameters[0x1dc / 4] = 1;
                }
        t->StoreMethodInformation(&Proc_5E6E30, -1, &Proc_5DC360, node, nullptr);
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E1C40: v = params[0x1C0] node property 0
    // (0x869E80 GetEntityPropertyValue thunk); params[0x230] send
    // -5 (0x869E60, pushes precede the branch); if v!=0xE and
    // [thread+0x3C]==0: params[0x230] _86B4B0(0x1A), its
    // params[0xA8]=0, StoreMethodInformation(Proc_5E0430, -1,
    // &Proc_5DC360, node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x5E2, handler
    // Proc_5E0430).
    static void State_5E1C40(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E1C40\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        int v = 0;
        Node* const src = ParamNode(node, 0x1c0);
        if (src && src->m_ScriptEntity && src->m_ScriptEntity->Script)
            src->m_ScriptEntity->Script->GetEntityPropertyValue(src, 0, &v);
        SendScript(ParamNode(node, 0x230), -5, nullptr);
        if (v != 0xe && !t->HasSavedCallStack())
        {
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = 0;
            }
        t->StoreMethodInformation(&Proc_5E0430, -1, &Proc_5DC360, node, nullptr);
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E31A0: params[0x230] send -5 (0x869E60); if
    // [thread+0x3C]==0: params[0x230] _86B4B0(0x19), its
    // params[0xA4]=0, StoreMethodInformation(Proc_5E1CE0, -1,
    // &Proc_5DC360, node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x5E2, handler
    // Proc_5E1CE0).
    static void State_5E31A0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E31A0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        SendScript(ParamNode(node, 0x230), -5, nullptr);
        if (!t->HasSavedCallStack())
        {
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 0;
            }
        t->StoreMethodInformation(&Proc_5E1CE0, -1, &Proc_5DC360, node, nullptr);
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D2570: params[0x230] send -5 (0x869E60); if
    // [thread+0x3C]==0, params[0x22C] TriggerGlobalScript(0x93);
    // if still none, clear Sleeping/[thread+0x30]=-1; then
    // DecreaseStateMessageCount (method id 0x5E2, handler
    // Proc_5D1E00).
    static void State_5D2570(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D2570\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        SendScript(ParamNode(node, 0x230), -5, nullptr);
        if (!t->HasSavedCallStack())
        {
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
            if (!t->HasSavedCallStack())
                t->ClearSleepingAndFrameWait();
        }
        t->DecreaseStateMessageCount();
    }

    // CharacterPlaceHolder::SetUsingModifiedFaction (0x5A1E00,
    // TOD1/CharacterPlaceholder.cpp) is not reachable by name
    // here: this header is included inside LoadScripts(), so
    // including CharacterPlaceholder.h would define a
    // function-local LoadScripts()::CharacterPlaceHolder with a
    // distinct mangled name. Declare the global method's symbol
    // directly instead (first argument is the member 'this').
    //  Real member declaration (thiscall via cast-receiver calls);
    //  a static declaration does not set ECX for the asm-labelled
    //  member symbol (see master_control.h shims).
    void SetUsingModifiedFaction_5A1E00(bool use)
        asm("_ZN20CharacterPlaceHolder23SetUsingModifiedFactionEb");

    // CharacterPlaceHolder::SetUsingSecretFaction (0x51D250,
    // TOD1/CharacterPlaceholder.cpp): same asm-shim situation as
    // SetUsingModifiedFaction_5A1E00 above.
    void SetUsingSecretFaction_51D250(bool use)
        asm("_ZN20CharacterPlaceHolder21SetUsingSecretFactionEb");

    // Native 0x5CAEA0-0x5CB011 (method id 0x5E7, handler
    // Proc_5E79B0): buf={callee-filled word0, parent params[0x18]}
    // (native word0 is an uninitialized stack slot the send -13
    // target fills; port zero-inits it); params[0x244] send -13
    // (0x869E60); slot2=buf[0]; bail to the tail when
    // [thread+0x3C]!=0 after each send. params[0x244] send -14
    // with buf2={buf[0]}. Poll property 0x2A8 (0x86A6A0) on the
    // *args node; params[0x244] send -12 with {slot2, poll, 4}.
    // If CommonScriptNode params[0x84]==*args, params[0x244] send
    // -12 again with {0, slot2, 4}. Then params[0xD0] node
    // SetUsingModifiedFaction(true) (0x5A1E00); parent _86B4B0(2),
    // parent params[0x18]=slot2; then DecreaseStateMessageCount.
    // No CurrentScriptNode store.
    static void State_5CAEA0(ScriptThread* t, void* args)
    {
        Trace("[character_sentry_ai] state 0x5CAEA0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const dst = ParamNode(node, 0x244);
        uint32_t buf[2] = { 0, ParentParamWord(node, 0x18) };
        SendScript(dst, -13, buf);
        t->CurrentLocalSlot(2) = (int)buf[0];
        if (t->HasSavedCallStack())
        {
            t->DecreaseStateMessageCount();
            return;
        }
        uint32_t buf2[1] = { buf[0] };
        SendScript(dst, -14, buf2);
        if (t->HasSavedCallStack())
        {
            t->DecreaseStateMessageCount();
            return;
        }
        int poll = 0;
        Node* const pollTarget = (Node*)(uintptr_t)ArgWord(args);
        if (pollTarget)
            pollTarget->GetScriptEntityPropertyValue(0x2a8, (uint8_t*)&poll);
        uint32_t buf3[3] = { buf[0], (uint32_t)poll, 4 };
        SendScript(dst, -12, buf3);
        if (t->HasSavedCallStack())
        {
            t->DecreaseStateMessageCount();
            return;
        }
        if (ParamWord(CommonScriptNode, 0x84) == ArgWord(args))
        {
            uint32_t buf4[3] = { 0, (uint32_t)t->CurrentLocalSlot(2), 4 };
            SendScript(dst, -12, buf4);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
        }
        Node* const factionNode = ParamNode(node, 0xd0);
        if (factionNode)
            ((character_sentry_ai*)(void*)factionNode)->SetUsingModifiedFaction_5A1E00(true);
        Node* const parent = node ? node->m_Parent : nullptr;
        if (parent)
        {
            parent->_86B4B0(2);
            if (parent->m_Parameters)
                parent->m_Parameters[0x18 / 4] = (uint32_t)t->CurrentLocalSlot(2);
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E6B20: if parent params[0x14] != 8 (ParentParamWord(node, 0x14) != 8),
    // StoreMethodInformation(Proc_5DC360, -1, &Proc_5DE530,
    // CurrentScriptNode, nullptr) via 0x48CDF0 ([node+0x40] is
    // m_Parent); then DecreaseStateMessageCount (method id
    // 0x5E8, handler Proc_5DC360).
    static void State_5E6B20(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E6B20\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node && ParentParamWord(node, 0x14) != 8)
        t->StoreMethodInformation(&Proc_5DC360, -1, &Proc_5DE530, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E7C60: if parent params[0x14] != 8 (ParentParamWord(node, 0x14) != 8),
    // StoreMethodInformation(Proc_5DC360, -1, &Proc_5E6E30,
    // CurrentScriptNode, nullptr) via 0x48CDF0 ([node+0x40] is
    // m_Parent); then DecreaseStateMessageCount (method id
    // 0x5E9, handler Proc_5DC360).
    static void State_5E7C60(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E7C60\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node && ParentParamWord(node, 0x14) != 8)
        t->StoreMethodInformation(&Proc_5DC360, -1, &Proc_5E6E30, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DF5F0: if parent params[0x18]==0xD skip all;
    // params[0x238] send -2 (0x869E60); if [thread+0x3C]==0,
    // params[0x234] send -21; if still none,
    // StoreMethodInformation(Proc_5DE530, -1, &Proc_5DC360,
    // node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x5F0, handler
    // Proc_5DE530).
    static void State_5DF5F0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DF5F0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node && ParentParamWord(node, 0x18) != 0xd)
        {
            SendScript(ParamNode(node, 0x238), -2, nullptr);
            if (!t->HasSavedCallStack())
            {
                SendScript(ParamNode(node, 0x234), -21, nullptr);
                if (!t->HasSavedCallStack())
        t->StoreMethodInformation(&Proc_5DE530, -1, &Proc_5DC360, node, nullptr);
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E78C0: StoreMethodInformation(Proc_5DE530, -1, &Proc_5DF660,
    // CurrentScriptNode, nullptr) via 0x48CDF0, then
    // DecreaseStateMessageCount (method id 0x5F4).
    static void State_5E78C0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E78C0\n");
        t->StoreMethodInformation(&Proc_5DE530, -1, &Proc_5DF660,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Purpose: native 0x5D6B50 (method id 0x5F5, handler
    // Proc_5DE530): paired state that runs Helper_5D2610(thread, 0)
    // (the throttled random target broadcast), then tails into
    // DecreaseStateMessageCount (0x48CD50). Native assembly
    // (0x5D6B50): call 0x5D2610 with (thread, 0), then
    // mov ecx,[thread]; jmp 0x48CD50.
    static void State_5D6B50(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D6B50\n");
        Helper_5D2610(t, 0);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E7950: if params[0xDC]==0: node _86B4B0(0x5D),
    // params[0x1C0]=*args, StoreMethodInformation(Proc_5DE530,
    // -1, &Proc_5E1CE0, node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x5FB, handler
    // Proc_5DE530).
    static void State_5E7950(ScriptThread* t, void* args)
    {
        Trace("[character_sentry_ai] state 0x5E7950\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node && ParamWord(node, 0xdc) == 0)
        {
            node->_86B4B0(0x5d);
            if (node->m_Parameters)
                node->m_Parameters[0x1c0 / 4] = ArgWord(args);
        t->StoreMethodInformation(&Proc_5DE530, -1, &Proc_5E1CE0, node, nullptr);
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CAD10: reset block: _86B4B0 markers interleaved
    // with params writes (0x48/0x7C/0x8C/0x88/0x90/0x94/0x98/
    // 0x9C/0xA0/0xA4 as 0.0f, 0xA8=0, 0xF0=1, 0x108=0, 0x1B0=1;
    // see code), slot0=slot1=0; params[0x22C] trigger 0x93;
    // if [thread+0x3C]==0 send -5 to params[0x230]; if still
    // none node TriggerGlobalScript(0x35F); then
    // DecreaseStateMessageCount (method id 0x5FD, handler
    // Proc_5E79B0).
    static void State_5CAD10(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CAD10\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
        {
            struct ResetRow { int marker; int off; uint32_t val; };
            static const ResetRow rows[] = {
                { 0x16, 0x48, 0 }, { 0x1a, 0x7c, 0 }, { 0x19, 0x8c, 0 },
                { 0x1b, 0x88, 0 }, { 0x1c, 0x90, 0 }, { 0x1d, 0x94, 0 },
                { 0x1e, 0x98, 0 }, { 0x1f, 0x9c, 0 }, { 0x20, 0xa0, 0 },
                { 0x21, 0xa4, 0 }, { 0x33, 0xa8, 0 }, { 0x39, 0xf0, 1 },
                { 0x59, 0x108, 0 },
            };
            node->_86B4B0(0x9);
            for (const ResetRow& row : rows)
            {
                if (node->m_Parameters)
                    node->m_Parameters[row.off / 4] = row.val;
                node->_86B4B0(row.marker);
            }
            if (node->m_Parameters)
                node->m_Parameters[0x1b0 / 4] = 1;
        }
        t->CurrentLocalSlot(0) = 0;
        t->CurrentLocalSlot(1) = 0;
        Node* const target = ParamNode(node, 0x22c);
        if (target)
            target->TriggerGlobalScript(0x93, nullptr);
        if (!t->HasSavedCallStack())
        {
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!t->HasSavedCallStack() && node)
                node->TriggerGlobalScript(0x35f, nullptr);
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E7BB0: StoreMethodInformation(Proc_5E79B0, -1, &Proc_5E79B0,
    // CurrentScriptNode, nullptr) via 0x48CDF0, then
    // DecreaseStateMessageCount (method id 0x5FE).
    static void State_5E7BB0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E7BB0\n");
        t->StoreMethodInformation(&Proc_5E79B0, -1, &Proc_5E79B0,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CB160: local slot 1 (at CurrentLocalOffset+1) = 0,
    // then DecreaseStateMessageCount (method id 0x5FF,
    // handler Proc_5E3210).
    static void State_5CB160(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CB160\n");
        t->CurrentLocalSlot(1) = 0;
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E3430: buf={3, 10.0f ([0x9B3BA8]), 0}; parent
    // params[0x9C] node send -3 (0x869E60, args=&buf); if ready
    // and params[0x238]-node params[0x20]!=0 send -12; if ready
    // and params[0x238]-node params[0x24]!=0 send -12 again; if
    // ready StoreMethodInformation(Proc_5E3210, 0, &Proc_5CAA40,
    // node, nullptr) via 0x48CE10; then
    // DecreaseStateMessageCount (method id 0x600, handler
    // Proc_5E3210).
    static void State_5E3430(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E3430\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        struct SendBuf { uint32_t a; float b; uint32_t c; };
        SendBuf buf = { 3, 10.0f, 0 };
        Node* const parent = node ? node->m_Parent : nullptr;
        SendScript(ParamNode(parent, 0x9c), -3, &buf);
        if (!t->HasSavedCallStack())
        {
            Node* const n238 = ParamNode(node, 0x238);
            if (ParamWord(n238, 0x20) != 0)
            {
                SendScript(n238, -12, nullptr);
                if (!t->HasSavedCallStack())
                {
                    if (ParamWord(n238, 0x24) != 0)
                        SendScript(n238, -12, nullptr);
                    if (!t->HasSavedCallStack())
        t->StoreMethodInformation(&Proc_5E3210, 0, &Proc_5CAA40, node, nullptr);
                }
            }
            else if (!t->HasSavedCallStack())
            {
                if (ParamWord(n238, 0x24) != 0)
                    SendScript(n238, -12, nullptr);
                if (!t->HasSavedCallStack())
        t->StoreMethodInformation(&Proc_5E3210, 0, &Proc_5CAA40, node, nullptr);
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E3550: StoreMethodInformation(Proc_5E3210, -1, &Proc_5D6B70,
    // CurrentScriptNode, nullptr) via 0x48CDF0, then
    // DecreaseStateMessageCount (method id 0x601).
    static void State_5E3550(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E3550\n");
        t->StoreMethodInformation(&Proc_5E3210, -1, &Proc_5D6B70,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Purpose: native 0x5D8B50 (method id 0x602, handler
    // Proc_5E3210): paired state that resolves a random entity via
    // Helper_5D88B0(thread, &mode) with mode = *args (first word of
    // the state arguments), then tails into
    // DecreaseStateMessageCount (0x48CD50).
    static void State_5D8B50(ScriptThread* t, void* args)
    {
        Trace("[character_sentry_ai] state 0x5D8B50\n");
        int mode = (int)ArgWord(args);
        Helper_5D88B0(t, &mode);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E6AA0: if parent params[0x14] == 9 (ParentParamWord(node, 0x14) == 9),
    // StoreMethodInformation(Proc_5D8E20, -1, &Proc_5E5A20,
    // CurrentScriptNode, nullptr) via 0x48CDF0 ([node+0x40] is
    // m_Parent); then DecreaseStateMessageCount (method id
    // 0x603, handler Proc_5D8E20).
    static void State_5E6AA0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E6AA0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node && ParentParamWord(node, 0x14) == 9)
        t->StoreMethodInformation(&Proc_5D8E20, -1, &Proc_5E5A20, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CB7D0: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x603, handler Proc_5E5B70).
    static void State_5CB7D0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CB7D0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CCBF0: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x603, handler Proc_5CB960).
    static void State_5CCBF0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CCBF0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CDD80: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x603, handler Proc_5CD150).
    static void State_5CDD80(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CDD80\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CF6F0: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x603, handler Proc_5CDE40).
    static void State_5CF6F0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CF6F0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CF760: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x603, handler Proc_5DCBD0).
    static void State_5CF760(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CF760\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CF890: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x603, handler Proc_5DDA80).
    static void State_5CF890(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CF890\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5C9780: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x603, handler Proc_5CA840).
    static void State_5C9780(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5C9780\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CFA40: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x603, handler Proc_5D5E00).
    static void State_5CFA40(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CFA40\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D0280: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x603, handler Proc_5CFF40).
    static void State_5D0280(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D0280\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D1110: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x603, handler Proc_5D0890).
    static void State_5D1110(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D1110\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D1BF0: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x603, handler Proc_5D1170).
    static void State_5D1BF0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D1BF0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D1C50: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x603, handler Proc_5E6E30).
    static void State_5D1C50(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D1C50\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D1D10: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x603, handler Proc_5E0430).
    static void State_5D1D10(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D1D10\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D1D70: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x603, handler Proc_5E1CE0).
    static void State_5D1D70(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D1D70\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E6A50: if local slot 1==0 and parent
    // params[0x14]==9, StoreMethodInformation(Proc_5D8E20, -1,
    // &Proc_5E5B70, node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x604, handler
    // Proc_5D8E20).
    static void State_5E6A50(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E6A50\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node && t->CurrentLocalSlot(1) == 0 && ParentParamWord(node, 0x14) == 9)
        t->StoreMethodInformation(&Proc_5D8E20, -1, &Proc_5E5B70, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CB7F0: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x604, handler Proc_5E5B70).
    static void State_5CB7F0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CB7F0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CCC10: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x604, handler Proc_5CB960).
    static void State_5CCC10(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CCC10\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CDDA0: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x604, handler Proc_5CD150).
    static void State_5CDDA0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CDDA0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CF710: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x604, handler Proc_5CDE40).
    static void State_5CF710(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CF710\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CF730: if CurrentScriptNode params[0xAC]==0,
    // TriggerGlobalScript(0x5E2, nullptr) (0x86A340); then
    // DecreaseStateMessageCount (method id 0x604, handler Proc_5DCBD0).
    // Null guards are port-side (native dereferences unchecked).
    static void State_5CF730(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CF730\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node && ParamWord(node, 0xac) == 0)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CF8B0: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x604, handler Proc_5DDA80).
    static void State_5CF8B0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CF8B0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5C97A0: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x604, handler Proc_5CA840).
    static void State_5C97A0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5C97A0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CFA60: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x604, handler Proc_5D5E00).
    static void State_5CFA60(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CFA60\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D02A0: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x604, handler Proc_5CFF40).
    static void State_5D02A0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D02A0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D1130: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x604, handler Proc_5D0890).
    static void State_5D1130(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D1130\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D1C10: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x604, handler Proc_5D1170).
    static void State_5D1C10(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D1C10\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D1C30: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x604, handler Proc_5E6E30).
    static void State_5D1C30(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D1C30\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D1D30: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x604, handler Proc_5E0430).
    static void State_5D1D30(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D1D30\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D1D90: CurrentScriptNode->TriggerGlobalScript(0x5E2,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x604, handler Proc_5E1CE0).
    static void State_5D1D90(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D1D90\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5e2, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CB810: clear Sleeping ([thread+0x34] &= ~bit24), set
    // [thread+0x30]=-1, then DecreaseStateMessageCount (method id
    // 0x605, handler Proc_5E5B70).
    static void State_5CB810(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CB810\n");
        t->ClearSleepingAndFrameWait();
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CB830: if params[0x1C4]!=0, buf={params[0x1C4],
    // params[0x1C8]}, Cache params[0x28C] send -14 (0x869E60);
    // else buf={worldpos(params[0x20C] node) (0x88CA80), 0},
    // send -13. If [thread+0x3C]==0: marker 0x5E,
    // params[0x1C4]=cache-node params[0x14]; marker 0x5F,
    // params[0x1C8]=cache-node params[0x18]; slot6=1; wake.
    // Then DecreaseStateMessageCount (method id 0x606,
    // handler Proc_5D8E20).
    static void State_5CB830(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CB830\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const cacheTgt = CacheParamNode(0x28c);
        if (node && ParamWord(node, 0x1c4) != 0)
        {
            uint32_t buf[2] = { ParamWord(node, 0x1c4), ParamWord(node, 0x1c8) };
            SendScript(cacheTgt, -14, buf);
        }
        else
        {
            uint32_t pos[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(node, 0x20c), pos);
            uint32_t buf[4] = { pos[0], pos[1], pos[2], 0 };
            SendScript(cacheTgt, -13, buf);
        }
        if (!t->HasSavedCallStack())
        {
            if (node)
            {
                node->_86B4B0(0x5e);
                if (node->m_Parameters)
                    node->m_Parameters[0x1c4 / 4] = ParamWord(cacheTgt, 0x14);
                node->_86B4B0(0x5f);
                if (node->m_Parameters)
                    node->m_Parameters[0x1c8 / 4] = ParamWord(cacheTgt, 0x18);
            }
            t->CurrentLocalSlot(6) = 1;
            t->ClearSleepingAndFrameWait();
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CDDC0: StoreMethodInformation(Proc_5CD150, -1, nullptr,
    // CurrentScriptNode, nullptr) via 0x48CDF0, then
    // DecreaseStateMessageCount (method id 0x606).
    static void State_5CDDC0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CDDC0\n");
        t->StoreMethodInformation(&Proc_5CD150, -1, nullptr,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E77A0: d = parent->GetLodDistance() (0x493F70);
    // if d <= 40.0f ([0x9BF514], unordered incl.): buf=
    // {params[0x1C4],params[0x1C8]}, Cache params[0x28C] send
    // -14 (0x869E60); if [thread+0x3C]==0: marker 0x5E,
    // params[0x1C4]=cache-node params[0x14]; marker 0x5F,
    // params[0x1C8]=cache-node params[0x18]; wake. Else
    // (d > 40): params[0x240] send -22; if none,
    // StoreMethodInformation(Proc_5E6E30, -1, &Proc_5DC360,
    // node, nullptr) via 0x48CDF0. Then
    // DecreaseStateMessageCount (method id 0x606, handler
    // Proc_5E6E30).
    static void State_5E77A0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E77A0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const parent = node ? node->m_Parent : nullptr;
        const float dist = parent ? parent->GetLodDistance() : 0.0f;
        if (dist > 40.0f)
        {
            SendScript(ParamNode(node, 0x240), -22, nullptr);
            if (!t->HasSavedCallStack())
        t->StoreMethodInformation(&Proc_5E6E30, -1, &Proc_5DC360, node, nullptr);
        }
        else
        {
            Node* const cacheTgt = CacheParamNode(0x28c);
            uint32_t buf[2] = { ParamWord(node, 0x1c4), ParamWord(node, 0x1c8) };
            SendScript(cacheTgt, -14, buf);
            if (!t->HasSavedCallStack())
            {
                if (node)
                {
                    node->_86B4B0(0x5e);
                    if (node->m_Parameters)
                        node->m_Parameters[0x1c4 / 4] = ParamWord(cacheTgt, 0x14);
                    node->_86B4B0(0x5f);
                    if (node->m_Parameters)
                        node->m_Parameters[0x1c8 / 4] = ParamWord(cacheTgt, 0x18);
                }
                t->ClearSleepingAndFrameWait();
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D25D0: params[0x22C] node->TriggerGlobalScript(0x93,
    // nullptr) (0x86A340); if [thread+0x3C]==0, clear Sleeping and set
    // [thread+0x30]=-1; then DecreaseStateMessageCount (method id
    // 0x606, handler Proc_5D1E00).
    static void State_5D25D0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D25D0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const target = ParamNode(node, 0x22c);
        if (target)
            target->TriggerGlobalScript(0x93, nullptr);
        if (!t->HasSavedCallStack())
            t->ClearSleepingAndFrameWait();
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DC2E0-0x5DC360 (method id 0x607, handler
    // Proc_5D8E20): node _86B4B0(0x60); params[0x1CC]++ (signed
    // cmp vs 5 after the increment); if <5,
    // StoreMethodInformation(Proc_5D8E20, -1, &Proc_5D8E20, node,
    // nullptr) via 0x48CDF0 and Decrease. Else params[0x230] send
    // -5 (0x869E60); if [thread+0x3C]==0, params[0x230] send -3;
    // then DecreaseStateMessageCount. No CurrentScriptNode store.
    static void State_5DC2E0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DC2E0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        int32_t count = 0;
        if (node)
        {
            node->_86B4B0(0x60);
            if (node->m_Parameters)
            {
                count = (int32_t)(node->m_Parameters[0x1cc / 4] + 1);
                node->m_Parameters[0x1cc / 4] = (uint32_t)count;
            }
        }
        if (count < 5)
        {
            t->StoreMethodInformation(&Proc_5D8E20, -1, &Proc_5D8E20, node, nullptr);
            t->DecreaseStateMessageCount();
            return;
        }
        SendScript(ParamNode(node, 0x230), -5, nullptr);
        if (!t->HasSavedCallStack())
            SendScript(ParamNode(node, 0x230), -3, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D1C90: node _86B4B0(0x60); params[0x1CC]++;
    // params[0x240] send -22 (0x869E60); if [thread+0x3C]==0,
    // params[0x230] send -5; if still none send -3; if still
    // none send -76; then DecreaseStateMessageCount (method id
    // 0x607, handler Proc_5E6E30).
    static void State_5D1C90(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D1C90\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
        {
            node->_86B4B0(0x60);
            if (node->m_Parameters)
                node->m_Parameters[0x1cc / 4] += 1;
        }
        SendScript(ParamNode(node, 0x240), -22, nullptr);
        if (!t->HasSavedCallStack())
        {
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!t->HasSavedCallStack())
            {
                SendScript(ParamNode(node, 0x230), -3, nullptr);
                if (!t->HasSavedCallStack())
                    SendScript(ParamNode(node, 0x230), -76, nullptr);
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E6BB0: pos = worldpos(params[0x234] node
    // params[8] node) (0x88CA80); node _86B4B0(0x3B);
    // params[0x110..0x118]=pos; if [thread+0x3C]==0 and
    // parent params[0x14]!=8, StoreMethodInformation(
    // Proc_5DC360, -1, &Proc_5DE530, node, nullptr) via
    // 0x48CDF0; then DecreaseStateMessageCount (method id
    // 0x608, handler Proc_5DC360).
    static void State_5E6BB0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E6BB0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        uint32_t pos[3] = { 0, 0, 0 };
        WorldPos3((Node*)(uintptr_t)ParamWord(ParamNode(node, 0x234), 0x8), pos);
        if (node)
        {
            node->_86B4B0(0x3b);
            if (node->m_Parameters)
                for (int i = 0; i < 3; ++i)
                    node->m_Parameters[(0x110 / 4) + i] = pos[i];
        }
        if (!t->HasSavedCallStack() && node && ParentParamWord(node, 0x14) != 8)
        t->StoreMethodInformation(&Proc_5DC360, -1, &Proc_5DE530, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CF780: v = params[0x234] node params[0x8]; params[0x230]
    // node _86B4B0(0x1A), params[0xA8]=v; _86B4B0(0x19), params[0xA4]=0;
    // then DecreaseStateMessageCount (method id 0x608,
    // handler Proc_5DCBD0). Null guards are port-side.
    static void State_5CF780(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CF780\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const src = ParamNode(node, 0x234);
        Node* const dst = ParamNode(node, 0x230);
        const uint32_t v = (src && src->m_Parameters) ? src->m_Parameters[0x8 / 4] : 0;
        if (dst)
        {
            dst->_86B4B0(0x1a);
            if (dst->m_Parameters)
                dst->m_Parameters[0xa8 / 4] = v;
            dst->_86B4B0(0x19);
            if (dst->m_Parameters)
                dst->m_Parameters[0xa4 / 4] = 0;
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5C97C0: v = params[0x234] node params[0x8]; params[0x230]
    // node _86B4B0(0x1A), params[0xA8]=v; _86B4B0(0x19), params[0xA4]=0;
    // then DecreaseStateMessageCount (method id 0x608,
    // handler Proc_5CA840). Null guards are port-side.
    static void State_5C97C0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5C97C0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const src = ParamNode(node, 0x234);
        Node* const dst = ParamNode(node, 0x230);
        const uint32_t v = (src && src->m_Parameters) ? src->m_Parameters[0x8 / 4] : 0;
        if (dst)
        {
            dst->_86B4B0(0x1a);
            if (dst->m_Parameters)
                dst->m_Parameters[0xa8 / 4] = v;
            dst->_86B4B0(0x19);
            if (dst->m_Parameters)
                dst->m_Parameters[0xa4 / 4] = 0;
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E7D50-0x5E8269 (method id 0x609, handler
    // Proc_5DC360): params[0x1DC]!=0 or params[0x14C]==0 -> Decrease
    // tail. If parent params[0x18]!=6 or parent params[0x14]==8 ->
    // world branch: pos=worldpos(params[0x14C] node) (0x88CA80);
    // node _86B4B0(0x3B), params[0x110..0x118]=pos; gate
    // [thread+0x3C]; params[0x230] node _86B4B0(0x1A), its
    // params[0xA8]=params[0x14C]; if parent params[0x14]!=8,
    // StoreMethodInformation(Proc_5DC360, -1, &Proc_5DE530, node,
    // nullptr) via 0x48CDF0; Decrease. Else: send -16 (0x869E60)
    // to parent params[0x28] node with buf={10.0f ([0x9B3BA8])};
    // gate; slot3=-1. Loop: thatNode=parent params[0x28] node,
    // _86B4B0(0x14); listWord=thatNode params[0x58]; slot3++;
    // count=[listWord+8]/elemSize (list [65]); slot3>=count ->
    // node _86B4B0(0x7F), params[0x250]=1,
    // StoreMethodInformation(Proc_5DC360, -1, &Proc_5E6E30, node,
    // nullptr) via 0x48CDF0, Decrease. slot0=list[slot3] (list
    // [65] idiom). v=property 5 (0x869E80) on slot0; v==0 -> loop.
    // v re-read; poll 0x2AB (0x86A6A0) on v-node: ==6 -> poll
    // 0x372 on slot0, that node TriggerGlobalScript(0x17A,
    // buf={node}) (0x86A340); gate -> loop. Else v re-read, poll
    // 0x2AB again: !=0xE -> loop. slot1=0. Cache params[0x25C]
    // node: idx=params[0x38]; if idx>-1: that node _86B4B0(4),
    // list=its params[0x1C] (list type [0xA3BC2C]=
    // GlobalScriptsArray[290]); elem=[elem+8]; ==0 -> slot1=1;
    // else marker 4 again, re-read elem field: ==1 -> slot1=1.
    // (ebp=1 on every path through this block.) If slot1!=0 and
    // params[0x14C]==CommonScriptNode params[0x84] -> loop.
    // v=property 5 on slot0 re-read: SetUsingSecretFaction(true)
    // (0x51D250); v re-read: SetUsingModifiedFaction(true)
    // (0x5A1E00). params[0x244] send -13 buf={0(word0 filled by
    // callee),0xE} (0x869E60); slot2=buf[0]; gate. v re-read
    // (property 5); v CallPropertySetter(0x2A8,{slot2})
    // (0x86A6C0); slot0 CallPropertySetter(0x2A8,{slot2});
    // params[0x244] send -14 buf={slot2}; gate. Poll 0x2A8 on
    // params[0x14C] node; params[0x244] send -12
    // buf={slot2,poll,4}; gate. params[0x14C]!=Common params[0x84]
    // -> loop. Poll 0x2A8 again; params[0x244] send -12
    // buf={poll,slot2,4}; gate -> loop. No CurrentScriptNode
    // store. Null guards are port-side.
    static void State_5E7D50(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E7D50\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (!node || ParamWord(node, 0x1dc) != 0 || ParamWord(node, 0x14c) == 0)
        {
            t->DecreaseStateMessageCount();
            return;
        }
        Node* const parent = node->m_Parent;
        if (ParentParamWord(node, 0x18) != 6 || ParentParamWord(node, 0x14) == 8)
        {
            uint32_t pos[3] = { 0, 0, 0 };
            WorldPos3(ParamNode(node, 0x14c), pos);
            if (node)
            {
                node->_86B4B0(0x3b);
                if (node->m_Parameters)
                    for (int i = 0; i < 3; ++i)
                        node->m_Parameters[(0x110 / 4) + i] = pos[i];
            }
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            Node* const dst = ParamNode(node, 0x230);
            if (dst)
            {
                dst->_86B4B0(0x1a);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa8 / 4] = ParamWord(node, 0x14c);
            }
            if (ParentParamWord(node, 0x14) != 8)
                t->StoreMethodInformation(&Proc_5DC360, -1, &Proc_5DE530, node, nullptr);
            t->DecreaseStateMessageCount();
            return;
        }
        {
            float ten = 10.0f;
            uint32_t buf[1] = { *reinterpret_cast<uint32_t*>(&ten) };
            SendScript(ParamNode(parent, 0x28), -16, buf);
        }
        if (t->HasSavedCallStack())
        {
            t->DecreaseStateMessageCount();
            return;
        }
        DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
        const int elemSize65 = listType65 ? (int)listType65->Size : 0;
        DataType* const listType290 = (DataType*)GlobalScriptsArray[290];
        const int elemSize290 = listType290 ? (int)listType290->Size : 0;
        auto listElem = [&](uint32_t listWord, int index, int elemSize) -> uint32_t {
            if (!listWord || elemSize <= 0 || index < 0)
                return 0;
            const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize * index * 4);
        };
        auto readProp5 = [&]() -> int {
            int v = 0;
            Node* const src = (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(0);
            if (src && src->m_ScriptEntity && src->m_ScriptEntity->Script)
                src->m_ScriptEntity->Script->GetEntityPropertyValue(src, 5, &v);
            return v;
        };
        t->CurrentLocalSlot(3) = -1;
        while (true)
        {
            Node* const thatNode = ParamNode(parent, 0x28);
            if (thatNode)
                thatNode->_86B4B0(0x14);
            const uint32_t listWord = ParamWord(thatNode, 0x58);
            const int idx = t->CurrentLocalSlot(3) + 1;
            t->CurrentLocalSlot(3) = idx;
            int count = 0;
            if (listWord && elemSize65 > 0)
                count = (listWord >= 0x1000000 && elemSize65 > 0) ? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size() / ((size_t)elemSize65 * 4)) : 0;
            if (idx >= count)
            {
                if (node)
                {
                    node->_86B4B0(0x7f);
                    if (node->m_Parameters)
                        node->m_Parameters[0x250 / 4] = 1;
                }
                t->StoreMethodInformation(&Proc_5DC360, -1, &Proc_5E6E30, node, nullptr);
                break;
            }
            t->CurrentLocalSlot(0) = (int)listElem(listWord, idx, elemSize65);
            Node* const slot0Node = (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(0);
            int v = readProp5();
            if (v == 0)
                continue;
            v = readProp5();
            Node* const vNode = (Node*)(uintptr_t)(uint32_t)v;
            int poll2ab = 0;
            if (vNode && vNode->m_ScriptEntity)
                vNode->GetScriptEntityPropertyValue(0x2ab, (uint8_t*)&poll2ab);
            if (poll2ab == 6)
            {
                int poll372 = 0;
                if (slot0Node && slot0Node->m_ScriptEntity)
                    slot0Node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&poll372);
                Node* const trigTarget = (Node*)(uintptr_t)(uint32_t)poll372;
                uint32_t buf[1] = { (uint32_t)(uintptr_t)node };
                if (trigTarget)
                    trigTarget->TriggerGlobalScript(0x17a, buf);
                if (t->HasSavedCallStack())
                {
                    t->DecreaseStateMessageCount();
                    return;
                }
                continue;
            }
            v = readProp5();
            Node* const vNode2 = (Node*)(uintptr_t)(uint32_t)v;
            poll2ab = 0;
            if (vNode2 && vNode2->m_ScriptEntity)
                vNode2->GetScriptEntityPropertyValue(0x2ab, (uint8_t*)&poll2ab);
            if (poll2ab != 0xe)
                continue;
            t->CurrentLocalSlot(1) = 0;
            Node* const cacheChild = ParamNode(CacheScriptNode, 0x25c);
            const int cacheIdx = (int)ParamWord(cacheChild, 0x38);
            if (cacheIdx > -1)
            {
                const uint32_t cacheList = ParamWord(cacheChild, 0x1c);
                if (cacheChild)
                    cacheChild->_86B4B0(4);
                const uint32_t elemWord = listElem(cacheList, cacheIdx, elemSize290);
                const uint32_t field8 = elemWord ? *(const uint32_t*)(uintptr_t)(elemWord + 8) : 0;
                if (field8 == 0)
                {
                    t->CurrentLocalSlot(1) = 1;
                }
                else
                {
                    if (cacheChild)
                        cacheChild->_86B4B0(4);
                    const uint32_t elemWord2 = listElem(ParamWord(cacheChild, 0x1c), cacheIdx, elemSize290);
                    const uint32_t field8b = elemWord2 ? *(const uint32_t*)(uintptr_t)(elemWord2 + 8) : 0;
                    if (field8b == 1)
                        t->CurrentLocalSlot(1) = 1;
                }
            }
            if (t->CurrentLocalSlot(1) != 0 &&
                ParamWord(node, 0x14c) == ParamWord(CommonScriptNode, 0x84))
                continue;
            Node* const dst244 = ParamNode(node, 0x244);
            v = readProp5();
            Node* const secretNode = (Node*)(uintptr_t)(uint32_t)v;
            if (secretNode)
                ((character_sentry_ai*)(void*)secretNode)->SetUsingSecretFaction_51D250(true);
            v = readProp5();
            Node* const factionNode = (Node*)(uintptr_t)(uint32_t)v;
            if (factionNode)
                ((character_sentry_ai*)(void*)factionNode)->SetUsingModifiedFaction_5A1E00(true);
            uint32_t buf13[2] = { 0, 0xe };
            SendScript(dst244, -13, buf13);
            t->CurrentLocalSlot(2) = (int)buf13[0];
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            v = readProp5();
            Node* const setterNode = (Node*)(uintptr_t)(uint32_t)v;
            uint32_t setterData = (uint32_t)t->CurrentLocalSlot(2);
            if (setterNode)
                setterNode->CallPropertySetter(0x2a8, &setterData);
            setterData = (uint32_t)t->CurrentLocalSlot(2);
            if (slot0Node)
                slot0Node->CallPropertySetter(0x2a8, &setterData);
            uint32_t buf14[1] = { (uint32_t)t->CurrentLocalSlot(2) };
            SendScript(dst244, -14, buf14);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            int poll = 0;
            Node* const pollTarget = ParamNode(node, 0x14c);
            if (pollTarget && pollTarget->m_ScriptEntity)
                pollTarget->GetScriptEntityPropertyValue(0x2a8, (uint8_t*)&poll);
            uint32_t buf12[3] = { (uint32_t)t->CurrentLocalSlot(2), (uint32_t)poll, 4 };
            SendScript(dst244, -12, buf12);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            if (ParamWord(node, 0x14c) != ParamWord(CommonScriptNode, 0x84))
                continue;
            poll = 0;
            if (pollTarget && pollTarget->m_ScriptEntity)
                pollTarget->GetScriptEntityPropertyValue(0x2a8, (uint8_t*)&poll);
            uint32_t buf12b[3] = { (uint32_t)poll, (uint32_t)t->CurrentLocalSlot(2), 4 };
            SendScript(dst244, -12, buf12b);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CD0D0: local slot 0 = 0.0f (movss xmm0), then
    // StoreMethodInformation(Proc_5CCF40, -1, nullptr,
    // CurrentScriptNode, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x609, handler
    // Proc_5CCF40).
    static void State_5CD0D0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CD0D0\n");
        t->CurrentLocalSlot(0) = 0;
        t->StoreMethodInformation(&Proc_5CCF40, -1, nullptr, ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CDDF0: if params[0x108]!=1: node _86B4B0(0x59),
    // params[0x1B0]=1, StoreMethodInformation(Proc_5CD150, -1,
    // nullptr, node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x609, handler
    // Proc_5CD150).
    static void State_5CDDF0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CDDF0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node && ParamWord(node, 0x108) != 1)
        {
            node->_86B4B0(0x59);
            if (node->m_Parameters)
                node->m_Parameters[0x1b0 / 4] = 1;
        t->StoreMethodInformation(&Proc_5CD150, -1, nullptr, node, nullptr);
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5C98C6-0x5C994C (script-local helper behind the
    // 0x5C98C0 thunk: push ecx; jmp 0x6C58CC, whose decoder loads
    // eax = *[ror11 [0x12AE5BC]] = [0xA3B75C] CurrentScriptNode and
    // jumps here; called with (thread, out) on the stack): mode =
    // node params[0xD8]; mode 0 -> *out=1; mode 1 ->
    // rf=Rand_number (0x484FA0 on tBuiltin [0xA3B578]); *out=0
    // when params[0x68]*0.01f <= 1.0f - params[0x30]/params[0x2C]
    // (comiss/jbe, unordered incl.) or params[0x6C]*0.01f < rf
    // (comiss/jb, unordered incl.), else *out=1; any other mode ->
    // *out=0. (0.01f is [0x9B342C], 1.0f is [0x9B33EC].)
    static void Helper_5C98C6(ScriptThread*, uint32_t* out)
    {
        Trace("[character_sentry_ai] helper 0x5C98C6\n");
        if (!out)
            return;
        Node* const node = ScriptThread::CurrentScriptNode;
        const uint32_t mode = ParamWord(node, 0xd8);
        if (mode == 0)
        {
            *out = 1;
            return;
        }
        if (mode != 1)
        {
            *out = 0;
            return;
        }
        float rf = 0.0f;
        if (tBuiltin)
            tBuiltin->Rand_number(&rf);
        const float ratio = ParamFloat(node, 0x30) / ParamFloat(node, 0x2c);
        if (!(ParamFloat(node, 0x68) * 0.01f > 1.0f - ratio))
        {
            *out = 0;
            return;
        }
        *out = (ParamFloat(node, 0x6c) * 0.01f >= rf) ? 1 : 0;
    }

    // Native 0x5C9950-0x5C9B52 (script-local helper called with
    // (thread, out); node is CurrentScriptNode at entry):
    // posA=worldpos(node params[0x1AC] node) (0x88CA80); if
    // [thread+0x3C]!=0 return without writing *out;
    // posB=worldpos(parent node); same gate; dist=|posA-posB|
    // (x87 sqrt of the squared float diffs); *out=(2.5f>dist)
    // ?1:0 ([0x9B3794]=2.5f, fcomip/jbe incl. equality and
    // unordered, hence the squared comparison below).
    static void Helper_5C9950(ScriptThread* t, uint32_t* out)
    {
        Trace("[character_sentry_ai] helper 0x5C9950\n");
        if (!out)
            return;
        Node* const node = ScriptThread::CurrentScriptNode;
        uint32_t posA[3] = { 0, 0, 0 };
        WorldPos3(ParamNode(node, 0x1ac), posA);
        if (t->HasSavedCallStack())
            return;
        uint32_t posB[3] = { 0, 0, 0 };
        WorldPos3(node ? node->m_Parent : nullptr, posB);
        if (t->HasSavedCallStack())
            return;
        float d[3];
        for (int i = 0; i < 3; ++i)
            d[i] = *reinterpret_cast<float*>(&posA[i]) - *reinterpret_cast<float*>(&posB[i]);
        const float distSq = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
        *out = (distSq < 6.25f) ? 1 : 0;
    }

    // Native 0x5DD870-0x5DDA2D (method id 0x609, handler
    // Proc_5DCBD0): Helper_5C98C6(thread, &out); if out==1,
    // StoreMethodInformation(Proc_5DCBD0, 0, &Proc_5D1170, node,
    // nullptr) via 0x48CE10 and Decrease. Else if
    // params[0x100] (float) >= params[0x2C]-params[0x30] (floats,
    // comiss/jb incl. unordered) and params[0x1B0]==0:
    // params[0x1AC]==0 -> Decrease; CurrentScriptNode re-stored
    // to the entry node; Helper_5C9950(thread, &out); out!=0 ->
    // Decrease; params[0x28]==4: node _86B4B0(0x87),
    // params[0x270]=0.0f, StoreMethodInformation(Proc_5DCBD0, -1,
    // &Proc_5CDE40, node, nullptr) via 0x48CDF0; else Cache
    // params[0x254] node params[0x1C] send -4 (0x869E60) with
    // {11, params[0xD0]}, gated StoreMethodInformation(
    // Proc_5DCBD0, -1, &Proc_5CD150, node, nullptr); then
    // Decrease. Else: params[0x14C]==0 -> Decrease; pos=
    // worldpos(params[0x14C] node) (0x88CA80); node _86B4B0(0x3B),
    // params[0x110..0x118]=pos; gated params[0x230] _86B4B0(0x1A),
    // params[0x230]-node params[0xA8]=params[0x14C]; then
    // DecreaseStateMessageCount.
    static void State_5DD870(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DD870\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        uint32_t out1 = 0;
        Helper_5C98C6(t, &out1);
        if (out1 == 1)
        {
            t->StoreMethodInformation(&Proc_5DCBD0, 0, &Proc_5D1170, node, nullptr);
            t->DecreaseStateMessageCount();
            return;
        }
        const float diff = ParamFloat(node, 0x2c) - ParamFloat(node, 0x30);
        if (ParamFloat(node, 0x100) >= diff && ParamWord(node, 0x1b0) == 0)
        {
            if (ParamWord(node, 0x1ac) == 0)
            {
                t->DecreaseStateMessageCount();
                return;
            }
            ScriptThread::CurrentScriptNode = node;
            uint32_t out2 = 1;
            Helper_5C9950(t, &out2);
            if (out2 != 0)
            {
                t->DecreaseStateMessageCount();
                return;
            }
            if (ParamWord(node, 0x28) == 4)
            {
                if (node)
                {
                    node->_86B4B0(0x87);
                    if (node->m_Parameters)
                        *reinterpret_cast<float*>(&node->m_Parameters[0x270 / 4]) = 0.0f;
                }
                t->StoreMethodInformation(&Proc_5DCBD0, -1, &Proc_5CDE40, node, nullptr);
            }
            else
            {
                uint32_t buf[2] = { 0xb, ParamWord(node, 0xd0) };
                SendScript((Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
                if (t->HasSavedCallStack())
                {
                    t->DecreaseStateMessageCount();
                    return;
                }
                t->StoreMethodInformation(&Proc_5DCBD0, -1, &Proc_5CD150, node, nullptr);
            }
            t->DecreaseStateMessageCount();
            return;
        }
        Node* const src = ParamNode(node, 0x14c);
        if (src)
        {
            uint32_t pos[3] = { 0, 0, 0 };
            WorldPos3(src, pos);
            if (node)
            {
                node->_86B4B0(0x3b);
                if (node->m_Parameters)
                    for (int i = 0; i < 3; ++i)
                        node->m_Parameters[(0x110 / 4) + i] = pos[i];
            }
            if (!t->HasSavedCallStack())
            {
                Node* const dst = ParamNode(node, 0x230);
                if (dst)
                {
                    dst->_86B4B0(0x1a);
                    if (dst->m_Parameters)
                        dst->m_Parameters[0xa8 / 4] = ParamWord(node, 0x14c);
                }
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DDF00-0x5DE0BD (method id 0x609, handler
    // Proc_5DDA80): identical shape to State_5DD870 (verified
    // per-body from disasm; only the handler constant and stack
    // slots differ): Helper_5C98C6(thread, &out); if out==1,
    // StoreMethodInformation(Proc_5DDA80, 0, &Proc_5D1170, node,
    // nullptr) via 0x48CE10 and Decrease. Else if
    // params[0x100] (float) >= params[0x2C]-params[0x30] and
    // params[0x1B0]==0: params[0x1AC]==0 -> Decrease;
    // CurrentScriptNode re-stored; Helper_5C9950(thread, &out);
    // out!=0 -> Decrease; params[0x28]==4: node _86B4B0(0x87),
    // params[0x270]=0.0f, StoreMethodInformation(Proc_5DDA80, -1,
    // &Proc_5CDE40, node, nullptr) via 0x48CDF0; else Cache
    // params[0x254] node params[0x1C] send -4 with {11,
    // params[0xD0]}, gated StoreMethodInformation(Proc_5DDA80,
    // -1, &Proc_5CD150, node, nullptr); then Decrease. Else:
    // params[0x14C]==0 -> Decrease; pos=worldpos(params[0x14C]
    // node); node _86B4B0(0x3B), params[0x110..0x118]=pos; gated
    // params[0x230] _86B4B0(0x1A), its params[0xA8]=params[0x14C];
    // then DecreaseStateMessageCount.
    static void State_5DDF00(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DDF00\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        uint32_t out1 = 0;
        Helper_5C98C6(t, &out1);
        if (out1 == 1)
        {
            t->StoreMethodInformation(&Proc_5DDA80, 0, &Proc_5D1170, node, nullptr);
            t->DecreaseStateMessageCount();
            return;
        }
        const float diff = ParamFloat(node, 0x2c) - ParamFloat(node, 0x30);
        if (ParamFloat(node, 0x100) >= diff && ParamWord(node, 0x1b0) == 0)
        {
            if (ParamWord(node, 0x1ac) == 0)
            {
                t->DecreaseStateMessageCount();
                return;
            }
            ScriptThread::CurrentScriptNode = node;
            uint32_t out2 = 1;
            Helper_5C9950(t, &out2);
            if (out2 != 0)
            {
                t->DecreaseStateMessageCount();
                return;
            }
            if (ParamWord(node, 0x28) == 4)
            {
                if (node)
                {
                    node->_86B4B0(0x87);
                    if (node->m_Parameters)
                        *reinterpret_cast<float*>(&node->m_Parameters[0x270 / 4]) = 0.0f;
                }
                t->StoreMethodInformation(&Proc_5DDA80, -1, &Proc_5CDE40, node, nullptr);
            }
            else
            {
                uint32_t buf[2] = { 0xb, ParamWord(node, 0xd0) };
                SendScript((Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
                if (t->HasSavedCallStack())
                {
                    t->DecreaseStateMessageCount();
                    return;
                }
                t->StoreMethodInformation(&Proc_5DDA80, -1, &Proc_5CD150, node, nullptr);
            }
            t->DecreaseStateMessageCount();
            return;
        }
        Node* const src = ParamNode(node, 0x14c);
        if (src)
        {
            uint32_t pos[3] = { 0, 0, 0 };
            WorldPos3(src, pos);
            if (node)
            {
                node->_86B4B0(0x3b);
                if (node->m_Parameters)
                    for (int i = 0; i < 3; ++i)
                        node->m_Parameters[(0x110 / 4) + i] = pos[i];
            }
            if (!t->HasSavedCallStack())
            {
                Node* const dst = ParamNode(node, 0x230);
                if (dst)
                {
                    dst->_86B4B0(0x1a);
                    if (dst->m_Parameters)
                        dst->m_Parameters[0xa8 / 4] = ParamWord(node, 0x14c);
                }
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D5C40-0x5D5DFD (method id 0x609, handler
    // Proc_5CA840): identical shape to State_5DD870 (verified
    // per-body from disasm; only the handler constant and stack
    // slots differ): Helper_5C98C6(thread, &out); if out==1,
    // StoreMethodInformation(Proc_5CA840, 0, &Proc_5D1170, node,
    // nullptr) via 0x48CE10 and Decrease. Else if
    // params[0x100] (float) >= params[0x2C]-params[0x30] and
    // params[0x1B0]==0: params[0x1AC]==0 -> Decrease;
    // CurrentScriptNode re-stored; Helper_5C9950(thread, &out);
    // out!=0 -> Decrease; params[0x28]==4: node _86B4B0(0x87),
    // params[0x270]=0.0f, StoreMethodInformation(Proc_5CA840, -1,
    // &Proc_5CDE40, node, nullptr) via 0x48CDF0; else Cache
    // params[0x254] node params[0x1C] send -4 with {11,
    // params[0xD0]}, gated StoreMethodInformation(Proc_5CA840,
    // -1, &Proc_5CD150, node, nullptr); then Decrease. Else:
    // params[0x14C]==0 -> Decrease; pos=worldpos(params[0x14C]
    // node); node _86B4B0(0x3B), params[0x110..0x118]=pos; gated
    // params[0x230] _86B4B0(0x1A), its params[0xA8]=params[0x14C];
    // then DecreaseStateMessageCount.
    static void State_5D5C40(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D5C40\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        uint32_t out1 = 0;
        Helper_5C98C6(t, &out1);
        if (out1 == 1)
        {
            t->StoreMethodInformation(&Proc_5CA840, 0, &Proc_5D1170, node, nullptr);
            t->DecreaseStateMessageCount();
            return;
        }
        const float diff = ParamFloat(node, 0x2c) - ParamFloat(node, 0x30);
        if (ParamFloat(node, 0x100) >= diff && ParamWord(node, 0x1b0) == 0)
        {
            if (ParamWord(node, 0x1ac) == 0)
            {
                t->DecreaseStateMessageCount();
                return;
            }
            ScriptThread::CurrentScriptNode = node;
            uint32_t out2 = 1;
            Helper_5C9950(t, &out2);
            if (out2 != 0)
            {
                t->DecreaseStateMessageCount();
                return;
            }
            if (ParamWord(node, 0x28) == 4)
            {
                if (node)
                {
                    node->_86B4B0(0x87);
                    if (node->m_Parameters)
                        *reinterpret_cast<float*>(&node->m_Parameters[0x270 / 4]) = 0.0f;
                }
                t->StoreMethodInformation(&Proc_5CA840, -1, &Proc_5CDE40, node, nullptr);
            }
            else
            {
                uint32_t buf[2] = { 0xb, ParamWord(node, 0xd0) };
                SendScript((Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
                if (t->HasSavedCallStack())
                {
                    t->DecreaseStateMessageCount();
                    return;
                }
                t->StoreMethodInformation(&Proc_5CA840, -1, &Proc_5CD150, node, nullptr);
            }
            t->DecreaseStateMessageCount();
            return;
        }
        Node* const src = ParamNode(node, 0x14c);
        if (src)
        {
            uint32_t pos[3] = { 0, 0, 0 };
            WorldPos3(src, pos);
            if (node)
            {
                node->_86B4B0(0x3b);
                if (node->m_Parameters)
                    for (int i = 0; i < 3; ++i)
                        node->m_Parameters[(0x110 / 4) + i] = pos[i];
            }
            if (!t->HasSavedCallStack())
            {
                Node* const dst = ParamNode(node, 0x230);
                if (dst)
                {
                    dst->_86B4B0(0x1a);
                    if (dst->m_Parameters)
                        dst->m_Parameters[0xa8 / 4] = ParamWord(node, 0x14c);
                }
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D69A0-0x5D6B4B (method id 0x609, handler
    // Proc_5D5E00): Helper_5C98C6(thread, &out); if out==1,
    // StoreMethodInformation(Proc_5D5E00, 0, &Proc_5D1170, node,
    // nullptr) via 0x48CE10 and Decrease. Else if
    // params[0x100] (float) >= params[0x2C]-params[0x30] (floats,
    // comiss/jb incl. unordered) and params[0x1B0]==0:
    // params[0x1AC]==0 -> Decrease; CurrentScriptNode re-stored
    // to the entry node; Helper_5C9950(thread, &out); out!=0 ->
    // Decrease; params[0x22C] TriggerGlobalScript(0x93)
    // (0x86A340), gated params[0x230] send -5 (0x869E60);
    // params[0x28]==4: node _86B4B0(0x87), params[0x270]=0.0f,
    // StoreMethodInformation(Proc_5D5E00, -1, &Proc_5CDE40, node,
    // nullptr) via 0x48CDF0; else Cache params[0x254] node
    // params[0x1C] send -4 with {11, params[0xD0]}, gated
    // StoreMethodInformation(Proc_5D5E00, -1, &Proc_5CD150, node,
    // nullptr). Else: trigger 0x93, gated send -5, gated
    // StoreMethodInformation(Proc_5D5E00, -1, &Proc_5D5E00, node,
    // nullptr). Then DecreaseStateMessageCount.
    static void State_5D69A0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D69A0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        uint32_t out1 = 0;
        Helper_5C98C6(t, &out1);
        if (out1 == 1)
        {
            t->StoreMethodInformation(&Proc_5D5E00, 0, &Proc_5D1170, node, nullptr);
            t->DecreaseStateMessageCount();
            return;
        }
        const float diff = ParamFloat(node, 0x2c) - ParamFloat(node, 0x30);
        if (ParamFloat(node, 0x100) >= diff && ParamWord(node, 0x1b0) == 0)
        {
            if (ParamWord(node, 0x1ac) == 0)
            {
                t->DecreaseStateMessageCount();
                return;
            }
            ScriptThread::CurrentScriptNode = node;
            uint32_t out2 = 1;
            Helper_5C9950(t, &out2);
            if (out2 != 0)
            {
                t->DecreaseStateMessageCount();
                return;
            }
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            if (ParamWord(node, 0x28) == 4)
            {
                if (node)
                {
                    node->_86B4B0(0x87);
                    if (node->m_Parameters)
                        *reinterpret_cast<float*>(&node->m_Parameters[0x270 / 4]) = 0.0f;
                }
                t->StoreMethodInformation(&Proc_5D5E00, -1, &Proc_5CDE40, node, nullptr);
            }
            else
            {
                uint32_t buf[2] = { 0xb, ParamWord(node, 0xd0) };
                SendScript((Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
                if (t->HasSavedCallStack())
                {
                    t->DecreaseStateMessageCount();
                    return;
                }
                t->StoreMethodInformation(&Proc_5D5E00, -1, &Proc_5CD150, node, nullptr);
            }
        }
        else
        {
            Node* const target = ParamNode(node, 0x22c);
            if (target)
                target->TriggerGlobalScript(0x93, nullptr);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (t->HasSavedCallStack())
            {
                t->DecreaseStateMessageCount();
                return;
            }
            t->StoreMethodInformation(&Proc_5D5E00, -1, &Proc_5D5E00, node, nullptr);
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D1C70: params[0x240] node send -12 (0x869E60 thunk
    // -> Scriptbaked::_48A7E0(node, -12, nullptr)), then
    // DecreaseStateMessageCount (method id 0x609, handler Proc_5E6E30).
    static void State_5D1C70(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D1C70\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        SendScript(ParamNode(node, 0x240), -12, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DCB70: StoreMethodInformation(Proc_5CA6E0, -1, &Proc_5DC360,
    // CurrentScriptNode, nullptr) via 0x48CDF0, then
    // DecreaseStateMessageCount (method id 0x60A).
    static void State_5DCB70(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DCB70\n");
        t->StoreMethodInformation(&Proc_5CA6E0, -1, &Proc_5DC360,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CD110: local slot 0 (at CurrentLocalOffset) = 0.0f
    // (movss xmm0), CurrentScriptNode->TriggerGlobalScript(0x5F0,
    // nullptr) (0x86A340), then DecreaseStateMessageCount (method id
    // 0x60A, handler Proc_5CCF40).
    static void State_5CD110(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CD110\n");
        t->CurrentLocalSlot(0) = 0;
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node)
            node->TriggerGlobalScript(0x5f0, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CF7E0: if local slot 3 (at CurrentLocalOffset+3) != 0,
    // skip to DecreaseStateMessageCount. Else: params[0x230] node
    // _86B4B0(0x19), params[0xA4]=1; v0..v2 = params[0x234] node
    // params[0x28..0x30]; _86B4B0(0x1B), params[0xAC..0xB4]=v0..v2;
    // then DecreaseStateMessageCount (method id 0x60A,
    // handler Proc_5DCBD0). Null guards are port-side.
    static void State_5CF7E0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CF7E0\n");
        if (t->CurrentLocalSlot(3) == 0)
        {
            Node* const node = ScriptThread::CurrentScriptNode;
            Node* const src = ParamNode(node, 0x234);
            Node* const dst = ParamNode(node, 0x230);
            uint32_t v[3] = { 0, 0, 0 };
            if (src && src->m_Parameters)
                for (int i = 0; i < 3; ++i)
                    v[i] = src->m_Parameters[(0x28 / 4) + i];
            if (dst)
            {
                dst->_86B4B0(0x19);
                if (dst->m_Parameters)
                    dst->m_Parameters[0xa4 / 4] = 1;
                dst->_86B4B0(0x1b);
                if (dst->m_Parameters)
                    for (int i = 0; i < 3; ++i)
                        dst->m_Parameters[(0xac / 4) + i] = v[i];
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5CA990: params[0x230] node _86B4B0(0x1A),
    // its params[0xA8]=0; StoreMethodInformation(Proc_5CA840,
    // -1, nullptr, node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x60A, handler
    // Proc_5CA840).
    static void State_5CA990(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CA990\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const dst = ParamNode(node, 0x230);
        if (dst)
        {
            dst->_86B4B0(0x1a);
            if (dst->m_Parameters)
                dst->m_Parameters[0xa8 / 4] = 0;
        }
        t->StoreMethodInformation(&Proc_5CA840, -1, nullptr, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DCBA0: StoreMethodInformation(Proc_5CA6E0, -1, &Proc_5DC360,
    // CurrentScriptNode, nullptr) via 0x48CDF0, then
    // DecreaseStateMessageCount (method id 0x60B).
    static void State_5DCBA0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DCBA0\n");
        t->StoreMethodInformation(&Proc_5CA6E0, -1, &Proc_5DC360,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DE170: StoreMethodInformation(Proc_5DDA80, -1, &Proc_5DCBD0,
    // CurrentScriptNode, nullptr) via 0x48CDF0, then
    // DecreaseStateMessageCount (method id 0x60B).
    static void State_5DE170(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DE170\n");
        t->StoreMethodInformation(&Proc_5DDA80, -1, &Proc_5DCBD0,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DE260: params[0x22C] TriggerGlobalScript(0x93);
    // if [thread+0x3C]==0, params[0x230] send -5 (0x869E60);
    // if still none: saved = (params[0xD8]==2 || (params[0xF0]!=0
    // and params[0x238]-node params[0x20]!=0)) ? Proc_5CA840 :
    // Proc_5DCBD0; StoreMethodInformation(Proc_5D5E00, -1, saved,
    // node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x60B, handler
    // Proc_5D5E00).
    static void State_5DE260(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DE260\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const target = ParamNode(node, 0x22c);
        if (target)
            target->TriggerGlobalScript(0x93, nullptr);
        if (!t->HasSavedCallStack())
        {
            SendScript(ParamNode(node, 0x230), -5, nullptr);
            if (!t->HasSavedCallStack())
            {
                void (*savedProc)(ScriptThread*) = &Proc_5DCBD0;
                if (node && (ParamWord(node, 0xd8) == 2 ||
                             (ParamWord(node, 0xf0) != 0 &&
                              ParamWord(ParamNode(node, 0x238), 0x20) != 0)))
                    savedProc = &Proc_5CA840;
        t->StoreMethodInformation(&Proc_5D5E00, -1, savedProc, node, nullptr);
            }
        }
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DE300: if params[0xD8]==2 Store(Proc_5CFF40, -1,
    // &Proc_5CA840, node, nullptr) else Store(Proc_5CFF40, -1,
    // &Proc_5DCBD0, node, nullptr) (both via 0x48CDF0); then
    // DecreaseStateMessageCount (method id 0x60B, handler
    // Proc_5CFF40).
    static void State_5DE300(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DE300\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        if (node && ParamWord(node, 0xd8) == 2)
        t->StoreMethodInformation(&Proc_5CFF40, -1, &Proc_5CA840, node, nullptr);
        else if (node)
        t->StoreMethodInformation(&Proc_5CFF40, -1, &Proc_5DCBD0, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E6D50: StoreMethodInformation(Proc_5CCC60, -1, &Proc_5DE530,
    // CurrentScriptNode, nullptr) via 0x48CDF0, then
    // DecreaseStateMessageCount (method id 0x60C).
    static void State_5E6D50(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E6D50\n");
        t->StoreMethodInformation(&Proc_5CCC60, -1, &Proc_5DE530,
                                  ScriptThread::CurrentScriptNode, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E6D80: params[0x230] _86B4B0(0x19), params[0xA4]=0;
    // v=params[0x234] params[8]; params[0x230] _86B4B0(0x1A),
    // params[0xA8]=v; params[0x23C] _86B4B0(0x18), params[0x9C]=0;
    // if params[0xAC]==0, StoreMethodInformation(Proc_5DCBD0, -1,
    // &Proc_5DDA80, node, nullptr) via 0x48CDF0; then
    // DecreaseStateMessageCount (method id 0x60D, handler
    // Proc_5DCBD0).
    static void State_5E6D80(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E6D80\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const dst230 = ParamNode(node, 0x230);
        Node* const dst23c = ParamNode(node, 0x23c);
        const uint32_t v = ParamWord(ParamNode(node, 0x234), 0x8);
        if (dst230)
        {
            dst230->_86B4B0(0x19);
            if (dst230->m_Parameters)
                dst230->m_Parameters[0xa4 / 4] = 0;
            dst230->_86B4B0(0x1a);
            if (dst230->m_Parameters)
                dst230->m_Parameters[0xa8 / 4] = v;
        }
        if (dst23c)
        {
            dst23c->_86B4B0(0x18);
            if (dst23c->m_Parameters)
                dst23c->m_Parameters[0x9c / 4] = 0;
        }
        if (node && ParamWord(node, 0xac) == 0)
        t->StoreMethodInformation(&Proc_5DCBD0, -1, &Proc_5DDA80, node, nullptr);
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DE1A0: s=params[0x234] node; if s params[8]==0
    // skip to Decrease. f=params[0xFC] (float), sq=f*f;
    // sf=s params[0x10] (float); if sf>sq and params[0xF0]==0,
    // Store(Proc_5CA840,-1,&Proc_5DDA80) and Decrease; else
    // saved = params[0xAC]==0 ? Proc_5D5E00 : Proc_5CFF40,
    // Store(Proc_5CA840,-1,saved) (all via 0x48CDF0); then
    // DecreaseStateMessageCount (method id 0x60D, handler
    // Proc_5CA840).
    static void State_5DE1A0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DE1A0\n");
        Node* const node = ScriptThread::CurrentScriptNode;
        Node* const src = ParamNode(node, 0x234);
        if (ParamWord(src, 0x8) != 0)
        {
            const float f = ParamFloat(node, 0xfc);
            const float sq = f * f;
            const float sf = ParamFloat(src, 0x10);
            if (sf > sq && ParamWord(node, 0xf0) == 0)
            {
        t->StoreMethodInformation(&Proc_5CA840, -1, &Proc_5DDA80, node, nullptr);
                t->DecreaseStateMessageCount();
                return;
            }
            void (*savedProc)(ScriptThread*) =
                (node && ParamWord(node, 0xac) == 0) ? &Proc_5D5E00 : &Proc_5CFF40;
        t->StoreMethodInformation(&Proc_5CA840, -1, savedProc, node, nullptr);
        }
        t->DecreaseStateMessageCount();
    }

public:
    character_sentry_ai() : Scriptbaked("character_sentry_ai", "Node", false, true)
    {
        field_60 = &Proc_5C90F0;
        AddMember(0x373, nullptr, 0);
        AddMember(0x36e, nullptr, 0);
        AddMember(0x619, (char*)"100.000000", 0);
        AddMember(0x618, nullptr, 0);
        AddMember(0x610, nullptr, 0);
        AddMember(0x151d, nullptr, 0);
        AddMember(0x1582, nullptr, 0);
        AddMember(0x1583, (char*)"45.000000", 0);
        AddMember(0xa2b, nullptr, 0);
        AddMember(0x1444, nullptr, 0);
        AddMember(0x1445, nullptr, 0);
        AddMember(0x1446, nullptr, 0);
        AddMember(0x1447, nullptr, 0);
        AddMember(0x1448, nullptr, 0);
        AddMember(0x1584, nullptr, 0);
        AddMember(0x1449, nullptr, 0);
        AddMember(0x144a, nullptr, 0);
        AddMember(0x144b, nullptr, 0);
        AddMember(0x144c, nullptr, 0);
        AddMember(0x144d, nullptr, 0);
        AddMember(0x144e, nullptr, 0);
        AddMember(0x144f, nullptr, 0);
        AddMember(0x1450, nullptr, 0);
        AddMember(0x1451, nullptr, 0);
        AddMember(0x1452, nullptr, 0);
        AddMember(0x1453, nullptr, 0);
        AddMember(0x1454, nullptr, 0);
        AddMember(0x1455, nullptr, 0);
        AddMember(0x1456, nullptr, 0);
        AddMember(0x1457, nullptr, 0);
        AddMember(0x1458, nullptr, 0);
        AddMember(0x1459, nullptr, 0);
        AddMember(0x145a, nullptr, 0);
        AddMember(0x145b, nullptr, 0);
        AddMember(0x1556, nullptr, 0);
        AddMember(0x1585, (char*)"5.000000", 0);
        AddMember(0x1586, (char*)"75.000000", 0);
        AddMember(0x29e, (char*)"false", 0);
        AddMember(0x145c, nullptr, 0);
        AddMember(0x2a3, (char*)"1.000000", 0);
        AddMember(0x2a4, (char*)"1.000000", 0);
        AddMember(0x2a2, nullptr, 0);
        AddMember(0x290, (char*)"0.000000", 0);
        AddMember(0x1555, nullptr, 0);
        AddMember(0x285, nullptr, 0);
        AddMember(0x28f, nullptr, 0);
        AddMember(0x295, nullptr, 0);
        AddMember(0x296, nullptr, 0);
        AddMember(0x297, nullptr, 0);
        AddMember(0x298, nullptr, 0);
        AddMember(0xac3, nullptr, 0);
        AddMember(0x293, nullptr, 0);
        AddMember(0x294, nullptr, 0);
        AddMember(0x1587, nullptr, 0);
        AddMember(0x1588, nullptr, 0);
        AddMember(0x1589, nullptr, 0);
        AddMember(0x299, nullptr, 0);
        AddMember(0x29a, nullptr, 0);
        AddMember(0x29b, nullptr, 0);
        AddMember(0x158a, nullptr, 0);
        AddMember(0x158b, (char*)"0.000000", 0);
        AddMember(0x158c, (char*)"false", 0);
        AddMember(0x158d, (char*)"false", 0);
        AddMember(0x158e, (char*)"false", 0);
        AddMember(0x158f, nullptr, 0);
        AddMember(0x1590, nullptr, 0);
        AddMember(0x1591, nullptr, 0);
        AddMember(0x64a, nullptr, 0);
        AddMember(0x64b, nullptr, 0);
        AddMember(0x64c, nullptr, 0);
        AddMember(0x64d, nullptr, 0);
        AddMember(0x64e, nullptr, 0);
        AddMember(0x64f, nullptr, 0);
        AddMember(0x650, nullptr, 0);
        AddMember(0x1592, nullptr, 0);
        AddMember(0x1593, nullptr, 0);
        AddMember(0x151a, (char*)"false", 0);
        AddMember(0x2a6, nullptr, 0);
        AddMember(0x2a7, nullptr, 0);
        AddMember(0x11a9, nullptr, 0);
        AddMember(0x8a5, nullptr, 0);
        AddMember(0x8a1, nullptr, 0);
        AddMember(0x8a2, nullptr, 0);
        AddMember(0x1594, nullptr, 0);
        AddMember(0x12c0, nullptr, 0);
        AddMember(0x1595, nullptr, 0);
        AddMember(0x1596, nullptr, 0);
        AddMember(0x1597, nullptr, 0);
        AddMember(0x1598, nullptr, 0);
        AddMember(0xacb, (char*)"false", 0);
        AddMember(0x29f, nullptr, 0);
        AddMember(0x1599, nullptr, 0);
        AddMember(0x159a, nullptr, 0);
        AddMember(0x159b, nullptr, 0);
        AddMember(0x159c, nullptr, 0);
        AddMember(0x159d, nullptr, 0);
        AddMember(0x159e, (char*)"0", 0);
        AddMember(0x159f, (char*)"true", 0);
        AddMember(0xa7a, nullptr, 0);
        AddMember(0x15a0, nullptr, 0);
        AddMember(0x15a1, nullptr, 0);
        AddMember(0x15a2, nullptr, 0);
        AddMember(0x15a3, nullptr, 0);
        AddMember(0x15a4, (char*)"false", 0);
        AddMember(0x1540, nullptr, 0);
        AddMember(0x15a5, nullptr, 0);
        AddMember(0x15a6, nullptr, 0);
        AddMember(0xac5, nullptr, 0);
        AddMember(0x15a7, nullptr, 0);
        AddMember(0x15a8, nullptr, 0);
        AddMember(0x15a9, nullptr, 0);
        AddMember(0x15aa, (char*)"false", 0);
        AddMember(0x15ab, nullptr, 0);
        AddMember(0x1293, nullptr, 0);
        AddMember(0x15ac, nullptr, 0);
        AddMember(0x15ad, nullptr, 0);
        AddMember(0x2a5, (char*)"49.000000", 0);
        AddMember(0x15ae, (char*)"false", 0);
        AddMember(0x62c, nullptr, 0);
        AddMember(0xf5, nullptr, 0);
        AddMember(0xad5, nullptr, 0);
        AddMember(0xd68, nullptr, 0);
        AddMember(0x1532, nullptr, 0);
        AddMember(0x1533, nullptr, 0);
        AddMember(0x15af, nullptr, 0);
        AddMember(0x1443, (char*)"0", 0);
        AddMember(0xaeb, (char*)"4", 0);
        AddMember(0x15b0, (char*)"true", 0);
        AddMember(0x15b1, nullptr, 0);
        AddMember(0x15b2, nullptr, 0);
        AddMember(0x15b3, nullptr, 0);
        AddMember(0x15b4, nullptr, 0);
        AddMember(0x154e, (char*)"0.000000", 0);
        AddMember(0x674, (char*)"false", 0);
        AddMember(0x15b5, nullptr, 0);
        AddMember(0x15b6, (char*)"0.000000", 0);

        AddMethod(0x11e, &Proc_5C9C90, &State_5E8270);
        AddMethod(0x11f, &Proc_5E79B0, &State_5E7B80);
        AddMethod(0x13a, &Proc_5C90F0, &State_5CA9E0);
        AddMethod(0x13c, &Proc_5C90F0, &State_5C9160);
        AddMethod(0x17a, &Proc_5DC360, &State_5E7CA0);
        AddMethod(0x183, &Proc_5E3210, &State_5E34F0);
        AddMethod(0x18c, &Proc_5E3210, &State_5E5980);
        AddMethod(0x193, &Proc_5CAA40, &State_5E59E0);
        AddMethod(0x193, &Proc_5C9D30, &State_5C9E90);
        AddMethod(0x19f, &Proc_5DC360, &State_5E6C40);
        AddMethod(0x233, &Proc_5E3210, &State_5E3370);
        AddMethod(0x238, &Proc_5E79B0, &State_5CACE0);
        AddMethod(0x242, &Proc_5E79B0, &State_5E7BE0);
        AddMethod(0x252, &Proc_5E3210, &State_5CB7B0);
        AddMethod(0x27b, &Proc_5DCBD0, &State_5DDA30);
        AddMethod(0x27b, &Proc_5DDA80, &State_5DE0C0);
        AddMethod(0x27b, &Proc_5CFF40, &State_5D0700);
        AddMethod(0x291, &Proc_5DE530, &State_5DF580);
        AddMethod(0x296, &Proc_5DDA80, &State_5CF870);
        AddMethod(0x296, &Proc_5D5E00, &State_5CF8D0);
        AddMethod(0x296, &Proc_5D0890, &State_5D1150);
        AddMethod(0x2fa, &Proc_5E3210, &State_5E3400);
        AddMethod(0x2fb, &Proc_5DC360, &State_5E6B60);
        AddMethod(0x2fb, &Proc_5DE530, &State_5DF4E0);
        AddMethod(0x331, &Proc_5E79B0, &State_5D5C00);
        AddMethod(0x35f, &Proc_5E3210, &State_5E3520);
        AddMethod(0x4d9, &Proc_5DC360, &State_5E6D00);
        AddMethod(0x4d9, &Proc_5DE530, &State_5E78F0);
        AddMethod(0x4df, &Proc_5E0430, &State_5D1D50);
        AddMethod(0x524, &Proc_5E3210, &State_5CB180);
        AddMethod(0x534, &Proc_5E3210, &State_5E3580);
        AddMethod(0x534, &Proc_5CA6E0, &State_5DCB20);
        AddMethod(0x534, &Proc_5D6B70, &State_5D1DB0);
        AddMethod(0x57d, &Proc_5DC360, &State_5CCC30);
        AddMethod(0x584, &Proc_5E3210, &State_5CB020);
        AddMethod(0x587, &Proc_5D5E00, &State_5CFA80);
        AddMethod(0x587, &Proc_5CFF40, &State_5D0350);
        AddMethod(0x589, &Proc_5D5E00, &State_5CFE30);
        AddMethod(0x589, &Proc_5CFF40, &State_5DE360);
        AddMethod(0x58b, &Proc_5CFF40, &State_5D0730);
        AddMethod(0x5a6, &Proc_5E3210, &State_5CB130);
        AddMethod(0x5ae, &Proc_5CFF40, &State_5D02C0);
        AddMethod(0x5b2, &Proc_5E3210, &State_5E33D0);
        AddMethod(0x5da, &Proc_5DE530, &State_5DF510);
        AddMethod(0x5de, &Proc_5DC360, &State_5E6AE0);
        AddMethod(0x5e1, &Proc_5D8E20, &State_5DC2B0);
        AddMethod(0x5e2, &Proc_5D8E20, &State_5E63E0);
        AddMethod(0x5e2, &Proc_5E5B70, &State_5E5D80);
        AddMethod(0x5e2, &Proc_5CB960, &State_5CCB10);
        AddMethod(0x5e2, &Proc_5CD150, &State_5CDC60);
        AddMethod(0x5e2, &Proc_5CDE40, &State_5CF5D0);
        AddMethod(0x5e2, &Proc_5DCBD0, &State_5DD5F0);
        AddMethod(0x5e2, &Proc_5DDA80, &State_5DE0F0);
        AddMethod(0x5e2, &Proc_5CA840, &State_5C9740);
        AddMethod(0x5e2, &Proc_5D5E00, &State_5CF8F0);
        AddMethod(0x5e2, &Proc_5D0890, &State_5D10F0);
        AddMethod(0x5e2, &Proc_5D1170, &State_5DE4A0);
        AddMethod(0x5e2, &Proc_5E6E30, &State_5E75A0);
        AddMethod(0x5e2, &Proc_5E0430, &State_5E1C40);
        AddMethod(0x5e2, &Proc_5E1CE0, &State_5E31A0);
        AddMethod(0x5e2, &Proc_5D1E00, &State_5D2570);
        AddMethod(0x5e7, &Proc_5E79B0, &State_5CAEA0);
        AddMethod(0x5e8, &Proc_5DC360, &State_5E6B20);
        AddMethod(0x5e9, &Proc_5DC360, &State_5E7C60);
        AddMethod(0x5f0, &Proc_5DE530, &State_5DF5F0);
        AddMethod(0x5f4, &Proc_5DE530, &State_5E78C0);
        AddMethod(0x5f5, &Proc_5DE530, &State_5D6B50);
        AddMethod(0x5fb, &Proc_5DE530, &State_5E7950);
        AddMethod(0x5fd, &Proc_5E79B0, &State_5CAD10);
        AddMethod(0x5fe, &Proc_5E79B0, &State_5E7BB0);
        AddMethod(0x5ff, &Proc_5E3210, &State_5CB160);
        AddMethod(0x600, &Proc_5E3210, &State_5E3430);
        AddMethod(0x601, &Proc_5E3210, &State_5E3550);
        AddMethod(0x602, &Proc_5E3210, &State_5D8B50);
        AddMethod(0x603, &Proc_5D8E20, &State_5E6AA0);
        AddMethod(0x603, &Proc_5E5B70, &State_5CB7D0);
        AddMethod(0x603, &Proc_5CB960, &State_5CCBF0);
        AddMethod(0x603, &Proc_5CD150, &State_5CDD80);
        AddMethod(0x603, &Proc_5CDE40, &State_5CF6F0);
        AddMethod(0x603, &Proc_5DCBD0, &State_5CF760);
        AddMethod(0x603, &Proc_5DDA80, &State_5CF890);
        AddMethod(0x603, &Proc_5CA840, &State_5C9780);
        AddMethod(0x603, &Proc_5D5E00, &State_5CFA40);
        AddMethod(0x603, &Proc_5CFF40, &State_5D0280);
        AddMethod(0x603, &Proc_5D0890, &State_5D1110);
        AddMethod(0x603, &Proc_5D1170, &State_5D1BF0);
        AddMethod(0x603, &Proc_5E6E30, &State_5D1C50);
        AddMethod(0x603, &Proc_5E0430, &State_5D1D10);
        AddMethod(0x603, &Proc_5E1CE0, &State_5D1D70);
        AddMethod(0x604, &Proc_5D8E20, &State_5E6A50);
        AddMethod(0x604, &Proc_5E5B70, &State_5CB7F0);
        AddMethod(0x604, &Proc_5CB960, &State_5CCC10);
        AddMethod(0x604, &Proc_5CD150, &State_5CDDA0);
        AddMethod(0x604, &Proc_5CDE40, &State_5CF710);
        AddMethod(0x604, &Proc_5DCBD0, &State_5CF730);
        AddMethod(0x604, &Proc_5DDA80, &State_5CF8B0);
        AddMethod(0x604, &Proc_5CA840, &State_5C97A0);
        AddMethod(0x604, &Proc_5D5E00, &State_5CFA60);
        AddMethod(0x604, &Proc_5CFF40, &State_5D02A0);
        AddMethod(0x604, &Proc_5D0890, &State_5D1130);
        AddMethod(0x604, &Proc_5D1170, &State_5D1C10);
        AddMethod(0x604, &Proc_5E6E30, &State_5D1C30);
        AddMethod(0x604, &Proc_5E0430, &State_5D1D30);
        AddMethod(0x604, &Proc_5E1CE0, &State_5D1D90);
        AddMethod(0x605, &Proc_5E5B70, &State_5CB810);
        AddMethod(0x606, &Proc_5D8E20, &State_5CB830);
        AddMethod(0x606, &Proc_5CD150, &State_5CDDC0);
        AddMethod(0x606, &Proc_5E6E30, &State_5E77A0);
        AddMethod(0x606, &Proc_5D1E00, &State_5D25D0);
        AddMethod(0x607, &Proc_5D8E20, &State_5DC2E0);
        AddMethod(0x607, &Proc_5E6E30, &State_5D1C90);
        AddMethod(0x608, &Proc_5DC360, &State_5E6BB0);
        AddMethod(0x608, &Proc_5DCBD0, &State_5CF780);
        AddMethod(0x608, &Proc_5CA840, &State_5C97C0);
        AddMethod(0x609, &Proc_5DC360, &State_5E7D50);
        AddMethod(0x609, &Proc_5CCF40, &State_5CD0D0);
        AddMethod(0x609, &Proc_5CD150, &State_5CDDF0);
        AddMethod(0x609, &Proc_5DCBD0, &State_5DD870);
        AddMethod(0x609, &Proc_5DDA80, &State_5DDF00);
        AddMethod(0x609, &Proc_5CA840, &State_5D5C40);
        AddMethod(0x609, &Proc_5D5E00, &State_5D69A0);
        AddMethod(0x609, &Proc_5E6E30, &State_5D1C70);
        AddMethod(0x60a, &Proc_5CA6E0, &State_5DCB70);
        AddMethod(0x60a, &Proc_5CCF40, &State_5CD110);
        AddMethod(0x60a, &Proc_5DCBD0, &State_5CF7E0);
        AddMethod(0x60a, &Proc_5CA840, &State_5CA990);
        AddMethod(0x60b, &Proc_5CA6E0, &State_5DCBA0);
        AddMethod(0x60b, &Proc_5DDA80, &State_5DE170);
        AddMethod(0x60b, &Proc_5D5E00, &State_5DE260);
        AddMethod(0x60b, &Proc_5CFF40, &State_5DE300);
        AddMethod(0x60c, &Proc_5CCC60, &State_5E6D50);
        AddMethod(0x60d, &Proc_5DCBD0, &State_5E6D80);
        AddMethod(0x60d, &Proc_5CA840, &State_5DE1A0);

        AddLocal(&Proc_5C90F0, nullptr);
        AddLocal(&Proc_5C9C90, nullptr);
        AddLocal(&Proc_5E79B0, tEntity);
        AddLocal(&Proc_5E79B0, tEntity);
        AddLocal(&Proc_5E79B0, tINTEGER);
        AddLocal(&Proc_5E79B0, tTRUTH);
        AddLocal(&Proc_5E3210, tEntity);
        AddLocal(&Proc_5E3210, tINTEGER);
        AddLocal(&Proc_5E3210, tINTEGER);
        AddLocal(&Proc_5E3210, tTRUTH);
        AddLocal(&Proc_5E3210, tVECTOR);
        AddLocal(&Proc_5E3210, tTRUTH);
        AddLocal(&Proc_5E3210, tINTEGER);
        AddLocal(&Proc_5E3210, tINTEGER);
        AddLocal(&Proc_5E3210, tEntity);
        AddLocal(&Proc_5E3210, tINTEGER);
        AddLocal(&Proc_5E3210, tINTEGER);
        AddLocal(&Proc_5E3210, tINTEGER);
        AddLocal(&Proc_5E3210, tTRUTH);
        AddLocal(&Proc_5E3210, tEntity);
        AddLocal(&Proc_5E3210, tINTEGER);
        AddLocal(&Proc_5E3210, tNUMBER);
        AddLocal(&Proc_5E3210, tNUMBER);
        AddLocal(&Proc_5E3210, tTRUTH);
        AddLocal(&Proc_5E3210, tVECTOR);
        AddLocal(&Proc_5E3210, tTRUTH);
        AddLocal(&Proc_5E3210, tNUMBER);
        AddLocal(&Proc_5E3210, tEntity);
        AddLocal(&Proc_5E3210, tEntity);
        AddLocal(&Proc_5E3210, tEntity);
        AddLocal(&Proc_5E3210, tINTEGER);
        AddLocal(&Proc_5E3210, tINTEGER);
        AddLocal(&Proc_5E3210, tVECTOR);
        AddLocal(&Proc_5E3210, tINTEGER);
        AddLocal(&Proc_5CAA40, nullptr);
        AddLocal(&Proc_5C9D30, nullptr);
        AddLocal(&Proc_5C9EC0, nullptr);
        AddLocal(&Proc_5C9FE0, nullptr);
        AddLocal(&Proc_5E5A20, nullptr);
        AddLocal(&Proc_5D8B80, nullptr);
        AddLocal(&Proc_5E5B70, tVECTOR);
        AddLocal(&Proc_5E5B70, tVECTOR);
        AddLocal(&Proc_5E5B70, tVECTOR);
        AddLocal(&Proc_5E5B70, tTRUTH);
        AddLocal(&Proc_5D8E20, tTRUTH);
        AddLocal(&Proc_5D8E20, tTRUTH);
        AddLocal(&Proc_5D8E20, tTRUTH);
        AddLocal(&Proc_5D8E20, tEntity);
        AddLocal(&Proc_5D8E20, tEntity);
        AddLocal(&Proc_5D8E20, tINTEGER);
        AddLocal(&Proc_5D8E20, tTRUTH);
        AddLocal(&Proc_5D8E20, tVECTOR);
        AddLocal(&Proc_5D8E20, tVECTOR);
        AddLocal(&Proc_5D8E20, tVECTOR);
        AddLocal(&Proc_5D8E20, tTRUTH);
        AddLocal(&Proc_5D8E20, tNUMBER);
        AddLocal(&Proc_5D8E20, tNUMBER);
        AddLocal(&Proc_5D8E20, tNUMBER);
        AddLocal(&Proc_5D8E20, tINTEGER);
        AddLocal(&Proc_5D8E20, tEntity);
        AddLocal(&Proc_5D8E20, tNUMBER);
        AddLocal(&Proc_5D8E20, (DataType*)GlobalScriptsArray[65]);
        AddLocal(&Proc_5D8E20, tINTEGER);
        AddLocal(&Proc_5D8E20, (DataType*)GlobalScriptsArray[65]);
        AddLocal(&Proc_5D8E20, (DataType*)GlobalScriptsArray[65]);
        AddLocal(&Proc_5CB960, tTRUTH);
        AddLocal(&Proc_5CB960, tNUMBER);
        AddLocal(&Proc_5CB960, tNUMBER);
        AddLocal(&Proc_5CB960, tNUMBER);
        AddLocal(&Proc_5CB960, tVECTOR);
        AddLocal(&Proc_5CB960, tNUMBER);
        AddLocal(&Proc_5CB960, tNUMBER);
        AddLocal(&Proc_5CB960, tTRUTH);
        AddLocal(&Proc_5CB960, tTRUTH);
        AddLocal(&Proc_5CB960, tVECTOR);
        AddLocal(&Proc_5DC360, tEntity);
        AddLocal(&Proc_5DC360, tTRUTH);
        AddLocal(&Proc_5DC360, tINTEGER);
        AddLocal(&Proc_5DC360, tINTEGER);
        AddLocal(&Proc_5DC360, tVECTOR);
        AddLocal(&Proc_5CA6E0, nullptr);
        AddLocal(&Proc_5CCC60, tTRUTH);
        AddLocal(&Proc_5CCF40, tNUMBER);
        AddLocal(&Proc_5CCF40, tINTEGER);
        AddLocal(&Proc_5CD150, tINTEGER);
        AddLocal(&Proc_5CD150, tNUMBER);
        AddLocal(&Proc_5CD150, tNUMBER);
        AddLocal(&Proc_5CD150, tNUMBER);
        AddLocal(&Proc_5CD150, tNUMBER);
        AddLocal(&Proc_5CD150, tNUMBER);
        AddLocal(&Proc_5CD150, tNUMBER);
        AddLocal(&Proc_5CD150, tEntity);
        AddLocal(&Proc_5CD150, tVECTOR);
        AddLocal(&Proc_5CD150, tNUMBER);
        AddLocal(&Proc_5CDE40, tINTEGER);
        AddLocal(&Proc_5CDE40, tNUMBER);
        AddLocal(&Proc_5CDE40, tNUMBER);
        AddLocal(&Proc_5CDE40, tNUMBER);
        AddLocal(&Proc_5CDE40, tEntity);
        AddLocal(&Proc_5CDE40, tVECTOR);
        AddLocal(&Proc_5CDE40, tVECTOR);
        AddLocal(&Proc_5CDE40, tVECTOR);
        AddLocal(&Proc_5CDE40, tNUMBER);
        AddLocal(&Proc_5CDE40, tEntity);
        AddLocal(&Proc_5CDE40, tNUMBER);
        AddLocal(&Proc_5CDE40, tNUMBER);
        AddLocal(&Proc_5CDE40, tVECTOR);
        AddLocal(&Proc_5CDE40, tVECTOR);
        AddLocal(&Proc_5DCBD0, tTRUTH);
        AddLocal(&Proc_5DCBD0, tTRUTH);
        AddLocal(&Proc_5DCBD0, tINTEGER);
        AddLocal(&Proc_5DCBD0, tTRUTH);
        AddLocal(&Proc_5DCBD0, tNUMBER);
        AddLocal(&Proc_5DCBD0, tINTEGER);
        AddLocal(&Proc_5DCBD0, tNUMBER);
        AddLocal(&Proc_5DDA80, tTRUTH);
        AddLocal(&Proc_5DDA80, tTRUTH);
        AddLocal(&Proc_5DDA80, tNUMBER);
        AddLocal(&Proc_5DDA80, tNUMBER);
        AddLocal(&Proc_5DDA80, tTRUTH);
        AddLocal(&Proc_5DDA80, tNUMBER);
        AddLocal(&Proc_5CA840, nullptr);
        AddLocal(&Proc_5D5E00, tQUATERNION);
        AddLocal(&Proc_5D5E00, tTRUTH);
        AddLocal(&Proc_5D5E00, tQUATERNION);
        AddLocal(&Proc_5D5E00, tNUMBER);
        AddLocal(&Proc_5D5E00, tNUMBER);
        AddLocal(&Proc_5D5E00, tNUMBER);
        AddLocal(&Proc_5D5E00, tINTEGER);
        AddLocal(&Proc_5D5E00, tNUMBER);
        AddLocal(&Proc_5D5E00, tINTEGER);
        AddLocal(&Proc_5D5E00, tNUMBER);
        AddLocal(&Proc_5D5E00, tNUMBER);
        AddLocal(&Proc_5D5E00, tTRUTH);
        AddLocal(&Proc_5D5E00, tNUMBER);
        AddLocal(&Proc_5CFF40, tTRUTH);
        AddLocal(&Proc_5CFF40, tQUATERNION);
        AddLocal(&Proc_5CFF40, tQUATERNION);
        AddLocal(&Proc_5CFF40, tNUMBER);
        AddLocal(&Proc_5CFF40, tINTEGER);
        AddLocal(&Proc_5CFF40, tINTEGER);
        AddLocal(&Proc_5CFF40, tINTEGER);
        AddLocal(&Proc_5CFF40, tINTEGER);
        AddLocal(&Proc_5D0890, tTRUTH);
        AddLocal(&Proc_5D0890, tTRUTH);
        AddLocal(&Proc_5D0890, tVECTOR);
        AddLocal(&Proc_5D0890, tNUMBER);
        AddLocal(&Proc_5D0890, tNUMBER);
        AddLocal(&Proc_5D1170, tVECTOR);
        AddLocal(&Proc_5D1170, tINTEGER);
        AddLocal(&Proc_5D1170, tNUMBER);
        AddLocal(&Proc_5D1170, tNUMBER);
        AddLocal(&Proc_5E6E30, tNUMBER);
        AddLocal(&Proc_5E6E30, tINTEGER);
        AddLocal(&Proc_5DE530, tTRUTH);
        AddLocal(&Proc_5DE530, tINTEGER);
        AddLocal(&Proc_5DE530, tTRUTH);
        AddLocal(&Proc_5DF660, (DataType*)GlobalScriptsArray[65]);
        AddLocal(&Proc_5DF660, tEntity);
        AddLocal(&Proc_5DF660, tINTEGER);
        AddLocal(&Proc_5DF660, tINTEGER);
        AddLocal(&Proc_5DF660, tTRUTH);
        AddLocal(&Proc_5DF660, tINTEGER);
        AddLocal(&Proc_5DF660, tINTEGER);
        AddLocal(&Proc_5DF660, tINTEGER);
        AddLocal(&Proc_5DF660, tINTEGER);
        AddLocal(&Proc_5DF660, tINTEGER);
        AddLocal(&Proc_5E0430, tTRUTH);
        AddLocal(&Proc_5E0430, tVECTOR);
        AddLocal(&Proc_5E0430, tINTEGER);
        AddLocal(&Proc_5E0430, tINTEGER);
        AddLocal(&Proc_5E0430, tINTEGER);
        AddLocal(&Proc_5E0430, tINTEGER);
        AddLocal(&Proc_5E0430, tNUMBER);
        AddLocal(&Proc_5E0430, tINTEGER);
        AddLocal(&Proc_5E1CE0, tVECTOR);
        AddLocal(&Proc_5E1CE0, tNUMBER);
        AddLocal(&Proc_5E1CE0, tNUMBER);
        AddLocal(&Proc_5E1CE0, tINTEGER);
        AddLocal(&Proc_5E1CE0, tINTEGER);
        AddLocal(&Proc_5E1CE0, tINTEGER);
        AddLocal(&Proc_5E1CE0, tINTEGER);
        AddLocal(&Proc_5D6B70, tNUMBER);
        AddLocal(&Proc_5D6B70, tINTEGER);
        AddLocal(&Proc_5D6B70, tNUMBER);
        AddLocal(&Proc_5D6B70, tTRUTH);
        AddLocal(&Proc_5D6B70, tEntity);
        AddLocal(&Proc_5D6B70, tTRUTH);
        AddLocal(&Proc_5D6B70, tVECTOR);
        AddLocal(&Proc_5D6B70, tEntity);
        AddLocal(&Proc_5D6B70, tTRUTH);
        AddLocal(&Proc_5D1E00, tVECTOR);

        CalculateSize();
    }

    static Scriptbaked* Create()
    {
        static Scriptbaked* inst = new character_sentry_ai();
        return inst;
    }
};

character_sentry_ai::Create();
