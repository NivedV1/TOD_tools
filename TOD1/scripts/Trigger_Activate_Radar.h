class Trigger_Activate_Radar : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in a node's parameter
	//  block as a Node* (params walks). Null guards are port-side
	//  (native dereferences unchecked); Area_Damage precedent.
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (camera_system SendScript).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: SecuROM-wrapped pair resolve helper @0x631940
	//  (entry jumps through slot [0x12AE8F8]; behaviour behind
	//  the slot sets properties 0x5B3=1 / 0x5B4=0 on pair[1]):
	//  called by Helper_7EDAC0 with (thread, &pair{0, node})
	//  under CommonTriggerScriptNode, and gates that helper on
	//  pair[0]. Behaviour behind the slot is not recovered here;
	//  documented no-op stub (Trigger_Activate_Enable_Disable
	//  VmPair_631940 precedent), so pair[0] keeps its caller-set
	//  0 and Helper_7EDAC0 takes its *out = 0 path.
	static void VmPair_631940(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: plaintext pair helper @0x632060 (cdecl (thread,
	//  pair); pair[1] = node): always writes pair[0] = 1 at the
	//  common exit. When the node's first child exists, its name
	//  gates on length (> 10, the tSTRING op8/op7 result slot),
	//  the first 11 chars (tSTRING op10 substr) are compared
	//  against "actionsound" (@0x9C04E8, tSTRING op1), and an
	//  equal prefix fires CallPropertySetter(0x5BA, &firstChild)
	//  on the node (@0x86A6C0). The repo StringType has no
	//  PerformOperation override, so the ops are modelled
	//  directly (Trigger_Activate_Enable_Disable Helper_632060
	//  precedent). Null guards are port-side.
	static void Helper_632060(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[1];
		Node* firstChild = node ? node->m_FirstChild : nullptr;
		if (firstChild && node)
		{
			const char* name = firstChild->GetName();
			if (name && std::strlen(name) > 10 &&
			    std::strncmp(name, "actionsound", 11) == 0)
			{
				uint32_t word = (uint32_t)(uintptr_t)firstChild;
				node->CallPropertySetter(0x5BA, &word);
			}
		}
		pair[0] = 1;
	}

	//  Purpose: SecuROM VM-thunk pair probe @0x631F90 (jmp
	//  *[0x12B0240]; body in the .securom section): invoked by
	//  Helper_7EDD20 with (thread, &pair{0, node}) under
	//  CommonTriggerScriptNode. Behavior is not statically
	//  recoverable; derived no-op stub, pair output dead at the
	//  call site (Trigger_Activate_Door VmPair_631F90 precedent).
	static void VmPair_631F90(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: SecuROM VM-thunk wake call @0x7EDCA0 (jmp
	//  *[0x12B0344]; body in the .securom section): invoked by
	//  Helper_7EDD20 (delay not positive) and State_7EE0F0 with
	//  (thread, 0). Not statically recoverable; documented no-op
	//  stub (Lever_Root VmCall precedent).
	static void VmCall_7EDCA0(ScriptThread*, int)
	{
	}

	//  Purpose: radar-target resolve helper @0x7EDAC0 (cdecl
	//  (thread, &out); called by State_7EDED0/State_7EE070):
	//  when params+0x04 is mode 0x1B, journals _86B4B0(3) and
	//  tests the params+0x10 name against "" (tSTRING op2
	//  {out, "", name} at [0x9B3356], modelled directly as the
	//  Enable_Disable precedent in Helper_7E3830): an equal
	//  (empty) name with params+0x0C still zero journals
	//  _86B4B0(2) and sets params+0x0C = 3. Probes this node
	//  under CommonTriggerScriptNode through VmPair_631940
	//  (stub above, pair preset {0, node}); a zero pair[0]
	//  writes *out = 0. The plaintext pair helper Helper_632060
	//  then runs under CommonTriggerScriptNode; a zero pair[0]
	//  also writes *out = 0. Otherwise, when params+0x04 is
	//  mode 0x12/0x13, journals _86B4B0(0xA) and copies the
	//  Cache params+0x264 node's params+0x2C word into
	//  params+0x2C, then writes *out = 1. While the
	//  VmPair_631940 stub above leaves pair[0] = 0, the port
	//  takes the *out = 0 path and the remaining plaintext
	//  below is the retained skeleton (documented deviation,
	//  Trigger_Activate_Enable_Disable precedent). Null guards
	//  are port-side (native dereferences unchecked).
	static void Helper_7EDAC0(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* params = node->m_Parameters;

		if (params[0x04 / sizeof(uint32_t)] == 0x1B)
		{
			node->_86B4B0(3);
			const char* name =
				(const char*)(uintptr_t)params[0x10 / sizeof(uint32_t)];
			const uint32_t opOut = (!name || name[0] == '\0') ? 1 : 0;
			if (params[0x0C / sizeof(uint32_t)] == 0 && opOut != 0)
			{
				node->_86B4B0(2);
				params[0x0C / sizeof(uint32_t)] = 3;
			}
		}

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631940(thread, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}

		pair[1] = (uint32_t)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632060(thread, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}

		const uint32_t mode = params[0x04 / sizeof(uint32_t)];
		if (mode == 0x12 || mode == 0x13)
		{
			Node* chain = ParamNode(CacheScriptNode, 0x264);
			const uint32_t chain2C = (chain && chain->m_Parameters)
				? chain->m_Parameters[0x2C / sizeof(uint32_t)]
				: 0;
			node->_86B4B0(0xA);
			params[0x2C / sizeof(uint32_t)] = chain2C;
		}
		*out = 1;
	}

	//  Purpose: radar-fire helper @0x7EDD20 (cdecl (thread, 0);
	//  called by State_7EDE70 when params+0x3C is set, and by
	//  State_7EE070 on its fire path): bails when this node's
	//  parent ([node+0x40]) IsDisabled (@0x88C8D0, polled on the
	//  parent in the native). Otherwise journals _86B4B0(6),
	//  zeroes params+0x1C, probes this node through
	//  VmPair_631F90 (stub above, pair preset {0, node}) under
	//  CommonTriggerScriptNode, and bails on a saved callstack
	//  ref (thread+0x3C). When params+0x24 float is positive,
	//  sends -6 with buffer {node, 0x13, params+0x24 float}
	//  (@0x869E60) to the Cache params+0x254 node's params+0x50
	//  node and leaves CurrentScriptNode set to CommonTrigger
	//  (native); otherwise restores this node and runs the
	//  VmCall_7EDCA0 wake stub. Plain ret on every path (no
	//  DecreaseStateMessageCount here; callers own the tail).
	//  Null guards are port-side (native dereferences unchecked).
	static void Helper_7EDD20(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;

		Node* parent = node->m_Parent;
		bool disabled = false;
		if (parent)
			parent->IsDisabled(&disabled);
		if (disabled)
			return;

		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] = 0;

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631F90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		const float value24 = *(const float*)&params[0x24 / sizeof(uint32_t)];
		if (value24 > 0.0f)
		{
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x13,
				*(const uint32_t*)&value24,
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -6, buf);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_7EDCA0(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7EDDF0 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on state
	//  0, states 1/2 gate pop(2) with a one-slot decrement on the
	//  pop paths, then the park epilogue (state 1, Sleeping set /
	//  SleepRealTime clear, GetSceneTime, deadline -1); default
	//  decrements and pops (objdump shape identical to Combo
	//  Handler_7DF670).
	static void Handler_7EDDF0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x1E7 (@0x7EDEC0,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7EDEC0(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7EDE70,
	//  objdump): a set params+0x38 ends the state. Otherwise a
	//  set params+0x3C runs the fire helper Helper_7EDD20; a
	//  zero params+0x3C journals _86B4B0(6) on this node and
	//  sets params+0x1C = 1. Ends with a tail
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7EDE70(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x38 / sizeof(uint32_t)] == 0)
			{
				if (params[0x3C / sizeof(uint32_t)] != 0)
				{
					Helper_7EDD20(thread, 0);
				}
				else
				{
					node->_86B4B0(6);
					params[0x1C / sizeof(uint32_t)] = 1;
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7EDED0,
	//  objdump): resolves this node's target through
	//  Helper_7EDAC0; a nonzero result ends the state. Otherwise
	//  journals _86B4B0(0xA) clearing params+0x2C, then zeroes
	//  thread local slot 0 (the native [[thread+8]+4]
	//  [CurrentLocalOffset] word) unless the Cache params+0x254
	//  node's params+0x90 word is zero AND this node IsDisabled
	//  (@0x88C8D0) reports true (the native store-0 paths), and
	//  journals _86B4B0(0xE) clearing params+0x3C. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7EDED0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		int resolved = 0;
		Helper_7EDAC0(thread, &resolved);
		if (resolved != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0xA);
		params[0x2C / sizeof(uint32_t)] = 0;

		Node* cache254 = ParamNode(CacheScriptNode, 0x254);
		const uint32_t chain90 = (cache254 && cache254->m_Parameters)
			? cache254->m_Parameters[0x90 / sizeof(uint32_t)]
			: 0;
		bool zeroSlot = true;
		if (chain90 == 0)
		{
			bool disabled = false;
			node->IsDisabled(&disabled);
			zeroSlot = !disabled;
		}
		if (zeroSlot)
			thread->CurrentLocalSlot(0) = 0;

		node->_86B4B0(0xE);
		params[0x3C / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7EDF90,
	//  objdump): runs params+0x2C/+0x30/+0x34 nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(0xA/0xB/0xC) on this node before each store-back
	//  and bailing to the DecreaseStateMessageCount tail on a
	//  saved callstack ref after the first two stores; a zero
	//  first result also journals _86B4B0(0xE) and clears
	//  params+0x3C. Null guards are port-side.
	static void State_7EDF90(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		auto clearPair = [&](int byteOffset) -> uint32_t
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {0, params[byteOffset / sizeof(uint32_t)]};
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			return pair[0];
		};

		uint32_t result = clearPair(0x2C);
		node->_86B4B0(0xA);
		params[0x2C / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0xE);
			params[0x3C / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x30);
		node->_86B4B0(0xB);
		params[0x30 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x34);
		node->_86B4B0(0xC);
		params[0x34 / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7EE070,
	//  objdump): when params+0x3C is already set, ends straight
	//  at the tail. Otherwise resolves this node's target
	//  through Helper_7EDAC0, journals _86B4B0(0xE) and stores
	//  the result into params+0x3C; a saved callstack ref or a
	//  zero result bails to the tail. Then a set params+0x38
	//  journals _86B4B0(8) and zeroes the params+0x24 float
	//  before running the fire helper Helper_7EDD20 under this
	//  node; a zero params+0x38 requires params+0x1C != 0 to run
	//  it. Ends with DecreaseStateMessageCount. Null guards are
	//  port-side.
	static void State_7EE070(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x3C / sizeof(uint32_t)] != 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			int resolved = 0;
			Helper_7EDAC0(thread, &resolved);
			node->_86B4B0(0xE);
			params[0x3C / sizeof(uint32_t)] = (uint32_t)resolved;
			if (thread->HasCallStackRef() || resolved == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			if (params[0x38 / sizeof(uint32_t)] != 0)
			{
				node->_86B4B0(8);
				params[0x24 / sizeof(uint32_t)] = 0;
			}
			else if (params[0x1C / sizeof(uint32_t)] == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			ScriptThread::CurrentScriptNode = node;
			Helper_7EDD20(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7EE0F0,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node; when
	//  args[0] == 0x13 and not disabled, restores this node as
	//  CurrentScriptNode and runs the VmCall_7EDCA0 wake stub.
	//  Ends with DecreaseStateMessageCount. Null guards are
	//  port-side (native dereferences unchecked).
	static void State_7EE0F0(ScriptThread* thread, void* args)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		const int* data = (const int*)args;
		if (node && data && data[0] == 0x13 && !disabled)
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_7EDCA0(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Radar", "Node", false, false);

		//  *(inst+0x60) = @0x7EDDF0 (objdump @0x7EE18B).
		inst->SetField60(&Handler_7EDDF0);

		//  Member registrations in Create @0x7EE140 (objdump,
		//  verified against the binary; 15 members).
		inst->AddMember(0x5b7, (char*)"26", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x8a6, nullptr, 0);
		inst->AddMember(0x8a7, (char*)"-1", 0);
		inst->AddMember(0x88c, (char*)"false", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		//  Method registrations in Create @0x7EE140 (objdump):
		//  0x13B (@7EDDF0/@7EDED0), 0x13C (@7EDDF0/@7EDF90),
		//  0x1A0 (@7EDDF0/@7EE0F0), 0x1D7 (@7EDDF0/@7EE070),
		//  0x1E7 (@7EDDF0/@7EDEC0), 0x1FB (@7EDDF0/@7EDE70).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7EDDF0, &State_7EDED0);
		inst->AddMethod(0x13c, &Handler_7EDDF0, &State_7EDF90);
		inst->AddMethod(0x1a0, &Handler_7EDDF0, &State_7EE0F0);
		inst->AddMethod(0x1d7, &Handler_7EDDF0, &State_7EE070);
		inst->AddMethod(0x1e7, &Handler_7EDDF0, &State_7EDEC0);
		inst->AddMethod(0x1fb, &Handler_7EDDF0, &State_7EDE70);

		//  Local registration in Create (objdump @0x7EE313):
		//  (@7EDDF0, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7EDDF0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Radar::Create();
