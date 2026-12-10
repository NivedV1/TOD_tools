class database_animslot : public Scriptbaked
{
public:
	//  Purpose: VM-thunk helper (@0x6306D0: jmp *[0x12B08A0] into the
	//  SecuROM VM region): called by State_640800 with
	//  (thread, &pair{node,...}) under CommonAnimSlotScriptNode.
	//  Behavior is not statically recoverable; derived no-op stub,
	//  accepted pending runtime capture (Lever_Root/@722810 precedent).
	static void VmCall_6306D0(ScriptThread*, int*)
	{
	}

	//  Purpose: park thread handler for the database_animslot data
	//  script (MotionAnimSlot animation-slot record; its paired
	//  state forwards activation under CommonAnimSlotScriptNode).
	//  Handler @0x640790 (field_60; thread handler for method 0x13A;
	//  REA observed FUN_00640790): no AdjustStackSize on state 0,
	//  states 1/2 pop via @48E8F0(2), no decrement on pops, park
	//  epilogue.
	static void Handler_640790(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x640800, objdump):
	//  builds pair {CurrentScriptNode, ...}, sets CurrentScriptNode
	//  to CommonAnimSlotScriptNode (@A3B594, left set as native),
	//  calls VmCall_6306D0(thread, &pair) (stub above), then
	//  DecreaseStateMessageCount (regular call).
	static void State_640800(ScriptThread* thread, void*)
	{
		int pair[2] = {(int)(uintptr_t)ScriptThread::CurrentScriptNode, 0};
		ScriptThread::CurrentScriptNode = CommonAnimSlotScriptNode;
		VmCall_6306D0(thread, pair);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_animslot", "MotionAnimSlot", false, false);

		//  *(inst+0x60) = FUN_00640790 (REA @0x640840, observed).
		inst->SetField60(&Handler_640790);

		inst->AddMember(0x14b9, (char*)"0.000000", 0);
		inst->AddMember(0x14ba, (char*)"0", 0);
		inst->AddMember(0x14bb, nullptr, 0);
		inst->AddMember(0x14bc, nullptr, 0);
		inst->AddMember(0x14bd, (char*)"0.000000", 0);
		inst->AddMember(0x14be, (char*)"0.000000", 0);
		inst->AddMember(0x14bf, (char*)"0.000000", 0);
		inst->AddMember(0x14c0, (char*)"0.000000", 0);
		inst->AddMember(0x14c1, nullptr, 0);
		inst->AddMember(0x14c2, nullptr, 0);
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x83, nullptr, 0);
		inst->AddMember(0x1355, (char*)"5", 0);
		inst->AddMember(0x1349, (char*)"0", 0);
		inst->AddMember(0x14c3, nullptr, 0);

		//  Method registration in @0x640840 (observed): 0x13A (thread
		//  @640790, state @640800).
		inst->AddMethod(0x13a, &Handler_640790, &State_640800);

		//  Local registration in @0x640840 (observed): (@640790, null).
		inst->AddLocal(&Handler_640790, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

database_animslot::Create();
