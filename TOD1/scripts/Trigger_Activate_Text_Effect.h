// Trigger_Activate_Text_Effect script class. Native ctor @0x7F0340: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Text_Effect", "Node", 0, 0),
// field_60 = 0x7F0050, 18 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 1 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7F0050, state 0x7F0110
//   method 0x13c: thread 0x7F0050, state 0x7F01D0
//   method 0x1a0: thread 0x7F0050, state 0x7F02F0
//   method 0x1d7: thread 0x7F0050, state 0x7F02B0
//   method 0x1e7: thread 0x7F0050, state 0x7F0100
//   method 0x1fb: thread 0x7F0050, state 0x7F00D0
class Trigger_Activate_Text_Effect : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x7F0050 (methods 0x13b, 0x13c, 0x1a0, 0x1d7, 0x1e7, 0x1fb). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F0050(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7F0110 for method(s) 0x13b.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F0110(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F01D0 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F01D0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F02F0 for method(s) 0x1a0.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F02F0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F02B0 for method(s) 0x1d7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F02B0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F0100 for method(s) 0x1e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F0100(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F00D0 for method(s) 0x1fb.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F00D0(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Text_Effect", "Node", false, false);

		//  *(inst+0x60) = 0x7F0050 (native ctor).
		inst->SetField60(&Handler_7F0050);

		inst->AddMember(0x88e, nullptr, 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x88f, nullptr, 0);
		inst->AddMember(0x890, nullptr, 0);
		inst->AddMember(0x891, nullptr, 0);
		inst->AddMember(0x892, (char*)"1.000000", 0);
		inst->AddMember(0x893, nullptr, 0);
		inst->AddMember(0x894, (char*)"false", 0);
		inst->AddMember(0x5b7, (char*)"62", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, nullptr, 0);

		inst->AddMethod(0x13b, &Handler_7F0050, &State_7F0110);
		inst->AddMethod(0x13c, &Handler_7F0050, &State_7F01D0);
		inst->AddMethod(0x1a0, &Handler_7F0050, &State_7F02F0);
		inst->AddMethod(0x1d7, &Handler_7F0050, &State_7F02B0);
		inst->AddMethod(0x1e7, &Handler_7F0050, &State_7F0100);
		inst->AddMethod(0x1fb, &Handler_7F0050, &State_7F00D0);

		inst->AddLocal(&Handler_7F0050, tINTEGER);

		//  TODO: unported 6 method handler(s) and 1 local(s) and field_60 handler (native @0x7F0050).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Text_Effect::Create();
