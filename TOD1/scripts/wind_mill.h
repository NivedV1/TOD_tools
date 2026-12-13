// wind_mill script class. Native ctor @0x8512C0: Scriptbaked
// ctor 0x48A530 ("wind_mill", "Node", 0, 1),
// field_60 = 0x8509E0, 2 AddMember calls (native order),
// 2 AddMethod calls (push order state, thread, id) and
// 6 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x8509E0, state 0x850A50
//   method 0x161: thread 0x8509E0, state 0x851290
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x8509E0.
class wind_mill : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x8509E0 when park-shaped,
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

	//  Purpose: park field_60 and thread handler and local proc @0x8509E0 (methods 0x13a, 0x161). Native body is the shared park shape; body in ParkHandler.
	static void Handler_8509E0(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: local proc @0x850AC0. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_850AC0(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x850A50 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_850A50(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x851290 for method(s) 0x161.
	//  TODO: state body not yet ported (wave 3).
	static void State_851290(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("wind_mill", "Node", false, true);

		//  *(inst+0x60) = 0x8509E0 (native ctor).
		inst->SetField60(&Handler_8509E0);

		inst->AddMember(0x12d7, nullptr, 0);
		inst->AddMember(0x9d1, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_8509E0, &State_850A50);
		inst->AddMethod(0x161, &Handler_8509E0, &State_851290);

		inst->AddLocal(&Handler_8509E0, nullptr);
		inst->AddLocal(&Handler_850AC0, tNUMBER);
		inst->AddLocal(&Handler_850AC0, tNUMBER);
		inst->AddLocal(&Handler_850AC0, tVECTOR);
		inst->AddLocal(&Handler_850AC0, tQUATERNION);
		inst->AddLocal(&Handler_850AC0, tQUATERNION);

		//  TODO: unported 2 method handler(s) and 5 local(s).
		inst->CalculateSize();
		
		return inst;
	};
};

wind_mill::Create();
