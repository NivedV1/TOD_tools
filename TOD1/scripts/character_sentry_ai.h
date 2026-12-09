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
// [65]) and list(integer) PerformOperation body ([216]).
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

    // Native 0x5C9D30 (registered handler, AddLocal x1): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5C9D30(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5C9D30 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5C9EC0 (saved-method target (AddLocal only), AddLocal x1): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5C9EC0(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5C9EC0 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5C9FE0 (saved-method target (AddLocal only), AddLocal x1): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5C9FE0(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5C9FE0 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5CA6E0 (registered handler, AddLocal x1): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5CA6E0(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CA6E0 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5CA840 (registered handler, AddLocal x1): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5CA840(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CA840 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5CAA40 (registered handler, AddLocal x1): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5CAA40(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CAA40 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5CB960 (registered handler, AddLocal x10): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5CB960(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CB960 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5CCC60 (registered handler, AddLocal x1): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5CCC60(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CCC60 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5CCF40 (registered handler, AddLocal x2): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5CCF40(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CCF40 stub\n");
        if (t)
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

    // Native 0x5CFF40 (registered handler, AddLocal x8): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5CFF40(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5CFF40 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5D0890 (registered handler, AddLocal x5): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5D0890(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5D0890 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5D1170 (registered handler, AddLocal x4): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5D1170(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5D1170 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5D1E00 (registered handler, AddLocal x1): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5D1E00(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5D1E00 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5D5E00 (registered handler, AddLocal x13): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5D5E00(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5D5E00 stub\n");
        if (t)
            t->PopFromCallstack();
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

    // Native 0x5DC360 (registered handler, AddLocal x5): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5DC360(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5DC360 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5DCBD0 (registered handler, AddLocal x7): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5DCBD0(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5DCBD0 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5DDA80 (registered handler, AddLocal x6): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5DDA80(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5DDA80 stub\n");
        if (t)
            t->PopFromCallstack();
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

    // Native 0x5E3210 (registered handler, AddLocal x28): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5E3210(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5E3210 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5E5A20 (saved-method target (AddLocal only), AddLocal x1): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5E5A20(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5E5A20 stub\n");
        if (t)
            t->PopFromCallstack();
    }

    // Native 0x5E5B70 (registered handler, AddLocal x4): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5E5B70(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5E5B70 stub\n");
        if (t)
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

    // Native 0x5E79B0 (registered handler, AddLocal x4): thread
    // handler not ported yet; stub pops its own frame.
    static void Proc_5E79B0(ScriptThread* t)
    {
        Trace("[character_sentry_ai] thread 0x5E79B0 stub\n");
        if (t)
            t->PopFromCallstack();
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

    // Native 0x5C9160 (method id 0x13C, handler Proc_5C90F0): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5C9160(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5C9160 stub\n");
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E7CA0 (method id 0x17A, handler Proc_5DC360): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5E7CA0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E7CA0 stub\n");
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

    // Native 0x5D5C00 (method id 0x331, handler Proc_5E79B0): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5D5C00(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D5C00 stub\n");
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

    // Native 0x5CB180 (method id 0x524, handler Proc_5E3210): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5CB180(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CB180 stub\n");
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

    // Native 0x5CFA80 (method id 0x587, handler Proc_5D5E00): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5CFA80(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CFA80 stub\n");
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D0350 (method id 0x587, handler Proc_5CFF40): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5D0350(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D0350 stub\n");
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

    // Native 0x5E63E0 (method id 0x5E2, handler Proc_5D8E20): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5E63E0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E63E0 stub\n");
        t->DecreaseStateMessageCount();
    }

    // Native 0x5E5D80 (method id 0x5E2, handler Proc_5E5B70): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5E5D80(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E5D80 stub\n");
        t->DecreaseStateMessageCount();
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

    // Native 0x5DD5F0 (method id 0x5E2, handler Proc_5DCBD0): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5DD5F0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DD5F0 stub\n");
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

    // Native 0x5CAEA0 (method id 0x5E7, handler Proc_5E79B0): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5CAEA0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5CAEA0 stub\n");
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

    // Native 0x5DC2E0 (method id 0x607, handler Proc_5D8E20): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5DC2E0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DC2E0 stub\n");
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

    // Native 0x5E7D50 (method id 0x609, handler Proc_5DC360): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5E7D50(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5E7D50 stub\n");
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

    // Native 0x5DD870 (method id 0x609, handler Proc_5DCBD0): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5DD870(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DD870 stub\n");
        t->DecreaseStateMessageCount();
    }

    // Native 0x5DDF00 (method id 0x609, handler Proc_5DDA80): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5DDF00(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5DDF00 stub\n");
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D5C40 (method id 0x609, handler Proc_5CA840): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5D5C40(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D5C40 stub\n");
        t->DecreaseStateMessageCount();
    }

    // Native 0x5D69A0 (method id 0x609, handler Proc_5D5E00): body not
    // ported yet; stub runs the native DecreaseStateMessageCount tail.
    static void State_5D69A0(ScriptThread* t, void*)
    {
        Trace("[character_sentry_ai] state 0x5D69A0 stub\n");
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
