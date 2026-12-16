class database_road_folder : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the database_road_folder data
	//  script (road folder record). Handler @0x650830
	//  (field_60; thread handler for method 0x1E7; objdump): no
	//  AdjustStackSize on state 0, states 1/2 pop via @48E8F0(2), no
	//  decrement on pops, park epilogue.
	static void Handler_650830(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x6508A0, objdump):
	//  tail DecreaseStateMessageCount only (completes the road-folder
	//  activation message).
	//  Verified faithful: native @0x6508a0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_6508A0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_road_folder", "Node", false, false);

		//  *(inst+0x60) = FUN_00650830 (objdump @0x6508B0, observed).
		inst->SetField60(&Handler_650830);

		inst->AddMember(0x98a, (char*)"2", 0);
		inst->AddMember(0x98d, (char*)"15.000000", 0);
		inst->AddMember(0x98b, (char*)"0", 0);
		inst->AddMember(0xaa3, (char*)"true", 0);

		//  Method registration in @0x6508B0 (observed): 0x1E7 (thread
		//  @650830, state @6508A0).
		inst->AddMethod(0x1e7, &Handler_650830, &State_6508A0);

		//  Local registration in @0x6508B0 (observed): (@650830, null).
		inst->AddLocal(&Handler_650830, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

database_road_folder::Create();
