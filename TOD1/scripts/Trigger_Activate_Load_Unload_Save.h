class Trigger_Activate_Load_Unload_Save : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in a node's parameter
	//  block as a Node* (params walks). Null guards are port-side
	//  (native dereferences unchecked; Trigger_Activate_Combo
	//  ParamNode precedent).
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

	//  Purpose: string equality for State_7E6C70's tSTRING
	//  PerformOperation(1) compare (repo StringType inherits the
	//  no-op DataType::PerformOperation, so the compare is
	//  modelled locally; Fake_Elevator_Root StringEqual
	//  precedent). Null never equals.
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

	//  Purpose: SecuROM VM-thunk pair helper @0x631F90 (jmp
	//  *0x12B0240; called by Helper_7E6B20 with (thread, &pair)
	//  under CommonTriggerScriptNode, pair[1] preset to this
	//  node). Behavior is not statically recoverable; derived
	//  no-op stub, pair output dead at the call site (Door
	//  VmPair_631F90 precedent).
	static void VmPair_631F90(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: SecuROM VM-thunk wake call @0x7E6AA0 (jmp
	//  *0x12B08AC; called by State_7E6EA0 and Helper_7E6B20 with
	//  (thread, 0) after restoring this node as
	//  CurrentScriptNode). Behavior is not statically
	//  recoverable; documented no-op stub (Lever_Root VmCall
	//  precedent).
	static void VmCall_7E6AA0(ScriptThread*, int)
	{
	}

	//  Purpose: load/unload/save-target resolve helper @0x7E6880
	//  (cdecl (thread, &out); called by State_7E6CC0/State_7E6E60):
	//  the native entry is a bare SecuROM VM thunk (jmp
	//  *0x12AF8E0) with no plaintext continuation in .text, so
	//  the resolved word is not statically recoverable; derived
	//  no-op stub that leaves *out untouched (Door Helper_7E2930 /
	//  Lever_Root VmCall precedent; callers zero-initialise *out,
	//  so the port takes the unresolved (zero) paths of both
	//  states -- deviation reported).
	static void Helper_7E6880(ScriptThread*, int*)
	{
	}

	//  Purpose: trigger-fire helper @0x7E6B20 (cdecl (thread, 0);
	//  called by State_7E6C40 under this node): probes the node
	//  through VmPair_631F90 (stub above) under
	//  CommonTriggerScriptNode and bails on a saved callstack
	//  ref. When params+0x1C float is positive, sends -6 with
	//  buffer {node, 0x13, params+0x1C float} (@0x869E60) to the
	//  Cache params+0x254 node's params+0x50 node and leaves
	//  CurrentScriptNode at CommonTrigger (native); otherwise
	//  restores this node and runs the VmCall_7E6AA0 wake stub.
	//  Plain ret on every path (no DecreaseStateMessageCount
	//  here; the caller owns the tail). Null guards are port-side
	//  (native dereferences unchecked).
	static void Helper_7E6B20(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* parameters = node->m_Parameters;

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631F90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		const float value1C =
			*(const float*)&parameters[0x1C / sizeof(uint32_t)];
		if (value1C > 0.0f)
		{
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x13,
				*(const uint32_t*)&value1C,
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -6, buf);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_7E6AA0(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7E6BC0 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on state
	//  0, states 1/2 gate pop(2) with a one-slot decrement on the
	//  pop paths, then the park epilogue (state 1, Sleeping set /
	//  SleepRealTime clear, GetSceneTime, deadline -1); default
	//  decrements and pops (objdump shape identical to Combo
	//  Handler_7DF670).
	static void Handler_7E6BC0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1FB (@0x7E6C40,
	//  objdump): a zero params+0x30 with a set params+0x34 runs
	//  the fire helper Helper_7E6B20. Ends with a tail
	//  DecreaseStateMessageCount (@0x48CD50). Null guards are
	//  port-side.
	static void State_7E6C40(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x30 / sizeof(uint32_t)] == 0 &&
			    parameters[0x34 / sizeof(uint32_t)] != 0)
				Helper_7E6B20(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7E6C70,
	//  objdump): compares args[0] (a string word) against
	//  "trigger" (@0x9C98DC) through tSTRING PerformOperation(1)
	//  {out, "trigger", args[0]} (modelled by StringEqual above,
	//  as the repo StringType PerformOperation is a no-op); a
	//  nonzero (equal) result restores this node as
	//  CurrentScriptNode. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences unchecked).
	static void State_7E6C70(ScriptThread* thread, void* args)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		const int* data = (const int*)args;
		const char* name = data
			? (const char*)(uintptr_t)(uint32_t)data[0]
			: nullptr;
		if (node && StringEqual(name, "trigger"))
			ScriptThread::CurrentScriptNode = node;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E6CC0,
	//  objdump): resolves this node's target through
	//  Helper_7E6880 (VM stub above); a nonzero result ends the
	//  state. Otherwise journals _86B4B0(8) clearing params+0x24,
	//  then zeroes local slot 0 unless the Cache params+0x254
	//  node's params+0x90 word is zero AND this node IsDisabled
	//  (@0x88C8D0) reports true (the native store-0 paths), and
	//  journals _86B4B0(0xC) clearing params+0x34. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E6CC0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		int resolved = 0;
		Helper_7E6880(thread, &resolved);
		if (resolved != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(8);
		parameters[0x24 / sizeof(uint32_t)] = 0;

		Node* cache254 = ParamNode(CacheScriptNode, 0x254);
		const uint32_t gate90 = (cache254 && cache254->m_Parameters)
			? cache254->m_Parameters[0x90 / sizeof(uint32_t)]
			: 0;
		bool zeroSlot = true;
		if (gate90 == 0)
		{
			bool disabled = false;
			node->IsDisabled(&disabled);
			zeroSlot = !disabled;
		}
		if (zeroSlot)
			thread->CurrentLocalSlot(0) = 0;

		node->_86B4B0(0xC);
		parameters[0x34 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E6D80,
	//  objdump): runs params+0x24/+0x28/+0x2C nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(8/9/0xA) on this node before each store-back and
	//  bailing to the DecreaseStateMessageCount tail on a saved
	//  callstack ref after the first two stores; a zero first
	//  result also journals _86B4B0(0xC) and clears params+0x34.
	//  Null guards are port-side.
	static void State_7E6D80(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		auto clearPair = [&](int byteOffset) -> uint32_t
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {0, parameters[byteOffset / sizeof(uint32_t)]};
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			return pair[0];
		};

		uint32_t result = clearPair(0x24);
		node->_86B4B0(8);
		parameters[0x24 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0xC);
			parameters[0x34 / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x28);
		node->_86B4B0(9);
		parameters[0x28 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x2C);
		node->_86B4B0(0xA);
		parameters[0x2C / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E6E60,
	//  objdump): when params+0x34 is still zero, resolves this
	//  node's target through Helper_7E6880 (VM stub above),
	//  journals _86B4B0(0xC) and stores the result into
	//  params+0x34. Ends with a tail DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7E6E60(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x34 / sizeof(uint32_t)] == 0)
			{
				int resolved = 0;
				Helper_7E6880(thread, &resolved);
				node->_86B4B0(0xC);
				parameters[0x34 / sizeof(uint32_t)] = (uint32_t)resolved;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E6EA0,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node; when
	//  args[0] == 0x13 and not disabled, restores this node as
	//  CurrentScriptNode and runs the VmCall_7E6AA0 wake stub.
	//  Ends with DecreaseStateMessageCount. Null guards are
	//  port-side (native dereferences unchecked).
	static void State_7E6EA0(ScriptThread* thread, void* args)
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
			VmCall_7E6AA0(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Load_Unload_Save", "Node", false, false);

		//  *(inst+0x60) = @0x7E6BC0 (objdump @0x7E6F3B).
		inst->SetField60(&Handler_7E6BC0);

		//  Member registrations in Create @0x7E6EF0 (objdump,
		//  verified against the binary; 13 members).
		inst->AddMember(0x5b7, (char*)"21", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x8d5, nullptr, 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x8d6, (char*)"false", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		//  Method registrations in Create @0x7E6EF0 (objdump):
		//  0x13B (@7E6BC0/@7E6CC0), 0x13C (@7E6BC0/@7E6D80),
		//  0x1A0 (@7E6BC0/@7E6EA0), 0x1D7 (@7E6BC0/@7E6E60),
		//  0x1E7 (@7E6BC0/@7E6C70), 0x1FB (@7E6BC0/@7E6C40).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7E6BC0, &State_7E6CC0);
		inst->AddMethod(0x13c, &Handler_7E6BC0, &State_7E6D80);
		inst->AddMethod(0x1a0, &Handler_7E6BC0, &State_7E6EA0);
		inst->AddMethod(0x1d7, &Handler_7E6BC0, &State_7E6E60);
		inst->AddMethod(0x1e7, &Handler_7E6BC0, &State_7E6C70);
		inst->AddMethod(0x1fb, &Handler_7E6BC0, &State_7E6C40);

		//  Local registration in Create (objdump @0x7E709A):
		//  (@7E6BC0, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7E6BC0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Load_Unload_Save::Create();
