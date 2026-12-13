// weapon_placeholder script class. Native ctor @0x843A60: Scriptbaked
// ctor 0x48A530 ("weapon_placeholder", "WeaponPlaceHolder", 0, 1),
// field_60 = 0x8430F0, 11 AddMember calls (native order),
// 12 AddMethod calls (push order state, thread, id) and
// 8 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x105: thread 0x8430F0, state 0x843380
//   method 0x13a: thread 0x8430F0, state 0x843210
//   method 0x13c: thread 0x8430F0, state 0x843270
//   method 0x144: thread 0x8430F0, state 0x843910
//   method 0x161: thread 0x8430F0, state 0x843250
//   method 0x1e7: thread 0x8430F0, state 0x843170
//   method 0x249: thread 0x8430F0, state 0x8433A0
//   method 0x24a: thread 0x843480, state 0x843700
//   method 0x2ab: thread 0x843480, state 0x843970
//   method 0x300: thread 0x8430F0, state 0x843930
//   method 0x301: thread 0x8430F0, state 0x843420
//   method 0x302: thread 0x843480, state 0x8439D0
class weapon_placeholder : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x8430F0 (methods 0x105, 0x13a, 0x13c, 0x144, 0x161, 0x1e7, 0x249, 0x300, 0x301). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_8430F0(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x843480 (methods 0x24a, 0x2ab, 0x302). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_843480(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x842CA0. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_842CA0(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x842D20. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_842D20(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x843380 for method(s) 0x105.
	//  TODO: state body not yet ported (wave 3).
	static void State_843380(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x843210 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_843210(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x843270 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_843270(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x843910 for method(s) 0x144.
	//  TODO: state body not yet ported (wave 3).
	static void State_843910(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x843250 for method(s) 0x161.
	//  TODO: state body not yet ported (wave 3).
	static void State_843250(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x843170 for method(s) 0x1e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_843170(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8433A0 for method(s) 0x249.
	//  TODO: state body not yet ported (wave 3).
	static void State_8433A0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x843700 for method(s) 0x24a.
	//  TODO: state body not yet ported (wave 3).
	static void State_843700(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x843970 for method(s) 0x2ab.
	//  TODO: state body not yet ported (wave 3).
	static void State_843970(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x843930 for method(s) 0x300.
	//  TODO: state body not yet ported (wave 3).
	static void State_843930(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x843420 for method(s) 0x301.
	//  TODO: state body not yet ported (wave 3).
	static void State_843420(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8439D0 for method(s) 0x302.
	//  TODO: state body not yet ported (wave 3).
	static void State_8439D0(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("weapon_placeholder", "WeaponPlaceHolder", false, true);

		//  *(inst+0x60) = 0x8430F0 (native ctor).
		inst->SetField60(&Handler_8430F0);

		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0xa84, nullptr, 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0xa7f, nullptr, 0);
		inst->AddMember(0xa80, nullptr, 0);
		inst->AddMember(0xa71, (char*)"false", 0);
		inst->AddMember(0xa72, nullptr, 0);
		inst->AddMember(0xa85, (char*)"-1", 0);
		inst->AddMember(0xa86, (char*)"-1", 0);
		inst->AddMember(0xa87, nullptr, 0);

		inst->AddMethod(0x105, &Handler_8430F0, &State_843380);
		inst->AddMethod(0x13a, &Handler_8430F0, &State_843210);
		inst->AddMethod(0x13c, &Handler_8430F0, &State_843270);
		inst->AddMethod(0x144, &Handler_8430F0, &State_843910);
		inst->AddMethod(0x161, &Handler_8430F0, &State_843250);
		inst->AddMethod(0x1e7, &Handler_8430F0, &State_843170);
		inst->AddMethod(0x249, &Handler_8430F0, &State_8433A0);
		inst->AddMethod(0x24a, &Handler_843480, &State_843700);
		inst->AddMethod(0x2ab, &Handler_843480, &State_843970);
		inst->AddMethod(0x300, &Handler_8430F0, &State_843930);
		inst->AddMethod(0x301, &Handler_8430F0, &State_843420);
		inst->AddMethod(0x302, &Handler_843480, &State_8439D0);

		inst->AddLocal(&Handler_8430F0, nullptr);
		inst->AddLocal(&Handler_8430F0, nullptr);
		inst->AddLocal(&Handler_8430F0, nullptr);
		inst->AddLocal(&Handler_842CA0, nullptr);
		inst->AddLocal(&Handler_843480, tINTEGER);
		inst->AddLocal(&Handler_843480, nullptr);
		inst->AddLocal(&Handler_843480, tINTEGER);
		inst->AddLocal(&Handler_842D20, nullptr);

		//  TODO: unported 12 method handler(s) and 8 local(s) and field_60 handler (native @0x8430F0).
		inst->CalculateSize();
		
		return inst;
	};
};

weapon_placeholder::Create();
