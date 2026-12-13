// vehicle_teleport_safe_point script class. Native ctor @0x832640: Scriptbaked
// ctor 0x48A530 ("vehicle_teleport_safe_point", "Node", 0, 1),
// field_60 = 0x8321A0, 3 AddMember calls (native order),
// 4 AddMethod calls (push order state, thread, id) and
// 3 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x8321A0, state 0x832220
//   method 0x161: thread 0x8321A0, state 0x8322B0
//   method 0x203: thread 0x832150, state 0x8325F0
//   method 0x203: thread 0x8321A0, state 0x8322E0
class vehicle_teleport_safe_point : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x8321A0 (methods 0x13a, 0x161, 0x203). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_8321A0(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x832150 (methods 0x203). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_832150(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x832300. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_832300(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x832220 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_832220(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8322B0 for method(s) 0x161.
	//  TODO: state body not yet ported (wave 3).
	static void State_8322B0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8325F0 for method(s) 0x203.
	//  TODO: state body not yet ported (wave 3).
	static void State_8325F0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8322E0 for method(s) 0x203.
	//  TODO: state body not yet ported (wave 3).
	static void State_8322E0(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("vehicle_teleport_safe_point", "Node", false, true);

		//  *(inst+0x60) = 0x8321A0 (native ctor).
		inst->SetField60(&Handler_8321A0);

		inst->AddMember(0x7f6, nullptr, 0);
		inst->AddMember(0x73b, nullptr, 0);
		inst->AddMember(0x222, (char*)"10.000000", 0);

		inst->AddMethod(0x13a, &Handler_8321A0, &State_832220);
		inst->AddMethod(0x161, &Handler_8321A0, &State_8322B0);
		inst->AddMethod(0x203, &Handler_832150, &State_8325F0);
		inst->AddMethod(0x203, &Handler_8321A0, &State_8322E0);

		inst->AddLocal(&Handler_8321A0, tINTEGER);
		inst->AddLocal(&Handler_832150, nullptr);
		inst->AddLocal(&Handler_832300, tNUMBER);

		//  TODO: unported 4 method handler(s) and 3 local(s) and field_60 handler (native @0x8321A0).
		inst->CalculateSize();
		
		return inst;
	};
};

vehicle_teleport_safe_point::Create();
