// master_control script class.
//
// Native ctor 0x72EE70 in the unpacked EXE (objdump: the
// "master_control" string at 0x9C657C is pushed at 0x72EE9B and
// Scriptbaked ctor 0x48A530 is called at 0x72EEA2 with
// ("master_control" @0x9C657C, "Node" @0x9BDE64, 0, 1), i.e.
// ("master_control", "Node", false, true) as below; field_60 is
// stored at 0x72EEB8: movl $0x72BCE0,0x60(%esi)). Then 72 AddMember
// calls (0x48AF10; order/defaults verified against the ctor push
// triples and unchanged), 37 AddMethod calls (0x48A690; push order
// per triple is state, thread, id -- port AddMethod(id, thread,
// state)) and 13 AddLocal calls (0x48A700; push order is type,
// proc). Local types are the DataType* globals the ctor loads:
// [0xA3CEC4]=tTRUTH, [0xA3CEE0]=tEntity, [0xA3CEB8]=tINTEGER,
// [0xA3CEC0]=tNUMBER, [0xA3B884]=GlobalScriptsArray[56]
// ("s_waiting_decal"), [0xA3B8B4]=GlobalScriptsArray[68]
// ("s_waiting_particle").
//
// Thread-handler round: Proc_72BCE0 (0x72BCE0-0x72BD59, field_60)
// is ported below (AdjustStackSize(5) park; verified by disasm: its
// body has no _86B4B0 markers and no params-slot stores -- the
// params-slot writes for its methods are in the paired State_*
// bodies). Proc_72C650 (0x72C650-0x72D45D ret, jump table @0x72D460
// states 0..26, int3 pad to 0x72D4D0) is NOT ported: its stub is
// retained (see its comment for the callee census / blockers), so
// its 24 paired State_* handlers also remain stubs. Paired states
// ported with Proc_72BCE0 (all terminate in the native
// DecreaseStateMessageCount tail): State_72C160, State_72C410,
// State_72C5A0, State_72BD60, State_72BD70, State_72BDE0,
// State_72BE50, State_72EDE0. Every other handler/body below is an
// env-gated (TOD_SCRIPT_TRACE) stub preserving native registration
// order and dispatch shape -- thread handlers pop their own frame,
// state bodies run the native DecreaseStateMessageCount (0x48CD50)
// tail -- so a dispatched thread deterministically unwinds instead
// of executing unported gameplay logic. Stubbed native addresses
// are kept in the function names for follow-up ports.
class master_control : public Scriptbaked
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
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }

	// Native 0x72BCE0 (field_60; thread handler for 13 methods,
	// AddLocal x5), 0x72BCE0-0x72BD59 ret, int3 pad to 0x72BD60; no
	// jump table (cmp/dec chain on [thread+0x40]+8 state).
	// state 0: AdjustStackSize(5) (0x48E6A0), then park.
	// states 1/2: saved-callstack gate index 2 (0x48E8F0);
	//   -1 -> pop tail, 1 -> return, else park.
	// any other state: pop tail. Pop tail @0x72BD12: StackSize -= 5
	//   ([thread+0x34] addw $-5, matching the state-0 Adjust(5)),
	//   then PopFromCallstack (0x48E470 tail jmp). Park @0x72BD29:
	//   state=1, clear SleepRealTime/set Sleeping, deadline -1 at
	//   [thread+0x2c] (native also calls GetSceneTime 0x48CD00 on
	//   this path and discards the result; omitted here, as in
	//   character_sentry_ai Proc_5C90F0). No _86B4B0 markers and no
	//   params-slot stores occur anywhere in this body.
	static void Proc_72BCE0(ScriptThread* t)
	{
		Trace("[master_control] thread 0x72BCE0\n");
		const int state = t->CurrentStackState();
		if (state == 0)
		{
			t->AdjustStackSize(5);
		}
		else if (state == 1 || state == 2)
		{
			if (t->HasSavedCallStack())
			{
				const int result = t->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					t->DecrementStackSize();
					t->DecrementStackSize();
					t->DecrementStackSize();
					t->DecrementStackSize();
					t->DecrementStackSize();
					t->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->PopFromCallstack();
			return;
		}
		t->SetCurrentStackState(1);
		t->MarkSleepingNoFrameWait();
	}

	// Native 0x72C650 (thread handler for 24 methods, AddLocal x8):
	// NOT ported (stub retained; do not half-port). Bounds by
	// objdump int3 pad: code 0x72C650-0x72D45D ret (0xE0D), jump
	// table @0x72D460 states 0..26 -> 72C68D,72C6EA,72C755,72C7A5,
	// 72C801 x2,72C832 x2,72C95E,72C99E,72C9F0,72CA8C,72CB80,
	// 72CCBE,72CD3B,72CDD0,72CE71,72D428 x2,72CEEC,72D0B6,72D1BE,
	// 72D2EB,72C863 x2,72C8CE x2; pad to 0x72D4D0 (cf.
	// procedures.jsonl, which incompletely lists only some entries
	// in this region). Terminal paths: gate result 1 -> ret
	// @0x72D453; gate -1 / states 17-18 -> pop cleanup @0x72D428
	// (struct-local Delete x2, StackSize -= 8, PopFromCallstack);
	// frame-wait tails @0x72D407/@0x72C8B9 ([thread+0x30] =
	// NewFrameNumber/TotalFrames + 1 by bit 0x10000000). Callee
	// census (call sites): 48E8F0 gate x19, 86B4B0 x28, 869E60 x9,
	// 86A340 x4, 869E80 x1, 48E6A0 Adjust(8), 48E470 pop tail,
	// 485310 tBuiltin GetConfigTruth("CheatOnStart"), 4851E0
	// tBuiltin IsDebugConsoleActive, 88C570 GetScene x2, 88C8D0
	// Node::IsDisabled, 896110 Scene::GetWindSize -- all known
	// idioms; blockers: 610000/7231F0/925370 ControlSetup
	// IsControlDown/IsControlPressed/IsControlPressed_Impl x7
	// (private ControlSetup methods, instance taken from a params
	// node; no script-port precedent), 72A870 script-local helper
	// (0x72A870-0x72AA76, itself unported), and struct-local
	// handling for locals 6/7 (s_waiting_decal GlobalScriptsArray
	// [56] / s_waiting_particle [68]): 87AE70 ReturnNew x2, 87AE10
	// Delete x5, 87AD80 x3 (entry is jmp *0x12AEB20) plus
	// vtable+0x44 PerformOperation(4) x3 on list types [146]/[242]
	// /[83] whose element fields are read back from the struct
	// buffers; port StructType has no ReturnNew/Delete override
	// (DataType base no-ops) and no script port models struct
	// locals. Stub pops its own frame.
	static void Proc_72C650(ScriptThread* t)
	{
		Trace("[master_control] thread 0x72C650 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Native 0x72D7D0 (method id 0x125, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D7D0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D7D0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72C580 (method id 0x13A, thread Proc_72BCE0),
	// 0x72C580-0x72C596 (tail jmp), int3 pad to 0x72C5A0: SKIPPED.
	// Wrapper only: calls helper 0x72B530 (thread, &local-out)
	// then tails to DecreaseStateMessageCount; the helper is
	// 0x72B530-0x72BB69 (~0x639, 26x FindNode_Impl 0x88EB60,
	// GetScene 0x88C570, 86A2B0) -- not small/clean. Stub runs the
	// native DecreaseStateMessageCount tail.
	static void State_72C580(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C580 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72BEC0 (method id 0x13C, thread Proc_72BCE0),
	// 0x72BEC0-0x72C0FB ret, int3 pad to 0x72C100: SKIPPED.
	// Callees: 629490 ClearNodePairIfTaggedForUnload x5 (with
	// _86B4B0 0x4C/0x4E/0x4F/0x50/0x52 journal + params
	// [0x150]/[0x158]/[0x15C]/[0x160]/[0x168] stores on the
	// CurrentScriptNode params[0x2C] node and saved-callstack
	// bails), vtable+0x44 PerformOperation(3) x2 on Global[146]
	// list(s_waiting_decal) params[0xC4] and Global[242]
	// list(s_waiting_particle) params[0xC8], and helper 0x72ADB0
	// (thread, 0) -- a SecuROM VM thunk (jmp *0x12AFB24, body not
	// recoverable from the static image), called when local slot
	// [stack+CurrentLocalOffset] is nonzero and params[0x168]==0.
	// Stub runs the native DecreaseStateMessageCount tail.
	static void State_72BEC0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72BEC0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72C410 (method id 0x13D, thread Proc_72BCE0),
	// 0x72C410-0x72C575 ret, int3 pad to 0x72C580. Callees:
	// 869E60 x6, 48CD50 tail. Arg word *(args): ==1 -> send -56 to
	// Cache params[0x254] node params[0x3C], bail to tail if the
	// thread gained a saved callstack, else local slot 3
	// ([stack + CurrentLocalOffset*4 + 0xC]) = 0, then common.
	// !=1 -> buf={Cache254 params[0x2C] node params[0x150], 0},
	// send -9 with buf to Cache params[0x260] node params[0x14],
	// bail if saved. Common: send -14 (nullptr) to the same
	// params[0x14] node, bail if saved; send -15 with buf={0.01f
	// ([0x9B342C])} to it, bail if saved; send -10 with buf={0.01f}
	// to Cache params[0x260] node params[0xC], bail if saved;
	// only when arg==0: send -9 with buf={1} to Cache254 node
	// params[0x40]. Tail: DecreaseStateMessageCount.
	static void State_72C410(ScriptThread* t, void* args)
	{
		Trace("[master_control] state 0x72C410\n");
		const uint32_t arg0 = ArgWord(args);
		Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
		if (arg0 == 1)
		{
			SendScript(ParamNode(cache254, 0x3c), -56, nullptr);
			if (t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			t->CurrentLocalSlot(3) = 0;
		}
		else
		{
			uint32_t buf[2] = { ParamWord(ParamNode(cache254, 0x2c), 0x150), 0 };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -9, buf);
			if (t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
		}
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -14, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			const float f = 0.01f;
			uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&f) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -15, buf);
		}
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			const float f = 0.01f;
			uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&f) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0xc), -10, buf);
		}
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (arg0 != 0)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 1 };
			SendScript(ParamNode(cache254, 0x40), -9, buf);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x72C5A0 (method id 0x161, thread Proc_72BCE0),
	// 0x72C5A0-0x72C620 (tail jmp), int3 pad to 0x72C630. Callees:
	// 869E60 x5, 48CD50 tail jmp. On CurrentScriptNode
	// ([0xA3B75C]) params: send -2 to params[0x2C], -2 to
	// params[0x34], -2 to params[0x38], -4 to params[0x3C], each
	// followed by a saved-callstack bail to the tail; then local
	// slot 4 ([stack + CurrentLocalOffset*4 + 0x10]) = 0; send -2
	// to params[0x44]; tail.
	static void State_72C5A0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C5A0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x2c), -2, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x34), -2, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x38), -2, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x3c), -4, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		t->CurrentLocalSlot(4) = 0;
		SendScript(ParamNode(node, 0x44), -2, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72D5D0 (method id 0x183, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D5D0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D5D0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D560 (method id 0x194, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D560(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D560 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72DFE0 (method id 0x1A0, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72DFE0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DFE0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72C160 (method id 0x1D6, thread Proc_72BCE0),
	// 0x72C160-0x72C240 ret, int3 pad to 0x72C250. Callees: 869E60,
	// 88D6C0 Node::SetPos x2, 86A340 TriggerGlobalScript x2,
	// 48CD50 tail. Send -8 to Cache params[0x264] node; bail to
	// tail if saved callstack; Cache params[0x2F8] node
	// SetPos({0,0,0,0}); Cache params[0x2FC] node SetPos({0,
	// 510.0f ([0x9C05EC]),0,0}); params[0x2F8] node
	// TriggerGlobalScript(0x293, nullptr); bail if saved;
	// params[0x2FC] node TriggerGlobalScript(0x293, nullptr);
	// tail. Nodes are re-read from Cache params at each use, as
	// native does.
	static void State_72C160(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C160\n");
		SendScript(ParamNode(CacheScriptNode, 0x264), -8, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (Node* const node = ParamNode(CacheScriptNode, 0x2f8))
			node->SetPos(Vector4f(0.0f, 0.0f, 0.0f, 0.0f));
		if (Node* const node = ParamNode(CacheScriptNode, 0x2fc))
			node->SetPos(Vector4f(0.0f, 510.0f, 0.0f, 0.0f));
		if (Node* const node = ParamNode(CacheScriptNode, 0x2f8))
			node->TriggerGlobalScript(0x293, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (Node* const node = ParamNode(CacheScriptNode, 0x2fc))
			node->TriggerGlobalScript(0x293, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72EDE0 (method id 0x1DA, thread Proc_72BCE0),
	// 0x72EDE0-0x72EE06 (tail jmp), int3 pad to 0x72EE10. Single
	// StoreMethodInformation via the 0x48CE10 phase-0 wrapper:
	// Store(Proc_72BCE0, 0, Proc_72C650, CurrentScriptNode
	// ([0xA3B75C]), [0xA3BD38]); then DecreaseStateMessageCount
	// tail jmp. [0xA3BD38] is GlobalScriptsArray[357] (a real
	// script pointer, GetGlobalScriptById(152) in ScriptDatabase.
	// cpp, not the [0xA3B7BC] dummy passed null in sibling ports),
	// so it is preserved here rather than nulled.
	static void State_72EDE0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72EDE0\n");
		t->StoreMethodInformation(&Proc_72BCE0, 0, &Proc_72C650,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[357]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72BD60 (method id 0x1E7, thread Proc_72BCE0),
	// 0x72BD60-0x72BD64: mov ecx,[esp+4]; jmp 0x48CD50 -- the
	// native body is exactly the DecreaseStateMessageCount tail
	// (int3 pad to 0x72BD70).
	static void State_72BD60(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72BD60\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D870 (method id 0x1EF, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D870(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D870 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D580 (method id 0x21B, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D580(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D580 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72DD20 (method id 0x24E, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72DD20(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DD20 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72E020 (method id 0x268, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72E020(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72E020 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D4D0 (method id 0x28F, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D4D0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D4D0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D910 (method id 0x290, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D910(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D910 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72C250 (method id 0x2BE, thread Proc_72BCE0),
	// 0x72C250-0x72C409 ret, int3 pad to 0x72C410: SKIPPED (not
	// small/clean). Callees: 86A340 TriggerGlobalScript x2
	// (0x183/0x194 on CurrentScriptNode), 869E80 property-4 poll,
	// 48CC50 (thread-flag word manip on params[0x2C] node's
	// thread), 62E140 x1, _86B4B0 x3; body loops over the
	// Cache params[0x510] list(entity) value with raw
	// list-buffer indexing (idiv by Global[65] type size at
	// [0xA3B8A8]+0x24, element load via [list+4]+4) and raw
	// stack-slot counters at [stack+CurrentLocalOffset] -- no
	// established raw-list modelling in the script ports. Stub
	// runs the native DecreaseStateMessageCount tail.
	static void State_72C250(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C250 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72EE10 (method id 0x304, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72EE10(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72EE10 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D690 (method id 0x3A1, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D690(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D690 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D5F0 (method id 0x3A4, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D5F0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D5F0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72DBE0 (method id 0x3D0, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72DBE0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DBE0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72DB30 (method id 0x3E1, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72DB30(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DB30 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D540 (method id 0x40A, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D540(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D540 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72BD70 (method id 0x444, thread Proc_72BCE0),
	// 0x72BD70-0x72BDD5 (tail jmp), int3 pad to 0x72BDE0. Callees:
	// 86B4B0 x2, 869E60, 48CD50 tail. Node = Cache ([0xA3B58C])
	// params[0x2B0] (re-read at each use): node _86B4B0(0x6D),
	// node params[0x1D4] = 9; node _86B4B0(0x6A), node
	// params[0x1C8] = 0; send -14 to node; tail.
	static void State_72BD70(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72BD70\n");
		if (Node* const node = ParamNode(CacheScriptNode, 0x2b0))
		{
			node->_86B4B0(0x6d);
			if (node->m_Parameters)
				node->m_Parameters[0x1d4 / 4] = 9;
		}
		if (Node* const node = ParamNode(CacheScriptNode, 0x2b0))
		{
			node->_86B4B0(0x6a);
			if (node->m_Parameters)
				node->m_Parameters[0x1c8 / 4] = 0;
		}
		SendScript(ParamNode(CacheScriptNode, 0x2b0), -14, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72BDE0 (method id 0x445, thread Proc_72BCE0),
	// 0x72BDE0-0x72BE45 (tail jmp), int3 pad to 0x72BE50. Same
	// shape as State_72BD70 on Cache params[0x2B0] node (re-read
	// at each use): node _86B4B0(0x6C), node params[0x1D0] = 9;
	// node _86B4B0(0x69), node params[0x1C4] = 0; send -15 to
	// node; DecreaseStateMessageCount tail.
	static void State_72BDE0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72BDE0\n");
		if (Node* const node = ParamNode(CacheScriptNode, 0x2b0))
		{
			node->_86B4B0(0x6c);
			if (node->m_Parameters)
				node->m_Parameters[0x1d0 / 4] = 9;
		}
		if (Node* const node = ParamNode(CacheScriptNode, 0x2b0))
		{
			node->_86B4B0(0x69);
			if (node->m_Parameters)
				node->m_Parameters[0x1c4 / 4] = 0;
		}
		SendScript(ParamNode(CacheScriptNode, 0x2b0), -15, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72BE50 (method id 0x446, thread Proc_72BCE0),
	// 0x72BE50-0x72BEB5 (tail jmp), int3 pad to 0x72BEC0. Same
	// shape as State_72BD70 on Cache params[0x2B0] node (re-read
	// at each use): node _86B4B0(0x6E), node params[0x1D8] = 9;
	// node _86B4B0(0x6B), node params[0x1CC] = 0; send -16 to
	// node; DecreaseStateMessageCount tail.
	static void State_72BE50(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72BE50\n");
		if (Node* const node = ParamNode(CacheScriptNode, 0x2b0))
		{
			node->_86B4B0(0x6e);
			if (node->m_Parameters)
				node->m_Parameters[0x1d8 / 4] = 9;
		}
		if (Node* const node = ParamNode(CacheScriptNode, 0x2b0))
		{
			node->_86B4B0(0x6b);
			if (node->m_Parameters)
				node->m_Parameters[0x1cc / 4] = 0;
		}
		SendScript(ParamNode(CacheScriptNode, 0x2b0), -16, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72C100 (method id 0x447, thread Proc_72BCE0),
	// 0x72C100-0x72C156 (tail jmp), int3 pad to 0x72C160: SKIPPED.
	// Calls helper 0x72B2D0 (thread, 0) first -- a SecuROM VM
	// thunk (jmp *0x12AFAA0; following bytes are obfuscated
	// push-ret blocks through 0x62E110, not a clean static body)
	// -- then saves-checks around sends -3/-9/-12 to
	// CurrentScriptNode params[0x28]/[0x2C]/[0x30]. Stub runs the
	// native DecreaseStateMessageCount tail.
	static void State_72C100(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C100 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72C630 (method id 0x448, thread Proc_72BCE0),
	// 0x72C630-0x72C643 (tail jmp), int3 pad to 0x72C650: SKIPPED.
	// Wrapper only: calls helper 0x72AFC0 (thread, 0) then tails
	// to DecreaseStateMessageCount; the helper is
	// 0x72AFC0-0x72B2CE ret (~0x30E; tBuiltin 485640/485480,
	// GetScene/GetScreenSize, Cache params[0x80..] float writes)
	// -- not small. Stub runs the native
	// DecreaseStateMessageCount tail.
	static void State_72C630(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C630 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D500 (method id 0x449, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D500(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D500 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D520 (method id 0x44A, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D520(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D520 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72EE40 (method id 0x44B, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72EE40(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72EE40 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D730 (method id 0x44C, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D730(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D730 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D9E0 (method id 0x44D, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D9E0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D9E0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72DA90 (method id 0x44E, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72DA90(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DA90 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72DC80 (method id 0x44F, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72DC80(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DC80 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72E070 (method id 0x450, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72E070(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72E070 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control", "Node", false, true);

		//  *(inst+0x60) = 0x72BCE0 at 0x72EEB8 in native ctor 0x72EE70.
		inst->SetField60(&Proc_72BCE0);
		
		inst->AddMember(0xb66, nullptr, 0);
		inst->AddMember(0x608, nullptr, 0);
		inst->AddMember(0x7ad, nullptr, 0);
		inst->AddMember(0xdcf, nullptr, 0);
		inst->AddMember(0xdd0, nullptr, 0);
		inst->AddMember(0xb4a, nullptr, 0);
		inst->AddMember(0x6c2, nullptr, 0);
		inst->AddMember(0x6c6, nullptr, 0);
		inst->AddMember(0xcbc, nullptr, 0);
		inst->AddMember(0x8d2, nullptr, 0);
		inst->AddMember(0x5bb, nullptr, 0);
		inst->AddMember(0x640, nullptr, 0);
		inst->AddMember(0xdd1, nullptr, 0);
		inst->AddMember(0xdd2, nullptr, 0);
		inst->AddMember(0x8da, nullptr, 0);
		inst->AddMember(0x6c8, nullptr, 0);
		inst->AddMember(0xdd3, nullptr, 0);
		inst->AddMember(0xdd4, nullptr, 0);
		inst->AddMember(0x8d7, nullptr, 0);
		inst->AddMember(0x918, nullptr, 0);
		inst->AddMember(0x611, nullptr, 0);
		inst->AddMember(0xdd5, nullptr, 0);
		inst->AddMember(0xdd6, nullptr, 0);
		inst->AddMember(0x63f, nullptr, 0);
		inst->AddMember(0xdd7, nullptr, 0);
		inst->AddMember(0xdd8, (char*)"false", 0);
		inst->AddMember(0xad7, (char*)"false", 0);
		inst->AddMember(0xdd9, nullptr, 0);
		inst->AddMember(0xad8, nullptr, 0);
		inst->AddMember(0xdda, nullptr, 0);
		inst->AddMember(0xad6, (char*)"false", 0);
		inst->AddMember(0x83d, (char*)"false", 0);
		inst->AddMember(0xddb, (char*)"false", 0);
		inst->AddMember(0xddc, (char*)"false", 0);
		inst->AddMember(0xddd, (char*)"false", 0);
		inst->AddMember(0xdde, (char*)"false", 0);
		inst->AddMember(0xddf, (char*)"true", 0);
		inst->AddMember(0x917, (char*)"true", 0);
		inst->AddMember(0x914, (char*)"false", 0);
		inst->AddMember(0xbef, (char*)"false", 0);
		inst->AddMember(0xde0, (char*)"false", 0);
		inst->AddMember(0xde1, (char*)"0", 0);
		inst->AddMember(0xde2, (char*)"1", 0);
		inst->AddMember(0xde3, (char*)"0", 0);
		inst->AddMember(0xde4, nullptr, 0);
		inst->AddMember(0xde5, nullptr, 0);
		inst->AddMember(0x93f, (char*)"false", 0);
		inst->AddMember(0x945, nullptr, 0);
		inst->AddMember(0xc9c, nullptr, 0);
		inst->AddMember(0xd70, nullptr, 0);
		inst->AddMember(0xd7d, nullptr, 0);
		inst->AddMember(0xd7e, nullptr, 0);
		inst->AddMember(0xca4, nullptr, 0);
		inst->AddMember(0xd7b, nullptr, 0);
		inst->AddMember(0xd7c, nullptr, 0);
		inst->AddMember(0xca3, nullptr, 0);
		inst->AddMember(0xc93, nullptr, 0);
		inst->AddMember(0xca1, nullptr, 0);
		inst->AddMember(0xca2, nullptr, 0);
		inst->AddMember(0xc9d, nullptr, 0);
		inst->AddMember(0xca0, nullptr, 0);
		inst->AddMember(0xdc8, (char*)"false", 0);
		inst->AddMember(0xde6, (char*)"0.000000", 0);
		inst->AddMember(0xb5a, (char*)"false", 0);
		inst->AddMember(0xc5f, (char*)"true", 0);
		inst->AddMember(0xde7, nullptr, 0);
		inst->AddMember(0xde8, nullptr, 0);
		inst->AddMember(0xcb7, nullptr, 0);
		inst->AddMember(0xde9, nullptr, 0);
		inst->AddMember(0xc61, (char*)"false", 0);
		inst->AddMember(0xcc0, (char*)"false", 0);
		inst->AddMember(0xdea, (char*)"false", 0);
		//	Registrations extracted from native ctor 0x72EE70
		//	(field_60 0x72BCE0 above; 37 methods and 13 locals below in
		//	native order). Proc_72BCE0 and its clean paired states
		//	(72C160/72C410/72C5A0/72BD60/72BD70/72BDE0/72BE50/72EDE0)
		//	are ported above; Proc_72C650, its 24 paired states and
		//	the remaining Proc_72BCE0-paired states remain stubs
		//	(see header summary) preserving registration indices
		//	and dispatch shape.
		inst->AddMethod(0x125, &Proc_72C650, &State_72D7D0);
		inst->AddMethod(0x13A, &Proc_72BCE0, &State_72C580);
		inst->AddMethod(0x13C, &Proc_72BCE0, &State_72BEC0);
		inst->AddMethod(0x13D, &Proc_72BCE0, &State_72C410);
		inst->AddMethod(0x161, &Proc_72BCE0, &State_72C5A0);
		inst->AddMethod(0x183, &Proc_72C650, &State_72D5D0);
		inst->AddMethod(0x194, &Proc_72C650, &State_72D560);
		inst->AddMethod(0x1A0, &Proc_72C650, &State_72DFE0);
		inst->AddMethod(0x1D6, &Proc_72BCE0, &State_72C160);
		inst->AddMethod(0x1DA, &Proc_72BCE0, &State_72EDE0);
		inst->AddMethod(0x1E7, &Proc_72BCE0, &State_72BD60);
		inst->AddMethod(0x1EF, &Proc_72C650, &State_72D870);
		inst->AddMethod(0x21B, &Proc_72C650, &State_72D580);
		inst->AddMethod(0x24E, &Proc_72C650, &State_72DD20);
		inst->AddMethod(0x268, &Proc_72C650, &State_72E020);
		inst->AddMethod(0x28F, &Proc_72C650, &State_72D4D0);
		inst->AddMethod(0x290, &Proc_72C650, &State_72D910);
		inst->AddMethod(0x2BE, &Proc_72BCE0, &State_72C250);
		inst->AddMethod(0x304, &Proc_72C650, &State_72EE10);
		inst->AddMethod(0x3A1, &Proc_72C650, &State_72D690);
		inst->AddMethod(0x3A4, &Proc_72C650, &State_72D5F0);
		inst->AddMethod(0x3D0, &Proc_72C650, &State_72DBE0);
		inst->AddMethod(0x3E1, &Proc_72C650, &State_72DB30);
		inst->AddMethod(0x40A, &Proc_72C650, &State_72D540);
		inst->AddMethod(0x444, &Proc_72BCE0, &State_72BD70);
		inst->AddMethod(0x445, &Proc_72BCE0, &State_72BDE0);
		inst->AddMethod(0x446, &Proc_72BCE0, &State_72BE50);
		inst->AddMethod(0x447, &Proc_72BCE0, &State_72C100);
		inst->AddMethod(0x448, &Proc_72BCE0, &State_72C630);
		inst->AddMethod(0x449, &Proc_72C650, &State_72D500);
		inst->AddMethod(0x44A, &Proc_72C650, &State_72D520);
		inst->AddMethod(0x44B, &Proc_72C650, &State_72EE40);
		inst->AddMethod(0x44C, &Proc_72C650, &State_72D730);
		inst->AddMethod(0x44D, &Proc_72C650, &State_72D9E0);
		inst->AddMethod(0x44E, &Proc_72C650, &State_72DA90);
		inst->AddMethod(0x44F, &Proc_72C650, &State_72DC80);
		inst->AddMethod(0x450, &Proc_72C650, &State_72E070);

		inst->AddLocal(&Proc_72BCE0, tTRUTH);
		inst->AddLocal(&Proc_72BCE0, tEntity);
		inst->AddLocal(&Proc_72BCE0, tINTEGER);
		inst->AddLocal(&Proc_72BCE0, tINTEGER);
		inst->AddLocal(&Proc_72BCE0, tINTEGER);
		inst->AddLocal(&Proc_72C650, tTRUTH);
		inst->AddLocal(&Proc_72C650, tNUMBER);
		inst->AddLocal(&Proc_72C650, tNUMBER);
		inst->AddLocal(&Proc_72C650, tTRUTH);
		inst->AddLocal(&Proc_72C650, tINTEGER);
		inst->AddLocal(&Proc_72C650, tINTEGER);
		inst->AddLocal(&Proc_72C650, (DataType*)GlobalScriptsArray[56]);
		inst->AddLocal(&Proc_72C650, (DataType*)GlobalScriptsArray[68]);
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control::Create();