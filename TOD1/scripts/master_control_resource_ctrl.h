// master_control_resource_ctrl script class.
//
// Native ctor 0x760450 in the unpacked EXE (objdump: the
// "master_control_resource_ctrl" string at 0x9C6E64 is pushed at
// 0x76047B and Scriptbaked ctor 0x48A530 is called at 0x760482 with
// ("master_control_resource_ctrl" @0x9C6E64, "Node" @0x9BDE64, 0, 1),
// i.e. ("master_control_resource_ctrl", "Node", false, true) as
// below; field_60 is stored at 0x76049B: movl $0x75ED50,0x60(%esi)).
// Then 8 AddMember calls (0x48AF10; order/defaults verified against
// the ctor push triples and unchanged: 0xC7E/0x940 default "false"
// (@0x9B36E4), 0xA13/0xA83/0x8E2/0xC7F/0xC80 null, 0xC75 default
// "true" (@0x9B36D4)), 18 AddMethod calls (0x48A690; push order per
// triple is state, thread, id -- port AddMethod(id, thread, state))
// and 13 AddLocal calls (0x48A700; push order is type, proc). Local
// types are the DataType* globals the ctor loads: [0xA3CEB8]=tINTEGER,
// [0xA3CEC4]=tTRUTH, [0xA3CEE0]=tEntity, [0xA3BBA0]=
// GlobalScriptsArray[255] ("s_genericres", ScriptDatabase.cpp).
//
// Dispatched from init_cache Handler_713440 case 6 via
// DispatchNeg869E60(MasterControl params[0x40], -15): negative ids
// map to method-list index -2-id (ScriptDatabase.cpp _48A7E0), so
// index 13 (id 0x3CA, thread Proc_75F2C0, state State_75F680) is the
// priority state and is ported below.
//
// Ported below: Proc_75ED50 (field_60 park handler) and the clean
// states State_75EDD0, State_75F650, State_75F680 (priority) and
// State_75F750. Every other handler/body is an env-gated
// (TOD_SCRIPT_TRACE) stub preserving native registration order and
// dispatch shape -- thread handlers pop their own frame, state
// bodies run the native DecreaseStateMessageCount (0x48CD50) tail --
// so a dispatched thread deterministically unwinds instead of
// executing unported gameplay logic. Each stub comment carries its
// native bounds and callee census. Stubbed native addresses are kept
// in the function names for follow-up ports. Native code
// dereferences the current node and params unchecked; null guards
// here are port-side.

class master_control_resource_ctrl : public Scriptbaked
{
public:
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

	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}

	// Native 0x75ED50 (field_60; thread handler for methods
	// 0x13A/0x13C/0x1D7, AddLocal x6), 0x75ED50-0x75EDC9 ret, int3
	// pad to 0x75EDD0; no jump table (cmp/dec chain on
	// [thread+0x40]+8 state).
	// state 0: AdjustStackSize(6) (0x48E6A0), then park.
	// states 1/2: saved-callstack gate index 2 (0x48E8F0);
	//   -1 -> pop tail, 1 -> return, else park.
	// any other state: pop tail. Pop tail @0x75ED82: StackSize -= 6
	//   ([thread+0x34] addw $-6, matching the state-0 Adjust(6)),
	//   then PopFromCallstack (0x48E470 tail jmp). Park @0x75ED99:
	//   state=1, clear SleepRealTime/set Sleeping, deadline -1 at
	//   [thread+0x2c] (native also calls GetSceneTime 0x48CD00 when
	//   bit 25 was clear and discards the result; omitted here, as
	//   in master_control Proc_72BCE0).
	static void Proc_75ED50(ScriptThread* t)
	{
		Trace("[master_control_resource_ctrl] thread 0x75ED50\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 6; ++i)
				t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(6);
		}
		else if (state == 1 || state == 2)
		{
			if (t->HasSavedCallStack())
			{
				const int result = t->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			popTail();
			return;
		}
		t->SetCurrentStackState(1);
		t->MarkSleepingNoFrameWait();
	}

	// Native 0x75F2C0 (thread handler for 15 methods, AddLocal x7):
	// SKIPPED. 0x75F2C0-0x75F511 (pop tail jmp 0x48E470), jump table
	// @0x75F518 states 0..7 ->
	// 75F2F4,75F321,75F321,75F3A5,75F3E9,75F3E9,75F40C,75F40C; int3
	// pad to 0x75F540. state 0: AdjustStackSize(7) (0x48E6A0) +
	// StructType ReturnNew (0x87AE70) for the slot-3 s_genericres
	// local (GlobalScriptsArray[255]); gates 2/3/5/7 (0x48E8F0);
	// GetScene (0x88C570) mode==2 branch to the state-1 tail;
	// _86B4B0(4) journals; outer/inner list indices from slots 5/6
	// into GlobalScriptsArray[403] list(list(s_genericres)) /
	// [336] list(s_genericres) via raw [type+0x24] size divides;
	// helper 0x75E9E0 (0x75E9E0-0x75ED49 ret, pad 0x75ED50:
	// property polls 0x869E80 x14 / setters 0x86A6C0 x3 /
	// TriggerGlobalScript 0x86A340 x2 / sends 0x869E60) -- which
	// itself calls the SecuROM-thunk helper 0x75E6B0
	// (jmp *[0x12B0914]) twice, so the handler cannot be ported
	// cleanly. Pop tail @0x75F4F6: struct Delete (0x87AE10) on
	// slot 3, StackSize -= 7. Stub pops the frame only (the stub
	// never adjusts the stack or allocates the struct local).
	static void Proc_75F2C0(ScriptThread* t)
	{
		Trace("[master_control_resource_ctrl] thread 0x75F2C0 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Native 0x75EDD0 (method id 0x13C, thread Proc_75ED50),
	// 0x75EDD0-0x75EE21 ret, int3 pad to 0x75EE30. Callees:
	// ClearNodePairIfTaggedForUnload (0x629490), _86B4B0 (0x86B4B0),
	// DecreaseStateMessageCount (0x48CD50 call). Logic: pair[1] =
	// CurrentScriptNode params[0x10] word; CurrentScriptNode set to
	// CommonScriptNode ([0xA3B590]) for the helper call and left
	// there on return (native side effect, mirrored); the helper
	// writes pair[0] = pair[1] node or null when tagged for unload;
	// then the original node _86B4B0(3), params[0x10] = pair[0]
	// word, Decrease tail.
	static void State_75EDD0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75EDD0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t pair[2] = { 0, ParamWord(node, 0x10) };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(t, pair);
		if (node)
			node->_86B4B0(3);
		SetParamWord(node, 0x10, pair[0]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F650 (method id 0x1A0, thread Proc_75F2C0),
	// 0x75F650-0x75F67A (tail jmp 0x48CD50), int3 pad to 0x75F680.
	// Callees: TriggerGlobalScript (0x86A340), Decrease tail. If
	// *(int*)args == 0x11: CurrentScriptNode
	// TriggerGlobalScript(0x28E, {0}); then the tail.
	static void State_75F650(ScriptThread* t, void* args)
	{
		Trace("[master_control_resource_ctrl] state 0x75F650\n");
		if (args && *reinterpret_cast<const int32_t*>(args) == 0x11)
		{
			uint32_t buf[1] = { 0 };
			if (Node* const node = ScriptThread::CurrentScriptNode)
				node->TriggerGlobalScript(0x28e, buf);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F680 (method id 0x3CA, thread Proc_75F2C0; index 13,
	// the -15 dispatch target from init_cache), 0x75F680-0x75F69D
	// (tail jmp 0x48CD50), int3 pad to 0x75F6B0. Callees: _86B4B0
	// (0x86B4B0), Decrease tail. Logic: CurrentScriptNode
	// _86B4B0(0); its params word at byte 0x04 = 1
	// (movl $1,0x4(%esi), esi = node params); then the tail.
	static void State_75F680(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F680\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x4, 1);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F750 (method id 0x3CC, thread Proc_75F2C0),
	// 0x75F750-0x75F767 (tail jmp 0x48CD50), int3 pad to 0x75F770.
	// No callees besides the tail: local slot 1
	// ([[thread+8]+4] + CurrentLocalOffset*4 + 4) = 0, then tail.
	static void State_75F750(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F750\n");
		if (t)
		{
			t->CurrentLocalSlot(1) = 0;
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x760330 (method id 0x13A, thread Proc_75ED50),
	// 0x760330-0x7603A7 (tail jmp 0x48CD50), int3 pad to 0x7603B0:
	// SKIPPED. Calls script-local helper 0x760170 (thread, &out)
	// (0x760170-0x760326 ret, pad 0x760330; callees: 0x4C8A50 x1,
	// _86B4B0 x6, vtable+0x44 PerformOperation x7, 0x8718D0 x1).
	// out != 0 -> StoreMethodInformation via 0x48CE10 phase-0
	// wrapper (Proc_75ED50, 0, Proc_75F2C0, CurrentScriptNode,
	// [0xA3BDC0]); else slot 0 = 0, node _86B4B0(7), params[0x20] = 0.
	// Stub runs the native DecreaseStateMessageCount tail.
	static void State_760330(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x760330 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7603B0 (method id 0x15D, thread Proc_75F2C0),
	// 0x7603B0-0x7603DF (tail jmp 0x48CD50), int3 pad to 0x7603F0:
	// SKIPPED. If CurrentScriptNode params[0x04] word != 0, straight
	// to the tail; else calls script-local helper 0x75FC80
	// (thread, {args[0], ..}) (0x75FC80-0x75FF59 ret, pad 0x75FF60;
	// callees: StructType ReturnNew/Delete/Clone 0x87AE70/0x87AE10/
	// 0x87AD80 on GlobalScriptsArray[255] s_genericres x6,
	// HasPropertyId 0x86A130 x2, polls 0x869E80 x3, setter 0x86A6C0,
	// _86B4B0 x3, sends 0x869E60 x2). Stub runs the native tail.
	static void State_7603B0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x7603B0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F700 (method id 0x186, thread Proc_75F2C0),
	// 0x75F700-0x75F73F (tail jmp 0x48CD50), int3 pad to 0x75F750:
	// SKIPPED. Calls helper 0x75E870 (thread, {args[0], ..}) whose
	// entry is jmp *[0x12AF728] -- a .securom VM thunk; then, when
	// the thread has no saved callstack ([thread+0x3C] == 0), local
	// slot 1 = 0; tail. Stub runs the native tail.
	static void State_75F700(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F700 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75EE30 (method id 0x1D7, thread Proc_75ED50),
	// 0x75EE30-0x75F2BB ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x75F2C0: SKIPPED. Large (~316 insn) contact-scan
	// state. Callees (all known repo idioms, body not ported here):
	// _86B4B0 x11, Node::Contacts (0x88CD30) x3, GetContactNode
	// (0x88CED0), ResolveObject (0x88D080), HasPropertyId (0x86A130),
	// GetEntityPropertyValue (0x869E80) x6, Helper_62E140 (disable
	// bit). Stub runs the native DecreaseStateMessageCount tail.
	static void State_75EE30(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75EE30 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F5E0 (method id 0x279, thread Proc_75F2C0),
	// 0x75F5E0-0x75F645 (tail jmp 0x48CD50), int3 pad to 0x75F650:
	// SKIPPED. slot 0 = CurrentScriptNode raw [node+0x44] word;
	// zero -> args[0] = 0 tail; else poll property 5 (0x869E80
	// GetEntityPropertyValue) == args[1] -> args[0] = slot node,
	// else step slot = [slot node+0x34] raw and repeat. The
	// +0x44/+0x34 native Node fields are not mapped in the port
	// layout, so the chain walk is not reproduced. Stub runs the
	// native tail.
	static void State_75F5E0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F5E0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F540 (method id 0x28E, thread Proc_75F2C0),
	// 0x75F540-0x75F5D3 ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x75F5E0: SKIPPED. CurrentScriptNode _86B4B0(1);
	// its params[0x08] = args[0]; slot 0 = raw [node+0x44] word;
	// while slot != 0: slot TriggerGlobalScript(0x28E, {args[0]}),
	// bail to tail if the thread gained a saved callstack, else
	// slot = [slot node+0x34] raw. Raw chain offsets unmapped (see
	// State_75F5E0). Stub runs the native tail.
	static void State_75F540(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F540 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F6B0 (method id 0x2AC, thread Proc_75F2C0),
	// 0x75F6B0-0x75F6EE (tail jmp 0x48CD50), int3 pad to 0x75F700:
	// SKIPPED. slot 1 = 0; CurrentScriptNode preserved; calls
	// helper 0x75E6B0 (thread, {args[0], ..}) whose entry is
	// jmp *[0x12B0914] -- a .securom VM thunk; then tail. Stub runs
	// the native tail.
	static void State_75F6B0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F6B0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F9F0 (method id 0x2BD, thread Proc_75F2C0),
	// 0x75F9F0-0x75FA4E (tail jmp 0x48CD50), int3 pad to 0x75FA60:
	// SKIPPED. slot 0 = raw [CurrentScriptNode+0x44] word; while
	// slot != 0: slot TriggerGlobalScript(0x2BD, nullptr), bail on
	// saved callstack, else slot = [slot node+0x34] raw. Raw chain
	// offsets unmapped. Stub runs the native tail.
	static void State_75F9F0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F9F0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F8C0 (method id 0x2FF, thread Proc_75F2C0),
	// 0x75F8C0-0x75F928 (tail jmp 0x48CD50), int3 pad to 0x75F930:
	// SKIPPED. slot 0 = raw [CurrentScriptNode+0x44] word; while
	// slot != 0: slot TriggerGlobalScript(0x2FF, {args[0]}), bail on
	// saved callstack, else slot = [slot node+0x34] raw. Raw chain
	// offsets unmapped. Stub runs the native tail.
	static void State_75F8C0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F8C0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x760420 (method id 0x307, thread Proc_75F2C0),
	// 0x760420-0x760440 (tail jmp 0x48CD50), int3 pad to ctor
	// 0x760450: SKIPPED. Calls helper 0x75FA60 (thread, {args[0], ..})
	// whose entry is jmp *[0x12B0100] -- a .securom VM thunk; then
	// tail. Stub runs the native tail.
	static void State_760420(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x760420 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F930 (method id 0x308, thread Proc_75F2C0),
	// 0x75F930-0x75F962 ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x75F970: SKIPPED. Calls helper 0x75E540
	// (thread, {args[0], args[1]}) whose entry is jmp *[0x12B0238]
	// -- a .securom VM thunk; then the tail call. Stub runs the
	// native tail.
	static void State_75F930(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F930 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7603F0 (method id 0x3CB, thread Proc_75F2C0),
	// 0x7603F0-0x760410 (tail jmp 0x48CD50), int3 pad to 0x760420:
	// SKIPPED. Calls script-local helper 0x75FF60 (thread, {args[0],
	// ..}) (0x75FF60-0x76016C ret, pad 0x760170; callees: 0x4C8A50,
	// HasPropertyId 0x86A130, _86B4B0, polls 0x869E80 x5, ListType
	// Clone 0x8717D0/0x8718D0, setter 0x86A6A0,
	// TriggerGlobalScript 0x86A340, helper 0x62E110, send 0x869E60);
	// then tail. Stub runs the native tail.
	static void State_7603F0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x7603F0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F770 (method id 0x3CD, thread Proc_75F2C0),
	// 0x75F770-0x75F8B7 ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x75F8C0: SKIPPED. s_genericres list sweep:
	// slot 0 = 0, slot 1 = -1; struct Delete/ReturnNew on slot 3;
	// _86B4B0(4); slot 1++ vs outer count from
	// GlobalScriptsArray[403] list(list(s_genericres)) via raw
	// [type+0x24] divides; inner element Clone (0x87AD80) from
	// [336] list(s_genericres); property 0xC poll == 1 increments
	// slot 0; params[0] = slot 0 word at the end. Needs the
	// list-index/struct-clone modelling pass. Stub runs the tail.
	static void State_75F770(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F770 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F970 (method id 0x3CE, thread Proc_75F2C0),
	// 0x75F970-0x75F9E4 (tail jmp 0x48CD50), int3 pad to 0x75F9F0:
	// SKIPPED. slot 0 = raw [CurrentScriptNode+0x44] word; while
	// slot != 0: poll property 5 (0x869E80) == args[0] ->
	// TriggerGlobalScript(0x3C8, nullptr) on the slot node, bail on
	// saved callstack; slot = [slot node+0x34] raw. Raw chain
	// offsets unmapped. Stub runs the native tail.
	static void State_75F970(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F970 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_resource_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x75ED50 at 0x76049B in native ctor 0x760450.
		inst->SetField60(&Proc_75ED50);

		inst->AddMember(0xc7e, (char*)"false", 0);
		inst->AddMember(0x940, (char*)"false", 0);
		inst->AddMember(0xa13, nullptr, 0);
		inst->AddMember(0xa83, nullptr, 0);
		inst->AddMember(0x8e2, nullptr, 0);
		inst->AddMember(0xc7f, nullptr, 0);
		inst->AddMember(0xc80, nullptr, 0);
		inst->AddMember(0xc75, (char*)"true", 0);
		//	Registrations extracted from native ctor 0x760450
		//	(field_60 0x75ED50 above; 18 methods and 13 locals below
		//	in native order). Proc_75ED50 is ported above with its
		//	clean paired states (75EDD0); Proc_75F2C0 and its
		//	remaining paired states are stubs (see their census
		//	comments) preserving registration indices and dispatch
		//	shape. Index 13 (0x3CA/75F680) is the -15 dispatch target
		//	from init_cache and is ported above.
		inst->AddMethod(0x13a, &Proc_75ED50, &State_760330);
		inst->AddMethod(0x13c, &Proc_75ED50, &State_75EDD0);
		inst->AddMethod(0x15d, &Proc_75F2C0, &State_7603B0);
		inst->AddMethod(0x186, &Proc_75F2C0, &State_75F700);
		inst->AddMethod(0x1a0, &Proc_75F2C0, &State_75F650);
		inst->AddMethod(0x1d7, &Proc_75ED50, &State_75EE30);
		inst->AddMethod(0x279, &Proc_75F2C0, &State_75F5E0);
		inst->AddMethod(0x28e, &Proc_75F2C0, &State_75F540);
		inst->AddMethod(0x2ac, &Proc_75F2C0, &State_75F6B0);
		inst->AddMethod(0x2bd, &Proc_75F2C0, &State_75F9F0);
		inst->AddMethod(0x2ff, &Proc_75F2C0, &State_75F8C0);
		inst->AddMethod(0x307, &Proc_75F2C0, &State_760420);
		inst->AddMethod(0x308, &Proc_75F2C0, &State_75F930);
		inst->AddMethod(0x3ca, &Proc_75F2C0, &State_75F680);
		inst->AddMethod(0x3cb, &Proc_75F2C0, &State_7603F0);
		inst->AddMethod(0x3cc, &Proc_75F2C0, &State_75F750);
		inst->AddMethod(0x3cd, &Proc_75F2C0, &State_75F770);
		inst->AddMethod(0x3ce, &Proc_75F2C0, &State_75F970);

		inst->AddLocal(&Proc_75ED50, tINTEGER);
		inst->AddLocal(&Proc_75ED50, tINTEGER);
		inst->AddLocal(&Proc_75ED50, tINTEGER);
		inst->AddLocal(&Proc_75ED50, tTRUTH);
		inst->AddLocal(&Proc_75ED50, tTRUTH);
		inst->AddLocal(&Proc_75ED50, tEntity);
		inst->AddLocal(&Proc_75F2C0, tEntity);
		inst->AddLocal(&Proc_75F2C0, tINTEGER);
		inst->AddLocal(&Proc_75F2C0, tINTEGER);
		inst->AddLocal(&Proc_75F2C0, (DataType*)GlobalScriptsArray[255]);
		inst->AddLocal(&Proc_75F2C0, tINTEGER);
		inst->AddLocal(&Proc_75F2C0, tINTEGER);
		inst->AddLocal(&Proc_75F2C0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

master_control_resource_ctrl::Create();
