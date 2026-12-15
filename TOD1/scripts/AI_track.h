class AI_track : public Scriptbaked
{
public:
	//  Park thread handler @0x493C40 (field_60; thread handler for method
	//  0x1E7; REA observed FUN_00493c40): AdjustStackSize(1) on state 0,
	//  states 1/2 pop via @48E8F0(2), stack size decremented by 1 on the
	//  pop paths, park epilogue (state=1, Sleeping set, scene-time sync,
	//  sleep-until -1).
	static void Handler_493C40(ScriptThread* thread)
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

	//  Paired state handler for method 0x1E7 (@0x493CC0, objdump):
	//  tail DecreaseStateMessageCount @48CD50 only.
	//  Verified faithful: native @0x493cc0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_493CC0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("AI_track", "Node", false, false);

		//  *(inst+0x60) = FUN_00493C40 (REA @0x493CD0, observed).
		inst->SetField60(&Handler_493C40);

		inst->AddMember(0x68d, nullptr, 0);
		inst->AddMember(0x7c5, nullptr, 0);
		inst->AddMember(0x6cb, nullptr, 0);

		//  Method registration in @0x493CD0 (observed): 0x1E7 (thread
		//  @493C40, state @493CC0).
		inst->AddMethod(0x1e7, &Handler_493C40, &State_493CC0);

		//  Local registration in @0x493CD0 (observed): (@493C40, tEntity)
		//  (DAT_00A3CEE0 = tEntity).
		inst->AddLocal(&Handler_493C40, tEntity);

		inst->CalculateSize();

		return inst;
	};
};

AI_track::Create();
