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
// sleep/frame-wait tails),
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

    // Native 0x5CB960 (registered handler, AddLocal x10): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5CB960(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CB960 stub\n");
        if (t)
            t->PopFromCallstack();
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

    // Native 0x5CD150 (registered handler, AddLocal x10): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5CD150(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CD150 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5CDE40 (registered handler, AddLocal x14): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5CDE40(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CDE40 stub\n");
        if (t)
            t->PopFromCallstack();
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
                    count = *(const int*)(uintptr_t)(listWord + 8) / elemSize;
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
                    const uint32_t inner = *(const uint32_t*)(uintptr_t)(listWord + 4);
                    const uint32_t data = inner ? *(const uint32_t*)(uintptr_t)(inner + 4) : 0;
                    if (data)
                        firstElem = *(const uint32_t*)(uintptr_t)data;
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

    // Native 0x5D6B70 (registered handler, AddLocal x9): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5D6B70(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5D6B70 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5D8B80 (saved-method target (AddLocal only), AddLocal x1): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5D8B80(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5D8B80 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5D8E20 (registered handler, AddLocal x21): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5D8E20(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5D8E20 stub\n");
        if (t)
            t->PopFromCallstack();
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
                const char* const base = (const char*)(uintptr_t)listWord;
                const int* const inner = *(const int* const*)(base + 4);
                const int* const data = inner ? *(const int* const*)((const char*)inner + 4) : nullptr;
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
            count = *(const int*)(uintptr_t)(listWord18c + 8) / elemSize65b;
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

    // Native 0x5DE530 (registered handler, AddLocal x3): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5DE530(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5DE530 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5DF660 (saved-method target (AddLocal only), AddLocal x10): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5DF660(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5DF660 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5E0430 (registered handler, AddLocal x8): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5E0430(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5E0430 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5E1CE0 (registered handler, AddLocal x7): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5E1CE0(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5E1CE0 stub\n");
        if (t)
            t->PopFromCallstack();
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

    // Native 0x5E6E30 (registered handler, AddLocal x2): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5E6E30(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5E6E30 stub\n");
        if (t)
            t->PopFromCallstack();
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

    // Native 0x5E7BE0 (method id 0x242, handler Proc_5E79B0): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5E7BE0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E7BE0 stub\n");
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
            const char* const base = (const char*)(uintptr_t)listWord;
            const int* const inner = *(const int* const*)(base + 4);
            const int* const data = inner ? *(const int* const*)((const char*)inner + 4) : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize * index);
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
            const char* const base = (const char*)(uintptr_t)listWord;
            const int* const inner = *(const int* const*)(base + 4);
            const int* const data = inner ? *(const int* const*)((const char*)inner + 4) : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize * index);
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
            count = *(const int*)(uintptr_t)(list4D4 + 8) / elemSize;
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

    // Native 0x5E3580 (method id 0x534, handler Proc_5E3210): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5E3580(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E3580 stub\n");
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
                        count = *(const int*)(uintptr_t)(listWord + 8) / elemSize;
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
                                const char* const base = (const char*)(uintptr_t)listWord;
                                const int* const inner = *(const int* const*)(base + 4);
                                const int* const data = inner ? *(const int* const*)((const char*)inner + 4) : nullptr;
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
                if (node)
                {
                    uint32_t buf1[1] = { ParamWord(node, 0x21c) };
                    node->_86B4B0(0x72);
                    if (listType)
                        listType->PerformOperation(3, buf1);
                    for (int i = 0; i < 5; ++i)
                    {
                        uint32_t buf2[2] = { 0, ParamWord(node, 0x21c) };
                        node->_86B4B0(0x72);
                        if (listType)
                            listType->PerformOperation(9, buf2);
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
    static void SetUsingModifiedFaction_5A1E00(Node* self, bool use)
        asm("_ZN20CharacterPlaceHolder23SetUsingModifiedFactionEb");

    // CharacterPlaceHolder::SetUsingSecretFaction (0x51D250,
    // TOD1/CharacterPlaceholder.cpp): same asm-shim situation as
    // SetUsingModifiedFaction_5A1E00 above.
    static void SetUsingSecretFaction_51D250(Node* self, bool use)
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
            SetUsingModifiedFaction_5A1E00(factionNode, true);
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

    // Native 0x5D6B50 (method id 0x5F5, handler Proc_5DE530): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5D6B50(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D6B50 stub\n");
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

    // Native 0x5D8B50 (method id 0x602, handler Proc_5E3210): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5D8B50(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D8B50 stub\n");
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
            const char* const base = (const char*)(uintptr_t)listWord;
            const int* const inner = *(const int* const*)(base + 4);
            const int* const data = inner ? *(const int* const*)((const char*)inner + 4) : nullptr;
            if (!data)
                return 0;
            return *(const uint32_t*)((const char*)data + elemSize * index);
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
                count = *(const int*)(uintptr_t)(listWord + 8) / elemSize65;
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
                SetUsingSecretFaction_51D250(secretNode, true);
            v = readProp5();
            Node* const factionNode = (Node*)(uintptr_t)(uint32_t)v;
            if (factionNode)
                SetUsingModifiedFaction_5A1E00(factionNode, true);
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
