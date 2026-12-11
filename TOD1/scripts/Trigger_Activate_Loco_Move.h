class Trigger_Activate_Loco_Move : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in a node's parameter
	//  block as a Node* (params walks). Null guards are port-side
	//  (native dereferences unchecked; Area_Damage precedent).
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

	//  Purpose: SecuROM VM-thunk probe @0x7E70C0 (jmp
	//  *[0x12B0834]; called by State_7E71E0/State_7E7380 with
	//  (thread, &out); the caller also computes the current
	//  local-slot address into esi before the call, which the VM
	//  entry may consume). Callers test/store out. Stub writes
	//  0 to *out (documented no-op stub, Combo VmCall_7DF450
	//  precedent), so the 0x13B reset proceeds and 0x1D7 stores
	//  0 pending a runtime capture.
	static void Probe_7E70C0(ScriptThread*, int* out)
	{
		if (out)
			*out = 0;
	}

	//  Purpose: SecuROM VM-thunk wake call @0x7E7540 (jmp
	//  *[0x12AF7B8]; called by Helper_7E7610 and State_7E75C0
	//  with (thread, 0) after restoring this node as
	//  CurrentScriptNode). Behavior is not statically
	//  recoverable; documented no-op stub (Lever_Root VmCall
	//  precedent).
	static void VmCall_7E7540(ScriptThread*, int)
	{
	}

	//  Purpose: SecuROM VM-thunk pair helper @0x631F90 (jmp
	//  *[0x12B0240]; called by Helper_7E7610 with (thread,
	//  &word) under CommonTriggerScriptNode, word preset to
	//  this node). Behavior is not statically recoverable;
	//  derived no-op stub (Door/Enable_Disable VmPair_631F90
	//  precedent); the word output is dead at the call site.
	static void VmPair_631F90(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: loco-fire helper @0x7E7610 (cdecl (thread, 0);
	//  called by State_7E76B0): probes this node through
	//  VmPair_631F90 (stub above, word preset to this node)
	//  under CommonTriggerScriptNode and bails plain on a saved
	//  callstack ref. When this node's params+0x1C float is
	//  positive, sends -6 with buffer {node, 0x13,
	//  params+0x1C float} (@0x869E60) to the Cache
	//  params+0x254 node's params+0x50 node and leaves
	//  CurrentScriptNode at CommonTrigger (native); otherwise
	//  restores this node and runs the VmCall_7E7540 wake stub.
	//  Plain ret on every path (no DecreaseStateMessageCount
	//  here; the caller owns the tail). Null guards are
	//  port-side (native dereferences unchecked).
	static void Helper_7E7610(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;

		uint32_t slotWord = (uint32_t)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631F90(thread, &slotWord);
		if (thread->HasCallStackRef())
			return;

		const float value1C = *(const float*)&params[0x1C / sizeof(uint32_t)];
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
			VmCall_7E7540(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7E7150 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on
	//  state 0, states 1/2 gate pop(2) with a one-slot decrement
	//  on the pop paths, then the park epilogue (state 1,
	//  Sleeping set / SleepRealTime clear, GetSceneTime,
	//  deadline -1); default pops (objdump shape identical to
	//  Combo Handler_7DF670).
	static void Handler_7E7150(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x7E71D0,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7E71D0(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E71E0,
	//  objdump): probes through Probe_7E70C0 (stubbed above);
	//  a nonzero probe ends the state. Otherwise journals
	//  _86B4B0(8) clearing params+0x24, then zeroes local slot
	//  0 unless the Cache params+0x254 node's params+0x90 word
	//  is zero AND this node IsDisabled (@0x88C8D0) reports
	//  true (the native store-0 paths), and journals
	//  _86B4B0(0xC) clearing params+0x34. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E71E0(ScriptThread* thread, void*)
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

		int probeOut = 0;
		Probe_7E70C0(thread, &probeOut);
		if (probeOut != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(8);
		params[0x24 / sizeof(uint32_t)] = 0;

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

		node->_86B4B0(0xC);
		params[0x34 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E72A0,
	//  objdump): runs params+0x24/+0x28/+0x2C nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode, journaling _86B4B0(8/9/0xA) on this
	//  node before each store-back and bailing to the
	//  DecreaseStateMessageCount tail on a saved callstack ref
	//  after the first two stores; a zero first result also
	//  journals _86B4B0(0xC) and clears params+0x34. Leaves
	//  CurrentScriptNode at CommonScriptNode (native).
	//  Null guards are port-side.
	static void State_7E72A0(ScriptThread* thread, void*)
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

		uint32_t result = clearPair(0x24);
		node->_86B4B0(8);
		params[0x24 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0xC);
			params[0x34 / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x28);
		node->_86B4B0(9);
		params[0x28 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x2C);
		node->_86B4B0(0xA);
		params[0x2C / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E7380,
	//  objdump): when params+0x34 is zero, probes through
	//  Probe_7E70C0 (stubbed above), journals _86B4B0(0xC) and
	//  stores the probe word into params+0x34. Ends with a
	//  tail DecreaseStateMessageCount. Null guards are
	//  port-side.
	static void State_7E7380(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x34 / sizeof(uint32_t)] == 0)
			{
				int probeOut = 0;
				Probe_7E70C0(thread, &probeOut);
				node->_86B4B0(0xC);
				params[0x34 / sizeof(uint32_t)] = (uint32_t)probeOut;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E75C0,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, restores this
	//  node as CurrentScriptNode and runs VmCall_7E7540 (the
	//  wake stub above). Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences
	//  unchecked).
	static void State_7E75C0(ScriptThread* thread, void* args)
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
			VmCall_7E7540(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7E76B0,
	//  objdump): when params+0x30 is zero and params+0x34 is
	//  set, runs Helper_7E7610 (loco fire). Ends with
	//  DecreaseStateMessageCount (tail jmp @0x48CD50).
	static void State_7E76B0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x30 / sizeof(uint32_t)] == 0 &&
			    params[0x34 / sizeof(uint32_t)] != 0)
				Helper_7E7610(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Loco_Move", "Node", false, false);

		//  *(inst+0x60) = @0x7E7150 (objdump @0x7E772B).
		inst->SetField60(&Handler_7E7150);

		//  Member registrations in Create @0x7E76E0 (objdump,
		//  verified against the binary; 14 members).
		inst->AddMember(0x5b7, (char*)"119", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x8d0, (char*)"0", 0);
		inst->AddMember(0x8d1, (char*)"false", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, (char*)"0", 0);

		//  Method registrations in Create @0x7E76E0 (objdump):
		//  0x13B (@7E7150/@7E71E0), 0x13C (@7E7150/@7E72A0),
		//  0x1A0 (@7E7150/@7E75C0), 0x1D7 (@7E7150/@7E7380),
		//  0x1E7 (@7E7150/@7E71D0), 0x1FB (@7E7150/@7E76B0).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7E7150, &State_7E71E0);
		inst->AddMethod(0x13c, &Handler_7E7150, &State_7E72A0);
		inst->AddMethod(0x1a0, &Handler_7E7150, &State_7E75C0);
		inst->AddMethod(0x1d7, &Handler_7E7150, &State_7E7380);
		inst->AddMethod(0x1e7, &Handler_7E7150, &State_7E71D0);
		inst->AddMethod(0x1fb, &Handler_7E7150, &State_7E76B0);

		//  Local registration in Create (objdump @0x7E78A3):
		//  (@7E7150, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7E7150, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Loco_Move::Create();
