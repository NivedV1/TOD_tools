// Trigger_Activate_Vignette script class. Native ctor @0x7F2B80: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Vignette", "Node", 0, 0),
// field_60 = 0x7F2890, 12 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 1 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7F2890, state 0x7F2950
//   method 0x13c: thread 0x7F2890, state 0x7F2A10
//   method 0x1a0: thread 0x7F2890, state 0x7F2B30
//   method 0x1d7: thread 0x7F2890, state 0x7F2AF0
//   method 0x1e7: thread 0x7F2890, state 0x7F2940
//   method 0x1fb: thread 0x7F2890, state 0x7F2910
class Trigger_Activate_Vignette : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x7F2890 (methods 0x13b, 0x13c, 0x1a0, 0x1d7, 0x1e7, 0x1fb). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F2890(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7F2950 for method(s) 0x13b.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F2950(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F2A10 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F2A10(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F2B30 for method(s) 0x1a0.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F2B30(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F2AF0 for method(s) 0x1d7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F2AF0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F2940 for method(s) 0x1e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F2940(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F2910 for method(s) 0x1fb.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F2910(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Vignette", "Node", false, false);

		//  *(inst+0x60) = 0x7F2890 (native ctor).
		inst->SetField60(&Handler_7F2890);

		inst->AddMember(0x5b7, (char*)"100", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x87a, nullptr, 0);
		inst->AddMember(0x5b5, (char*)"0", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		inst->AddMethod(0x13b, &Handler_7F2890, &State_7F2950);
		inst->AddMethod(0x13c, &Handler_7F2890, &State_7F2A10);
		inst->AddMethod(0x1a0, &Handler_7F2890, &State_7F2B30);
		inst->AddMethod(0x1d7, &Handler_7F2890, &State_7F2AF0);
		inst->AddMethod(0x1e7, &Handler_7F2890, &State_7F2940);
		inst->AddMethod(0x1fb, &Handler_7F2890, &State_7F2910);

		inst->AddLocal(&Handler_7F2890, tINTEGER);

		//  TODO: unported 6 method handler(s) and 1 local(s) and field_60 handler (native @0x7F2890).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Vignette::Create();
