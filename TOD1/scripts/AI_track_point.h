class AI_track_point : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the AI_track_point script
	//  (AI navigation track point; member 0x652 at params+0x10 is its
	//  travel-time/distance value). Handler @0x493D80 (field_60;
	//  thread handler for methods 0x191/0x1E7; objdump):
	//  AdjustStackSize(1) on state 0, states 1/2 pop via @48E8F0(2),
	//  stack decremented by 1 on pops, park epilogue.
	static void Handler_493D80(ScriptThread* thread)
	{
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

	//  Purpose: paired state for method 0x1E7 (@0x493E00, objdump):
	//  tail DecreaseStateMessageCount only.
	//  Verified faithful: native @0x493e00 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_493E00(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x191 (@0x493E10, objdump):
	//  *(float*)args = params+0x10 * 0.27777779f ([0x9BDEC8], km/h to
	//  m/s style unit scale); tail DecreaseStateMessageCount.
	static void State_493E10(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		*(float*)args = *(float*)&node->m_Parameters[0x10 / sizeof(uint32_t)] * 0.27777779f;
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("AI_track_point", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"11", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x653, (char*)"10.000000", 0);
		inst->AddMember(0x652, nullptr, 0);
		inst->AddMember(0x6cd, nullptr, 0);
		inst->AddMember(0x6cf, nullptr, 0);
		inst->AddMember(0x6ca, nullptr, 0);
		inst->AddMember(0x7c3, nullptr, 0);
		inst->AddMember(0x7c4, nullptr, 0);
		//  *(inst+0x60) = FUN_00493D80 (objdump @0x493E40, observed).
		inst->SetField60(&Handler_493D80);

		//  Method registrations in @0x493E40 (observed): 0x191 (thread
		//  @493D80, state @493E10), 0x1E7 (thread @493D80, state @493E00).
		inst->AddMethod(0x191, &Handler_493D80, &State_493E10);
		inst->AddMethod(0x1e7, &Handler_493D80, &State_493E00);

		//  Local registration in @0x493E40 (observed): (@493D80, tEntity)
		//  (DAT_00A3CEE0 = tEntity).
		inst->AddLocal(&Handler_493D80, tEntity);
		
		inst->CalculateSize();
		
		return inst;
	};
};

AI_track_point::Create();