class master_delivery_control : public Scriptbaked
{
public:
	//  Purpose: park thread handler @0x787C40 (field_60; thread
	//  handler for method 0x13A; objdump): state 0
	//  AdjustStackSize(1) (@48E6A0); states 1/2 gate pop(2)
	//  (-1: StackSize -= 1 then pop callstack, 1 returns, other
	//  falls to park); default StackSize -= 1 + pop. Park
	//  epilogue: state=1, Sleeping set / SleepRealTime cleared,
	//  GetSceneTime, sleep deadline -1 (Handler_4B9E20 shape).
	static void Handler_787C40(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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

	//  Purpose: paired state for method 0x13A (@0x787CC0,
	//  objdump): DecreaseStateMessageCount only (native is the
	//  tail-jmp stub mov ecx,[esp+4]; jmp @48CD50).
	//  Verified faithful: native @0x787cc0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_787CC0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_delivery_control", "Node", false, false);
		
		inst->AddMember(0xbb9, (char*)"0", 0);
		inst->AddMember(0xbba, nullptr, 0);

		//  Native ctor @0x787CD0 (objdump): field_60 = 0x787C40
		//  ([esi+0x60] store at 0x787D1B); AddMethod @48A690
		//  (state 0x787CC0, thread 0x787C40, id 0x13A);
		//  AddLocal @48A700 (type = [0xA3CEE0] = tEntity,
		//  proc 0x787C40).
		inst->SetField60(&Handler_787C40);
		inst->AddMethod(0x13a, &Handler_787C40, &State_787CC0);
		inst->AddLocal(&Handler_787C40, tEntity);
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_delivery_control::Create();
