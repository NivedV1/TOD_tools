class Trigger_Activate_Particle : public Scriptbaked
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

	//  Purpose: SecuROM VM-thunk call @0x631F90 (jmp *[0x12B0240];
	//  body in the .securom section): invoked by Helper_7EA1D0
	//  with (thread, &slot) under CommonTriggerScriptNode, the
	//  slot preset to the current node. Behavior is not
	//  statically recoverable; documented no-op stub
	//  (Lever_Root VmCall / Combo VmCall_631F90 precedent).
	static void VmCall_631F90(ScriptThread*, int*)
	{
	}

	//  Purpose: SecuROM VM-thunk wake call @0x7EA150 (jmp
	//  *[0x12AFC2C]): invoked by Helper_7EA1D0 and
	//  State_7EA450 with (thread, 0) after restoring this node
	//  as CurrentScriptNode. Behavior is not statically
	//  recoverable; documented no-op stub (Lever_Root VmCall
	//  precedent; Combo VmCall_7DF520 shape).
	static void VmCall_7EA150(ScriptThread*, int)
	{
	}

	//  Purpose: resolve this node's particle target and report
	//  success in *out (script-local helper @0x7EA4A0, cdecl
	//  (thread, &out); called by State_7EA580/State_7EA640).
	//  The native entry is a bare SecuROM VM thunk (jmp
	//  *[0x12B03C4]) and its continuation at @0x7EA4B0 runs
	//  behind VM trampolines: when params+0x38 reads 2 or a
	//  VM-global sentinel word (@0x12B0DF4, zero in the
	//  unpacked image), it tail-jumps through the shared
	//  chunk @0x495050 (journal _86B4B0(4), params+0x18 = 1;
	//  a zero params+0x14 journals _86B4B0(0xC) and clears
	//  params+0x38, otherwise sends -11/-8 and stores a
	//  float into params+0x50), then sends -10
	//  {params+0x14} and -12 {node} (@0x869E60) to the Cache
	//  params+0x254 node's params+0x40 node; any other
	//  params+0x38 value sends only the -12 {node}. The
	//  *out word is written only inside the VM thunk, so the
	//  resolved word (and the sentinel gate) are not
	//  statically recoverable; derived no-op stub that
	//  leaves *out untouched (Door Helper_7E2930 precedent;
	//  callers zero-initialise *out, so the port takes the
	//  unresolved paths of both states -- deviation
	//  reported).
	static void Helper_7EA4A0(ScriptThread*, int*)
	{
	}

	//  Purpose: particle-fire helper @0x7EA1D0 (cdecl
	//  (thread, 0); called by State_7EA310/State_7EA640):
	//  bails when this node IsDisabled (@0x88C8D0). Otherwise
	//  journals _86B4B0(8), zeroes params+0x28, probes the
	//  node through VmCall_631F90 (stub above) under
	//  CommonTriggerScriptNode with the slot preset to this
	//  node, and bails on a saved callstack ref. When
	//  params+0x30 (float) is positive, sends -6 with buffer
	//  {node, 0x13, params+0x30 float} (@0x869E60) to the
	//  Cache params+0x254 node's params+0x50 node and leaves
	//  CurrentScriptNode at CommonTrigger (native);
	//  otherwise restores this node and runs the
	//  VmCall_7EA150 wake stub. Plain ret on every path (no
	//  DecreaseStateMessageCount here; callers own the tail).
	//  Null guards are port-side (native dereferences unchecked).
	static void Helper_7EA1D0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* parameters = node->m_Parameters;

		bool disabled = false;
		node->IsDisabled(&disabled);
		if (disabled)
			return;

		node->_86B4B0(8);
		parameters[0x28 / sizeof(uint32_t)] = 0;

		int slotWord = (int)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmCall_631F90(thread, &slotWord);
		if (thread->HasCallStackRef())
			return;

		const float value30 =
			*(const float*)&parameters[0x30 / sizeof(uint32_t)];
		if (value30 > 0.0f)
		{
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x13,
				*(const uint32_t*)&value30,
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -6, buf);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_7EA150(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7EA290 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on
	//  state 0, states 1/2 gate pop(2) with a one-slot
	//  decrement on the pop paths, then the park epilogue
	//  (state 1, Sleeping set / SleepRealTime clear,
	//  GetSceneTime, deadline -1); default pops (objdump
	//  shape identical to Combo Handler_7DF670).
	static void Handler_7EA290(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x7EA360,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7EA360(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7EA310,
	//  objdump): a set params+0x44 ends the state. Otherwise
	//  a set params+0x48 runs the fire helper Helper_7EA1D0;
	//  a zero params+0x48 journals _86B4B0(8) and sets
	//  params+0x28 = 1. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7EA310(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x44 / sizeof(uint32_t)] == 0)
			{
				if (parameters[0x48 / sizeof(uint32_t)] != 0)
				{
					Helper_7EA1D0(thread, 0);
				}
				else
				{
					node->_86B4B0(8);
					parameters[0x28 / sizeof(uint32_t)] = 1;
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7EA370,
	//  objdump): runs params+0x38/+0x3C/+0x40 nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(0xC/0xD/0xE) on this node before each
	//  store-back and bailing to the
	//  DecreaseStateMessageCount tail on a saved callstack
	//  ref after the first two stores; a zero first result
	//  also journals _86B4B0(0x10) and clears params+0x48.
	//  Null guards are port-side.
	static void State_7EA370(ScriptThread* thread, void*)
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

		uint32_t result = clearPair(0x38);
		node->_86B4B0(0xC);
		parameters[0x38 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0x10);
			parameters[0x48 / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x3C);
		node->_86B4B0(0xD);
		parameters[0x3C / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x40);
		node->_86B4B0(0xE);
		parameters[0x40 / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7EA450,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, restores this
	//  node as CurrentScriptNode and runs the VmCall_7EA150
	//  wake stub. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences unchecked).
	static void State_7EA450(ScriptThread* thread, void* args)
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
			VmCall_7EA150(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7EA580,
	//  objdump): resolves this node's particle target through
	//  Helper_7EA4A0 (VM stub above); a nonzero result ends
	//  the state. Otherwise journals _86B4B0(0xC) clearing
	//  params+0x38, then zeroes local slot 0 unless the Cache
	//  params+0x254 node's params+0x90 word is zero AND this
	//  node IsDisabled (@0x88C8D0) reports true (the native
	//  store-0 paths), and journals _86B4B0(0x10) clearing
	//  params+0x48. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7EA580(ScriptThread* thread, void*)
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
		Helper_7EA4A0(thread, &resolved);
		if (resolved != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0xC);
		parameters[0x38 / sizeof(uint32_t)] = 0;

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

		node->_86B4B0(0x10);
		parameters[0x48 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7EA640,
	//  objdump): when params+0x48 is still zero, resolves
	//  this node's particle target through Helper_7EA4A0 (VM
	//  stub above), journals _86B4B0(0x10) and stores the
	//  result into params+0x48; a saved callstack ref or a
	//  zero result bails to the tail. Otherwise a set
	//  params+0x44 journals _86B4B0(0xA) and zeroes the
	//  params+0x30 float before running the fire helper
	//  Helper_7EA1D0 under this node; a zero params+0x44
	//  requires params+0x28 != 0 to run it. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7EA640(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x48 / sizeof(uint32_t)] == 0)
			{
				int resolved = 0;
				Helper_7EA4A0(thread, &resolved);
				node->_86B4B0(0x10);
				parameters[0x48 / sizeof(uint32_t)] = (uint32_t)resolved;
				if (thread->HasCallStackRef() || resolved == 0)
				{
					thread->DecreaseStateMessageCount();
					return;
				}

				if (parameters[0x44 / sizeof(uint32_t)] != 0)
				{
					node->_86B4B0(0xA);
					parameters[0x30 / sizeof(uint32_t)] = 0;
				}
				else if (parameters[0x28 / sizeof(uint32_t)] == 0)
				{
					thread->DecreaseStateMessageCount();
					return;
				}

				ScriptThread::CurrentScriptNode = node;
				Helper_7EA1D0(thread, 0);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Particle", "Node", false, false);

		//  *(inst+0x60) = @0x7EA290 (objdump @0x7EA70B).
		inst->SetField60(&Handler_7EA290);

		//  Member registrations in Create @0x7EA6C0 (objdump,
		//  verified against the binary; 18 members).
		inst->AddMember(0x837, (char*)"0", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x8c0, (char*)"11", 0);
		inst->AddMember(0x8c1, nullptr, 0);
		inst->AddMember(0x8c2, (char*)"-1.000000", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x5b7, (char*)"28", 0);
		inst->AddMember(0x8c3, nullptr, 0);
		inst->AddMember(0x88c, (char*)"false", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, nullptr, 0);

		//  Method registrations in Create @0x7EA6C0 (objdump):
		//  0x13B (@7EA290/@7EA580), 0x13C (@7EA290/@7EA370),
		//  0x1A0 (@7EA290/@7EA450), 0x1D7 (@7EA290/@7EA640),
		//  0x1E7 (@7EA290/@7EA360), 0x1FB (@7EA290/@7EA310).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7EA290, &State_7EA580);
		inst->AddMethod(0x13c, &Handler_7EA290, &State_7EA370);
		inst->AddMethod(0x1a0, &Handler_7EA290, &State_7EA450);
		inst->AddMethod(0x1d7, &Handler_7EA290, &State_7EA640);
		inst->AddMethod(0x1e7, &Handler_7EA290, &State_7EA360);
		inst->AddMethod(0x1fb, &Handler_7EA290, &State_7EA310);

		//  Local registration in Create (objdump @0x7EA8C3):
		//  (@7EA290, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7EA290, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Particle::Create();
