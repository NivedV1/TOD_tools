class civilian_enemies_parent : public Scriptbaked
{
public:
	//  Purpose: VM-thunk helper (@0x61DBF0: jmp *[0x12B073C] into the
	//  SecuROM VM region; body is dispatcher-obfuscated): called by
	//  State_61DCB0 with (thread, &localByte) on civilian-enemies
	//  parent activation. Behavior is not statically recoverable;
	//  derived no-op stub, accepted pending runtime capture (same
	//  disposition as Lever_Root VmCall_13126A0 / @722810 stubs).
	static void VmCall_61DBF0(ScriptThread*, int*)
	{
	}

	//  Purpose: park thread handler for the civilian_enemies_parent
	//  script (parent node grouping civilian enemies; members seed
	//  enable=true plus two link slots). Handler @0x61DB80
	//  (field_60; thread handler for method 0x13B; REA observed
	//  FUN_0061db80): no AdjustStackSize on state 0, states 1/2 pop
	//  via @48E8F0(2), no decrement on pops, park epilogue.
	static void Handler_61DB80(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13B (@0x61DCB0, objdump):
	//  calls VmCall_61DBF0(thread, &local) (stub above), then
	//  DecreaseStateMessageCount (regular call).
	static void State_61DCB0(ScriptThread* thread, void*)
	{
		int local = 0;
		VmCall_61DBF0(thread, &local);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("civilian_enemies_parent", "Node", false, false);

		//  *(inst+0x60) = FUN_0061DB80 (REA @0x61DCD0, observed).
		inst->SetField60(&Handler_61DB80);

		inst->AddMember(0x9fc, (char*)"true", 0);
		inst->AddMember(0x9fd, nullptr, 0);
		inst->AddMember(0x8c3, nullptr, 0);

		//  Method registration in @0x61DCD0 (observed): 0x13B (thread
		//  @61DB80, state @61DCB0).
		inst->AddMethod(0x13b, &Handler_61DB80, &State_61DCB0);

		//  Local registration in @0x61DCD0 (observed): (@61DB80, null).
		inst->AddLocal(&Handler_61DB80, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

civilian_enemies_parent::Create();
