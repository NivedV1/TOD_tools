class target_dummy_physic_ctrl : public Scriptbaked
{
public:
	//  Purpose: SecuROM VM thunk callee @0x7B4660 (jmp *0x12AFDC0
	//  in the unpacked EXE; called by State_7B4700 with
	//  (thread, 0)): behaviour is not statically recoverable, so
	//  this is a documented no-op stub (Lever_Root VmCall_13126A0
	//  precedent), accepted pending a runtime capture.
	static void VmCall_7B4660(ScriptThread*, int)
	{
	}

	//  Purpose: no-Adjust park thread handler @0x7B45F0
	//  (field_60 and the thread handler for method 0x13A):
	//  state 0 parks directly; states 1/2 gate pop(2), with -1
	//  popping the callstack with no stack-size decrement and
	//  result 1 returning quietly; every other path parks
	//  (state=1, Sleeping set / SleepRealTime clear via
	//  SetSleepFlags, GetSceneTime, sleep deadline -1;
	//  Handler_7AC850 precedent in target_ctrl.h).
	static void Handler_7B45F0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x7B4700,
	//  objdump): runs the VM-thunked helper VmCall_7B4660 stub
	//  with (thread, 0), then the DecreaseStateMessageCount
	//  tail. No transition is installed by this state.
	static void State_7B4700(ScriptThread* thread, void*)
	{
		VmCall_7B4660(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("target_dummy_physic_ctrl", "Node", false, false);

		//  *(inst+0x60) = @0x7B45F0 (objdump in Create @0x7B4768).
		inst->SetField60(&Handler_7B45F0);

		inst->AddMember(0x7eb, nullptr, 0);
		inst->AddMember(0x69d, nullptr, 0);
		inst->AddMember(0x69b, nullptr, 0);

		//  Method registration in Create (objdump): 0x13A
		//  (thread @7B45F0, state @7B4700).
		inst->AddMethod(0x13a, &Handler_7B45F0, &State_7B4700);

		//  Local registration in Create (objdump):
		//  (@7B45F0, null).
		inst->AddLocal(&Handler_7B45F0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

target_dummy_physic_ctrl::Create();
