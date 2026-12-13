// Trigger_Activate_Weapons script class. Native ctor @0x7F3DD0: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Weapons", "Node", 0, 0),
// field_60 = 0x7F2DD0, 14 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 1 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7F2DD0, state 0x7F2E60
//   method 0x13c: thread 0x7F2DD0, state 0x7F2F20
//   method 0x1a0: thread 0x7F2DD0, state 0x7F3CB0
//   method 0x1d7: thread 0x7F2DD0, state 0x7F3000
//   method 0x1e7: thread 0x7F2DD0, state 0x7F2E50
//   method 0x1fb: thread 0x7F2DD0, state 0x7F3DA0
class Trigger_Activate_Weapons : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x7F2DD0 (methods 0x13b, 0x13c, 0x1a0, 0x1d7, 0x1e7, 0x1fb). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F2DD0(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7F2E60 for method(s) 0x13b.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F2E60(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F2F20 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F2F20(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F3CB0 for method(s) 0x1a0.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F3CB0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F3000 for method(s) 0x1d7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F3000(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F2E50 for method(s) 0x1e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F2E50(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F3DA0 for method(s) 0x1fb.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F3DA0(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Weapons", "Node", false, false);

		//  *(inst+0x60) = 0x7F2DD0 (native ctor).
		inst->SetField60(&Handler_7F2DD0);

		inst->AddMember(0x5b7, (char*)"51", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"0", 0);
		inst->AddMember(0x86f, (char*)"0", 0);
		inst->AddMember(0x870, (char*)"10", 0);
		inst->AddMember(0x871, (char*)"false", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		inst->AddMethod(0x13b, &Handler_7F2DD0, &State_7F2E60);
		inst->AddMethod(0x13c, &Handler_7F2DD0, &State_7F2F20);
		inst->AddMethod(0x1a0, &Handler_7F2DD0, &State_7F3CB0);
		inst->AddMethod(0x1d7, &Handler_7F2DD0, &State_7F3000);
		inst->AddMethod(0x1e7, &Handler_7F2DD0, &State_7F2E50);
		inst->AddMethod(0x1fb, &Handler_7F2DD0, &State_7F3DA0);

		inst->AddLocal(&Handler_7F2DD0, tINTEGER);

		//  TODO: unported 6 method handler(s) and 1 local(s) and field_60 handler (native @0x7F2DD0).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Weapons::Create();
