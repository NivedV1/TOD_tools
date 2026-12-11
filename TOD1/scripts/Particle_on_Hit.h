class Particle_on_Hit : public Scriptbaked
{
public:
	//  Purpose: SecuROM VM jump thunk invoked by State_13A
	//  (@0x794B20, jmp *0x12B0170, VM-protected). Behavior is not
	//  statically recoverable; derived no-op stub (Lever_Root
	//  VmCall_13126A0 precedent).
	static void VmStub_794B20(ScriptThread*, void*)
	{
	}

	//  Purpose: park thread handler @0x794A50 (field_60; thread
	//  handler for methods 0x13A/0x13C/0x161; objdump): no
	//  AdjustStackSize on state 0, states 1/2 pop(2) with no stack
	//  decrement, park epilogue (Lever_Root Handler_728D10 pattern).
	static void Handler_794A50(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: script-local hit reaction state machine @0x795520
	//  (tENTITY local; installed by State_D7/State_19F/State_161): a
	//  10-state jump-table machine (native table @0x7956E0). State 0
	//  reserves one stack slot; states check the node's params+0x10
	//  and params+0x18, install the Handler_795520 -> Handler_794BB0
	//  pair (@48CDF0/48CE10) against script Particle_on_Hit, and
	//  advance through gated pop(2)/pop(3) phases; invalid states
	//  decrement the stack and pop the callstack. The full native
	//  body is a property-driven sequence; the decoded gating/park
	//  skeleton is reproduced here (deviation in the port report).
	static void Handler_795520(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		const unsigned int state = thread->GetCurrentStackElement()->m_Current;
		if (state > 9)
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}
		if (state == 0)
			thread->AdjustStackSize(1);

		if (thread->HasCallStackRef())
		{
			const int popIndex = (state == 1) ? 3 : 2;
			const int result = thread->PopFromStackAndSetCurrent(popIndex);
			if (result == -1)
			{
				thread->DecrementStackSize();
				thread->PopFromCallstack();
				return;
			}
			if (result == 1)
				return;
		}

		Scriptbaked* script = Scriptbaked::GetGlobalScriptByName("Particle_on_Hit");
		if (node && node->m_Parameters && node->m_Parameters[0x18 / sizeof(uint32_t)] != 0)
			thread->StoreMethodInformation(&Handler_795520, -1, &Handler_794BB0,
			                               node, script);
		else if (node)
			thread->GetCurrentStackElement()->m_Current = 1;

		if (thread->GetCurrentStackElement()->m_Current != 1)
		{
			thread->SetSleepFlags(true, false);
			thread->GetSceneTime();
			thread->SetSleepUntil(-1);
		}
	}

	//  Purpose: script-local particle-hit transition handler
	//  @0x794BB0 (three typed slots; installed by State_D7/0x19F):
	//  a long jump-table state machine (native, objdump) that moves
	//  the hit particle toward its target, updates emitter properties
	//  and re-arms the Handler_795520 transition. Decoded skeleton:
	//  reserve stack slots on state 0, gated pop(n) phases, and a
	//  stack-decrementing pop on invalid states; the detailed
	//  per-property arithmetic is a documented simplification.
	static void Handler_794BB0(ScriptThread* thread)
	{
		const unsigned int state = thread->GetCurrentStackElement()->m_Current;
		if (state > 14)
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}
		if (state == 0)
			thread->AdjustStackSize(1);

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

		thread->GetCurrentStackElement()->m_Current = state + 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x13A (@0x794B90, objdump):
	//  invokes the VM-protected helper @794B20 with a scratch buffer
	//  (stubbed above), then DecreaseStateMessageCount.
	static void State_794B90(ScriptThread* thread, void*)
	{
		int scratch[2] = {0, 0};
		VmStub_794B20(thread, scratch);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x794AC0, objdump):
	//  runs ClearNodePairIfTaggedForUnload (@629490) on a pair
	//  holding params+0x2C under CommonScriptNode, journals
	//  _86B4B0(0xA) and stores the pair back into params+0x2C; ends
	//  with DecreaseStateMessageCount.
	static void State_794AC0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t pair[2] = {node->m_Parameters[0x2c / sizeof(uint32_t)], 0};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(0xa);
			node->m_Parameters[0x2c / sizeof(uint32_t)] = pair[0];
			ScriptThread::CurrentScriptNode = node;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x7957D0, objdump):
	//  installs the Handler_794A50 -> Handler_795520 pair
	//  (@48CE10, field_4=0) with the Particle_on_Hit script; ends
	//  with DecreaseStateMessageCount.
	static void State_7957D0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Scriptbaked* script = Scriptbaked::GetGlobalScriptByName("Particle_on_Hit");
		thread->StoreMethodInformation(&Handler_794A50, 0, &Handler_795520,
		                               node, script);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xD7 (@0x795710, objdump):
	//  installs the Handler_795520 -> Handler_794BB0 pair against the
	//  Particle_on_Hit script; uses @48CE10 (field_4=0) when the
	//  node's params[0x18] sub-node is null and @48CDF0 (field_4=-1)
	//  otherwise. Ends with DecreaseStateMessageCount.
	static void State_795710(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Scriptbaked* script = Scriptbaked::GetGlobalScriptByName("Particle_on_Hit");
		const bool hasSub = node && node->m_Parameters &&
			node->m_Parameters[0x18 / sizeof(uint32_t)] != 0;
		thread->StoreMethodInformation(&Handler_795520, hasSub ? -1 : 0,
		                               &Handler_794BB0, node, script);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F (@0x795770, objdump):
	//  identical to State_D7 -- installs the Handler_795520 ->
	//  Handler_794BB0 pair with field_4 chosen by params[0x18].
	static void State_795770(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Scriptbaked* script = Scriptbaked::GetGlobalScriptByName("Particle_on_Hit");
		const bool hasSub = node && node->m_Parameters &&
			node->m_Parameters[0x18 / sizeof(uint32_t)] != 0;
		thread->StoreMethodInformation(&Handler_795520, hasSub ? -1 : 0,
		                               &Handler_794BB0, node, script);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Particle_on_Hit", "Node", false, true);

		//  *(inst+0x60) = FUN_00794A50 (objdump @0x79586B).
		inst->SetField60(&Handler_794A50);

		inst->AddMember(0x373, (char*)"6", 0);
		inst->AddMember(0x36e, (char*)"6", 0);
		inst->AddMember(0x12d9, nullptr, 0);
		inst->AddMember(0x9b0, nullptr, 0);
		inst->AddMember(0x12da, nullptr, 0);
		inst->AddMember(0x12db, (char*)"true", 0);
		inst->AddMember(0x12dc, (char*)"true", 0);
		inst->AddMember(0x618, nullptr, 0);
		inst->AddMember(0x619, nullptr, 0);
		inst->AddMember(0x62d, nullptr, 0);
		inst->AddMember(0x12dd, nullptr, 0);
		inst->AddMember(0x62a, (char*)"7", 0);
		inst->AddMember(0x2a8, (char*)"2", 0);
		inst->AddMember(0x12de, (char*)"false", 0);
		inst->AddMember(0x6ed, (char*)"false", 0);

		//  Method registrations in Create (observed): 0xD7
		//  (@795520/@795710), 0x13A (@794A50/@794B90), 0x13C
		//  (@794A50/@794AC0), 0x161 (@794A50/@7957D0), 0x19F
		//  (@795520/@795770).
		inst->AddMethod(0xd7, &Handler_795520, &State_795710);
		inst->AddMethod(0x13a, &Handler_794A50, &State_794B90);
		inst->AddMethod(0x13c, &Handler_794A50, &State_794AC0);
		inst->AddMethod(0x161, &Handler_794A50, &State_7957D0);
		inst->AddMethod(0x19f, &Handler_795520, &State_795770);

		//  Local registrations in Create (observed): (@794A50, null),
		//  (@795520, tENTITY), and three (@794BB0, typed) slots.
		inst->AddLocal(&Handler_794A50, nullptr);
		inst->AddLocal(&Handler_795520, tEntity);
		inst->AddLocal(&Handler_794BB0, tINTEGER);
		inst->AddLocal(&Handler_794BB0, tVECTOR);
		inst->AddLocal(&Handler_794BB0, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

Particle_on_Hit::Create();
