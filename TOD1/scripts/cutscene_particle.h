//  cutscene_particle script class.
//
//  Native ctor @0x6383C0 (field_60 = Handler_638310, parent "Node",
//  a3/a4 = 0/0): 2 members, 4 methods, 1 local, 5 distinct bodies.
//  Purpose: cutscene particle placeholder node. Its thread handler
//  simply parks the stage (sleep until scene time / deadline -1) so
//  the node stays alive under the cutscene; all four method states
//  are no-op DecreaseStateMessageCount tails (the particle work is
//  driven externally).
//
//  Ported members (decoded from TOD-GOG.exe objdump):
//    Handler_638310 @0x638310, State_638380 @0x638380,
//    State_638390 @0x638390, State_6383A0 @0x6383A0,
//    State_6383B0 @0x6383B0.
class cutscene_particle : public Scriptbaked
{
public:
	//  Purpose: field_60 thread handler @0x638310 (thread handler
	//  for methods 0xF9/0x13C/0x144/0x161 and the single local;
	//  objdump): state 0 falls straight into the park epilogue,
	//  states 1/2 pop via PopFromStackAndSetCurrent(2) @48E8F0 when
	//  a saved callstack ref ([thread+0x3C]) exists (-1 ->
	//  PopFromCallstack @48E470, 1 -> plain return), any other
	//  state pops the callstack. No AdjustStackSize and no
	//  stack-size decrement (HUD_mission Handler_6D8660 shape).
	//  Park: current state = 1, Sleeping set / SleepRealTime
	//  cleared, scene time read (@48CD00), sleep deadline -1.
	static void Handler_638310(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13C (@0x638380, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x638380 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_638380(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x638390, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x638390 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_638390(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x6383A0, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x6383a0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_6383A0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xF9 (@0x6383B0, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x6383b0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_6383B0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("cutscene_particle", "Node", false, false);
		inst->AddMember(0x8c0, (char*)"11", 0);
		inst->AddMember(0x8c3, nullptr, 0);
		inst->SetField60(&Handler_638310);
		inst->AddMethod(0xf9, &Handler_638310, &State_6383B0);
		inst->AddMethod(0x13c, &Handler_638310, &State_638380);
		inst->AddMethod(0x144, &Handler_638310, &State_638390);
		inst->AddMethod(0x161, &Handler_638310, &State_6383A0);
		inst->AddLocal(&Handler_638310, nullptr);
		inst->CalculateSize();
		return inst;
	};
};

cutscene_particle::Create();
