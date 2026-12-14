class character_sentry_draw : public Scriptbaked
{
public:
	//  Purpose: park thread handler @0x5EA500 (field_60; thread
	//  handler for methods 0x13C/0x1E7/0x532; objdump): state 0
	//  falls straight into the park epilogue, states 1/2 pop via
	//  @48E8F0(2) when a saved callstack ref exists, any other
	//  state pops the callstack. No AdjustStackSize and no
	//  stack-size decrement (CollisionWarning Handler_61DDE0 shape).
	static void Handler_5EA500(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x5EA570).
	//  Verified faithful, not a stub: the native body is only
	//  `mov ecx,[esp+4]; jmp 0x48CD50`, i.e. a tail-call into
	//  DecreaseStateMessageCount, so there is nothing else to port.
	static void State_5EA570(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x532 (@0x5EA580).
	//  Verified faithful, not a stub: native is a tail-call into
	//  DecreaseStateMessageCount (`mov ecx,[esp+4]; jmp 0x48CD50`).
	static void State_5EA580(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x5EA590).
	//  Verified faithful, not a stub: native is a tail-call into
	//  DecreaseStateMessageCount (`mov ecx,[esp+4]; jmp 0x48CD50`).
	static void State_5EA590(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_sentry_draw", "Node", false, false);
		
		inst->AddMember(0x157c, nullptr, 0);
		inst->AddMember(0x157d, (char*)"true", 0);
		inst->AddMember(0x157e, (char*)"true", 0);
		inst->AddMember(0x157f, (char*)"true", 0);
		inst->AddMember(0x1580, (char*)"true", 0);
		inst->AddMember(0x1581, (char*)"true", 0);

		//  Native ctor @0x5EA5B0 (objdump): field_60 = 0x5EA500;
		//  AddMethod @48A690 (state, thread, id): 0x13C state
		//  0x5EA590, 0x1E7 state 0x5EA570, 0x532 state 0x5EA580,
		//  thread 0x5EA500 for all; AddLocal @48A700 (type 0,
		//  proc 0x5EA500).
		inst->SetField60(&Handler_5EA500);
		inst->AddMethod(0x13c, &Handler_5EA500, &State_5EA590);
		inst->AddMethod(0x1e7, &Handler_5EA500, &State_5EA570);
		inst->AddMethod(0x532, &Handler_5EA500, &State_5EA580);
		inst->AddLocal(&Handler_5EA500, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_sentry_draw::Create();
