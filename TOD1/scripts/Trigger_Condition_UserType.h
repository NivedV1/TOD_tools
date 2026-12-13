// Trigger_Condition_UserType script class. Native ctor @0x7F9EE0: Scriptbaked
// ctor 0x48A530 ("Trigger_Condition_UserType", "Node", 0, 1),
// field_60 = 0x7F98D0, 13 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 5 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7F98D0, state 0x7F9960
//   method 0x13e: thread 0x7F9A50, state 0x7F9E60
//   method 0x13e: thread 0x7F98D0, state 0x7F9EE0
//   method 0x161: thread 0x7F98D0, state 0x7F9EA0
//   method 0x1d7: thread 0x7F98D0, state 0x7F99F0
//   method 0x1e7: thread 0x7F98D0, state 0x7F9950
class Trigger_Condition_UserType : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x7F98D0 (methods 0x13a, 0x13e, 0x161, 0x1d7, 0x1e7). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F98D0(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x7F9A50 (methods 0x13e). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F9A50(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x7F9B40. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F9B40(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7F9960 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F9960(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F9E60 for method(s) 0x13e.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F9E60(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F9EE0 for method(s) 0x13e.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F9EE0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F9EA0 for method(s) 0x161.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F9EA0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F99F0 for method(s) 0x1d7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F99F0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F9950 for method(s) 0x1e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F9950(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Condition_UserType", "Node", false, true);

		//  *(inst+0x60) = 0x7F98D0 (native ctor).
		inst->SetField60(&Handler_7F98D0);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x835, nullptr, 0);
		inst->AddMember(0x854, (char*)"524288", 0);
		inst->AddMember(0x855, (char*)"1", 0);
		inst->AddMember(0xf3, (char*)"5.000000", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x833, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x834, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_7F98D0, &State_7F9960);
		inst->AddMethod(0x13e, &Handler_7F9A50, &State_7F9E60);
		inst->AddMethod(0x13e, &Handler_7F98D0, &State_7F9EE0);
		inst->AddMethod(0x161, &Handler_7F98D0, &State_7F9EA0);
		inst->AddMethod(0x1d7, &Handler_7F98D0, &State_7F99F0);
		inst->AddMethod(0x1e7, &Handler_7F98D0, &State_7F9950);

		inst->AddLocal(&Handler_7F98D0, tINTEGER);
		inst->AddLocal(&Handler_7F9B40, nullptr);
		inst->AddLocal(&Handler_7F9B40, tVECTOR);
		inst->AddLocal(&Handler_7F9B40, tNUMBER);
		inst->AddLocal(&Handler_7F9A50, tTRUTH);

		//  TODO: unported 6 method handler(s) and 5 local(s) and field_60 handler (native @0x7F98D0).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Condition_UserType::Create();
