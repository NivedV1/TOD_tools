// Trigger_Activate_Trig_Noaction_Reactivate script class. Native ctor @0x7F12F0: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Trig_Noaction_Reactivate", "Node", 0, 0),
// field_60 = 0x7F06E0, 22 AddMember calls (native order),
// 7 AddMethod calls (push order state, thread, id) and
// 1 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7F06E0, state 0x7F0770
//   method 0x13c: thread 0x7F06E0, state 0x7F0830
//   method 0x1a0: thread 0x7F06E0, state 0x7F1100
//   method 0x1d7: thread 0x7F06E0, state 0x7F1250
//   method 0x1e7: thread 0x7F06E0, state 0x7F0760
//   method 0x1fb: thread 0x7F06E0, state 0x7F1200
//   method 0x203: thread 0x7F06E0, state 0x7F0940
class Trigger_Activate_Trig_Noaction_Reactivate : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x7F06E0 (methods 0x13b, 0x13c, 0x1a0, 0x1d7, 0x1e7, 0x1fb, 0x203). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F06E0(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7F0770 for method(s) 0x13b.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F0770(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F0830 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F0830(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F1100 for method(s) 0x1a0.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F1100(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F1250 for method(s) 0x1d7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F1250(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F0760 for method(s) 0x1e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F0760(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F1200 for method(s) 0x1fb.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F1200(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F0940 for method(s) 0x203.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F0940(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Trig_Noaction_Reactivate", "Node", false, false);

		//  *(inst+0x60) = 0x7F06E0 (native ctor).
		inst->SetField60(&Handler_7F06E0);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b7, (char*)"10", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x888, (char*)"0.000000", 0);
		inst->AddMember(0x889, (char*)"10.000000", 0);
		inst->AddMember(0x88a, nullptr, 0);
		inst->AddMember(0x88b, nullptr, 0);
		inst->AddMember(0x88c, (char*)"false", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x66f, (char*)"false", 0);
		inst->AddMember(0x88d, (char*)"false", 0);
		inst->AddMember(0x668, (char*)"10.000000", 0);
		inst->AddMember(0x669, (char*)"1.000000", 0);

		inst->AddMethod(0x13b, &Handler_7F06E0, &State_7F0770);
		inst->AddMethod(0x13c, &Handler_7F06E0, &State_7F0830);
		inst->AddMethod(0x1a0, &Handler_7F06E0, &State_7F1100);
		inst->AddMethod(0x1d7, &Handler_7F06E0, &State_7F1250);
		inst->AddMethod(0x1e7, &Handler_7F06E0, &State_7F0760);
		inst->AddMethod(0x1fb, &Handler_7F06E0, &State_7F1200);
		inst->AddMethod(0x203, &Handler_7F06E0, &State_7F0940);

		inst->AddLocal(&Handler_7F06E0, tINTEGER);

		//  TODO: unported 7 method handler(s) and 1 local(s) and field_60 handler (native @0x7F06E0).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Trig_Noaction_Reactivate::Create();
