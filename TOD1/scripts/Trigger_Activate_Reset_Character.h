// Trigger_Activate_Reset_Character script class. Native ctor @0x7EEDA0: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Reset_Character", "Node", 0, 1),
// field_60 = 0x7EE910, 38 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 2 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7EE910, state 0x7EE9F0
//   method 0x13c: thread 0x7EE910, state 0x7EEAB0
//   method 0x1a0: thread 0x7EE910, state 0x7EED60
//   method 0x1d7: thread 0x7EE910, state 0x7EED10
//   method 0x1e7: thread 0x7EE910, state 0x7EE9E0
//   method 0x1fb: thread 0x7EE910, state 0x7EE990
class Trigger_Activate_Reset_Character : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x7EE910 (methods 0x13b, 0x13c, 0x1a0, 0x1d7, 0x1e7, 0x1fb). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7EE910(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x7EE670. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7EE670(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7EE9F0 for method(s) 0x13b.
	//  TODO: state body not yet ported (wave 3).
	static void State_7EE9F0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7EEAB0 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7EEAB0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7EED60 for method(s) 0x1a0.
	//  TODO: state body not yet ported (wave 3).
	static void State_7EED60(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7EED10 for method(s) 0x1d7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7EED10(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7EE9E0 for method(s) 0x1e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7EE9E0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7EE990 for method(s) 0x1fb.
	//  TODO: state body not yet ported (wave 3).
	static void State_7EE990(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Reset_Character", "Node", false, true);

		//  *(inst+0x60) = 0x7EE910 (native ctor).
		inst->SetField60(&Handler_7EE910);

		inst->AddMember(0x5b7, (char*)"31", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x285, nullptr, 0);
		inst->AddMember(0x28e, nullptr, 0);
		inst->AddMember(0x28f, (char*)"1", 0);
		inst->AddMember(0x2a0, (char*)"1", 0);
		inst->AddMember(0x2a1, (char*)"1", 0);
		inst->AddMember(0x2a2, (char*)"0", 0);
		inst->AddMember(0x2a6, (char*)"0", 0);
		inst->AddMember(0x2a7, (char*)"0", 0);
		inst->AddMember(0x29f, (char*)"100.000000", 0);
		inst->AddMember(0x2a8, (char*)"1", 0);
		inst->AddMember(0x290, (char*)"0.000000", 0);
		inst->AddMember(0x293, (char*)"false", 0);
		inst->AddMember(0x294, (char*)"0", 0);
		inst->AddMember(0x295, (char*)"false", 0);
		inst->AddMember(0x296, (char*)"false", 0);
		inst->AddMember(0x297, (char*)"false", 0);
		inst->AddMember(0x298, (char*)"0", 0);
		inst->AddMember(0x299, (char*)"0", 0);
		inst->AddMember(0x29a, (char*)"false", 0);
		inst->AddMember(0x89f, nullptr, 0);
		inst->AddMember(0x8a0, nullptr, 0);
		inst->AddMember(0x8a1, nullptr, 0);
		inst->AddMember(0x8a2, nullptr, 0);
		inst->AddMember(0x8a3, nullptr, 0);
		inst->AddMember(0x8a4, nullptr, 0);
		inst->AddMember(0x8a5, nullptr, 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		inst->AddMethod(0x13b, &Handler_7EE910, &State_7EE9F0);
		inst->AddMethod(0x13c, &Handler_7EE910, &State_7EEAB0);
		inst->AddMethod(0x1a0, &Handler_7EE910, &State_7EED60);
		inst->AddMethod(0x1d7, &Handler_7EE910, &State_7EED10);
		inst->AddMethod(0x1e7, &Handler_7EE910, &State_7EE9E0);
		inst->AddMethod(0x1fb, &Handler_7EE910, &State_7EE990);

		inst->AddLocal(&Handler_7EE910, tINTEGER);
		inst->AddLocal(&Handler_7EE670, nullptr);

		//  TODO: unported 6 method handler(s) and 2 local(s) and field_60 handler (native @0x7EE910).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Reset_Character::Create();
