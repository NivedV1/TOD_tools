// Trigger_Activate_Sound script class. Native ctor @0x7EFBC0: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Sound", "Node", 0, 0),
// field_60 = 0x7EF340, 21 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 1 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7EF340, state 0x7EF3D0
//   method 0x13c: thread 0x7EF340, state 0x7EF490
//   method 0x1a0: thread 0x7EF340, state 0x7EFAA0
//   method 0x1d7: thread 0x7EF340, state 0x7EF5E0
//   method 0x1e7: thread 0x7EF340, state 0x7EF3C0
//   method 0x1fb: thread 0x7EF340, state 0x7EFB90
class Trigger_Activate_Sound : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x7EF340 (methods 0x13b, 0x13c, 0x1a0, 0x1d7, 0x1e7, 0x1fb). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7EF340(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7EF3D0 for method(s) 0x13b.
	//  TODO: state body not yet ported (wave 3).
	static void State_7EF3D0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7EF490 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7EF490(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7EFAA0 for method(s) 0x1a0.
	//  TODO: state body not yet ported (wave 3).
	static void State_7EFAA0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7EF5E0 for method(s) 0x1d7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7EF5E0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7EF3C0 for method(s) 0x1e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7EF3C0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7EFB90 for method(s) 0x1fb.
	//  TODO: state body not yet ported (wave 3).
	static void State_7EFB90(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Sound", "Node", false, false);

		//  *(inst+0x60) = 0x7EF340 (native ctor).
		inst->SetField60(&Handler_7EF340);

		inst->AddMember(0x837, (char*)"0", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x896, nullptr, 0);
		inst->AddMember(0x897, nullptr, 0);
		inst->AddMember(0x898, (char*)"false", 0);
		inst->AddMember(0x899, nullptr, 0);
		inst->AddMember(0x89a, nullptr, 0);
		inst->AddMember(0x89b, (char*)"true", 0);
		inst->AddMember(0x89c, nullptr, 0);
		inst->AddMember(0x89d, nullptr, 0);
		inst->AddMember(0x89e, nullptr, 0);
		inst->AddMember(0x5b7, (char*)"56", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, nullptr, 0);

		inst->AddMethod(0x13b, &Handler_7EF340, &State_7EF3D0);
		inst->AddMethod(0x13c, &Handler_7EF340, &State_7EF490);
		inst->AddMethod(0x1a0, &Handler_7EF340, &State_7EFAA0);
		inst->AddMethod(0x1d7, &Handler_7EF340, &State_7EF5E0);
		inst->AddMethod(0x1e7, &Handler_7EF340, &State_7EF3C0);
		inst->AddMethod(0x1fb, &Handler_7EF340, &State_7EFB90);

		inst->AddLocal(&Handler_7EF340, tINTEGER);

		//  TODO: unported 6 method handler(s) and 1 local(s) and field_60 handler (native @0x7EF340).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Sound::Create();
