class database_animslot : public Scriptbaked
{
public:
	//  Purpose: shared animslot parameter-mirroring helper. Real body at
	//  @0x6306D0 in TOD-GOG.exe (0x6306D0..0x631539; the old dump only
	//  had a SecuROM VM thunk here). Called by State_640800 with
	//  (thread, &pair{CurrentScriptNode,...}) under
	//  CommonAnimSlotScriptNode. It journals the node's params slot
	//  (@86B4B0), copies pair[0] into [[CurrentScriptNode+0x18]+4], then
	//  loops over the script-data entry count at [[@A3B590+0x18]+0x268]
	//  re-evaluating each entry's params via @630590 (the VM
	//  expression/param reader, which can yield: the body re-checks
	//  thread+0x3C after every read and bails to the epilogue @63152F)
	//  and mirrors the results into an anim-slot parameter object
	//  (+0x8C current entry, +0x8D name index, +0x90 int array,
	//  +0xA0 name table, +0xB0/+0xB4 bitfields) through the bit
	//  accessors @631560..@631740, the name setter @6317A0 and the
	//  table setters @6318E0/@631910. The name table at
	//  @9C0474..@9C04AC holds the weapon-slot names (Melee, Gun,
	//  AutoLong, Dual, HandGrenade, Shield, Mariachi).
	//  Needs engine types the port does not have (the anim-slot
	//  parameter object and the VM param evaluator), so it stays the
	//  documented no-op stub, consistent with the
	//  database_animslot_crossblend / _actioninfo_for_motions copies.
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
