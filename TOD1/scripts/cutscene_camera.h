class cutscene_camera : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the cutscene_camera script
	//  (Camera-derived; drives cameras during cutscenes). Handler
	//  @0x635220 (field_60; thread handler for method 0xAD; REA
	//  observed FUN_00635220): no AdjustStackSize on state 0, states
	//  1/2 pop via @48E8F0(2), no decrement on pops, park epilogue.
	static void Handler_635220(ScriptThread* thread)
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

	//  Purpose: paired state for method 0xAD (@0x635290, objdump):
	//  tail DecreaseStateMessageCount only (completes the cutscene
	//  camera activation message).
	//  Verified faithful: native @0x635290 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_635290(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("cutscene_camera", "Camera", false, false);

		//  *(inst+0x60) = FUN_00635220 (REA @0x6352A0, observed).
		inst->SetField60(&Handler_635220);

		//  No members in @0x6352A0 (observed).

		//  Method registration in @0x6352A0 (observed): 0xAD (thread
		//  @635220, state @635290).
		inst->AddMethod(0xad, &Handler_635220, &State_635290);

		//  Local registration in @0x6352A0 (observed): (@635220, null).
		inst->AddLocal(&Handler_635220, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

cutscene_camera::Create();
