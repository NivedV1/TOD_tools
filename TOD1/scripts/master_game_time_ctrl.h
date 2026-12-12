class master_game_time_ctrl : public Scriptbaked
{
public:
	//  Purpose: park thread handler @0x7883B0 (field_60; thread
	//  handler for method 0x356; objdump): state 0 falls straight
	//  into the park epilogue, states 1/2 pop via @48E8F0(2) when
	//  a saved callstack ref exists, any other state pops the
	//  callstack. No AdjustStackSize and no stack-size decrement
	//  (CollisionWarning Handler_61DDE0 shape).
	static void Handler_7883B0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x356 (@0x788420,
	//  objdump): journals marker 0 (_86B4B0) on the current node
	//  ([0xA3B75C], not the Cache node [0xA3B58C]), stores the
	//  second-argument word (*state) into its params+0x04, then
	//  DecreaseStateMessageCount.
	static void State_788420(ScriptThread* thread, void* state)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0);
			if (node->m_Parameters)
				node->m_Parameters[0x04 / sizeof(uint32_t)] =
					state ? *(uint32_t*)state : 0;
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_game_time_ctrl", "Node", false, false);
		
		inst->AddMember(0xb67, nullptr, 0);
		inst->AddMember(0xb6b, nullptr, 0);
		inst->AddMember(0xb6c, nullptr, 0);
		inst->AddMember(0xb6d, nullptr, 0);
		inst->AddMember(0xb6e, nullptr, 0);

		//  Native ctor @0x788450 (objdump): field_60 = 0x7883B0
		//  ([esi+0x60] store at 0x788498); AddMethod @48A690
		//  (state 0x788420, thread 0x7883B0, id 0x356);
		//  AddLocal @48A700 (type 0, proc 0x7883B0).
		inst->SetField60(&Handler_7883B0);
		inst->AddMethod(0x356, &Handler_7883B0, &State_788420);
		inst->AddLocal(&Handler_7883B0, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_game_time_ctrl::Create();
