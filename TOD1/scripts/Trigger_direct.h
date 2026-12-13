// Trigger_direct script class. Native ctor @0x7FBB20: Scriptbaked
// ctor 0x48A530 ("Trigger_direct", "Node", 0, 1),
// field_60 = 0x7FB2D0, 23 AddMember calls (native order),
// 8 AddMethod calls (push order state, thread, id) and
// 6 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7FB2D0, state 0x7FB350
//   method 0x13c: thread 0x7FB2D0, state 0x7FB6A0
//   method 0x204: thread 0x7FB1E0, state 0x7FB9A0
//   method 0x20a: thread 0x7FB1E0, state 0x7FBA60
//   method 0x20b: thread 0x7FB1E0, state 0x7FBAC0
//   method 0x218: thread 0x7FB1E0, state 0x7FB2A0
//   method 0x21a: thread 0x7FB1E0, state 0x7FBA00
//   method 0x21e: thread 0x7FB950, state 0x7FB980
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x7FB1E0.
class Trigger_direct : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x7FB2D0 when park-shaped,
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

	//  Purpose: field_60 and thread handler and local proc @0x7FB2D0 (methods 0x13a, 0x13c). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7FB2D0(ScriptThread*)
	{
	}

	//  Purpose: park thread handler and local proc @0x7FB1E0 (methods 0x204, 0x20a, 0x20b, 0x218, 0x21a). Native body is the shared park shape; body in ParkHandler.
	static void Handler_7FB1E0(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: thread handler and local proc @0x7FB950 (methods 0x21e). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7FB950(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x7FB7C0. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7FB7C0(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x7FB250. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7FB250(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7FB350 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FB350(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FB6A0 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FB6A0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FB9A0 for method(s) 0x204.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FB9A0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FBA60 for method(s) 0x20a.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FBA60(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FBAC0 for method(s) 0x20b.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FBAC0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FB2A0 for method(s) 0x218.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FB2A0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FBA00 for method(s) 0x21a.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FBA00(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FB980 for method(s) 0x21e.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FB980(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_direct", "Node", false, true);

		//  *(inst+0x60) = 0x7FB2D0 (native ctor).
		inst->SetField60(&Handler_7FB2D0);

		inst->AddMember(0x83e, nullptr, 0);
		inst->AddMember(0x83f, (char*)"6", 0);
		inst->AddMember(0x6a8, nullptr, 0);
		inst->AddMember(0x6a9, (char*)"false", 0);
		inst->AddMember(0x840, (char*)"1.000000", 0);
		inst->AddMember(0x841, (char*)"false", 0);
		inst->AddMember(0x842, (char*)"false", 0);
		inst->AddMember(0x843, (char*)"true", 0);
		inst->AddMember(0x844, (char*)"false", 0);
		inst->AddMember(0x5b9, (char*)"true", 0);
		inst->AddMember(0x845, nullptr, 0);
		inst->AddMember(0x846, (char*)"", 0);
		inst->AddMember(0x847, (char*)"", 0);
		inst->AddMember(0x848, (char*)"", 0);
		inst->AddMember(0x849, (char*)"", 0);
		inst->AddMember(0x84a, (char*)"", 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x84b, (char*)"false", 0);
		inst->AddMember(0x84c, nullptr, 0);
		inst->AddMember(0x84d, nullptr, 0);
		inst->AddMember(0x677, nullptr, 0);
		inst->AddMember(0x84e, nullptr, 0);
		inst->AddMember(0x802, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_7FB2D0, &State_7FB350);
		inst->AddMethod(0x13c, &Handler_7FB2D0, &State_7FB6A0);
		inst->AddMethod(0x204, &Handler_7FB1E0, &State_7FB9A0);
		inst->AddMethod(0x20a, &Handler_7FB1E0, &State_7FBA60);
		inst->AddMethod(0x20b, &Handler_7FB1E0, &State_7FBAC0);
		inst->AddMethod(0x218, &Handler_7FB1E0, &State_7FB2A0);
		inst->AddMethod(0x21a, &Handler_7FB1E0, &State_7FBA00);
		inst->AddMethod(0x21e, &Handler_7FB950, &State_7FB980);

		inst->AddLocal(&Handler_7FB2D0, nullptr);
		inst->AddLocal(&Handler_7FB2D0, nullptr);
		inst->AddLocal(&Handler_7FB1E0, nullptr);
		inst->AddLocal(&Handler_7FB7C0, nullptr);
		inst->AddLocal(&Handler_7FB250, nullptr);
		inst->AddLocal(&Handler_7FB950, tINTEGER);

		//  TODO: unported 8 method handler(s) and 5 local(s) and field_60 handler (native @0x7FB2D0).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_direct::Create();
