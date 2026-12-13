// Trigger_Condition_Counter script class. Native ctor @0x7F7C90: Scriptbaked
// ctor 0x48A530 ("Trigger_Condition_Counter", "Node", 0, 1),
// field_60 = 0x7F74A0, 14 AddMember calls (native order),
// 11 AddMethod calls (push order state, thread, id) and
// 8 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7F74A0, state 0x7F7520
//   method 0x13c: thread 0x7F74A0, state 0x7F75B0
//   method 0x13e: thread 0x7F74A0, state 0x7F7C90
//   method 0x144: thread 0x7F74A0, state 0x7F76B0
//   method 0x161: thread 0x7F74A0, state 0x7F7C60
//   method 0x1d7: thread 0x7F74A0, state 0x7F7BC0
//   method 0x1e7: thread 0x7F74A0, state 0x7F77E0
//   method 0x216: thread 0x7F74A0, state 0x7F77F0
//   method 0x218: thread 0x7F6FB0, state 0x7F7470
//   method 0x21f: thread 0x7F7B10, state 0x7F7B80
//   method 0x220: thread 0x7F7B10, state 0x7F7BA0
class Trigger_Condition_Counter : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x7F74A0 (methods 0x13a, 0x13c, 0x13e, 0x144, 0x161, 0x1d7, 0x1e7, 0x216). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F74A0(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x7F6FB0 (methods 0x218). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F6FB0(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x7F7B10 (methods 0x21f, 0x220). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F7B10(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x7F7870. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F7870(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x7F7110. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F7110(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7F7520 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F7520(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F75B0 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F75B0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F7C90 for method(s) 0x13e.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F7C90(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F76B0 for method(s) 0x144.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F76B0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F7C60 for method(s) 0x161.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F7C60(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F7BC0 for method(s) 0x1d7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F7BC0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F77E0 for method(s) 0x1e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F77E0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F77F0 for method(s) 0x216.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F77F0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F7470 for method(s) 0x218.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F7470(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F7B80 for method(s) 0x21f.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F7B80(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F7BA0 for method(s) 0x220.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F7BA0(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Condition_Counter", "Node", false, true);

		//  *(inst+0x60) = 0x7F74A0 (native ctor).
		inst->SetField60(&Handler_7F74A0);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x836, nullptr, 0);
		inst->AddMember(0x84f, (char*)"", 0);
		inst->AddMember(0x835, (char*)"2", 0);
		inst->AddMember(0x85e, (char*)"1", 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x851, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x834, nullptr, 0);
		inst->AddMember(0x833, nullptr, 0);
		inst->AddMember(0x7cf, (char*)"0", 0);

		inst->AddMethod(0x13a, &Handler_7F74A0, &State_7F7520);
		inst->AddMethod(0x13c, &Handler_7F74A0, &State_7F75B0);
		inst->AddMethod(0x13e, &Handler_7F74A0, &State_7F7C90);
		inst->AddMethod(0x144, &Handler_7F74A0, &State_7F76B0);
		inst->AddMethod(0x161, &Handler_7F74A0, &State_7F7C60);
		inst->AddMethod(0x1d7, &Handler_7F74A0, &State_7F7BC0);
		inst->AddMethod(0x1e7, &Handler_7F74A0, &State_7F77E0);
		inst->AddMethod(0x216, &Handler_7F74A0, &State_7F77F0);
		inst->AddMethod(0x218, &Handler_7F6FB0, &State_7F7470);
		inst->AddMethod(0x21f, &Handler_7F7B10, &State_7F7B80);
		inst->AddMethod(0x220, &Handler_7F7B10, &State_7F7BA0);

		inst->AddLocal(&Handler_7F74A0, tINTEGER);
		inst->AddLocal(&Handler_7F74A0, tTRUTH);
		inst->AddLocal(&Handler_7F74A0, tINTEGER);
		inst->AddLocal(&Handler_7F7870, nullptr);
		inst->AddLocal(&Handler_7F6FB0, nullptr);
		inst->AddLocal(&Handler_7F7B10, tINTEGER);
		inst->AddLocal(&Handler_7F7B10, tINTEGER);
		inst->AddLocal(&Handler_7F7110, nullptr);

		//  TODO: unported 11 method handler(s) and 8 local(s) and field_60 handler (native @0x7F74A0).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Condition_Counter::Create();
