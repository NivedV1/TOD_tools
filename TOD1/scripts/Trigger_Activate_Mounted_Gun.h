class Trigger_Activate_Mounted_Gun : public Scriptbaked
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

	//  Purpose: SecuROM VM-thunk pair helper @0x631F90 (jmp
	//  *0x12B0240; called by Helper_7E8910 with (thread, &pair)
	//  under CommonTriggerScriptNode, pair[1] preset to this
	//  node). Behavior is not statically recoverable; derived
	//  no-op stub, pair output dead at the call site (Door /
	//  Enable_Disable VmPair_631F90 precedent).
	static void VmPair_631F90(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: SecuROM VM-thunk wake call @0x7E8870 (jmp
	//  *0x12AFEFC; called by Helper_7E8910 and State_7E8C50
	//  with (thread, 0) after restoring this node as
	//  CurrentScriptNode). Behavior is not statically
	//  recoverable; documented no-op stub (Lever_Root VmCall
	//  precedent).
	static void VmCall_7E8870(ScriptThread*, int)
	{
	}

	//  Purpose: gun-target resolve helper @0x7E8740 (entry is
	//  a SecuROM thunk jmp *[0x12AF880]; called by
	//  State_7E8A70 / State_7E8C10 with (thread, &out), out
	//  zero-initialised here as in the family ports -- the
	//  native out slot is uninitialised stack scratch). The
	//  VM-side *out write is not recovered, so this stub
	//  writes 0 to *out (documented no-op stub, Combo
	//  VmCall_7DF450 precedent): the 0x13B reset proceeds and
	//  0x1D7 stores 0 into params+0x38 pending a runtime
	//  capture. The plaintext chunk @0x7E8810 sitting between
	//  this thunk and the wake thunk uses this node's
	//  params+0x14 target node, params+0x18 mode (0x41 ==
	//  member 0x5B7 default "65", 0x42) and params+0x28 arg
	//  word exactly as a resolver for this script would --
	//  mode 0x41 fires TriggerGlobalScript 0x266 (@0x86A340)
	//  with the params+0x28 word as arg on the params+0x14
	//  node, mode 0x42 fires 0x267 with a null arg -- so that
	//  chunk is modelled here as the resolver's trigger
	//  side-effect. Linkage is inferred from adjacency and
	//  semantics only: no direct reference to @0x7E8810 exists
	//  in the image (its only reachability would be through
	//  the VM slot), so this is a documented deviation
	//  reported to the caller.
	static void Helper_7E8740(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			const uint32_t mode = params[0x18 / sizeof(uint32_t)];
			Node* target = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
			if (mode == 0x41)
			{
				uint32_t argWord = params[0x28 / sizeof(uint32_t)];
				if (target)
					target->TriggerGlobalScript(0x266, &argWord);
			}
			else if (mode == 0x42)
			{
				if (target)
					target->TriggerGlobalScript(0x267, nullptr);
			}
		}
		if (out)
			*out = 0;
		(void)thread;
	}

	//  Purpose: gun-fire helper @0x7E8910 (cdecl (thread, 0);
	//  called by State_7E8A30 under this node): sets
	//  CurrentScriptNode to CommonTriggerScriptNode
	//  ([0xA3B598]), probes it through VmPair_631F90 (stub
	//  above, pair preset {0, node}), and bails on a saved
	//  callstack ref. When this node's params+0x20 float is
	//  positive, sends -6 with buffer {node, 0x13, params+0x20
	//  float} (@0x869E60) to the Cache params+0x254 node's
	//  params+0x50 node and leaves CurrentScriptNode set to
	//  CommonTrigger (native); otherwise restores this node
	//  and runs the VmCall_7E8870 wake stub. Plain ret on
	//  every path (no DecreaseStateMessageCount here; the
	//  caller owns the tail). Null guards are port-side.
	static void Helper_7E8910(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631F90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		const float value20 = *(const float*)&params[0x20 / sizeof(uint32_t)];
		if (value20 > 0.0f)
		{
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x13,
				*(const uint32_t*)&value20,
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -6, buf);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_7E8870(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7E89B0 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on
	//  state 0, states 1/2 gate pop(2) with a one-slot decrement
	//  on the pop paths, then the park epilogue (state 1,
	//  Sleeping set / SleepRealTime clear, GetSceneTime,
	//  deadline -1); default decrements and pops (objdump shape
	//  identical to Combo Handler_7DF670).
	static void Handler_7E89B0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1FB (@0x7E8A30,
	//  objdump): ends immediately when params+0x34 is set;
	//  otherwise, when params+0x38 is set, runs the fire
	//  helper Helper_7E8910. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7E8A30(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x34 / sizeof(uint32_t)] == 0 &&
			    params[0x38 / sizeof(uint32_t)] != 0)
				Helper_7E8910(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7E8A60,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7E8A60(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E8A70,
	//  objdump): resolves this node's target through
	//  Helper_7E8740 (stubbed above); a nonzero result ends
	//  the state. Otherwise journals _86B4B0(9) clearing
	//  params+0x28, then zeroes local slot 0 unless the Cache
	//  params+0x254 node's params+0x90 word is zero AND this
	//  node IsDisabled (@0x88C8D0) reports true (the native
	//  store-0 paths), and journals _86B4B0(0xD) clearing
	//  params+0x38. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7E8A70(ScriptThread* thread, void*)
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
		Helper_7E8740(thread, &resolved);
		if (resolved != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(9);
		params[0x28 / sizeof(uint32_t)] = 0;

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

		node->_86B4B0(0xD);
		params[0x38 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E8B30,
	//  objdump): runs params+0x28/+0x2C/+0x30 nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(9/0xA/0xB) on this node before each store-back
	//  and bailing to the DecreaseStateMessageCount tail on a
	//  saved callstack ref after the first two stores; a zero
	//  first result also journals _86B4B0(0xD) and clears
	//  params+0x38. Null guards are port-side.
	static void State_7E8B30(ScriptThread* thread, void*)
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

		uint32_t result = clearPair(0x28);
		node->_86B4B0(9);
		params[0x28 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0xD);
			params[0x38 / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x2C);
		node->_86B4B0(0xA);
		params[0x2C / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x30);
		node->_86B4B0(0xB);
		params[0x30 / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E8C10,
	//  objdump): when params+0x38 is still zero, resolves
	//  this node's target through Helper_7E8740 (stubbed
	//  above), journals _86B4B0(0xD) and stores the result
	//  into params+0x38. Ends with a tail
	//  DecreaseStateMessageCount (no callstack-ref bail here,
	//  unlike the Door/Enable_Disable 0x1D7 states). Null
	//  guards are port-side.
	static void State_7E8C10(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x38 / sizeof(uint32_t)] == 0)
			{
				int resolved = 0;
				Helper_7E8740(thread, &resolved);
				node->_86B4B0(0xD);
				params[0x38 / sizeof(uint32_t)] = (uint32_t)resolved;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E8C50,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, restores this
	//  node as CurrentScriptNode and runs the VmCall_7E8870
	//  wake stub. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences unchecked).
	static void State_7E8C50(ScriptThread* thread, void* args)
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
			VmCall_7E8870(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Mounted_Gun", "Node", false, false);

		//  *(inst+0x60) = @0x7E89B0 (objdump @0x7E8CE8).
		inst->SetField60(&Handler_7E89B0);

		//  Member registrations in Create @0x7E8CA0 (objdump,
		//  verified against the binary; 14 members).
		inst->AddMember(0x8ca, nullptr, 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, nullptr, 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x8cb, nullptr, 0);
		inst->AddMember(0x5b7, (char*)"65", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		//  Method registrations in Create @0x7E8CA0 (objdump):
		//  0x13B (@7E89B0/@7E8A70), 0x13C (@7E89B0/@7E8B30),
		//  0x1A0 (@7E89B0/@7E8C50), 0x1D7 (@7E89B0/@7E8C10),
		//  0x1E7 (@7E89B0/@7E8A60), 0x1FB (@7E89B0/@7E8A30).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7E89B0, &State_7E8A70);
		inst->AddMethod(0x13c, &Handler_7E89B0, &State_7E8B30);
		inst->AddMethod(0x1a0, &Handler_7E89B0, &State_7E8C50);
		inst->AddMethod(0x1d7, &Handler_7E89B0, &State_7E8C10);
		inst->AddMethod(0x1e7, &Handler_7E89B0, &State_7E8A60);
		inst->AddMethod(0x1fb, &Handler_7E89B0, &State_7E8A30);

		//  Local registration in Create @0x7E8CA0 (objdump):
		//  (@7E89B0, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7E89B0, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Mounted_Gun::Create();
