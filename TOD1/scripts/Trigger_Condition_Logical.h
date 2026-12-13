// Trigger_Condition_Logical script class. Native ctor @0x7F8A90: Scriptbaked
// ctor 0x48A530 ("Trigger_Condition_Logical", "Node", 0, 1),
// field_60 = 0x7F8050, 18 AddMember calls (native order),
// 8 AddMethod calls (push order state, thread, id) and
// 3 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7F8050, state 0x7F88F0
//   method 0x13b: thread 0x7F8050, state 0x7F80D0
//   method 0x13c: thread 0x7F8050, state 0x7F8150
//   method 0x13e: thread 0x7F82C0, state 0x7F85A0
//   method 0x13e: thread 0x7F8050, state 0x7F8290
//   method 0x144: thread 0x7F8050, state 0x7F8250
//   method 0x1d7: thread 0x7F8050, state 0x7F8980
//   method 0x222: thread 0x7F8050, state 0x7F8A10
class Trigger_Condition_Logical : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x7F8050 (methods 0x13a, 0x13b, 0x13c, 0x13e, 0x144, 0x1d7, 0x222). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F8050(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x7F82C0 (methods 0x13e). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F82C0(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7F88F0 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F88F0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F80D0 for method(s) 0x13b.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F80D0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F8150 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F8150(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F85A0 for method(s) 0x13e.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F85A0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F8290 for method(s) 0x13e.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F8290(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F8250 for method(s) 0x144.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F8250(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F8980 for method(s) 0x1d7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F8980(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F8A10 for method(s) 0x222.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F8A10(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Condition_Logical", "Node", false, true);

		//  *(inst+0x60) = 0x7F8050 (native ctor).
		inst->SetField60(&Handler_7F8050);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"4", 0);
		inst->AddMember(0x84f, (char*)"", 0);
		inst->AddMember(0x835, (char*)"0", 0);
		inst->AddMember(0x85e, (char*)"1", 0);
		inst->AddMember(0x85f, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x7cf, (char*)"0", 0);
		inst->AddMember(0x851, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5bd, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x834, nullptr, 0);
		inst->AddMember(0x833, nullptr, 0);
		inst->AddMember(0x860, (char*)"false", 0);
		inst->AddMember(0x861, nullptr, 0);
		inst->AddMember(0x7e6, (char*)"true", 0);

		inst->AddMethod(0x13a, &Handler_7F8050, &State_7F88F0);
		inst->AddMethod(0x13b, &Handler_7F8050, &State_7F80D0);
		inst->AddMethod(0x13c, &Handler_7F8050, &State_7F8150);
		inst->AddMethod(0x13e, &Handler_7F82C0, &State_7F85A0);
		inst->AddMethod(0x13e, &Handler_7F8050, &State_7F8290);
		inst->AddMethod(0x144, &Handler_7F8050, &State_7F8250);
		inst->AddMethod(0x1d7, &Handler_7F8050, &State_7F8980);
		inst->AddMethod(0x222, &Handler_7F8050, &State_7F8A10);

		inst->AddLocal(&Handler_7F8050, tINTEGER);
		inst->AddLocal(&Handler_7F8050, tTRUTH);
		inst->AddLocal(&Handler_7F82C0, tTRUTH);

		//  TODO: unported 8 method handler(s) and 3 local(s) and field_60 handler (native @0x7F8050).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Condition_Logical::Create();
