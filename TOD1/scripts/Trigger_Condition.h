// Trigger_Condition script class. Native ctor @0x7F5EF0: Scriptbaked
// ctor 0x48A530 ("Trigger_Condition", "Node", 0, 1),
// field_60 = 0x7F4770, 21 AddMember calls (native order),
// 15 AddMethod calls (push order state, thread, id) and
// 9 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7F4770, state 0x7F4800
//   method 0x13b: thread 0x7F4770, state 0x7F4890
//   method 0x13c: thread 0x7F4770, state 0x7F5C70
//   method 0x13e: thread 0x7F4770, state 0x7F5EF0
//   method 0x144: thread 0x7F4770, state 0x7F5460
//   method 0x161: thread 0x7F4770, state 0x7F5BD0
//   method 0x1d7: thread 0x7F4770, state 0x7F5DA0
//   method 0x1e7: thread 0x7F4770, state 0x7F47F0
//   method 0x216: thread 0x7F4770, state 0x7F55E0
//   method 0x218: thread 0x7F4A00, state 0x7F5380
//   method 0x21f: thread 0x7F53B0, state 0x7F5420
//   method 0x220: thread 0x7F53B0, state 0x7F5440
//   method 0x226: thread 0x7F4770, state 0x7F55B0
//   method 0x227: thread 0x7F4770, state 0x7F4910
//   method 0x227: thread 0x7F5640, state 0x7F4980
class Trigger_Condition : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x7F4770 (methods 0x13a, 0x13b, 0x13c, 0x13e, 0x144, 0x161, 0x1d7, 0x1e7, 0x216, 0x226, 0x227). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F4770(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x7F4A00 (methods 0x218). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F4A00(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x7F53B0 (methods 0x21f, 0x220). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F53B0(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x7F5640 (methods 0x227). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F5640(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x7F3FC0. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F3FC0(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7F4800 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F4800(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F4890 for method(s) 0x13b.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F4890(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F5C70 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F5C70(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F5EF0 for method(s) 0x13e.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F5EF0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F5460 for method(s) 0x144.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F5460(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F5BD0 for method(s) 0x161.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F5BD0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F5DA0 for method(s) 0x1d7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F5DA0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F47F0 for method(s) 0x1e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F47F0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F55E0 for method(s) 0x216.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F55E0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F5380 for method(s) 0x218.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F5380(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F5420 for method(s) 0x21f.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F5420(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F5440 for method(s) 0x220.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F5440(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F55B0 for method(s) 0x226.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F55B0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F4910 for method(s) 0x227.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F4910(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F4980 for method(s) 0x227.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F4980(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Condition", "Node", false, true);

		//  *(inst+0x60) = 0x7F4770 (native ctor).
		inst->SetField60(&Handler_7F4770);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x836, nullptr, 0);
		inst->AddMember(0x84f, (char*)"", 0);
		inst->AddMember(0x835, (char*)"2", 0);
		inst->AddMember(0x868, (char*)"-1", 0);
		inst->AddMember(0x869, (char*)"false", 0);
		inst->AddMember(0x86a, nullptr, 0);
		inst->AddMember(0x86b, (char*)"0.000000", 0);
		inst->AddMember(0x86c, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x851, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x834, nullptr, 0);
		inst->AddMember(0x833, nullptr, 0);
		inst->AddMember(0x5b8, nullptr, 0);
		inst->AddMember(0x5b9, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x7fd, nullptr, 0);
		inst->AddMember(0x674, (char*)"false", 0);

		inst->AddMethod(0x13a, &Handler_7F4770, &State_7F4800);
		inst->AddMethod(0x13b, &Handler_7F4770, &State_7F4890);
		inst->AddMethod(0x13c, &Handler_7F4770, &State_7F5C70);
		inst->AddMethod(0x13e, &Handler_7F4770, &State_7F5EF0);
		inst->AddMethod(0x144, &Handler_7F4770, &State_7F5460);
		inst->AddMethod(0x161, &Handler_7F4770, &State_7F5BD0);
		inst->AddMethod(0x1d7, &Handler_7F4770, &State_7F5DA0);
		inst->AddMethod(0x1e7, &Handler_7F4770, &State_7F47F0);
		inst->AddMethod(0x216, &Handler_7F4770, &State_7F55E0);
		inst->AddMethod(0x218, &Handler_7F4A00, &State_7F5380);
		inst->AddMethod(0x21f, &Handler_7F53B0, &State_7F5420);
		inst->AddMethod(0x220, &Handler_7F53B0, &State_7F5440);
		inst->AddMethod(0x226, &Handler_7F4770, &State_7F55B0);
		inst->AddMethod(0x227, &Handler_7F4770, &State_7F4910);
		inst->AddMethod(0x227, &Handler_7F5640, &State_7F4980);

		inst->AddLocal(&Handler_7F4770, tINTEGER);
		inst->AddLocal(&Handler_7F4770, tTRUTH);
		inst->AddLocal(&Handler_7F4770, tINTEGER);
		inst->AddLocal(&Handler_7F5640, tNUMBER);
		inst->AddLocal(&Handler_7F5640, nullptr);
		inst->AddLocal(&Handler_7F4A00, tINTEGER);
		inst->AddLocal(&Handler_7F53B0, tINTEGER);
		inst->AddLocal(&Handler_7F53B0, tINTEGER);
		inst->AddLocal(&Handler_7F3FC0, nullptr);

		//  TODO: unported 15 method handler(s) and 9 local(s) and field_60 handler (native @0x7F4770).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Condition::Create();
