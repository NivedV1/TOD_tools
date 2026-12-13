// Trigger_Activate_Tutorial script class. Native ctor @0x7F1D00: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Tutorial", "Node", 0, 1),
// field_60 = 0x7F1AB0, 17 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 3 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7F1AB0, state 0x7F1B70
//   method 0x13c: thread 0x7F1AB0, state 0x7F1C10
//   method 0x1a0: thread 0x7F1AB0, state 0x7F1CC0
//   method 0x1d7: thread 0x7F1AB0, state 0x7F1C80
//   method 0x1ea: thread 0x7F16B0, state 0x7F1840
//   method 0x1fb: thread 0x7F1AB0, state 0x7F1B30
class Trigger_Activate_Tutorial : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x7F1AB0 (methods 0x13a, 0x13c, 0x1a0, 0x1d7, 0x1fb). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F1AB0(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x7F16B0 (methods 0x1ea). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F16B0(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x7F1580. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F1580(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7F1B70 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F1B70(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F1C10 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F1C10(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F1CC0 for method(s) 0x1a0.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F1CC0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F1C80 for method(s) 0x1d7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F1C80(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F1840 for method(s) 0x1ea.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F1840(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F1B30 for method(s) 0x1fb.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F1B30(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Tutorial", "Node", false, true);

		//  *(inst+0x60) = 0x7F1AB0 (native ctor).
		inst->SetField60(&Handler_7F1AB0);

		inst->AddMember(0x5b7, (char*)"0", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x87e, (char*)"1", 0);
		inst->AddMember(0x87f, (char*)"1", 0);
		inst->AddMember(0x880, (char*)"false", 0);
		inst->AddMember(0x881, (char*)"true", 0);
		inst->AddMember(0x882, (char*)"3.000000", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x883, (char*)"1", 0);
		inst->AddMember(0x884, nullptr, 0);
		inst->AddMember(0x885, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_7F1AB0, &State_7F1B70);
		inst->AddMethod(0x13c, &Handler_7F1AB0, &State_7F1C10);
		inst->AddMethod(0x1a0, &Handler_7F1AB0, &State_7F1CC0);
		inst->AddMethod(0x1d7, &Handler_7F1AB0, &State_7F1C80);
		inst->AddMethod(0x1ea, &Handler_7F16B0, &State_7F1840);
		inst->AddMethod(0x1fb, &Handler_7F1AB0, &State_7F1B30);

		inst->AddLocal(&Handler_7F1AB0, tINTEGER);
		inst->AddLocal(&Handler_7F16B0, nullptr);
		inst->AddLocal(&Handler_7F1580, nullptr);

		//  TODO: unported 6 method handler(s) and 3 local(s) and field_60 handler (native @0x7F1AB0).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Tutorial::Create();
