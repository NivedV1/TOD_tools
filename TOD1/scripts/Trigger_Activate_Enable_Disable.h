class Trigger_Activate_Enable_Disable : public Scriptbaked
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

	//  Purpose: SecuROM-wrapped pair resolve helper @0x631940
	//  (entry jumps through slot [0x12AE8F8]; continuation at
	//  @0x631954 sets properties 0x5B3=1 / 0x5B4=0 on pair[1] and
	//  continues behind the slot): called by Helper_7E3830 with
	//  (thread, &pair{0, node}) under CommonTriggerScriptNode, and
	//  gates that helper on pair[0]. Behavior behind the slot is
	//  not recovered here; documented no-op stub (Cutscene
	//  VmPair_631940 / Lever_Root precedent), so pair[0] keeps its
	//  caller-set 0 and Helper_7E3830 takes its *out = 0 path.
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
	//  directly (Cutscene Helper_632060 precedent). Null guards
	//  are port-side (native dereferences unchecked).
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

	//  Purpose: SecuROM VM-thunk pair helper @0x631F90 (jmp
	//  *0x12B0240; called by Helper_7E3F90 with (thread, &pair)
	//  under CommonTriggerScriptNode, pair[1] preset to this
	//  node). Behavior is not statically recoverable; derived
	//  no-op stub, pair output dead at the call site (Door
	//  VmPair_631F90 precedent).
	static void VmPair_631F90(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: SecuROM VM-thunk wake call @0x7E3C60 (jmp
	//  *0x12AFCE4; called by State_7E3F40 and Helper_7E3F90 with
	//  (thread, 0) after restoring this node as
	//  CurrentScriptNode). Behavior is not statically
	//  recoverable; documented no-op stub (Lever_Root VmCall
	//  precedent).
	static void VmCall_7E3C60(ScriptThread*, int)
	{
	}

	//  Purpose: enable/disable-target resolve helper @0x7E3830
	//  (cdecl (thread, &out); called by State_7E3D70/State_7E40A0):
	//  when params+0x04 is mode 0x46/0x47, journals _86B4B0(2) and
	//  sets params+0x0C = 1. Probes this node under
	//  CommonTriggerScriptNode through VmPair_631940 (stub above,
	//  pair preset {0, node}); a zero pair[0] writes *out = 0. The
	//  plaintext pair helper Helper_632060 then runs under
	//  CommonTriggerScriptNode; a zero pair[0] also writes *out=0.
	//  Otherwise journals _86B4B0(4) and tests the params+0x14
	//  name against "" (tSTRING op2 {out, "", name} at
	//  [0x9B3356], modelled directly as Tracking_Ctrl precedent):
	//  empty writes *out = 1. A non-empty name journals
	//  _86B4B0(4) again, resolves it from the scene (GetScene
	//  @0x88C570 + FindNode_Impl @0x88EB60), journals _86B4B0(0xA)
	//  into params+0x2C, bails leaving *out untouched on a saved
	//  callstack ref (callers zero-initialise it), else writes
	//  *out = 1. While the VmPair_631940 stub above leaves
	//  pair[0] = 0, the port takes the *out = 0 path and the
	//  remaining plaintext below is the retained skeleton
	//  (documented deviation, Camera Thunk_631940 precedent).
	//  Null guards are port-side.
	static void Helper_7E3830(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* parameters = node->m_Parameters;

		const uint32_t mode = parameters[0x04 / sizeof(uint32_t)];
		if (mode == 0x46 || mode == 0x47)
		{
			node->_86B4B0(2);
			parameters[0x0C / sizeof(uint32_t)] = 1;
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

		node->_86B4B0(4);
		const char* name =
			(const char*)(uintptr_t)parameters[0x14 / sizeof(uint32_t)];
		if (!name || name[0] == '\0')
		{
			*out = 1;
			return;
		}

		if (Entity* scene = node->GetScene())
		{
			node->_86B4B0(4);
			int findArgs[2] = {
				0, (int)parameters[0x14 / sizeof(uint32_t)]};
			((Node*)scene)->FindNode_Impl(findArgs);
			node->_86B4B0(0xA);
			parameters[0x2C / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		}
		else
		{
			node->_86B4B0(4);
			node->_86B4B0(0xA);
			parameters[0x2C / sizeof(uint32_t)] = 0;
		}

		if (thread->HasCallStackRef())
			return;
		*out = 1;
	}

	//  Purpose: trigger-fire helper @0x7E3F90 (cdecl (thread, 0);
	//  called by State_7E4050/State_7E40A0 under this node): bails
	//  when this node IsDisabled (@0x88C8D0). Otherwise journals
	//  _86B4B0(5), zeroes params+0x18, probes it through
	//  VmPair_631F90 (stub above) under CommonTriggerScriptNode,
	//  and bails on a saved callstack ref. When params+0x20 float
	//  is positive, sends -6 with buffer {node, 0x13, params+0x20
	//  float} (@0x869E60) to the Cache params+0x254 node's
	//  params+0x50 node and leaves CurrentScriptNode at
	//  CommonTrigger (native); otherwise restores this node and
	//  runs the VmCall_7E3C60 wake stub. Plain ret on every path
	//  (no DecreaseStateMessageCount here; callers own the tail).
	//  Null guards are port-side (native dereferences unchecked).
	static void Helper_7E3F90(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* parameters = node->m_Parameters;

		bool disabled = false;
		node->IsDisabled(&disabled);
		if (disabled)
			return;

		node->_86B4B0(5);
		parameters[0x18 / sizeof(uint32_t)] = 0;

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631F90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		const float value20 =
			*(const float*)&parameters[0x20 / sizeof(uint32_t)];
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
			VmCall_7E3C60(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7E3CE0 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on state
	//  0, states 1/2 gate pop(2) with a one-slot decrement on the
	//  pop paths, then the park epilogue (state 1, Sleeping set /
	//  SleepRealTime clear, GetSceneTime, deadline -1); default
	//  decrements and pops (objdump shape identical to Combo
	//  Handler_7DF670).
	static void Handler_7E3CE0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x7E3D60,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7E3D60(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E3D70,
	//  objdump): resolves this node's target through
	//  Helper_7E3830; a nonzero result ends the state. Otherwise
	//  journals _86B4B0(9) clearing params+0x28, then zeroes local
	//  slot 0 unless the Cache params+0x254 node's params+0x90
	//  word is zero AND this node IsDisabled (@0x88C8D0) reports
	//  true (the native store-0 paths), and journals _86B4B0(0xE)
	//  clearing params+0x3C. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7E3D70(ScriptThread* thread, void*)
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
		Helper_7E3830(thread, &resolved);
		if (resolved != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(9);
		parameters[0x28 / sizeof(uint32_t)] = 0;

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

		node->_86B4B0(0xE);
		parameters[0x3C / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E3E30,
	//  objdump): runs params+0x28/+0x30/+0x34/+0x2C nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(9/0xB/0xC/0xA) on this node before each store-back
	//  and bailing to the DecreaseStateMessageCount tail on a
	//  saved callstack ref after the first three stores; a zero
	//  first result also journals _86B4B0(0xE) and clears
	//  params+0x3C. Null guards are port-side.
	static void State_7E3E30(ScriptThread* thread, void*)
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

		uint32_t result = clearPair(0x28);
		node->_86B4B0(9);
		parameters[0x28 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0xE);
			parameters[0x3C / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x30);
		node->_86B4B0(0xB);
		parameters[0x30 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x34);
		node->_86B4B0(0xC);
		parameters[0x34 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x2C);
		node->_86B4B0(0xA);
		parameters[0x2C / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E3F40,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node; when
	//  args[0] == 0x13 and not disabled, restores this node as
	//  CurrentScriptNode and runs the VmCall_7E3C60 wake stub.
	//  Ends with DecreaseStateMessageCount. Null guards are
	//  port-side (native dereferences unchecked).
	static void State_7E3F40(ScriptThread* thread, void* args)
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
			VmCall_7E3C60(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7E4050,
	//  objdump): a set params+0x38 ends the state. Otherwise a
	//  set params+0x3C runs the fire helper Helper_7E3F90; a zero
	//  params+0x3C journals _86B4B0(5) and sets params+0x18 = 1.
	//  Ends with DecreaseStateMessageCount. Null guards are
	//  port-side.
	static void State_7E4050(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x38 / sizeof(uint32_t)] == 0)
			{
				if (parameters[0x3C / sizeof(uint32_t)] != 0)
				{
					Helper_7E3F90(thread, 0);
				}
				else
				{
					node->_86B4B0(5);
					parameters[0x18 / sizeof(uint32_t)] = 1;
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E40A0,
	//  objdump): when params+0x3C is still zero, resolves this
	//  node's target through Helper_7E3830, journals _86B4B0(0xE)
	//  and stores the result into params+0x3C; a saved callstack
	//  ref or a zero result bails to the tail. Otherwise a set
	//  params+0x38 journals _86B4B0(7) and zeroes the params+0x20
	//  float before running the fire helper Helper_7E3F90 under
	//  this node; a zero params+0x38 requires params+0x18 != 0 to
	//  run it. Ends with DecreaseStateMessageCount. Null guards
	//  are port-side.
	static void State_7E40A0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x3C / sizeof(uint32_t)] != 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			int resolved = 0;
			Helper_7E3830(thread, &resolved);
			node->_86B4B0(0xE);
			parameters[0x3C / sizeof(uint32_t)] = (uint32_t)resolved;
			if (thread->HasCallStackRef() || resolved == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			if (parameters[0x38 / sizeof(uint32_t)] != 0)
			{
				node->_86B4B0(7);
				parameters[0x20 / sizeof(uint32_t)] = 0;
			}
			else if (parameters[0x18 / sizeof(uint32_t)] == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			ScriptThread::CurrentScriptNode = node;
			Helper_7E3F90(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Enable_Disable", "Node", false, false);

		//  *(inst+0x60) = @0x7E3CE0 (objdump @0x7E416B).
		inst->SetField60(&Handler_7E3CE0);

		//  Member registrations in Create @0x7E4120 (objdump,
		//  verified against the binary; 15 members).
		inst->AddMember(0x5b7, (char*)"6", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x8d5, nullptr, 0);
		inst->AddMember(0x88c, (char*)"false", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x8b6, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		//  Method registrations in Create @0x7E4120 (objdump):
		//  0x13B (@7E3CE0/@7E3D70), 0x13C (@7E3CE0/@7E3E30),
		//  0x1A0 (@7E3CE0/@7E3F40), 0x1D7 (@7E3CE0/@7E40A0),
		//  0x1E7 (@7E3CE0/@7E3D60), 0x1FB (@7E3CE0/@7E4050).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7E3CE0, &State_7E3D70);
		inst->AddMethod(0x13c, &Handler_7E3CE0, &State_7E3E30);
		inst->AddMethod(0x1a0, &Handler_7E3CE0, &State_7E3F40);
		inst->AddMethod(0x1d7, &Handler_7E3CE0, &State_7E40A0);
		inst->AddMethod(0x1e7, &Handler_7E3CE0, &State_7E3D60);
		inst->AddMethod(0x1fb, &Handler_7E3CE0, &State_7E4050);

		//  Local registration in Create (objdump @0x7E42ED):
		//  (@7E3CE0, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7E3CE0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Enable_Disable::Create();
