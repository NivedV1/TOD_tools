// vehicle_root script class. Native ctor @0x825CC0: Scriptbaked
// ctor 0x48A530 ("vehicle_root", "Model", 0, 1),
// field_60 = 0x824A70, 37 AddMember calls (native order),
// 17 AddMethod calls (push order state, thread, id) and
// 6 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0xc0: thread 0x824A70, state 0x8255F0
//   method 0xc1: thread 0x824A70, state 0x825610
//   method 0xca: thread 0x824A70, state 0x825C40
//   method 0xd7: thread 0x824A70, state 0x825840
//   method 0x13a: thread 0x824A70, state 0x824B80
//   method 0x13b: thread 0x824A70, state 0x824F90
//   method 0x13c: thread 0x824A70, state 0x824AF0
//   method 0x15f: thread 0x824A70, state 0x825790
//   method 0x161: thread 0x824A70, state 0x8250D0
//   method 0x162: thread 0x824A70, state 0x825210
//   method 0x163: thread 0x824A70, state 0x825650
//   method 0x164: thread 0x824A70, state 0x825750
//   method 0x165: thread 0x824A70, state 0x8257B0
//   method 0x166: thread 0x824A70, state 0x8257D0
//   method 0x167: thread 0x824A70, state 0x825BE0
//   method 0x168: thread 0x824A70, state 0x825C80
//   method 0x169: thread 0x8246C0, state 0x824730
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x8246C0, 0x824650.
class vehicle_root : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x824A70 when park-shaped,
	//  plus any byte-identical siblings): state 0 falls through,
	//  states 1/2 pop-wait via @48E8F0(2) (-1 pops the callstack,
	//  1 returns), any other state pops the callstack; park
	//  epilogue state=1, sleep flags, scene-time read, sleep-until
	//  -1 (HUD_menues Handler_6D8360 shape, same as
	//  Trigger_Root_Menu::ParkHandler).
	static void ParkHandler(ScriptThread* thread)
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

	//  Purpose: field_60 and thread handler and local proc @0x824A70 (methods 0xc0, 0xc1, 0xca, 0xd7, 0x13a, 0x13b, 0x13c, 0x15f, 0x161, 0x162, 0x163, 0x164, 0x165, 0x166, 0x167, 0x168). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_824A70(ScriptThread*)
	{
	}

	//  Purpose: park thread handler and local proc @0x8246C0 (methods 0x169). Native body is the shared park shape; body in ParkHandler.
	static void Handler_8246C0(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: park local proc @0x824650. Native body is the shared park shape; body in ParkHandler.
	static void Handler_824650(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: state handler @0x8255F0 for method(s) 0xc0.
	//  TODO: state body not yet ported (wave 3).
	static void State_8255F0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x825610 for method(s) 0xc1.
	//  TODO: state body not yet ported (wave 3).
	static void State_825610(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x825C40 for method(s) 0xca.
	//  TODO: state body not yet ported (wave 3).
	static void State_825C40(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x825840 for method(s) 0xd7.
	//  TODO: state body not yet ported (wave 3).
	static void State_825840(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x824B80 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_824B80(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x824F90 for method(s) 0x13b.
	//  TODO: state body not yet ported (wave 3).
	static void State_824F90(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x824AF0 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_824AF0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x825790 for method(s) 0x15f.
	//  TODO: state body not yet ported (wave 3).
	static void State_825790(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8250D0 for method(s) 0x161.
	//  TODO: state body not yet ported (wave 3).
	static void State_8250D0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x825210 for method(s) 0x162.
	//  TODO: state body not yet ported (wave 3).
	static void State_825210(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x825650 for method(s) 0x163.
	//  TODO: state body not yet ported (wave 3).
	static void State_825650(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x825750 for method(s) 0x164.
	//  TODO: state body not yet ported (wave 3).
	static void State_825750(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8257B0 for method(s) 0x165.
	//  TODO: state body not yet ported (wave 3).
	static void State_8257B0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8257D0 for method(s) 0x166.
	//  TODO: state body not yet ported (wave 3).
	static void State_8257D0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x825BE0 for method(s) 0x167.
	//  TODO: state body not yet ported (wave 3).
	static void State_825BE0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x825C80 for method(s) 0x168.
	//  TODO: state body not yet ported (wave 3).
	static void State_825C80(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x824730 for method(s) 0x169.
	//  TODO: state body not yet ported (wave 3).
	static void State_824730(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("vehicle_root", "Model", false, true);

		//  *(inst+0x60) = 0x824A70 (native ctor).
		inst->SetField60(&Handler_824A70);

		inst->AddMember(0x373, (char*)"1", 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x623, nullptr, 0);
		inst->AddMember(0x624, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x616, nullptr, 0);
		inst->AddMember(0x625, nullptr, 0);
		inst->AddMember(0x626, nullptr, 0);
		inst->AddMember(0x627, nullptr, 0);
		inst->AddMember(0x628, (char*)"-10000", 0);
		inst->AddMember(0x629, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x62a, (char*)"6", 0);
		inst->AddMember(0x62b, (char*)"0", 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0x62c, nullptr, 0);
		inst->AddMember(0x62d, nullptr, 0);
		inst->AddMember(0x62e, nullptr, 0);
		inst->AddMember(0x13a, nullptr, 0);
		inst->AddMember(0x62f, nullptr, 0);
		inst->AddMember(0x630, nullptr, 0);
		inst->AddMember(0x2a8, (char*)"2", 0);
		inst->AddMember(0x631, nullptr, 0);
		inst->AddMember(0x632, nullptr, 0);
		inst->AddMember(0x633, nullptr, 0);
		inst->AddMember(0x2ab, nullptr, 0);
		inst->AddMember(0x634, nullptr, 0);
		inst->AddMember(0x635, (char*)"false", 0);
		inst->AddMember(0x636, (char*)"false", 0);
		inst->AddMember(0x637, (char*)"false", 0);
		inst->AddMember(0x638, (char*)"1", 0);
		inst->AddMember(0x639, (char*)"true", 0);
		inst->AddMember(0x63a, nullptr, 0);
		inst->AddMember(0x63b, nullptr, 0);
		inst->AddMember(0x63c, nullptr, 0);
		inst->AddMember(0x63d, (char*)"1.000000", 0);
		inst->AddMember(0x374, nullptr, 0);

		inst->AddMethod(0xc0, &Handler_824A70, &State_8255F0);
		inst->AddMethod(0xc1, &Handler_824A70, &State_825610);
		inst->AddMethod(0xca, &Handler_824A70, &State_825C40);
		inst->AddMethod(0xd7, &Handler_824A70, &State_825840);
		inst->AddMethod(0x13a, &Handler_824A70, &State_824B80);
		inst->AddMethod(0x13b, &Handler_824A70, &State_824F90);
		inst->AddMethod(0x13c, &Handler_824A70, &State_824AF0);
		inst->AddMethod(0x15f, &Handler_824A70, &State_825790);
		inst->AddMethod(0x161, &Handler_824A70, &State_8250D0);
		inst->AddMethod(0x162, &Handler_824A70, &State_825210);
		inst->AddMethod(0x163, &Handler_824A70, &State_825650);
		inst->AddMethod(0x164, &Handler_824A70, &State_825750);
		inst->AddMethod(0x165, &Handler_824A70, &State_8257B0);
		inst->AddMethod(0x166, &Handler_824A70, &State_8257D0);
		inst->AddMethod(0x167, &Handler_824A70, &State_825BE0);
		inst->AddMethod(0x168, &Handler_824A70, &State_825C80);
		inst->AddMethod(0x169, &Handler_8246C0, &State_824730);

		inst->AddLocal(&Handler_824A70, nullptr);
		inst->AddLocal(&Handler_824A70, tNUMBER);
		inst->AddLocal(&Handler_824A70, tINTEGER);
		inst->AddLocal(&Handler_824A70, nullptr);
		inst->AddLocal(&Handler_824650, nullptr);
		inst->AddLocal(&Handler_8246C0, nullptr);

		//  TODO: unported 17 method handler(s) and 4 local(s) and field_60 handler (native @0x824A70).
		inst->CalculateSize();
		
		return inst;
	};
};

vehicle_root::Create();
