class test_fade_forwarder : public Scriptbaked
{
public:
	//  Purpose: park thread handler @0x7BC8E0 (field_60 and the
	//  thread handler for method 0x1E7; objdump @0x7BC8E0):
	//  no AdjustStackSize on state 0, states 1/2 gate pop(2),
	//  -1 pops the callstack with no stack-size decrement,
	//  state 1 returns, default pops. Park epilogue writes
	//  state 1, Sleeping set / SleepRealTime clear,
	//  GetSceneTime and deadline -1 (global_prop_list
	//  Handler_688F40 shape). Null guards are port-side
	//  (native dereferences thread/current element unchecked).
	static void Handler_7BC8E0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x7BC950,
	//  objdump): tail Decreases the state message count only
	//  (mov ecx, thread; jmp @48CD50).
	//  Verified faithful: native @0x7bc950 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7BC950(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("test_fade_forwarder", "Node", false, false);

		//  *(inst+0x60) = @0x7BC8E0 (objdump @0x7BC9AE).
		inst->SetField60(&Handler_7BC8E0);

		//  Method registration in Create @0x7BC960 (objdump):
		//  0x1E7 (thread @7BC8E0, state @7BC950). No members.
		inst->AddMethod(0x1e7, &Handler_7BC8E0, &State_7BC950);

		//  Local registration in Create (objdump @0x7BC9BA):
		//  (@7BC8E0, null).
		inst->AddLocal(&Handler_7BC8E0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

test_fade_forwarder::Create();
