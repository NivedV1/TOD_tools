// Trigger_Root script class. Native ctor @0x7FDED0: Scriptbaked
// ctor 0x48A530 ("Trigger_Root", "Node", 0, 1),
// field_60 = 0x7FC9E0, 27 AddMember calls (native order),
// 14 AddMethod calls (push order state, thread, id) and
// 7 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7FC9E0, state 0x7FCAB0
//   method 0x13c: thread 0x7FC9E0, state 0x7FCAD0
//   method 0x161: thread 0x7FC9E0, state 0x7FD400
//   method 0x19f: thread 0x7FC9E0, state 0x7FDD00
//   method 0x1e7: thread 0x7FC9E0, state 0x7FCAA0
//   method 0x1eb: thread 0x7FC9E0, state 0x7FD490
//   method 0x204: thread 0x7FC9E0, state 0x7FDB70
//   method 0x205: thread 0x7FC9E0, state 0x7FDDA0
//   method 0x20a: thread 0x7FC9E0, state 0x7FDC00
//   method 0x20b: thread 0x7FC9E0, state 0x7FDC80
//   method 0x20c: thread 0x7FC9E0, state 0x7FDE40
//   method 0x217: thread 0x7FC9E0, state 0x7FD560
//   method 0x219: thread 0x7FC9E0, state 0x7FD4B0
//   method 0x21a: thread 0x7FC9E0, state 0x7FDAF0
class Trigger_Root : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x7FC9E0 (methods 0x13a, 0x13c, 0x161, 0x19f, 0x1e7, 0x1eb, 0x204, 0x205, 0x20a, 0x20b, 0x20c, 0x217, 0x219, 0x21a). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7FC9E0(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x7FCB60. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7FCB60(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x7FC6F0. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7FC6F0(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7FCAB0 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FCAB0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FCAD0 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FCAD0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FD400 for method(s) 0x161.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FD400(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FDD00 for method(s) 0x19f.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FDD00(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FCAA0 for method(s) 0x1e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FCAA0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FD490 for method(s) 0x1eb.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FD490(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FDB70 for method(s) 0x204.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FDB70(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FDDA0 for method(s) 0x205.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FDDA0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FDC00 for method(s) 0x20a.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FDC00(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FDC80 for method(s) 0x20b.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FDC80(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FDE40 for method(s) 0x20c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FDE40(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FD560 for method(s) 0x217.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FD560(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FD4B0 for method(s) 0x219.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FD4B0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FDAF0 for method(s) 0x21a.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FDAF0(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Root", "Node", false, true);

		//  *(inst+0x60) = 0x7FC9E0 (native ctor).
		inst->SetField60(&Handler_7FC9E0);

		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x7fd, nullptr, 0);
		inst->AddMember(0x6a8, (char*)"false", 0);
		inst->AddMember(0x6a9, (char*)"false", 0);
		inst->AddMember(0x821, nullptr, 0);
		inst->AddMember(0x5b8, nullptr, 0);
		inst->AddMember(0x822, nullptr, 0);
		inst->AddMember(0x823, nullptr, 0);
		inst->AddMember(0x824, nullptr, 0);
		inst->AddMember(0x5bd, nullptr, 0);
		inst->AddMember(0x825, nullptr, 0);
		inst->AddMember(0x826, nullptr, 0);
		inst->AddMember(0x827, (char*)"false", 0);
		inst->AddMember(0x828, (char*)"1", 0);
		inst->AddMember(0x5b9, (char*)"false", 0);
		inst->AddMember(0x829, (char*)"0.000000", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0x82a, (char*)"false", 0);
		inst->AddMember(0x82b, (char*)"false", 0);
		inst->AddMember(0x82c, nullptr, 0);
		inst->AddMember(0x82d, (char*)"false", 0);
		inst->AddMember(0x82e, (char*)"false", 0);
		inst->AddMember(0x82f, (char*)"true", 0);
		inst->AddMember(0x830, (char*)"false", 0);
		inst->AddMember(0x831, nullptr, 0);
		inst->AddMember(0x802, nullptr, 0);
		inst->AddMember(0x832, (char*)"1", 0);

		inst->AddMethod(0x13a, &Handler_7FC9E0, &State_7FCAB0);
		inst->AddMethod(0x13c, &Handler_7FC9E0, &State_7FCAD0);
		inst->AddMethod(0x161, &Handler_7FC9E0, &State_7FD400);
		inst->AddMethod(0x19f, &Handler_7FC9E0, &State_7FDD00);
		inst->AddMethod(0x1e7, &Handler_7FC9E0, &State_7FCAA0);
		inst->AddMethod(0x1eb, &Handler_7FC9E0, &State_7FD490);
		inst->AddMethod(0x204, &Handler_7FC9E0, &State_7FDB70);
		inst->AddMethod(0x205, &Handler_7FC9E0, &State_7FDDA0);
		inst->AddMethod(0x20a, &Handler_7FC9E0, &State_7FDC00);
		inst->AddMethod(0x20b, &Handler_7FC9E0, &State_7FDC80);
		inst->AddMethod(0x20c, &Handler_7FC9E0, &State_7FDE40);
		inst->AddMethod(0x217, &Handler_7FC9E0, &State_7FD560);
		inst->AddMethod(0x219, &Handler_7FC9E0, &State_7FD4B0);
		inst->AddMethod(0x21a, &Handler_7FC9E0, &State_7FDAF0);

		inst->AddLocal(&Handler_7FC9E0, nullptr);
		inst->AddLocal(&Handler_7FC9E0, nullptr);
		inst->AddLocal(&Handler_7FC9E0, nullptr);
		inst->AddLocal(&Handler_7FCB60, tINTEGER);
		inst->AddLocal(&Handler_7FCB60, nullptr);
		inst->AddLocal(&Handler_7FCB60, tINTEGER);
		inst->AddLocal(&Handler_7FC6F0, nullptr);

		//  TODO: unported 14 method handler(s) and 7 local(s) and field_60 handler (native @0x7FC9E0).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Root::Create();
