// weapon_shell_move_ctrl script class. Native ctor @0x84F5E0: Scriptbaked
// ctor 0x48A530 ("weapon_shell_move_ctrl", "Node", 0, 1),
// field_60 = 0x849200, 19 AddMember calls (native order),
// 7 AddMethod calls (push order state, thread, id) and
// 31 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x849200, state 0x84B3D0
//   method 0x161: thread 0x849200, state 0x849B60
//   method 0x4cd: thread 0x849200, state 0x849270
//   method 0x4dc: thread 0x849200, state 0x84B420
//   method 0x4dd: thread 0x8492A0, state 0x84F420
//   method 0x4de: thread 0x84B800, state 0x84DD20
//   method 0x4de: thread 0x84DE70, state 0x84F2F0
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x849200.
class weapon_shell_move_ctrl : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x849200 when park-shaped,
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

	//  Purpose: park field_60 and thread handler and local proc @0x849200 (methods 0x13b, 0x161, 0x4cd, 0x4dc). Native body is the shared park shape; body in ParkHandler.
	static void Handler_849200(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: thread handler and local proc @0x8492A0 (methods 0x4dd). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_8492A0(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x84B800 (methods 0x4de). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_84B800(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x84DE70 (methods 0x4de). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_84DE70(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x84B3D0 for method(s) 0x13b.
	//  TODO: state body not yet ported (wave 3).
	static void State_84B3D0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x849B60 for method(s) 0x161.
	//  TODO: state body not yet ported (wave 3).
	static void State_849B60(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x849270 for method(s) 0x4cd.
	//  TODO: state body not yet ported (wave 3).
	static void State_849270(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x84B420 for method(s) 0x4dc.
	//  TODO: state body not yet ported (wave 3).
	static void State_84B420(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x84F420 for method(s) 0x4dd.
	//  TODO: state body not yet ported (wave 3).
	static void State_84F420(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x84DD20 for method(s) 0x4de.
	//  TODO: state body not yet ported (wave 3).
	static void State_84DD20(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x84F2F0 for method(s) 0x4de.
	//  TODO: state body not yet ported (wave 3).
	static void State_84F2F0(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("weapon_shell_move_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x849200 (native ctor).
		inst->SetField60(&Handler_849200);

		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x7d7, nullptr, 0);
		inst->AddMember(0x10fb, nullptr, 0);
		inst->AddMember(0x10fc, nullptr, 0);
		inst->AddMember(0x10fd, nullptr, 0);
		inst->AddMember(0x10fe, nullptr, 0);
		inst->AddMember(0x10ff, nullptr, 0);
		inst->AddMember(0xa69, nullptr, 0);
		inst->AddMember(0xa67, nullptr, 0);
		inst->AddMember(0xa68, nullptr, 0);
		inst->AddMember(0x1100, nullptr, 0);
		inst->AddMember(0x1101, nullptr, 0);
		inst->AddMember(0xa6c, nullptr, 0);
		inst->AddMember(0xa6a, nullptr, 0);
		inst->AddMember(0xa6b, nullptr, 0);
		inst->AddMember(0x1102, nullptr, 0);
		inst->AddMember(0x1103, nullptr, 0);
		inst->AddMember(0x1104, nullptr, 0);
		inst->AddMember(0x1105, nullptr, 0);

		inst->AddMethod(0x13b, &Handler_849200, &State_84B3D0);
		inst->AddMethod(0x161, &Handler_849200, &State_849B60);
		inst->AddMethod(0x4cd, &Handler_849200, &State_849270);
		inst->AddMethod(0x4dc, &Handler_849200, &State_84B420);
		inst->AddMethod(0x4dd, &Handler_8492A0, &State_84F420);
		inst->AddMethod(0x4de, &Handler_84B800, &State_84DD20);
		inst->AddMethod(0x4de, &Handler_84DE70, &State_84F2F0);

		inst->AddLocal(&Handler_849200, nullptr);
		inst->AddLocal(&Handler_8492A0, nullptr);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tINTEGER);
		inst->AddLocal(&Handler_84B800, tTRUTH);
		inst->AddLocal(&Handler_84B800, tTRUTH);
		inst->AddLocal(&Handler_84B800, tVECTOR);
		inst->AddLocal(&Handler_84B800, tVECTOR);
		inst->AddLocal(&Handler_84B800, tVECTOR);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tVECTOR);
		inst->AddLocal(&Handler_84B800, tTRUTH);
		inst->AddLocal(&Handler_84B800, tVECTOR);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tTRUTH);

		//  TODO: unported 7 method handler(s) and 30 local(s).
		inst->CalculateSize();
		
		return inst;
	};
};

weapon_shell_move_ctrl::Create();
