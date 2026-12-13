// vaporize_object_placeholder script class. Native ctor @0x802820: Scriptbaked
// ctor 0x48A530 ("vaporize_object_placeholder", "PlaceHolder", 0, 1),
// field_60 = 0x802070, 14 AddMember calls (native order),
// 7 AddMethod calls (push order state, thread, id) and
// 3 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x802070, state 0x8025C0
//   method 0x13c: thread 0x802070, state 0x8020E0
//   method 0x144: thread 0x802070, state 0x802600
//   method 0x184: thread 0x802620, state 0x802740
//   method 0x2ab: thread 0x802620, state 0x802700
//   method 0x300: thread 0x802180, state 0x8027E0
//   method 0x302: thread 0x802620, state 0x802780
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x802070.
class vaporize_object_placeholder : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x802070 when park-shaped,
	//  plus any byte-identical siblings): state 0 falls through,
	//  states 1/2 pop-wait via @48E8F0(2) (-1 pops the callstack,
	//  1 returns), any other state pops the callstack; park
	//  epilogue state=1, sleep flags, scene-time read, sleep-until
	//  -1 (HUD_menues Handler_6D8360 shape, same as
	//  Trigger_Root_Menu::ParkHandler).
	static void ParkHandler(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park field_60 and thread handler and local proc @0x802070 (methods 0x13a, 0x13c, 0x144). Native body is the shared park shape; body in ParkHandler.
	static void Handler_802070(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: thread handler and local proc @0x802620 (methods 0x184, 0x2ab, 0x302). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_802620(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x802180 (methods 0x300). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_802180(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x8025C0 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_8025C0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8020E0 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_8020E0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x802600 for method(s) 0x144.
	//  TODO: state body not yet ported (wave 3).
	static void State_802600(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x802740 for method(s) 0x184.
	//  TODO: state body not yet ported (wave 3).
	static void State_802740(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x802700 for method(s) 0x2ab.
	//  TODO: state body not yet ported (wave 3).
	static void State_802700(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8027E0 for method(s) 0x300.
	//  TODO: state body not yet ported (wave 3).
	static void State_8027E0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x802780 for method(s) 0x302.
	//  TODO: state body not yet ported (wave 3).
	static void State_802780(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("vaporize_object_placeholder", "PlaceHolder", false, true);

		//  *(inst+0x60) = 0x802070 (native ctor).
		inst->SetField60(&Handler_802070);

		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"3", 0);
		inst->AddMember(0x27f, (char*)"7", 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x281, (char*)"0", 0);
		inst->AddMember(0x283, (char*)"false", 0);
		inst->AddMember(0x284, (char*)"0.000000", 0);
		inst->AddMember(0x1f0, nullptr, 0);
		inst->AddMember(0xaa1, nullptr, 0);
		inst->AddMember(0x280, (char*)"0", 0);
		inst->AddMember(0xa7d, nullptr, 0);
		inst->AddMember(0xa89, (char*)"false", 0);
		inst->AddMember(0xa8a, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_802070, &State_8025C0);
		inst->AddMethod(0x13c, &Handler_802070, &State_8020E0);
		inst->AddMethod(0x144, &Handler_802070, &State_802600);
		inst->AddMethod(0x184, &Handler_802620, &State_802740);
		inst->AddMethod(0x2ab, &Handler_802620, &State_802700);
		inst->AddMethod(0x300, &Handler_802180, &State_8027E0);
		inst->AddMethod(0x302, &Handler_802620, &State_802780);

		inst->AddLocal(&Handler_802070, nullptr);
		inst->AddLocal(&Handler_802180, nullptr);
		inst->AddLocal(&Handler_802620, tINTEGER);

		//  TODO: unported 7 method handler(s) and 2 local(s).
		inst->CalculateSize();
		
		return inst;
	};
};

vaporize_object_placeholder::Create();
