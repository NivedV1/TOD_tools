class HUD_menues : public Scriptbaked
{
public:
	//  Entry/park handler @0x6D8360 (field_60; also thread handler body for
	//  methods 0x13A/0x161, and identical body at @0x6D8420 for method
	//  0x11F - REA observed FUN_006d8360/FUN_006d8420, byte-identical logic).
	//  State is m_CurrentStackElement->m_Current; +0x3C is m_CallStackRef.
	//  Unlike IntroMain @723BB0 there is no AdjustStackSize on state 0 and
	//  no stack-size decrement on the default path.
	static void Handler_6D8360(ScriptThread* thread)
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

		//  Epilogue: state = 1, Sleeping set / SleepRealTime cleared
		//  (flags & ~0x2000000 | 0x1000000), scene-time sync, park.
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Thread handler @0x6D83D0 (method 0x1FB; REA observed FUN_006d83d0):
	//  state 0 -> state=1 + SetSleepTime(-1.0f, false) @48F2E0 and return;
	//  states 1/2 with a callstack ref pop and return on result 1;
	//  everything else pops the callstack.
	static void Handler_6D83D0(ScriptThread* thread)
	{
		const int current = thread->GetCurrentStackElement()->m_Current;
		if (current == 0)
		{
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		if ((current == 1 || current == 2) && thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(2);
			if (result != -1 && result == 1)
				return;
		}

		thread->PopFromCallstack();
	}

	//  Paired state handler for method 0x11F (@0x6D8490, objdump):
	//  StoreMethodInformation(@48CDF0 wrapper: field_4=-1) pairing
	//  thread handlers @6D8420 -> @6D83D0, then DecreaseStateMessageCount.
	static void State_6D8490(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_6D8360, -1, &Handler_6D83D0,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("HUD_menues"));
		thread->DecreaseStateMessageCount();
	}

	//  Paired state handler for method 0x13A (@0x6D84D0, objdump):
	//  tail-jumps straight to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x6d84d0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_6D84D0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Paired state handler for method 0x161 (@0x6D84E0, objdump):
	//  StoreMethodInformation(@48CE10 wrapper: field_4=0) pairing
	//  @6D8360 -> @6D83D0, then DecreaseStateMessageCount.
	static void State_6D84E0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_6D8360, 0, &Handler_6D83D0,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("HUD_menues"));
		thread->DecreaseStateMessageCount();
	}

	//  Paired state handler for method 0x1FB (@0x6D8510, objdump):
	//  StoreMethodInformation(@48CDF0 wrapper: field_4=-1) pairing
	//  thread handlers @6D83D0 -> @6D8420, then DecreaseStateMessageCount.
	static void State_6D8510(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_6D83D0, -1, &Handler_6D8360,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("HUD_menues"));
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_menues", "Node", false, true);

		//  *(inst+0x60) = FUN_006D8360 (REA @0x6D8540, observed).
		inst->SetField60(&Handler_6D8360);

		inst->AddMember(0xf6a, nullptr, 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0xf6b, (char*)"0", 0);
		inst->AddMember(0xf6c, (char*)"0", 0);

		//  Method registrations in @0x6D8540 (observed; AddMethod @48A690 =
		//  (id, threadHandler, stateHandler)). @6D8420's body is identical
		//  to @6D8360, so Handler_6D8360 serves both thread slots; the
		//  @48CDF0/@48CE10 wrappers fix field_4 at -1/0 (REA observed).
		inst->AddMethod(0x11f, &Handler_6D8360, &State_6D8490);
		inst->AddMethod(0x13a, &Handler_6D8360, &State_6D84D0);
		inst->AddMethod(0x161, &Handler_6D8360, &State_6D84E0);
		inst->AddMethod(0x1fb, &Handler_6D83D0, &State_6D8510);

		//  Local registrations in @0x6D8540 (observed; AddLocal @48A700(proc, 0)).
		inst->AddLocal(&Handler_6D8360, nullptr);
		inst->AddLocal(&Handler_6D83D0, nullptr);
		inst->AddLocal(&Handler_6D8360, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

HUD_menues::Create();
