class gotopoint : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the gotopoint marker script
	//  (a go-to navigation point an AI/character can be sent to;
	//  members seed its speed 2.0 and count/flag 1). Handler @0x68C360
	//  (field_60; thread handler for method 0x1E7; REA observed
	//  FUN_0068c360): no AdjustStackSize on state 0, states 1/2 pop via
	//  @48E8F0(2), no decrement on pops, park epilogue.
	static void Handler_68C360(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x68C3D0, objdump):
	//  tail DecreaseStateMessageCount only (completes the go-to
	//  activation message).
	//  Verified faithful: native @0x68c3d0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_68C3D0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("gotopoint", "Node", false, false);

		//  *(inst+0x60) = FUN_0068C360 (REA @0x68C3E0, observed).
		inst->SetField60(&Handler_68C360);

		inst->AddMember(0x12c0, (char*)"2.000000", 0);
		inst->AddMember(0x11bb, (char*)"1", 0);

		//  Method registration in @0x68C3E0 (observed): 0x1E7 (thread
		//  @68C360, state @68C3D0).
		inst->AddMethod(0x1e7, &Handler_68C360, &State_68C3D0);

		//  Local registration in @0x68C3E0 (observed): (@68C360, null).
		inst->AddLocal(&Handler_68C360, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

gotopoint::Create();
