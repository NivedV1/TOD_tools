class Trigger_Activate_Fog : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: SecuROM VM-thunk call @0x7E5490 (jmp *[0x12B03B0];
	//  body in the .securom section): resolve probe called by
	//  the 0x13B/0x1D7 states with (thread, &out), the out word
	//  overlapping the incoming thread-arg stack slot. Behavior
	//  is not statically recoverable; documented stub writes 0
	//  to *out (Trigger_Activate_Combo VmCall_7DF450 precedent),
	//  so the 0x13B reset proceeds and 0x1D7 stores 0 pending a
	//  runtime capture.
	static void VmCall_7E5490(ScriptThread*, int* out)
	{
		if (out)
			*out = 0;
	}

	//  Purpose: SecuROM VM-thunk call @0x7E5BA0 (jmp *[0x12AF65C];
	//  body in the .securom section): activation call invoked
	//  by the 0x1A0 state and Helper_7E5C70 with (thread, 0)
	//  under this node. Behavior is not statically recoverable
	//  from the Fog call sites; documented no-op stub
	//  (Lever_Root VmCall precedent). Deviation: the shared
	//  native helper @0x7E5720 (mode dispatch on params+0x08
	//  values 0x57/0x69/0x7F, Cache counter params+0x560,
	//  TriggerGlobalScript 0x277/0x278 sends; reached in the
	//  binary only via a ret-trampoline in another script at
	//  @0x68C553, not registered or directly called from Fog)
	//  is the plausible plaintext continuation behind this VM
	//  thunk and is not ported here pending a runtime capture.
	static void VmCall_7E5BA0(ScriptThread*, int)
	{
	}

	//  Purpose: SecuROM VM-thunk pair helper @0x631F90
	//  (jmp *[0x12B0240]; called by Helper_7E5C70 with
	//  (thread, &pair{0, node}) under CommonTriggerScriptNode).
	//  Behavior is not statically recoverable; documented no-op
	//  stub (Trigger_Activate_Door VmPair precedent), pair
	//  output dead at the call site.
	static void VmPair_631F90(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: fog-fire helper @0x7E5C70 (cdecl (thread, 0);
	//  called by State_7E5D10): swaps CurrentScriptNode to
	//  CommonTriggerScriptNode ([0xA3B598]), probes it through
	//  VmPair_631F90 (stub above, pair {0, node}), and bails
	//  on a saved callstack ref (leaving CurrentScriptNode
	//  swapped, as native). When this node's params+0x38
	//  float is positive, sends -10 with buffer
	//  {node, 0x13, params+0x38 float} (@0x869E60) to the
	//  Cache params+0x254 node's params+0x50 node and returns
	//  with CurrentScriptNode left at CommonTrigger (native);
	//  otherwise restores this node and runs VmCall_7E5BA0
	//  (stubbed above). Null guards are port-side.
	static void Helper_7E5C70(ScriptThread* thread, int)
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

		const float value38 = *(const float*)&params[0x38 / sizeof(uint32_t)];
		if (value38 > 0.0f)
		{
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x13,
				*(const uint32_t*)&value38,
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -10, buf);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_7E5BA0(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7E5520 (field_60; thread
	//  handler for methods 0x13B/0x13C/0x1A0/0x1D7/0x1E7/0x1FB):
	//  AdjustStackSize(1) on state 0, states 1/2 gate pop(2)
	//  with a one-slot decrement on the pop paths, then the
	//  park epilogue (state 1, Sleeping set / SleepRealTime
	//  clear, GetSceneTime, deadline -1); default pops
	//  (objdump shape identical to Trigger_Activate_Color).
	static void Handler_7E5520(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x7E55A0,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7E55A0(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E55B0,
	//  objdump): probes through VmCall_7E5490 (stubbed above);
	//  a nonzero probe bails straight to the tail. Otherwise
	//  journals _86B4B0(0x0C) clearing params+0x40, then zeroes
	//  local slot 0 when the Cache params+0x254 node's
	//  params+0x90 word is nonzero, or this node is not
	//  disabled (IsDisabled @0x88C8D0 polls false); journals
	//  _86B4B0(0x10) clearing params+0x50. Ends with
	//  DecreaseStateMessageCount. Null guards port-side.
	static void State_7E55B0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		int probeOut = 0;
		VmCall_7E5490(thread, &probeOut);
		if (probeOut != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0x0C);
		params[0x40 / sizeof(uint32_t)] = 0;

		if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) != 0)
		{
			thread->CurrentLocalSlot(0) = 0;
		}
		else
		{
			bool disabled = false;
			node->IsDisabled(&disabled);
			if (!disabled)
				thread->CurrentLocalSlot(0) = 0;
		}

		node->_86B4B0(0x10);
		params[0x50 / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E5670,
	//  objdump): resolves params+0x40 through the
	//  ClearNodePairIfTaggedForUnload helper (@0x629490) under
	//  CommonScriptNode (left set as native), journals
	//  _86B4B0(0x0C), stores the resolved word back, and when
	//  the thread has no saved callstack ref and the resolved
	//  word is zero, journals _86B4B0(0x10) and zeroes
	//  params+0x50. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7E5670(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		uint32_t pair[2] = {0, params[0x40 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);

		node->_86B4B0(0x0C);
		const uint32_t resolved = pair[0];
		params[0x40 / sizeof(uint32_t)] = resolved;

		if (!thread->HasCallStackRef() && resolved == 0)
		{
			node->_86B4B0(0x10);
			params[0x50 / sizeof(uint32_t)] = 0;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E56E0,
	//  objdump): when params+0x50 is zero, probes through
	//  VmCall_7E5490 (stubbed above), journals _86B4B0(0x10)
	//  and stores the probe word into params+0x50. Ends with a
	//  tail DecreaseStateMessageCount. Null guards port-side.
	static void State_7E56E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread)
			return;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x50 / sizeof(uint32_t)] == 0)
			{
				int probeOut = 0;
				VmCall_7E5490(thread, &probeOut);
				node->_86B4B0(0x10);
				params[0x50 / sizeof(uint32_t)] = (uint32_t)probeOut;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E5C20,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, restores this
	//  node as CurrentScriptNode and runs VmCall_7E5BA0
	//  (stubbed above). Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences unchecked).
	static void State_7E5C20(ScriptThread* thread, void* args)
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
			VmCall_7E5BA0(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7E5D10,
	//  objdump): when params+0x4C is zero and params+0x50 is
	//  set, runs Helper_7E5C70 (the fog-fire helper above).
	//  Ends with a tail DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7E5D10(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread)
			return;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x4C / sizeof(uint32_t)] == 0 &&
		    node->m_Parameters[0x50 / sizeof(uint32_t)] != 0)
		{
			Helper_7E5C70(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Fog", "Node", false, false);

		//  *(inst+0x60) = @0x7E5520 (objdump @0x7E5D8B).
		inst->SetField60(&Handler_7E5520);

		//  Member registrations in Create @0x7E5D40 (objdump,
		//  verified against the binary; 18 members).
		inst->AddMember(0x837, (char*)"87", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x8dc, (char*)"-1.000000 -1.000000 -1.000000", 0);
		inst->AddMember(0x8dd, (char*)"-1.000000", 0);
		inst->AddMember(0x8de, (char*)"-1.000000", 0);
		inst->AddMember(0x8df, (char*)"-1.000000", 0);
		inst->AddMember(0x8e0, (char*)"-1.000000", 0);
		inst->AddMember(0x8e1, (char*)"false", 0);
		inst->AddMember(0x5b7, (char*)"87", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, nullptr, 0);

		//  Method registrations in Create @0x7E5D40 (objdump):
		//  0x13B (thread @7E5520, state @7E55B0), 0x13C
		//  (@7E5520/@7E5670), 0x1A0 (@7E5520/@7E5C20), 0x1D7
		//  (@7E5520/@7E56E0), 0x1E7 (@7E5520/@7E55A0), 0x1FB
		//  (@7E5520/@7E5D10). All 6 method registrations are
		//  ported here.
		inst->AddMethod(0x13b, &Handler_7E5520, &State_7E55B0);
		inst->AddMethod(0x13c, &Handler_7E5520, &State_7E5670);
		inst->AddMethod(0x1a0, &Handler_7E5520, &State_7E5C20);
		inst->AddMethod(0x1d7, &Handler_7E5520, &State_7E56E0);
		inst->AddMethod(0x1e7, &Handler_7E5520, &State_7E55A0);
		inst->AddMethod(0x1fb, &Handler_7E5520, &State_7E5D10);

		//  Local registration in Create @0x7E5D40 (objdump):
		//  (@7E5520, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7E5520, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Fog::Create();
