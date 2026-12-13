// Trigger_Condition_Vehicle script class. Native ctor @0x7FAEA0: Scriptbaked
// ctor 0x48A530 ("Trigger_Condition_Vehicle", "Node", 0, 1),
// field_60 = 0x7FA680, 16 AddMember calls (native order),
// 12 AddMethod calls (push order state, thread, id) and
// 8 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7FA680, state 0x7FA700
//   method 0x13c: thread 0x7FA680, state 0x7FA790
//   method 0x13e: thread 0x7FA680, state 0x7FAEA0
//   method 0x13e: thread 0x7FA140, state 0x7FACE0
//   method 0x144: thread 0x7FA680, state 0x7FA890
//   method 0x161: thread 0x7FA680, state 0x7FAE70
//   method 0x1d7: thread 0x7FA680, state 0x7FADD0
//   method 0x1e7: thread 0x7FA680, state 0x7FA9C0
//   method 0x215: thread 0x7FA680, state 0x7FA9D0
//   method 0x218: thread 0x7FA140, state 0x7FA650
//   method 0x21f: thread 0x7FAD20, state 0x7FAD90
//   method 0x220: thread 0x7FAD20, state 0x7FADB0
class Trigger_Condition_Vehicle : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x7FA680 (methods 0x13a, 0x13c, 0x13e, 0x144, 0x161, 0x1d7, 0x1e7, 0x215). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7FA680(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x7FA140 (methods 0x13e, 0x218). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7FA140(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x7FAD20 (methods 0x21f, 0x220). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7FAD20(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x7FAA40. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7FAA40(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x7FA2A0. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7FA2A0(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7FA700 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FA700(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FA790 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FA790(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FAEA0 for method(s) 0x13e.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FAEA0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FACE0 for method(s) 0x13e.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FACE0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FA890 for method(s) 0x144.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FA890(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FAE70 for method(s) 0x161.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FAE70(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FADD0 for method(s) 0x1d7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FADD0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FA9C0 for method(s) 0x1e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FA9C0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FA9D0 for method(s) 0x215.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FA9D0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FA650 for method(s) 0x218.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FA650(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FAD90 for method(s) 0x21f.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FAD90(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FADB0 for method(s) 0x220.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FADB0(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Condition_Vehicle", "Node", false, true);

		//  *(inst+0x60) = 0x7FA680 (native ctor).
		inst->SetField60(&Handler_7FA680);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x836, nullptr, 0);
		inst->AddMember(0x84f, (char*)"", 0);
		inst->AddMember(0x850, (char*)"", 0);
		inst->AddMember(0x835, (char*)"11", 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x851, nullptr, 0);
		inst->AddMember(0x852, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5bd, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x824, nullptr, 0);
		inst->AddMember(0x834, nullptr, 0);
		inst->AddMember(0x833, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_7FA680, &State_7FA700);
		inst->AddMethod(0x13c, &Handler_7FA680, &State_7FA790);
		inst->AddMethod(0x13e, &Handler_7FA680, &State_7FAEA0);
		inst->AddMethod(0x13e, &Handler_7FA140, &State_7FACE0);
		inst->AddMethod(0x144, &Handler_7FA680, &State_7FA890);
		inst->AddMethod(0x161, &Handler_7FA680, &State_7FAE70);
		inst->AddMethod(0x1d7, &Handler_7FA680, &State_7FADD0);
		inst->AddMethod(0x1e7, &Handler_7FA680, &State_7FA9C0);
		inst->AddMethod(0x215, &Handler_7FA680, &State_7FA9D0);
		inst->AddMethod(0x218, &Handler_7FA140, &State_7FA650);
		inst->AddMethod(0x21f, &Handler_7FAD20, &State_7FAD90);
		inst->AddMethod(0x220, &Handler_7FAD20, &State_7FADB0);

		inst->AddLocal(&Handler_7FA680, tINTEGER);
		inst->AddLocal(&Handler_7FA680, tTRUTH);
		inst->AddLocal(&Handler_7FA680, tINTEGER);
		inst->AddLocal(&Handler_7FAA40, nullptr);
		inst->AddLocal(&Handler_7FA140, nullptr);
		inst->AddLocal(&Handler_7FAD20, tINTEGER);
		inst->AddLocal(&Handler_7FAD20, tINTEGER);
		inst->AddLocal(&Handler_7FA2A0, nullptr);

		//  TODO: unported 12 method handler(s) and 8 local(s) and field_60 handler (native @0x7FA680).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Condition_Vehicle::Create();
