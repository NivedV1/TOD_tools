// master_control_object_fade_ctrl script class.
//
// Native ctor 0x74EB50 in the unpacked EXE (objdump: the
// "master_control_object_fade_ctrl" string at 0x9C6C2C is pushed at
// 0x74EB7B and Scriptbaked ctor 0x48A530 is called at 0x74EB82 with
// ("master_control_object_fade_ctrl" @0x9C6C2C, "Node" @0x9BDE64, 0,
// 1), i.e. ("master_control_object_fade_ctrl", "Node", false, true)
// as below; field_60 is stored at 0x74EB9B:
// movl $0x74D9C0,0x60(%esi)). Then 5 AddMember calls (0x48AF10;
// order/defaults verified against the ctor push triples and
// unchanged: 0xF6 default "false" (@0x9B36E4), 0xCDC/0xCDD/0xCDE/
// 0xB29 null), 6 AddMethod calls (0x48A690; push order per triple is
// state, thread, id -- port AddMethod(id, thread, state)) and 3
// AddLocal calls (0x48A700; push order is type, proc). Local types
// are the DataType* globals the ctor loads: [0xA3CEB8]=tINTEGER,
// [0xA3B7F4]=GlobalScriptsArray[20] ("s_fadeentity",
// ScriptDatabase.cpp).
//
// Dispatched from init_cache Handler_713440 Case16 via
// DispatchNeg869E60(MasterControl params[0x60], -7, args): negative
// ids map to method-list index -2-id (ScriptDatabase.cpp _48A7E0),
// so index 5 (id 0x3FD, thread Proc_74DA80, state State_74DFD0) is
// the priority state. It calls the SecuROM-entry helper 0x74D790
// and is stubbed with its census below (registration is live, so
// the dispatch resolves and unwinds via the native tail).
//
// Ported below: Proc_74D9C0 (field_60) and Proc_74DA80 (park
// handlers with s_fadeentity struct-local init/cleanup) and
// State_74E8D0 with its helper Helper_74D960. Every other body is
// an env-gated (TOD_SCRIPT_TRACE) stub preserving native
// registration order and dispatch shape -- state bodies run the
// native DecreaseStateMessageCount (0x48CD50) tail -- so a
// dispatched method deterministically unwinds instead of executing
// unported gameplay logic. Each stub comment carries its native
// bounds and callee census. Stubbed native addresses are kept in
// the function names for follow-up ports. Native code dereferences
// the current node and params unchecked; null guards here are
// port-side.

class master_control_object_fade_ctrl : public Scriptbaked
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

	// Script-local modelling of the native StructType ops on the
	// s_fadeentity locals (GlobalScriptsArray[20]): ReturnNew
	// (0x87AE70, allocate Size dwords zeroed, store into the slot)
	// and Delete (0x87AE10, per-field Delete then free -- the slot
	// is NOT nulled), as in master_control's WaitingStructNew/Delete.
	// s_fadeentity = entity,number,number,number (4 plain dwords,
	// ScriptDatabase.cpp: Object/StartOpacity/paPerSec/DelayTimer),
	// so per-field ReturnNew on a zeroed buffer is a no-op and
	// zero-init is exact. Buffers are new[]'d here and delete[]'d in
	// Delete (native uses the game allocator; not script-observable).
	static uint32_t* FadeStructNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[20];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		slot = (int)(uintptr_t)buf;
		return buf;
	}
	static void FadeStructDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		delete[] buf;
	}

	// Native 0x74D9C0 (field_60; thread handler for methods
	// 0x13A/0x13C, AddLocal x2: slot0 tINTEGER, slot1 s_fadeentity),
	// 0x74D9C0-0x74DA76 ret, int3 pad to 0x74DA80; no jump table
	// (cmp/dec chain on [thread+0x40]+8 state; edi = stack base +
	// CurrentLocalOffset*4 throughout).
	// state 0: AdjustStackSize(2) (0x48E6A0); StructType ReturnNew
	//   (0x87AE70) on slot 1; then park.
	// states 1/2: saved-callstack gate index 2 (0x48E8F0);
	//   -1 -> pop tail, 1 -> return, else park.
	// any other state: pop tail. Pop tail @0x74DA01: struct Delete
	//   (0x87AE10) on slot 1, StackSize -= 2 ([thread+0x34] addw $-2,
	//   matching the state-0 Adjust(2)), then PopFromCallstack
	//   (0x48E470 tail jmp). Park @0x74DA45: state=1, clear
	//   SleepRealTime/set Sleeping, deadline -1 at [thread+0x2c]
	//   (native also calls GetSceneTime 0x48CD00 when bit 25 was
	//   clear and discards the result; omitted here, as in
	//   master_control Proc_72BCE0).
	static void Proc_74D9C0(ScriptThread* t)
	{
		Trace("[master_control_object_fade_ctrl] thread 0x74D9C0\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			FadeStructDelete(t->CurrentLocalSlot(1));
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(2);
			FadeStructNew(t->CurrentLocalSlot(1));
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

	// Native 0x74DA80 (thread handler for methods
	// 0x281/0x283/0x3FC/0x3FD, AddLocal x1: slot0 s_fadeentity),
	// 0x74DA80-0x74DB30 ret, int3 pad to 0x74DB40; no jump table
	// (cmp/dec chain; edi = stack base + CurrentLocalOffset*4).
	// state 0: AdjustStackSize(1) (0x48E6A0); StructType ReturnNew
	//   (0x87AE70) on slot 0; then park.
	// states 1/2: saved-callstack gate index 2 (0x48E8F0);
	//   -1 -> pop tail, 1 -> return, else park.
	// any other state: pop tail. Pop tail @0x74DAC1: struct Delete
	//   (0x87AE10) on slot 0, StackSize -= 1 ([thread+0x34] decw,
	//   matching the state-0 Adjust(1)), then PopFromCallstack
	//   (0x48E470 tail jmp). Park @0x74DAFF: state=1, clear
	//   SleepRealTime/set Sleeping, deadline -1 (GetSceneTime
	//   discarded as in Proc_74D9C0).
	static void Proc_74DA80(ScriptThread* t)
	{
		Trace("[master_control_object_fade_ctrl] thread 0x74DA80\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			FadeStructDelete(t->CurrentLocalSlot(0));
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(1);
			FadeStructNew(t->CurrentLocalSlot(0));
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

	// Native 0x74D960 (script-local helper called only from
	// State_74E8D0 with (thread, &out); the thread argument is never
	// read), 0x74D960-0x74D9BD ret, int3 pad to 0x74D9C0. Callees:
	// _86B4B0 (0x86B4B0) x2, vtable+0x44 PerformOperation(3) x2 on
	// GlobalScriptsArray[182] list(s_fadeentity). Logic:
	// CurrentScriptNode _86B4B0(1); PerformOperation(3) clear on a
	// copy of the params[0x08] word; _86B4B0(2); PerformOperation(3)
	// clear on a copy of the params[0x0C] word; *out = 1
	// unconditionally. The native passes stack copies of the words
	// (list contents freed through the copy, slots unchanged);
	// mirrored with the repo PerformOperation pointer-array
	// adaptation as in master_control Helper_72B530.
	static void Helper_74D960(ScriptThread*, uint32_t* out)
	{
		if (!out)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(1);
			DataType* const listType = (DataType*)GlobalScriptsArray[182];
			uint32_t word = ParamWord(node, 0x8);
			if (listType && word)
			{
				int* pp[1] = { (int*)&word };
				listType->PerformOperation(3, pp);
			}
			node->_86B4B0(2);
			word = ParamWord(node, 0xc);
			if (listType && word)
			{
				int* pp[1] = { (int*)&word };
				listType->PerformOperation(3, pp);
			}
		}
		*out = 1;
	}

	// Native 0x74E8D0 (method id 0x13A, thread Proc_74D9C0),
	// 0x74E8D0-0x74E90F (tail jmp 0x48CD50), int3 pad to 0x74E920.
	// Callees: Helper_74D960 above, StoreMethodInformation via the
	// 0x48CE10 phase-0 wrapper, Decrease tail. Logic: helper
	// (thread, &out); out != 0 (the helper always sets 1) ->
	// Store(Proc_74D9C0, 0, Proc_74DA80, CurrentScriptNode
	// ([0xA3B75C]), [0xA3BA08]); then the tail. [0xA3BA08] is
	// GlobalScriptsArray[153] (a real script pointer,
	// GetGlobalScriptById(141) in ScriptDatabase.cpp), so it is
	// preserved rather than nulled, as in master_control
	// State_72EDE0.
	static void State_74E8D0(ScriptThread* t, void*)
	{
		Trace("[master_control_object_fade_ctrl] state 0x74E8D0\n");
		uint32_t out = 0;
		Helper_74D960(t, &out);
		if (out != 0)
			t->StoreMethodInformation(&Proc_74D9C0, 0, &Proc_74DA80,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[153]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x74E920 (method id 0x13C, thread Proc_74D9C0),
	// 0x74E920-0x74EB2B ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x74EB30: SKIPPED. Callees: _86B4B0 x8, StructType
	// Clone (0x87AD80) x2 / Delete (0x87AE10) x2 on the slot-1
	// s_fadeentity local, GetIsTaggedForUnload (0x88D490) x2,
	// vtable+0x44 PerformOperation x2, StoreMethodInformation via
	// 0x48CE10 (Proc_74D9C0, 0, Proc_74DA80, node, [0xA3BA08]) @
	// 0x74EB18. Needs the struct-clone/tagged-pair pass. Stub runs
	// the native DecreaseStateMessageCount tail.
	static void State_74E920(ScriptThread* t, void*)
	{
		Trace("[master_control_object_fade_ctrl] state 0x74E920 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x74DB40 (method id 0x281, thread Proc_74DA80),
	// 0x74DB40-0x74DD77 ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x74DD80: SKIPPED. Callees: _86B4B0 x13, StructType
	// Clone (0x87AD80) x2 / Delete (0x87AE10) x2, vtable+0x44
	// PerformOperation x1, script-local helper 0x74D590 (thread,
	// ..) (0x74D590-0x74D780 ret, pad 0x74D790; callees: ReturnNew
	// 0x87AE70, HasPropertyId 0x86A130, polls 0x86A6A0 x2, setter
	// 0x86A6C0, VM helper 0x62E110, _86B4B0 x3, TriggerScript
	// 0x86A2B0, Delete 0x87AE10; self-recursive x1). Needs the
	// helper + struct-clone pass. Stub runs the native tail.
	static void State_74DB40(ScriptThread* t, void*)
	{
		Trace("[master_control_object_fade_ctrl] state 0x74DB40 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x74DD80 (method id 0x283, thread Proc_74DA80),
	// 0x74DD80-0x74DFC0 ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x74DFD0: SKIPPED. Same template as State_74DB40
	// (_86B4B0 x13, Clone/Delete x2, PerformOperation x1) but calls
	// helper 0x74D790 whose entry is sub $0x24,%esp; jmp
	// *[0x12AEC54] -- a .securom VM thunk with plaintext
	// continuation @0x74D799 (0x74D799-0x74D95C ret, pad 0x74D960).
	// Stub runs the native tail.
	static void State_74DD80(ScriptThread* t, void*)
	{
		Trace("[master_control_object_fade_ctrl] state 0x74DD80 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x74EB30 (method id 0x3FC, thread Proc_74DA80),
	// 0x74EB30-0x74EB43 (tail jmp 0x48CD50), int3 pad to ctor
	// 0x74EB50: SKIPPED. Wrapper only: calls script-local helper
	// 0x74E220 (thread, 0) (0x74E220-0x74E8C1 ret, pad 0x74E8D0;
	// callees: StructType ReturnNew 0x87AE70, _86B4B0 x2, Clone
	// 0x87AD80, Delete 0x87AE10, polls 0x86A6A0 x3), then tails to
	// DecreaseStateMessageCount. Stub runs the native tail.
	static void State_74EB30(ScriptThread* t, void*)
	{
		Trace("[master_control_object_fade_ctrl] state 0x74EB30 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x74DFD0 (method id 0x3FD, thread Proc_74DA80; index 5,
	// the -7 dispatch target from init_cache Case16, args
	// {uberBlackScreen, 0.5f, 0.3f, uberBlackScreen} to MasterControl
	// params[0x60]), 0x74DFD0-0x74E212 ret (DecreaseStateMessageCount
	// call tail), int3 pad to 0x74E220: SKIPPED. Same template as
	// State_74DD80 (_86B4B0 x13, Clone/Delete x2, PerformOperation
	// x1) calling SecuROM-entry helper 0x74D790 (jmp *[0x12AEC54],
	// continuation @0x74D799). Stub runs the native tail.
	static void State_74DFD0(ScriptThread* t, void*)
	{
		Trace("[master_control_object_fade_ctrl] state 0x74DFD0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_object_fade_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x74D9C0 at 0x74EB9B in native ctor 0x74EB50.
		inst->SetField60(&Proc_74D9C0);

		inst->AddMember(0xf6, (char*)"false", 0);
		inst->AddMember(0xcdc, nullptr, 0);
		inst->AddMember(0xcdd, nullptr, 0);
		inst->AddMember(0xcde, nullptr, 0);
		inst->AddMember(0xb29, nullptr, 0);
		//	Registrations extracted from native ctor 0x74EB50
		//	(field_60 0x74D9C0 above; 6 methods and 3 locals below in
		//	native order). Proc_74D9C0/Proc_74DA80 are ported above
		//	with State_74E8D0; the remaining paired states are stubs
		//	(see their census comments) preserving registration
		//	indices and dispatch shape. Index 5 (0x3FD/74DFD0) is the
		//	-7 dispatch target from init_cache.
		inst->AddMethod(0x13a, &Proc_74D9C0, &State_74E8D0);
		inst->AddMethod(0x13c, &Proc_74D9C0, &State_74E920);
		inst->AddMethod(0x281, &Proc_74DA80, &State_74DB40);
		inst->AddMethod(0x283, &Proc_74DA80, &State_74DD80);
		inst->AddMethod(0x3fc, &Proc_74DA80, &State_74EB30);
		inst->AddMethod(0x3fd, &Proc_74DA80, &State_74DFD0);

		inst->AddLocal(&Proc_74D9C0, tINTEGER);
		inst->AddLocal(&Proc_74D9C0, (DataType*)GlobalScriptsArray[20]);
		inst->AddLocal(&Proc_74DA80, (DataType*)GlobalScriptsArray[20]);

		inst->CalculateSize();

		return inst;
	};
};

master_control_object_fade_ctrl::Create();
