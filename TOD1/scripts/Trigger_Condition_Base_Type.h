// Trigger_Condition_Base_Type script class. Native ctor @0x7F6D80: Scriptbaked
// ctor 0x48A530 ("Trigger_Condition_Base_Type", "Node", 0, 1),
// field_60 = 0x7F6330, 12 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 7 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7F6330, state 0x7F63C0
//   method 0x13e: thread 0x7F6400, state 0x7F6C80
//   method 0x161: thread 0x7F6330, state 0x7F6CC0
//   method 0x1d7: thread 0x7F6330, state 0x7F6CF0
//   method 0x1e7: thread 0x7F6330, state 0x7F63B0
//   method 0x218: thread 0x7F6400, state 0x7F6530
class Trigger_Condition_Base_Type : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x7F6330 (methods 0x13a, 0x161, 0x1d7, 0x1e7). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F6330(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x7F6400 (methods 0x13e, 0x218). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F6400(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x7F6560. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F6560(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7F63C0 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F63C0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F6C80 for method(s) 0x13e.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F6C80(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F6CC0 for method(s) 0x161.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F6CC0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F6CF0 for method(s) 0x1d7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F6CF0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F63B0 for method(s) 0x1e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F63B0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F6530 for method(s) 0x218.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F6530(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Condition_Base_Type", "Node", false, true);

		//  *(inst+0x60) = 0x7F6330 (native ctor).
		inst->SetField60(&Handler_7F6330);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x863, nullptr, 0);
		inst->AddMember(0x864, (char*)"-1", 0);
		inst->AddMember(0x865, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x835, (char*)"4", 0);
		inst->AddMember(0x866, (char*)"14", 0);
		inst->AddMember(0xf3, (char*)"5.000000", 0);
		inst->AddMember(0x833, nullptr, 0);
		inst->AddMember(0x867, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_7F6330, &State_7F63C0);
		inst->AddMethod(0x13e, &Handler_7F6400, &State_7F6C80);
		inst->AddMethod(0x161, &Handler_7F6330, &State_7F6CC0);
		inst->AddMethod(0x1d7, &Handler_7F6330, &State_7F6CF0);
		inst->AddMethod(0x1e7, &Handler_7F6330, &State_7F63B0);
		inst->AddMethod(0x218, &Handler_7F6400, &State_7F6530);

		inst->AddLocal(&Handler_7F6330, tTRUTH);
		inst->AddLocal(&Handler_7F6560, tINTEGER);
		inst->AddLocal(&Handler_7F6560, tINTEGER);
		inst->AddLocal(&Handler_7F6560, tTRUTH);
		inst->AddLocal(&Handler_7F6560, tTRUTH);
		inst->AddLocal(&Handler_7F6560, nullptr);
		inst->AddLocal(&Handler_7F6400, tTRUTH);

		//  TODO: unported 6 method handler(s) and 7 local(s) and field_60 handler (native @0x7F6330).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Condition_Base_Type::Create();
