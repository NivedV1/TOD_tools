// Trigger_Condition_Mission_More script class. Native ctor @0x7F9630: Scriptbaked
// ctor 0x48A530 ("Trigger_Condition_Mission_More", "Node", 0, 1),
// field_60 = 0x7F93A0, 13 AddMember calls (native order),
// 7 AddMethod calls (push order state, thread, id) and
// 5 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7F93A0, state 0x7F9420
//   method 0x13c: thread 0x7F93A0, state 0x7F9460
//   method 0x13e: thread 0x7F9120, state 0x7F91F0
//   method 0x13e: thread 0x7F93A0, state 0x7F94C0
//   method 0x144: thread 0x7F93A0, state 0x7F9440
//   method 0x1e7: thread 0x7F93A0, state 0x7F94F0
//   method 0x216: thread 0x7F93A0, state 0x7F9500
class Trigger_Condition_Mission_More : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x7F93A0 (methods 0x13a, 0x13c, 0x13e, 0x144, 0x1e7, 0x216). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F93A0(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x7F9120 (methods 0x13e). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F9120(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7F9420 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F9420(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F9460 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F9460(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F91F0 for method(s) 0x13e.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F91F0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F94C0 for method(s) 0x13e.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F94C0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F9440 for method(s) 0x144.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F9440(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F94F0 for method(s) 0x1e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F94F0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F9500 for method(s) 0x216.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F9500(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Condition_Mission_More", "Node", false, true);

		//  *(inst+0x60) = 0x7F93A0 (native ctor).
		inst->SetField60(&Handler_7F93A0);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x856, (char*)"1", 0);
		inst->AddMember(0x857, nullptr, 0);
		inst->AddMember(0x858, nullptr, 0);
		inst->AddMember(0x859, nullptr, 0);
		inst->AddMember(0x85a, nullptr, 0);
		inst->AddMember(0x85b, nullptr, 0);
		inst->AddMember(0x85c, nullptr, 0);
		inst->AddMember(0x835, (char*)"7", 0);
		inst->AddMember(0x833, nullptr, 0);
		inst->AddMember(0x834, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_7F93A0, &State_7F9420);
		inst->AddMethod(0x13c, &Handler_7F93A0, &State_7F9460);
		inst->AddMethod(0x13e, &Handler_7F9120, &State_7F91F0);
		inst->AddMethod(0x13e, &Handler_7F93A0, &State_7F94C0);
		inst->AddMethod(0x144, &Handler_7F93A0, &State_7F9440);
		inst->AddMethod(0x1e7, &Handler_7F93A0, &State_7F94F0);
		inst->AddMethod(0x216, &Handler_7F93A0, &State_7F9500);

		inst->AddLocal(&Handler_7F93A0, tINTEGER);
		inst->AddLocal(&Handler_7F93A0, tINTEGER);
		inst->AddLocal(&Handler_7F93A0, tINTEGER);
		inst->AddLocal(&Handler_7F93A0, tINTEGER);
		inst->AddLocal(&Handler_7F9120, nullptr);

		//  TODO: unported 7 method handler(s) and 5 local(s) and field_60 handler (native @0x7F93A0).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Condition_Mission_More::Create();
