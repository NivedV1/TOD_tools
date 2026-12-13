// tutorial_ctrl script class. Native ctor @0x801A20: Scriptbaked
// ctor 0x48A530 ("tutorial_ctrl", "Node", 0, 1),
// field_60 = 0x800F10, 4 AddMember calls (native order),
// 7 AddMethod calls (push order state, thread, id) and
// 8 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x800F10, state 0x801950
//   method 0x13c: thread 0x800F10, state 0x800F90
//   method 0x1e8: thread 0x801160, state 0x8011E0
//   method 0x1f0: thread 0x801160, state 0x8012E0
//   method 0x1f1: thread 0x801160, state 0x8019A0
//   method 0x1f2: thread 0x801160, state 0x801370
//   method 0x1f3: thread 0x801160, state 0x8019C0
class tutorial_ctrl : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x800F10 (methods 0x13a, 0x13c). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_800F10(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x801160 (methods 0x1e8, 0x1f0, 0x1f1, 0x1f2, 0x1f3). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_801160(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x8013F0. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_8013F0(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x801950 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_801950(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x800F90 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_800F90(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8011E0 for method(s) 0x1e8.
	//  TODO: state body not yet ported (wave 3).
	static void State_8011E0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8012E0 for method(s) 0x1f0.
	//  TODO: state body not yet ported (wave 3).
	static void State_8012E0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8019A0 for method(s) 0x1f1.
	//  TODO: state body not yet ported (wave 3).
	static void State_8019A0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x801370 for method(s) 0x1f2.
	//  TODO: state body not yet ported (wave 3).
	static void State_801370(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8019C0 for method(s) 0x1f3.
	//  TODO: state body not yet ported (wave 3).
	static void State_8019C0(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("tutorial_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x800F10 (native ctor).
		inst->SetField60(&Handler_800F10);

		inst->AddMember(0x7cb, nullptr, 0);
		inst->AddMember(0x7cc, nullptr, 0);
		inst->AddMember(0x7cd, nullptr, 0);
		inst->AddMember(0x7ce, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_800F10, &State_801950);
		inst->AddMethod(0x13c, &Handler_800F10, &State_800F90);
		inst->AddMethod(0x1e8, &Handler_801160, &State_8011E0);
		inst->AddMethod(0x1f0, &Handler_801160, &State_8012E0);
		inst->AddMethod(0x1f1, &Handler_801160, &State_8019A0);
		inst->AddMethod(0x1f2, &Handler_801160, &State_801370);
		inst->AddMethod(0x1f3, &Handler_801160, &State_8019C0);

		inst->AddLocal(&Handler_800F10, tINTEGER);
		inst->AddLocal(&Handler_800F10, tINTEGER);
		inst->AddLocal(&Handler_800F10, tTRUTH);
		inst->AddLocal(&Handler_801160, nullptr);
		inst->AddLocal(&Handler_801160, tINTEGER);
		inst->AddLocal(&Handler_801160, tINTEGER);
		inst->AddLocal(&Handler_8013F0, tINTEGER);
		inst->AddLocal(&Handler_8013F0, tINTEGER);

		//  TODO: unported 7 method handler(s) and 8 local(s) and field_60 handler (native @0x800F10).
		inst->CalculateSize();
		
		return inst;
	};
};

tutorial_ctrl::Create();
