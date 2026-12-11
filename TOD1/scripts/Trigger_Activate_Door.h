class Trigger_Activate_Door : public Scriptbaked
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

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue) and return it (zeroed first;
	//  camera_system PollPropNode precedent).
	static uint32_t PollWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: VM-thunk pair helper @0x631F90 (jmp *0x12B0240;
	//  called by Local_7E2A80 with (thread, &pair{0, node}) under
	//  CommonTriggerScriptNode). Behavior is not statically
	//  recoverable; derived no-op stub, accepted pending runtime
	//  capture (database_animslot VmCall_6306D0 precedent). The
	//  pair output is dead at the call site.
	static void VmPair_631F90(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: VM-thunk pair helper @0x631E90 (jmp *0x12AF5A0;
	//  called by Local_7E2A80 with (thread, &pair{0, node}) under
	//  CommonTriggerScriptNode). Derived no-op stub (same
	//  disposition as VmPair_631F90); the pair output is dead at
	//  the call site.
	static void VmPair_631E90(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: resolve this node's door node into *out
	//  (script-local helper @0x7E2930, cdecl (thread, &out);
	//  called by State_7E2D60/State_7E2EC0). The native entry is a
	//  bare SecuROM VM thunk (jmp *0x12AF944) and its continuation
	//  at @0x7E2940 is VM-scrambled with no plaintext body, so the
	//  resolved word is not statically recoverable; derived no-op
	//  stub that leaves *out untouched (Lever_Root VmCall
	//  precedent; callers zero-initialise *out, so the port takes
	//  the unresolved paths of both states -- deviation reported).
	static void Helper_7E2930(ScriptThread*, int*)
	{
	}

	//  Purpose: park thread handler @0x7E2C70 (field_60; thread
	//  handler for methods 0x13B/0x13C/0x1A0/0x1D7/0x1E7/0x1FB):
	//  AdjustStackSize(1) on state 0, states 1/2 gate pop(2) with a
	//  one-slot decrement on the pop paths, park epilogue (state 1,
	//  Sleeping set / SleepRealTime clear, GetSceneTime, deadline
	//  -1); default decrements and pops.
	static void Handler_7E2C70(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x7E2D50, objdump):
	//  the native body is a bare tail-jump to
	//  DecreaseStateMessageCount (@0x48CD50); no other work.
	static void State_7E2D50(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E2D60, objdump):
	//  runs Helper_7E2930 (door resolution, VM stub above) under
	//  this node; a nonzero helper result bails straight to the
	//  DecreaseStateMessageCount tail. Otherwise journals
	//  _86B4B0(9) and zeroes params+0x28, then when the Cache
	//  params+0x254 node's params+0x90 word is nonzero, or this
	//  node is not disabled (IsDisabled @0x88C8D0), zeroes thread
	//  local slot 0; journals _86B4B0(0xB) and zeroes params+0x30.
	//  Null guards on the cache chain are port-side.
	static void State_7E2D60(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		int resolved = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_7E2930(thread, &resolved);
		if (resolved != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(9);
		parameters[0x28 / sizeof(uint32_t)] = 0;

		Node* cache254 = ParamNode(CacheScriptNode, 0x254);
		const uint32_t gate90 = cache254 && cache254->m_Parameters
			? cache254->m_Parameters[0x90 / sizeof(uint32_t)] : 0;
		if (gate90 != 0)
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

		node->_86B4B0(0xB);
		parameters[0x30 / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E2E20, objdump):
	//  drops tagged-for-unload nodes from params+0x28/+0x24 through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(9/8) on this node after each step and storing
	//  pair[0] back; a zeroed params+0x28 also zeroes params+0x30
	//  (journal _86B4B0(0xB)); a thread+0x3C gate after the first
	//  step bails to the tail DecreaseStateMessageCount
	//  (@0x48CD50).
	static void State_7E2E20(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		auto clearStep = [&](int byteOffset, int journalAfter) -> uint32_t
		{
			uint32_t pair[2] = {0, parameters[byteOffset / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(journalAfter);
			parameters[byteOffset / sizeof(uint32_t)] = pair[0];
			return pair[0];
		};

		const uint32_t cleared28 = clearStep(0x28, 9);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (cleared28 == 0)
		{
			node->_86B4B0(0xB);
			parameters[0x30 / sizeof(uint32_t)] = 0;
		}

		clearStep(0x24, 8);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E2EC0, objdump):
	//  when params+0x30 is still zero, runs Helper_7E2930 (door
	//  resolution, VM stub above), journals _86B4B0(0xB) and stores
	//  the helper result into params+0x30; thread+0x3C and
	//  zero-result gates bail to the tail. Otherwise, when
	//  params+0x2C is nonzero it journals _86B4B0(7) and zeroes the
	//  params+0x20 float before installing the Handler_7E2C70 ->
	//  Local_7E2A80 transition (@0x48CE10, field_4=0) with global
	//  script GlobalScriptsArray[219] (native [0xA3BB10]); when
	//  params+0x2C is zero the install requires params+0x18 != 0.
	//  Ends with DecreaseStateMessageCount.
	static void State_7E2EC0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		if (parameters[0x30 / sizeof(uint32_t)] == 0)
		{
			int resolved = 0;
			Helper_7E2930(thread, &resolved);
			node->_86B4B0(0xB);
			parameters[0x30 / sizeof(uint32_t)] = (uint32_t)resolved;
			if (thread->HasCallStackRef() || resolved == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		if (parameters[0x2C / sizeof(uint32_t)] != 0)
		{
			node->_86B4B0(7);
			parameters[0x20 / sizeof(uint32_t)] = 0;
		}
		else if (parameters[0x18 / sizeof(uint32_t)] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		thread->StoreMethodInformation(&Handler_7E2C70, 0, &Local_7E2A80,
		                               node, (Scriptbaked*)GlobalScriptsArray[219]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E2F50, objdump):
	//  when args[0] == 0x13 and this node is not disabled
	//  (IsDisabled @0x88C8D0), wakes the thread (Sleeping cleared,
	//  frame-wait deadline -1, thread+0x30/0x34 words); ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E2F50(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && args && *(const int*)args == 0x13)
		{
			bool disabled = false;
			node->IsDisabled(&disabled);
			if (!disabled && thread)
				thread->ClearSleepingAndFrameWait();
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: door-fire chunk shared by Local_7E2600's modes:
	//  polls properties 0x5BF then 0x7FD (@0x86A6A0) on this node's
	//  parent node ([node+0x40] in the native) and fires global
	//  script 0x19F (@0x86A340) on the params+0x28 node with args
	//  {poll5BF, poll7FD}. Null guards are port-side.
	static void FireDoor_7E2600(Node* node, uint32_t* parameters)
	{
		const uint32_t poll5BF = PollWord_86A6A0(node->m_Parent, 0x5BF);
		const uint32_t poll7FD = PollWord_86A6A0(node->m_Parent, 0x7FD);
		uint32_t args[2] = {poll5BF, poll7FD};
		Node* target = (Node*)(uintptr_t)parameters[0x28 / sizeof(uint32_t)];
		if (target)
			target->TriggerGlobalScript(0x19F, args);
	}

	//  Purpose: door-animation local @0x7E2600 (null local;
	//  transition target installed by Local_7E2A80): state 0
	//  dispatches on params+0x04 (door mode): 0x2E polls property
	//  0x90F on the params+0x28 node and pops unless it reads 1,
	//  then fires (FireDoor chunk); 0x2F pops unless that poll
	//  reads 0, then fires; 0x30 fires unconditionally; 0x31 polls
	//  0x90F and fires only when it reads 1 (else the state-5 sleep
	//  epilogue), after which the mode-0x31 path gates pop(4) into
	//  that epilogue. Fired paths gate pop(1)/pop(2)/pop(3) with
	//  the native inverted pop test (only a yield result 1
	//  returns; -1, 0 and no-ref all pop). States 1/2/3 enter at
	//  those gates, state 4 at pop(4) (standard gate), states 5/6
	//  gate pop(6) then re-poll 0x90F (nonzero pops) and fire into
	//  gate pop(7) (standard) and the pop exit; state 7 gates
	//  pop(7). The epilogue parks at state 5 with
	//  SetSleepTime(params+0x14 float, false) (@0x48F2E0).
	static void Local_7E2600(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		auto doGate = [&](int gateState) -> bool
		{
			if (!thread->HasCallStackRef())
				return false;
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return true;
			}
			return result == 1;
		};
		auto doGateInverted = [&](int gateState) -> bool
		{
			if (!thread->HasCallStackRef())
			{
				thread->PopFromCallstack();
				return true;
			}
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == 1)
				return true;
			thread->PopFromCallstack();
			return true;
		};
		auto sleepEpilogue = [&]()
		{
			thread->GetCurrentStackElement()->m_Current = 5;
			thread->SetSleepTime(
				*(const float*)&parameters[0x14 / sizeof(uint32_t)], false);
		};
		Node* modeNode = (Node*)(uintptr_t)parameters[0x28 / sizeof(uint32_t)];

		switch (state)
		{
		case 0:
		{
			const int mode = (int)parameters[0x04 / sizeof(uint32_t)];
			if (mode == 0x31)
			{
				if (PollWord_86A6A0(modeNode, 0x90F) == 1)
				{
					FireDoor_7E2600(node, parameters);
					if (doGate(4))
						return;
				}
				sleepEpilogue();
				return;
			}
			if (mode == 0x2E)
			{
				if (PollWord_86A6A0(modeNode, 0x90F) != 1)
				{
					thread->PopFromCallstack();
					return;
				}
				FireDoor_7E2600(node, parameters);
				doGateInverted(1);
				return;
			}
			if (mode == 0x2F)
			{
				if (PollWord_86A6A0(modeNode, 0x90F) != 0)
				{
					thread->PopFromCallstack();
					return;
				}
				FireDoor_7E2600(node, parameters);
				doGateInverted(2);
				return;
			}
			if (mode == 0x30)
			{
				FireDoor_7E2600(node, parameters);
				doGateInverted(3);
				return;
			}
			thread->PopFromCallstack();
			return;
		}

		case 1:
			doGateInverted(1);
			return;

		case 2:
			doGateInverted(2);
			return;

		case 3:
			doGateInverted(3);
			return;

		case 4:
			if (doGate(4))
				return;
			sleepEpilogue();
			return;

		case 5:
		case 6:
			if (doGate(6))
				return;
			if (PollWord_86A6A0(modeNode, 0x90F) != 0)
			{
				thread->PopFromCallstack();
				return;
			}
			FireDoor_7E2600(node, parameters);
			if (doGate(7))
				return;
			thread->PopFromCallstack();
			return;

		case 7:
			if (doGate(7))
				return;
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: door-activation local @0x7E2A80 (null local;
	//  transition target installed by State_7E2EC0 and State_7E2CF0):
	//  state 0 journals _86B4B0(5) on this node, zeroes
	//  params+0x18, runs the VM pair helper under
	//  CommonTriggerScriptNode (VmPair_631F90 stub, pair output
	//  dead) and gates pop(1); while params+0x20 (float) > 0 it
	//  sends -6 {node, 0x13, params+0x20} (@0x869E60) to the
	//  Cache254 params+0x50 node and gates pop(2), then parks at
	//  state 3 with SetSleepTime(-1.0f, false) (@0x48F2E0). States
	//  3/4 gate pop(4) into the VM pair helper @0x631E90
	//  (VmPair_631E90 stub) under CommonTriggerScriptNode, gate
	//  pop(5), park at state 6 and PushToCallStack (@0x48E700)
	//  Local_7E2600 with this node and dummy
	//  GlobalScriptsArray[219] (native [0xA3BB10]). State 5 enters
	//  at the pop(5) gate. States 6/7 gate pop(7); a nonzero
	//  property 0x5BF poll (@0x86A6A0) on this node's parent
	//  journals _86B4B0(0xA) and zeroes params+0x2C before popping;
	//  other states pop.
	static void Local_7E2A80(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		auto doGate = [&](int gateState) -> bool
		{
			if (!thread->HasCallStackRef())
				return false;
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return true;
			}
			return result == 1;
		};
		auto sendMinus6 = [&]()
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			const float value = *(const float*)&parameters[0x20 / sizeof(uint32_t)];
			uint32_t args[3] = {(uint32_t)(uintptr_t)node, 0x13,
			                    *(const uint32_t*)&value};
			SendScript(target, -6, args);
		};

		switch (state)
		{
		case 0:
		{
			node->_86B4B0(5);
			parameters[0x18 / sizeof(uint32_t)] = 0;
			uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			VmPair_631F90(thread, pair);
			if (doGate(1))
				return;
			if (*(const float*)&parameters[0x20 / sizeof(uint32_t)] > 0.0f)
			{
				sendMinus6();
				if (doGate(2))
					return;
			}
			thread->GetCurrentStackElement()->m_Current = 3;
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		case 1:
			if (doGate(1))
				return;
			if (*(const float*)&parameters[0x20 / sizeof(uint32_t)] > 0.0f)
			{
				sendMinus6();
				if (doGate(2))
					return;
			}
			thread->GetCurrentStackElement()->m_Current = 3;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 2:
			if (doGate(2))
				return;
			thread->GetCurrentStackElement()->m_Current = 3;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 3:
		case 4:
		{
			if (doGate(4))
				return;
			uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			VmPair_631E90(thread, pair);
			if (doGate(5))
				return;
			thread->GetCurrentStackElement()->m_Current = 6;
			thread->PushToCallStack(&Local_7E2600, 0, node,
			                        (void*)GlobalScriptsArray[219]);
			return;
		}

		case 5:
			if (doGate(5))
				return;
			thread->GetCurrentStackElement()->m_Current = 6;
			thread->PushToCallStack(&Local_7E2600, 0, node,
			                        (void*)GlobalScriptsArray[219]);
			return;

		case 6:
		case 7:
			if (doGate(7))
				return;
			if (PollWord_86A6A0(node->m_Parent, 0x5BF) != 0)
			{
				node->_86B4B0(0xA);
				parameters[0x2C / sizeof(uint32_t)] = 0;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: paired state for method 0x1FB (@0x7E2CF0, objdump):
	//  when params+0x2C == 0: a nonzero params+0x30 installs the
	//  Handler_7E2C70 -> Local_7E2A80 transition (@0x48CE10,
	//  field_4=0) on this node with global script
	//  GlobalScriptsArray[219] (native [0xA3BB10]); a zero
	//  params+0x30 journals _86B4B0(5) and sets params+0x18 = 1.
	//  Ends with DecreaseStateMessageCount.
	static void State_7E2CF0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x2C / sizeof(uint32_t)] == 0)
			{
				if (parameters[0x30 / sizeof(uint32_t)] != 0)
				{
					thread->StoreMethodInformation(&Handler_7E2C70, 0, &Local_7E2A80,
					                               node, (Scriptbaked*)GlobalScriptsArray[219]);
				}
				else
				{
					node->_86B4B0(5);
					parameters[0x18 / sizeof(uint32_t)] = 1;
				}
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Door", "Node", false, true);

		//  *(inst+0x60) = @0x7E2C70 (objdump @0x7E2FDB).
		inst->SetField60(&Handler_7E2C70);

		//  Member registrations in Create @0x7E2F90 (objdump,
		//  verified against the binary; 13 members).
		inst->AddMember(0x5b7, (char*)"46", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"2", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x90e, nullptr, 0);
		inst->AddMember(0x88c, (char*)"false", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x83a, nullptr, 0);

		//  Method registrations in Create @0x7E2F90 (objdump):
		//  0x13B (thread @7E2C70, state @7E2D60), 0x13C
		//  (@7E2C70/@7E2E20), 0x1A0 (@7E2C70/@7E2F50), 0x1D7
		//  (@7E2C70/@7E2EC0), 0x1E7 (@7E2C70/@7E2D50), 0x1FB
		//  (@7E2C70/@7E2CF0). All 6 method registrations are
		//  ported here.
		inst->AddMethod(0x13b, &Handler_7E2C70, &State_7E2D60);
		inst->AddMethod(0x13c, &Handler_7E2C70, &State_7E2E20);
		inst->AddMethod(0x1a0, &Handler_7E2C70, &State_7E2F50);
		inst->AddMethod(0x1d7, &Handler_7E2C70, &State_7E2EC0);
		inst->AddMethod(0x1e7, &Handler_7E2C70, &State_7E2D50);
		inst->AddMethod(0x1fb, &Handler_7E2C70, &State_7E2CF0);

		//  Local registrations in Create @0x7E2F90 (objdump):
		//  (@7E2C70, tINTEGER), (@7E2A80, null), (@7E2600, null).
		inst->AddLocal(&Handler_7E2C70, tINTEGER);
		inst->AddLocal(&Local_7E2A80, nullptr);
		inst->AddLocal(&Local_7E2600, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Door::Create();
