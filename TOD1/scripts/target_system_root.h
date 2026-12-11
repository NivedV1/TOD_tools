class target_system_root : public Scriptbaked
{
public:
	//  Purpose: park thread handler @0x7B92B0 (field_60; thread
	//  handler for methods 0x13A/0x13B): no AdjustStackSize on
	//  state 0, states 1/2 gate pop(2), -1 pops the callstack
	//  without a stack-size decrement, gate result 1 returns,
	//  default pops; park epilogue (Handler_688F40 precedent in
	//  global_prop_list.h). Null guards are port-side.
	static void Handler_7B92B0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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

	//  Purpose: paired state for method 0x13A (@0x7B9320,
	//  objdump): looks up "FactionTable" (journal 7), "Probe"
	//  (journal 8) and "TargetDatabase" (journal 9) via
	//  FindNode_Impl (@88EB60) on the current node, storing the
	//  found nodes into params+0x20/+0x24/+0x28, gated on a set
	//  saved callstack ref between lookups. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side
	//  (bird_root State_4A6070 precedent).
	static void State_7B9320(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			int found[2] = {0, 0};

			found[1] = (int)(uintptr_t)"FactionTable";
			node->FindNode_Impl(found);
			node->_86B4B0(7);
			params[0x20 / sizeof(uint32_t)] = (uint32_t)found[0];

			if (!thread->HasCallStackRef())
			{
				found[1] = (int)(uintptr_t)"Probe";
				node->FindNode_Impl(found);
				node->_86B4B0(8);
				params[0x24 / sizeof(uint32_t)] = (uint32_t)found[0];

				if (!thread->HasCallStackRef())
				{
					found[1] = (int)(uintptr_t)"TargetDatabase";
					node->FindNode_Impl(found);
					node->_86B4B0(9);
					params[0x28 / sizeof(uint32_t)] = (uint32_t)found[0];
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7B93C0,
	//  objdump): triggers global script 0x11E (@86A340) on the
	//  params+0x20 node, then (gated on a set saved callstack
	//  ref) on the params+0x28 node, then on the params+0x24
	//  node. Ends with DecreaseStateMessageCount (native tail
	//  jmp @48CD50). Null guards are port-side.
	static void State_7B93C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			Node* const first = (Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)];
			if (first)
				first->TriggerGlobalScript(0x11e, nullptr);

			if (!thread->HasCallStackRef())
			{
				Node* const third = (Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)];
				if (third)
					third->TriggerGlobalScript(0x11e, nullptr);

				if (!thread->HasCallStackRef())
				{
					Node* const second = (Node*)(uintptr_t)params[0x24 / sizeof(uint32_t)];
					if (second)
						second->TriggerGlobalScript(0x11e, nullptr);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: five-slot local transition handler @0x7B9420
	//  (registered for the tVECTOR/tEntity/tINTEGER locals):
	//  state 0 reserves 5 stack slots (@48E6A0), then every state
	//  decrements the stack size by 5 ([thread+0x34] addw $-5)
	//  and pops the callstack (@48E470). Null guards are
	//  port-side.
	static void Handler_7B9420(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		if (thread->GetCurrentStackElement()->m_Current == 0)
			thread->AdjustStackSize(5);
		for (int i = 0; i < 5; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("target_system_root", "Node", false, true);

		inst->AddMember(0x9dc, (char*)"0.040000", 0);
		//  *(inst+0x60) = @0x7B92B0 (objdump Create @0x7B949B).
		inst->SetField60(&Handler_7B92B0);
		inst->AddMember(0xf3, (char*)"50.000000", 0);
		inst->AddMember(0x9dd, (char*)"0.000000", 0);
		inst->AddMember(0x9de, (char*)"false", 0);
		inst->AddMember(0x9df, (char*)"5", 0);
		inst->AddMember(0x9e0, (char*)"8", 0);
		inst->AddMember(0x9e1, (char*)"false", 0);
		inst->AddMember(0x6aa, nullptr, 0);
		inst->AddMember(0x9e2, nullptr, 0);
		inst->AddMember(0x9e3, nullptr, 0);

		//  Method registrations in Create (objdump): 0x13A
		//  (thread @7B92B0, state @7B9320), 0x13B
		//  (@7B92B0/@7B93C0).
		inst->AddMethod(0x13a, &Handler_7B92B0, &State_7B9320);
		inst->AddMethod(0x13b, &Handler_7B92B0, &State_7B93C0);

		//  Local registrations in Create (objdump):
		//  (@7B92B0, null), (@7B9420, tVECTOR [0xA3CEB4]),
		//  (@7B9420, tEntity [0xA3CEE0]),
		//  (@7B9420, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7B92B0, nullptr);
		inst->AddLocal(&Handler_7B9420, tVECTOR);
		inst->AddLocal(&Handler_7B9420, tEntity);
		inst->AddLocal(&Handler_7B9420, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

target_system_root::Create();
