class Trigger_Activate_Prop : public Scriptbaked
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

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (native passes a reused stack slot; missing
	//  properties leave zero here, Gate_AICtrl PollWord_869E80
	//  precedent). Null guards are port-side.
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: SecuROM-wrapped pair resolve helper @0x631940
	//  (entry jumps through slot [0x12AE8F8]; continuation at
	//  @0x631954 sets properties 0x5B3=1 / 0x5B4=0 on pair[1] and
	//  continues behind the slot): called by Helper_7EC610 with
	//  (thread, &pair{0, node}) under CommonTriggerScriptNode,
	//  and gates that helper on pair[0]. Behavior behind the
	//  slot is not recovered here; documented no-op stub
	//  (Trigger_Activate_Enable_Disable VmPair_631940 precedent),
	//  so pair[0] keeps its caller-set 0 and Helper_7EC610 takes
	//  its *out = 0 path (deviation reported; the plaintext
	//  skeleton below is retained for a runtime capture).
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
	//  directly (Trigger_Activate_Cutscene Helper_632060
	//  precedent). Null guards are port-side (native
	//  dereferences unchecked).
	static void Helper_632060(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[1];
		Node* firstChild = node ? node->m_FirstChild : nullptr;
		if (firstChild)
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

	//  Purpose: disable-flag helper @0x62E140 (shared with
	//  Lever_Root Helper_62E140): with CurrentScriptNode as the
	//  context node, bails when the target word equals the
	//  context node's params+0x84, when params+0x88 is nonzero,
	//  or when the target is null; otherwise sets the target's
	//  Disable flag bit ((flags & 0xFFE) | 1). Called by
	//  Helper_7EC610 under CommonScriptNode with the resolved
	//  Prop_Placeholder node in the target slot.
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xffe) | 1));
	}

	//  Purpose: VM-thunk pair helper @0x631F90 (jmp *0x12B0240;
	//  called by Handler_7EC880 state 0 with (thread, &pair{0,
	//  node}) under CommonTriggerScriptNode). Behavior is not
	//  statically recoverable; derived no-op stub, accepted
	//  pending runtime capture (Trigger_Activate_Door
	//  VmPair_631F90 precedent). The pair output is dead at the
	//  call site (only a saved-callstack-ref gate follows).
	static void VmPair_631F90(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: VM-thunk pair helper @0x631E90 (jmp *0x12AF5A0;
	//  called by Handler_7EC880 with (thread, &pair{0, node})
	//  under CommonTriggerScriptNode). Derived no-op stub (same
	//  disposition as VmPair_631F90); the pair output is dead
	//  at the call site.
	static void VmPair_631E90(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: SecuROM VM-thunk call @0x7EC7B0 (jmp
	//  *[0x12AFE90], slot -> 0x1313400; body in the .securom
	//  section, and the bytes after the entry @0x7EC7C0 are
	//  VM-scrambled dispatch into the VM region): invoked by
	//  Handler_7EC880 state 0's fallthrough (params+0x38 float
	//  not positive) and states 3/4, with (thread, 0) after
	//  restoring this node as CurrentScriptNode. Behavior is
	//  not statically recoverable; documented no-op stub
	//  (Lever_Root VmCall precedent).
	static void VmCall_7EC7B0(ScriptThread*, int)
	{
	}

	//  Purpose: prop-target resolve helper @0x7EC610 (cdecl
	//  (thread, &out); called by State_7ECCF0/State_7ECEC0):
	//  probes this node under CommonTriggerScriptNode through
	//  VmPair_631940 (stub above, pair preset {0, node}); a zero
	//  pair[0] writes *out = 0. The plaintext pair helper
	//  Helper_632060 then runs under CommonTriggerScriptNode;
	//  a zero pair[0] also writes *out = 0. Otherwise finds
	//  "Prop_Placeholder" (@0x9C9B34) from this node
	//  (FindNode_Impl @0x88EB60), journals _86B4B0(3) into
	//  params+0x10, and bails leaving *out untouched on a saved
	//  callstack ref (callers zero-initialise it); a zero find
	//  result writes *out = 0. On success it snapshots the
	//  found node's world position (GetWorldPos @0x88CA80,
	//  xyz) into params+0x14 (journal 4) and world orientation
	//  (GetWorldOrient @0x88CAE0) into params+0x20 (journal 5),
	//  gating on a saved callstack ref after each snapshot,
	//  then fires CallPropertySetter(0x283, &1) and
	//  CallPropertySetter(0x284, &0.0f) on the found node
	//  (@0x86A6C0) and runs Helper_62E140 under
	//  CommonScriptNode; another saved-ref gate leaves *out
	//  untouched, otherwise *out = 1. While the VmPair_631940
	//  stub above leaves pair[0] = 0, the port takes the
	//  *out = 0 path and the remaining plaintext below is the
	//  retained skeleton (documented deviation,
	//  Trigger_Activate_Enable_Disable Helper_7E3830
	//  precedent). Null guards are port-side.
	static void Helper_7EC610(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* parameters = node->m_Parameters;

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

		int findArgs[2] = {0, (int)"Prop_Placeholder"};
		node->FindNode_Impl(findArgs);
		node->_86B4B0(3);
		parameters[0x10 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		Node* found = (Node*)(uintptr_t)(uint32_t)findArgs[0];

		if (thread->HasCallStackRef())
			return;
		if (!found)
		{
			*out = 0;
			return;
		}

		Vector4f worldPos;
		found->GetWorldPos(worldPos);
		node->_86B4B0(4);
		parameters[0x14 / sizeof(uint32_t)] = *(const uint32_t*)&worldPos.x;
		parameters[0x18 / sizeof(uint32_t)] = *(const uint32_t*)&worldPos.y;
		parameters[0x1C / sizeof(uint32_t)] = *(const uint32_t*)&worldPos.z;

		if (thread->HasCallStackRef())
			return;

		int worldOrient[4] = {0, 0, 0, 0};
		found->GetWorldOrient(worldOrient);
		node->_86B4B0(5);
		for (int i = 0; i < 4; ++i)
			parameters[(0x20 + i * 4) / sizeof(uint32_t)] = (uint32_t)worldOrient[i];

		if (thread->HasCallStackRef())
			return;

		int one = 1;
		found->CallPropertySetter(0x283, &one);
		float zero = 0.0f;
		found->CallPropertySetter(0x284, &zero);

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		int targetWord = (int)(uintptr_t)found;
		Helper_62E140(thread, &targetWord);

		if (thread->HasCallStackRef())
			return;
		*out = 1;
	}

	//  Purpose: park thread handler @0x7ECC20 (field_60; thread
	//  handler for methods 0x13B/0x13C/0x1A0/0x1D7/0x1E7/0x1FB):
	//  AdjustStackSize(1) on state 0, states 1/2 gate pop(2)
	//  with a one-slot decrement on the pop paths, then the
	//  park epilogue (state 1, Sleeping set / SleepRealTime
	//  clear, GetSceneTime, deadline -1); default pops
	//  (objdump shape identical to Trigger_Activate_Combo
	//  Handler_7DF670).
	static void Handler_7ECC20(ScriptThread* thread)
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

	//  Purpose: prop-activation machine @0x7EC880 (thread
	//  handler for methods 0x24C/0x24D and the null local
	//  installed by State_7ECCA0/State_7ECEC0; 14-state jump
	//  table @0x7ECBE4, no AdjustStackSize): state 0 probes
	//  this node through VmPair_631F90 (stub above) under
	//  CommonTriggerScriptNode and gates pop(1); while
	//  params+0x38 (float) > 0 it sends -6 {node, 0x13,
	//  params+0x38} (@0x869E60) to the Cache params+0x254
	//  node's params+0x50 node and gates pop(2), then parks at
	//  state 3 with SetSleepTime(-1.0f, false) (@0x48F2E0).
	//  States 3/4 gate pop(4) into the VmCall_7EC7B0 wake stub
	//  (thread, 0) under this node, gate pop(5), and park at
	//  state 6. States 6/7 gate pop(7), then fire
	//  TriggerGlobalScript 0x24A (@0x86A340) on the
	//  params+0x10 node with args {node, 0} and gate pop(8).
	//  The poll chunk polls entity property 3 (@0x869E80) on
	//  the params+0x10 node: a zero result polls property
	//  0x5B9 (@0x86A6A0) on this node's parent, popping when
	//  it reads zero and otherwise journaling _86B4B0(0xE)
	//  with params+0x50 cleared before the pop; a nonzero
	//  result with params+0x30 set re-polls property 3, polls
	//  property 0xF5 on the result node and fires
	//  TriggerGlobalScript 0x93 (null args) on that poll's
	//  node, gates pop(9), then polls property 3 again, polls
	//  property 0x372 on the result and fires
	//  TriggerGlobalScript 0x24B (null args) on that poll's
	//  node, gates pop(10). A zero params+0x30 skips both
	//  inner chunks. The tail probes through VmPair_631E90
	//  (stub above) under CommonTriggerScriptNode, gates
	//  pop(11), and a nonzero parent property-0x5B9 poll
	//  parks at state 12; states 12/13 gate pop(13) into the
	//  journal/pop tail. Every gate is the standard native
	//  pop(N) shape (-1 pops, 1 returns, no saved ref falls
	//  through) and the pop exit is a bare PopFromCallstack.
	//  Null guards are port-side.
	static void Handler_7EC880(ScriptThread* thread)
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
		auto parkSleep = [&](int nextState)
		{
			thread->GetCurrentStackElement()->m_Current = (unsigned int)nextState;
			thread->SetSleepTime(-1.0f, false);
		};

		switch (state)
		{
		case 0: goto Body0;
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3:
		case 4: goto Gate4;
		case 5: goto Gate5;
		case 6:
		case 7: goto Gate7;
		case 8: goto Gate8;
		case 9: goto Gate9;
		case 10: goto Gate10;
		case 11: goto Gate11;
		case 12:
		case 13: goto Gate13;
		default: thread->PopFromCallstack(); return;
		}

	Body0:
		{
			uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			VmPair_631F90(thread, pair);
		}
	Gate1:
		if (doGate(1))
			return;
		if (*(const float*)&parameters[0x38 / sizeof(uint32_t)] > 0.0f)
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			const float value38 = *(const float*)&parameters[0x38 / sizeof(uint32_t)];
			uint32_t args[3] = {(uint32_t)(uintptr_t)node, 0x13,
			                    *(const uint32_t*)&value38};
			SendScript(target, -6, args);
		}
		else
		{
			goto VmChunk;
		}
	Gate2:
		if (doGate(2))
			return;
		parkSleep(3);
		return;

	Gate4:
		if (doGate(4))
			return;
	VmChunk:
		ScriptThread::CurrentScriptNode = node;
		VmCall_7EC7B0(thread, 0);
	Gate5:
		if (doGate(5))
			return;
		parkSleep(6);
		return;

	Gate7:
		if (doGate(7))
			return;
		{
			Node* target = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
			uint32_t args[2] = {(uint32_t)(uintptr_t)node, 0};
			if (target)
				target->TriggerGlobalScript(0x24A, args);
		}
	Gate8:
		if (doGate(8))
			return;
		{
			Node* propNode = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
			uint32_t poll3 = 0;
			PollWord_869E80(propNode, 3, poll3);
			if (poll3 == 0)
			{
				if (PollWord_86A6A0(node->m_Parent, 0x5B9) == 0)
				{
					thread->PopFromCallstack();
					return;
				}
				goto JournalChunk;
			}
			if (parameters[0x30 / sizeof(uint32_t)] == 0)
				goto VmPairChunk;
			uint32_t poll3A = 0;
			PollWord_869E80(propNode, 3, poll3A);
			Node* pollF5Node = (Node*)(uintptr_t)PollWord_86A6A0(
				(Node*)(uintptr_t)poll3A, 0xF5);
			if (pollF5Node)
				pollF5Node->TriggerGlobalScript(0x93, nullptr);
		}
	Gate9:
		if (doGate(9))
			return;
		{
			Node* propNode = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
			uint32_t poll3B = 0;
			PollWord_869E80(propNode, 3, poll3B);
			Node* poll372Node = (Node*)(uintptr_t)PollWord_86A6A0(
				(Node*)(uintptr_t)poll3B, 0x372);
			if (poll372Node)
				poll372Node->TriggerGlobalScript(0x24B, nullptr);
		}
	Gate10:
		if (doGate(10))
			return;
	VmPairChunk:
		{
			uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			VmPair_631E90(thread, pair);
		}
	Gate11:
		if (doGate(11))
			return;
		if (PollWord_86A6A0(node->m_Parent, 0x5B9) == 0)
		{
			thread->PopFromCallstack();
			return;
		}
		parkSleep(12);
		return;

	Gate13:
		if (doGate(13))
			return;
	JournalChunk:
		node->_86B4B0(0xE);
		parameters[0x50 / sizeof(uint32_t)] = 0;
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7ECCE0,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7ECCE0(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7ECCF0,
	//  objdump): resolves this node's prop target through
	//  Helper_7EC610; a nonzero result ends the state.
	//  Otherwise journals _86B4B0(0xA) clearing params+0x40,
	//  then zeroes local slot 0 unless the Cache params+0x254
	//  node's params+0x90 word is zero AND this node
	//  IsDisabled (@0x88C8D0) reports true (the native store-0
	//  paths), and journals _86B4B0(0xF) clearing params+0x54.
	//  Ends with DecreaseStateMessageCount. Null guards are
	//  port-side.
	static void State_7ECCF0(ScriptThread* thread, void*)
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
		Helper_7EC610(thread, &resolved);
		if (resolved != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0xA);
		parameters[0x40 / sizeof(uint32_t)] = 0;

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

		node->_86B4B0(0xF);
		parameters[0x54 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7ECDB0,
	//  objdump): runs params+0x40/+0x48/+0x4C/+0x44 nodes
	//  through ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(0xA/0xC/0xD/0xB) on this node before each
	//  store-back and bailing to the DecreaseStateMessageCount
	//  tail on a saved callstack ref after the first three
	//  stores; a zero first result also journals _86B4B0(0xF)
	//  and clears params+0x54. Null guards are port-side.
	static void State_7ECDB0(ScriptThread* thread, void*)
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

		uint32_t result = clearPair(0x40);
		node->_86B4B0(0xA);
		parameters[0x40 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0xF);
			parameters[0x54 / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x48);
		node->_86B4B0(0xC);
		parameters[0x48 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x4C);
		node->_86B4B0(0xD);
		parameters[0x4C / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x44);
		node->_86B4B0(0xB);
		parameters[0x44 / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7ECEC0,
	//  objdump): a set params+0x54 ends the state. Otherwise
	//  resolves this node's prop target through Helper_7EC610,
	//  journals _86B4B0(0xF) and stores the result into
	//  params+0x54; a saved callstack ref or a zero result
	//  bails to the tail. With params+0x50 set it installs the
	//  Handler_7ECC20 -> Handler_7EC880 transition (@0x48CE10,
	//  field_4=0) on this node with global script
	//  GlobalScriptsArray[392] (native [0xA3BDC8]). Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7ECEC0(ScriptThread* thread, void*)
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

		if (parameters[0x54 / sizeof(uint32_t)] != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		int resolved = 0;
		Helper_7EC610(thread, &resolved);
		node->_86B4B0(0xF);
		parameters[0x54 / sizeof(uint32_t)] = (uint32_t)resolved;
		if (thread->HasCallStackRef() || resolved == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (parameters[0x50 / sizeof(uint32_t)] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		thread->StoreMethodInformation(&Handler_7ECC20, 0, &Handler_7EC880,
		                               node, (Scriptbaked*)GlobalScriptsArray[392]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7ECF30,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, wakes the thread
	//  inline ([thread+0x34] Sleeping bit clear, frame-wait
	//  deadline -1 at [thread+0x30]; ClearSleepingAndFrameWait).
	//  Ends with DecreaseStateMessageCount. Null guards are
	//  port-side (native dereferences unchecked).
	static void State_7ECF30(ScriptThread* thread, void* args)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		const int* data = (const int*)args;
		if (node && data && data[0] == 0x13 && !disabled)
			thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7ECCA0,
	//  objdump): when params+0x50 == 0 and params+0x54 != 0,
	//  installs the Handler_7ECC20 -> Handler_7EC880 transition
	//  (@0x48CE10, field_4=0) on this node with global script
	//  GlobalScriptsArray[392] (native [0xA3BDC8]); ends with
	//  DecreaseStateMessageCount.
	static void State_7ECCA0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x50 / sizeof(uint32_t)] == 0 &&
			    parameters[0x54 / sizeof(uint32_t)] != 0)
			{
				thread->StoreMethodInformation(&Handler_7ECC20, 0, &Handler_7EC880,
				                               node, (Scriptbaked*)GlobalScriptsArray[392]);
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x24C (@0x7EC5D0,
	//  objdump): wakes the thread inline ([thread+0x34]
	//  Sleeping bit clear, frame-wait deadline -1 at
	//  [thread+0x30]; ClearSleepingAndFrameWait), then tails
	//  into DecreaseStateMessageCount (@0x48CD50).
	static void State_7EC5D0(ScriptThread* thread, void*)
	{
		if (thread)
		{
			thread->ClearSleepingAndFrameWait();
			thread->DecreaseStateMessageCount();
		}
	}

	//  Purpose: paired state for method 0x24D (@0x7EC5F0,
	//  objdump): byte-identical wake to State_7EC5D0 (method
	//  0x24C) -- ClearSleepingAndFrameWait, then the
	//  DecreaseStateMessageCount tail (@0x48CD50).
	static void State_7EC5F0(ScriptThread* thread, void*)
	{
		if (thread)
		{
			thread->ClearSleepingAndFrameWait();
			thread->DecreaseStateMessageCount();
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Prop", "Node", false, true);

		//  *(inst+0x60) = @0x7ECC20 (objdump @0x7ECFBB).
		inst->SetField60(&Handler_7ECC20);

		//  Member registrations in Create @0x7ECF70 (objdump,
		//  verified against the binary; 16 members).
		inst->AddMember(0x5b7, (char*)"89", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"0", 0);
		inst->AddMember(0x8b2, nullptr, 0);
		inst->AddMember(0x8b3, nullptr, 0);
		inst->AddMember(0x8b4, nullptr, 0);
		inst->AddMember(0x8b5, (char*)"true", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x8b6, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		//  Method registrations in Create @0x7ECF70 (objdump):
		//  0x13B (@7ECC20/@7ECCF0), 0x13C (@7ECC20/@7ECDB0),
		//  0x1A0 (@7ECC20/@7ECF30), 0x1D7 (@7ECC20/@7ECEC0),
		//  0x1E7 (@7ECC20/@7ECCE0), 0x1FB (@7ECC20/@7ECCA0),
		//  0x24C (thread @7EC880, state @7EC5D0), 0x24D
		//  (@7EC880/@7EC5F0). All 8 method registrations are
		//  ported here.
		inst->AddMethod(0x13b, &Handler_7ECC20, &State_7ECCF0);
		inst->AddMethod(0x13c, &Handler_7ECC20, &State_7ECDB0);
		inst->AddMethod(0x1a0, &Handler_7ECC20, &State_7ECF30);
		inst->AddMethod(0x1d7, &Handler_7ECC20, &State_7ECEC0);
		inst->AddMethod(0x1e7, &Handler_7ECC20, &State_7ECCE0);
		inst->AddMethod(0x1fb, &Handler_7ECC20, &State_7ECCA0);
		inst->AddMethod(0x24c, &Handler_7EC880, &State_7EC5D0);
		inst->AddMethod(0x24d, &Handler_7EC880, &State_7EC5F0);

		//  Local registrations in Create @0x7ECF70 (objdump):
		//  (@7ECC20, tINTEGER [0xA3CEB8]), (@7EC880, null).
		inst->AddLocal(&Handler_7ECC20, tINTEGER);
		inst->AddLocal(&Handler_7EC880, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Prop::Create();
