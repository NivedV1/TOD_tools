class database_animslot_actioninfo_for_motions : public Scriptbaked
{
public:
	//  Purpose: VM-thunk helper (@0x6306D0: jmp *[0x12B08A0] into the
	//  SecuROM VM region): called by State_640A40 with
	//  (thread, &pair{node,...}) under CommonAnimSlotScriptNode.
	//  Behavior is not statically recoverable; derived no-op stub,
	//  accepted pending runtime capture (database_animslot precedent).
	static void VmCall_6306D0(ScriptThread*, int*)
	{
	}

	//  Purpose: park thread handler for the animslot action-info data
	//  script (motion action info record). Handler @0x6409D0
	//  (field_60; thread handler for method 0x13A; objdump): no
	//  AdjustStackSize on state 0, states 1/2 pop via @48E8F0(2), no
	//  decrement on pops, park epilogue.
	static void Handler_6409D0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x640A40, objdump):
	//  builds pair {CurrentScriptNode}, sets CurrentScriptNode to
	//  CommonAnimSlotScriptNode (@A3B594, left set as native), calls
	//  VmCall_6306D0(thread, &pair) (stub above), then
	//  DecreaseStateMessageCount (regular call).
	static void State_640A40(ScriptThread* thread, void*)
	{
		int pair[2] = {(int)(uintptr_t)ScriptThread::CurrentScriptNode, 0};
		ScriptThread::CurrentScriptNode = CommonAnimSlotScriptNode;
		VmCall_6306D0(thread, pair);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_animslot_actioninfo_for_motions", "MotionAnimSlot", false, false);

		//  *(inst+0x60) = FUN_006409D0 (objdump @0x640A80, observed).
		inst->SetField60(&Handler_6409D0);

		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x36e, (char*)"0", 0);

		//  Method registration in @0x640A80 (observed): 0x13A (thread
		//  @6409D0, state @640A40).
		inst->AddMethod(0x13a, &Handler_6409D0, &State_640A40);

		//  Local registration in @0x640A80 (observed): (@6409D0, null).
		inst->AddLocal(&Handler_6409D0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

database_animslot_actioninfo_for_motions::Create();
