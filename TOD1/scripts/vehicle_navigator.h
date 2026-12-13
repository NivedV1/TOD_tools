// vehicle_navigator script class. Native ctor @0x814BC0: Scriptbaked
// ctor 0x48A530 ("vehicle_navigator", "Node", 0, 1),
// field_60 = 0x8112C0, 9 AddMember calls (native order),
// 15 AddMethod calls (push order state, thread, id) and
// 40 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x90: thread 0x810AA0, state 0x810D90
//   method 0x91: thread 0x810AA0, state 0x810EF0
//   method 0x11e: thread 0x810A50, state 0x811290
//   method 0x13a: thread 0x8112C0, state 0x811340
//   method 0x15b: thread 0x810AA0, state 0x810B30
//   method 0x15f: thread 0x810AA0, state 0x810D10
//   method 0x16a: thread 0x810AA0, state 0x810B60
//   method 0x16c: thread 0x811AE0, state 0x814A40
//   method 0x16c: thread 0x811380, state 0x811AB0
//   method 0x16c: thread 0x810AA0, state 0x810FD0
//   method 0x16e: thread 0x810AA0, state 0x810F50
//   method 0x16f: thread 0x810AA0, state 0x810F90
//   method 0x170: thread 0x810AA0, state 0x814BC0
//   method 0x171: thread 0x811AE0, state 0x814A70
//   method 0x172: thread 0x811100, state 0x814B90
class vehicle_navigator : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x8112C0 (methods 0x13a). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_8112C0(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x810AA0 (methods 0x90, 0x91, 0x15b, 0x15f, 0x16a, 0x16c, 0x16e, 0x16f, 0x170). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_810AA0(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x810A50 (methods 0x11e). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_810A50(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x811AE0 (methods 0x16c, 0x171). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_811AE0(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x811380 (methods 0x16c). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_811380(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x811100 (methods 0x172). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_811100(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x810D90 for method(s) 0x90.
	//  TODO: state body not yet ported (wave 3).
	static void State_810D90(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x810EF0 for method(s) 0x91.
	//  TODO: state body not yet ported (wave 3).
	static void State_810EF0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x811290 for method(s) 0x11e.
	//  TODO: state body not yet ported (wave 3).
	static void State_811290(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x811340 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_811340(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x810B30 for method(s) 0x15b.
	//  TODO: state body not yet ported (wave 3).
	static void State_810B30(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x810D10 for method(s) 0x15f.
	//  TODO: state body not yet ported (wave 3).
	static void State_810D10(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x810B60 for method(s) 0x16a.
	//  TODO: state body not yet ported (wave 3).
	static void State_810B60(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x814A40 for method(s) 0x16c.
	//  TODO: state body not yet ported (wave 3).
	static void State_814A40(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x811AB0 for method(s) 0x16c.
	//  TODO: state body not yet ported (wave 3).
	static void State_811AB0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x810FD0 for method(s) 0x16c.
	//  TODO: state body not yet ported (wave 3).
	static void State_810FD0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x810F50 for method(s) 0x16e.
	//  TODO: state body not yet ported (wave 3).
	static void State_810F50(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x810F90 for method(s) 0x16f.
	//  TODO: state body not yet ported (wave 3).
	static void State_810F90(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x814BC0 for method(s) 0x170.
	//  TODO: state body not yet ported (wave 3).
	static void State_814BC0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x814A70 for method(s) 0x171.
	//  TODO: state body not yet ported (wave 3).
	static void State_814A70(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x814B90 for method(s) 0x172.
	//  TODO: state body not yet ported (wave 3).
	static void State_814B90(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("vehicle_navigator", "Node", false, true);

		//  *(inst+0x60) = 0x8112C0 (native ctor).
		inst->SetField60(&Handler_8112C0);

		inst->AddMember(0x651, nullptr, 0);
		inst->AddMember(0x652, nullptr, 0);
		inst->AddMember(0x653, nullptr, 0);
		inst->AddMember(0x654, nullptr, 0);
		inst->AddMember(0x655, nullptr, 0);
		inst->AddMember(0x656, nullptr, 0);
		inst->AddMember(0x657, nullptr, 0);
		inst->AddMember(0x658, nullptr, 0);
		inst->AddMember(0x659, nullptr, 0);

		inst->AddMethod(0x90, &Handler_810AA0, &State_810D90);
		inst->AddMethod(0x91, &Handler_810AA0, &State_810EF0);
		inst->AddMethod(0x11e, &Handler_810A50, &State_811290);
		inst->AddMethod(0x13a, &Handler_8112C0, &State_811340);
		inst->AddMethod(0x15b, &Handler_810AA0, &State_810B30);
		inst->AddMethod(0x15f, &Handler_810AA0, &State_810D10);
		inst->AddMethod(0x16a, &Handler_810AA0, &State_810B60);
		inst->AddMethod(0x16c, &Handler_811AE0, &State_814A40);
		inst->AddMethod(0x16c, &Handler_811380, &State_811AB0);
		inst->AddMethod(0x16c, &Handler_810AA0, &State_810FD0);
		inst->AddMethod(0x16e, &Handler_810AA0, &State_810F50);
		inst->AddMethod(0x16f, &Handler_810AA0, &State_810F90);
		inst->AddMethod(0x170, &Handler_810AA0, &State_814BC0);
		inst->AddMethod(0x171, &Handler_811AE0, &State_814A70);
		inst->AddMethod(0x172, &Handler_811100, &State_814B90);

		inst->AddLocal(&Handler_8112C0, tTRUTH);
		inst->AddLocal(&Handler_810A50, nullptr);
		inst->AddLocal(&Handler_810AA0, nullptr);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tVECTOR);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tTRUTH);
		inst->AddLocal(&Handler_811AE0, tTRUTH);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tTRUTH);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, nullptr);
		inst->AddLocal(&Handler_811AE0, tINTEGER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tVECTOR);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tVECTOR);
		inst->AddLocal(&Handler_811AE0, tQUATERNION);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tTRUTH);
		inst->AddLocal(&Handler_811AE0, tTRUTH);
		inst->AddLocal(&Handler_811AE0, tTRUTH);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811100, nullptr);
		inst->AddLocal(&Handler_811380, tTRUTH);
		inst->AddLocal(&Handler_811380, tNUMBER);
		inst->AddLocal(&Handler_811380, nullptr);
		inst->AddLocal(&Handler_811380, tINTEGER);
		inst->AddLocal(&Handler_811380, tINTEGER);

		//  TODO: unported 15 method handler(s) and 40 local(s) and field_60 handler (native @0x8112C0).
		inst->CalculateSize();
		
		return inst;
	};
};

vehicle_navigator::Create();
