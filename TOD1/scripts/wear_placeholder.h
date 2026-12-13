// wear_placeholder script class. Native ctor @0x8506E0: Scriptbaked
// ctor 0x48A530 ("wear_placeholder", "PlaceHolder", 0, 1),
// field_60 = 0x84FDD0, 18 AddMember calls (native order),
// 11 AddMethod calls (push order state, thread, id) and
// 7 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x105: thread 0x84FDD0, state 0x84FFE0
//   method 0x13a: thread 0x84FDD0, state 0x84FE50
//   method 0x13c: thread 0x84FDD0, state 0x84FE90
//   method 0x144: thread 0x84FDD0, state 0x8505E0
//   method 0x184: thread 0x8500E0, state 0x850360
//   method 0x249: thread 0x84FDD0, state 0x850000
//   method 0x24a: thread 0x8500E0, state 0x8503A0
//   method 0x2ab: thread 0x8500E0, state 0x850640
//   method 0x300: thread 0x84FDD0, state 0x850600
//   method 0x301: thread 0x84FDD0, state 0x850080
//   method 0x302: thread 0x8500E0, state 0x850680
class wear_placeholder : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x84FDD0 (methods 0x105, 0x13a, 0x13c, 0x144, 0x249, 0x300, 0x301). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_84FDD0(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x8500E0 (methods 0x184, 0x24a, 0x2ab, 0x302). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_8500E0(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x84FA40. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_84FA40(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x84FFE0 for method(s) 0x105.
	//  TODO: state body not yet ported (wave 3).
	static void State_84FFE0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x84FE50 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_84FE50(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x84FE90 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_84FE90(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8505E0 for method(s) 0x144.
	//  TODO: state body not yet ported (wave 3).
	static void State_8505E0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x850360 for method(s) 0x184.
	//  TODO: state body not yet ported (wave 3).
	static void State_850360(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x850000 for method(s) 0x249.
	//  TODO: state body not yet ported (wave 3).
	static void State_850000(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8503A0 for method(s) 0x24a.
	//  TODO: state body not yet ported (wave 3).
	static void State_8503A0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x850640 for method(s) 0x2ab.
	//  TODO: state body not yet ported (wave 3).
	static void State_850640(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x850600 for method(s) 0x300.
	//  TODO: state body not yet ported (wave 3).
	static void State_850600(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x850080 for method(s) 0x301.
	//  TODO: state body not yet ported (wave 3).
	static void State_850080(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x850680 for method(s) 0x302.
	//  TODO: state body not yet ported (wave 3).
	static void State_850680(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("wear_placeholder", "PlaceHolder", false, true);

		//  *(inst+0x60) = 0x84FDD0 (native ctor).
		inst->SetField60(&Handler_84FDD0);

		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"5", 0);
		inst->AddMember(0x27f, (char*)"4", 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x281, (char*)"0", 0);
		inst->AddMember(0x283, (char*)"false", 0);
		inst->AddMember(0x284, (char*)"0.000000", 0);
		inst->AddMember(0x1f0, nullptr, 0);
		inst->AddMember(0xa7c, nullptr, 0);
		inst->AddMember(0xa73, nullptr, 0);
		inst->AddMember(0x280, (char*)"0", 0);
		inst->AddMember(0xa7d, nullptr, 0);
		inst->AddMember(0xa7e, (char*)"true", 0);
		inst->AddMember(0xa7f, nullptr, 0);
		inst->AddMember(0xa80, nullptr, 0);
		inst->AddMember(0xa81, (char*)"-1", 0);
		inst->AddMember(0xa82, nullptr, 0);

		inst->AddMethod(0x105, &Handler_84FDD0, &State_84FFE0);
		inst->AddMethod(0x13a, &Handler_84FDD0, &State_84FE50);
		inst->AddMethod(0x13c, &Handler_84FDD0, &State_84FE90);
		inst->AddMethod(0x144, &Handler_84FDD0, &State_8505E0);
		inst->AddMethod(0x184, &Handler_8500E0, &State_850360);
		inst->AddMethod(0x249, &Handler_84FDD0, &State_850000);
		inst->AddMethod(0x24a, &Handler_8500E0, &State_8503A0);
		inst->AddMethod(0x2ab, &Handler_8500E0, &State_850640);
		inst->AddMethod(0x300, &Handler_84FDD0, &State_850600);
		inst->AddMethod(0x301, &Handler_84FDD0, &State_850080);
		inst->AddMethod(0x302, &Handler_8500E0, &State_850680);

		inst->AddLocal(&Handler_84FDD0, nullptr);
		inst->AddLocal(&Handler_84FDD0, nullptr);
		inst->AddLocal(&Handler_84FDD0, nullptr);
		inst->AddLocal(&Handler_84FA40, nullptr);
		inst->AddLocal(&Handler_8500E0, tINTEGER);
		inst->AddLocal(&Handler_8500E0, nullptr);
		inst->AddLocal(&Handler_8500E0, tINTEGER);

		//  TODO: unported 11 method handler(s) and 7 local(s) and field_60 handler (native @0x84FDD0).
		inst->CalculateSize();
		
		return inst;
	};
};

wear_placeholder::Create();
