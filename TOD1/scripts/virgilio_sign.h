// virgilio_sign script class. Native ctor @0x8343A0: Scriptbaked
// ctor 0x48A530 ("virgilio_sign", "Node", 0, 1),
// field_60 = 0x833390, 5 AddMember calls (native order),
// 5 AddMethod calls (push order state, thread, id) and
// 11 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0xd7: thread 0x834310, state 0x833350
//   method 0x13a: thread 0x833390, state 0x833410
//   method 0x13b: thread 0x833390, state 0x833490
//   method 0x161: thread 0x833390, state 0x834370
//   method 0x525: thread 0x8334C0, state 0x8341A0
class virgilio_sign : public Scriptbaked
{
public:
	//  Purpose: field_60 and thread handler and local proc @0x833390 (methods 0x13a, 0x13b, 0x161). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_833390(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x834310 (methods 0xd7). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_834310(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x8334C0 (methods 0x525). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_8334C0(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x833350 for method(s) 0xd7.
	//  TODO: state body not yet ported (wave 3).
	static void State_833350(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x833410 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_833410(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x833490 for method(s) 0x13b.
	//  TODO: state body not yet ported (wave 3).
	static void State_833490(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x834370 for method(s) 0x161.
	//  TODO: state body not yet ported (wave 3).
	static void State_834370(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8341A0 for method(s) 0x525.
	//  TODO: state body not yet ported (wave 3).
	static void State_8341A0(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("virgilio_sign", "Node", false, true);

		//  *(inst+0x60) = 0x833390 (native ctor).
		inst->SetField60(&Handler_833390);

		inst->AddMember(0x373, (char*)"6", 0);
		inst->AddMember(0x36e, (char*)"6", 0);
		inst->AddMember(0x12d8, nullptr, 0);
		inst->AddMember(0x2a8, (char*)"2", 0);
		inst->AddMember(0x6ed, (char*)"false", 0);

		inst->AddMethod(0xd7, &Handler_834310, &State_833350);
		inst->AddMethod(0x13a, &Handler_833390, &State_833410);
		inst->AddMethod(0x13b, &Handler_833390, &State_833490);
		inst->AddMethod(0x161, &Handler_833390, &State_834370);
		inst->AddMethod(0x525, &Handler_8334C0, &State_8341A0);

		inst->AddLocal(&Handler_833390, nullptr);
		inst->AddLocal(&Handler_834310, nullptr);
		inst->AddLocal(&Handler_8334C0, tNUMBER);
		inst->AddLocal(&Handler_8334C0, tNUMBER);
		inst->AddLocal(&Handler_8334C0, tNUMBER);
		inst->AddLocal(&Handler_8334C0, tNUMBER);
		inst->AddLocal(&Handler_8334C0, tNUMBER);
		inst->AddLocal(&Handler_8334C0, tNUMBER);
		inst->AddLocal(&Handler_8334C0, tVECTOR);
		inst->AddLocal(&Handler_8334C0, tQUATERNION);
		inst->AddLocal(&Handler_8334C0, tQUATERNION);

		//  TODO: unported 5 method handler(s) and 11 local(s) and field_60 handler (native @0x833390).
		inst->CalculateSize();
		
		return inst;
	};
};

virgilio_sign::Create();
