// Trigger_Root_Mission script class. Native ctor @0x800440: Scriptbaked
// ctor 0x48A530 ("Trigger_Root_Mission", "Node", 0, 1),
// field_60 = 0x7FFB60, 11 AddMember calls (native order),
// 8 AddMethod calls (push order state, thread, id) and
// 5 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7FFB60, state 0x8003D0
//   method 0x1d7: thread 0x7FFB60, state 0x800080
//   method 0x204: thread 0x7FFCF0, state 0x7FFEA0
//   method 0x205: thread 0x7FFCF0, state 0x7FFFC0
//   method 0x209: thread 0x7FFBD0, state 0x7FFE70
//   method 0x20a: thread 0x7FFCF0, state 0x7FFF00
//   method 0x20b: thread 0x7FFCF0, state 0x7FFF60
//   method 0x20c: thread 0x7FFCF0, state 0x800020
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x7FFB60, 0x7FFCF0, 0x7FFBD0.
class Trigger_Root_Mission : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x7FFB60 when park-shaped,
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

	//  Purpose: park field_60 and thread handler and local proc @0x7FFB60 (methods 0x13a, 0x1d7). Native body is the shared park shape; body in ParkHandler.
	static void Handler_7FFB60(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: park thread handler and local proc @0x7FFCF0 (methods 0x204, 0x205, 0x20a, 0x20b, 0x20c). Native body is the shared park shape; body in ParkHandler.
	static void Handler_7FFCF0(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: park thread handler and local proc @0x7FFBD0 (methods 0x209). Native body is the shared park shape; body in ParkHandler.
	static void Handler_7FFBD0(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: local proc @0x7FFC40. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7FFC40(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x7FFD60. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7FFD60(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x8003D0 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_8003D0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x800080 for method(s) 0x1d7.
	//  TODO: state body not yet ported (wave 3).
	static void State_800080(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FFEA0 for method(s) 0x204.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FFEA0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FFFC0 for method(s) 0x205.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FFFC0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FFE70 for method(s) 0x209.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FFE70(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FFF00 for method(s) 0x20a.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FFF00(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FFF60 for method(s) 0x20b.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FFF60(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x800020 for method(s) 0x20c.
	//  TODO: state body not yet ported (wave 3).
	static void State_800020(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Root_Mission", "Node", false, true);

		//  *(inst+0x60) = 0x7FFB60 (native ctor).
		inst->SetField60(&Handler_7FFB60);

		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x7fd, nullptr, 0);
		inst->AddMember(0x6a8, (char*)"true", 0);
		inst->AddMember(0x6a9, (char*)"false", 0);
		inst->AddMember(0x7fe, (char*)"-1", 0);
		inst->AddMember(0x7ff, (char*)"-1", 0);
		inst->AddMember(0x800, (char*)"0", 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x5b9, (char*)"false", 0);
		inst->AddMember(0x802, (char*)"false", 0);

		inst->AddMethod(0x13a, &Handler_7FFB60, &State_8003D0);
		inst->AddMethod(0x1d7, &Handler_7FFB60, &State_800080);
		inst->AddMethod(0x204, &Handler_7FFCF0, &State_7FFEA0);
		inst->AddMethod(0x205, &Handler_7FFCF0, &State_7FFFC0);
		inst->AddMethod(0x209, &Handler_7FFBD0, &State_7FFE70);
		inst->AddMethod(0x20a, &Handler_7FFCF0, &State_7FFF00);
		inst->AddMethod(0x20b, &Handler_7FFCF0, &State_7FFF60);
		inst->AddMethod(0x20c, &Handler_7FFCF0, &State_800020);

		inst->AddLocal(&Handler_7FFB60, nullptr);
		inst->AddLocal(&Handler_7FFBD0, nullptr);
		inst->AddLocal(&Handler_7FFC40, nullptr);
		inst->AddLocal(&Handler_7FFCF0, nullptr);
		inst->AddLocal(&Handler_7FFD60, nullptr);

		//  TODO: unported 8 method handler(s) and 2 local(s).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Root_Mission::Create();
