// Trigger_Condition_Mission script class. Native ctor @0x7F8FC0: Scriptbaked
// ctor 0x48A530 ("Trigger_Condition_Mission", "Node", 0, 1),
// field_60 = 0x7F8D10, 7 AddMember calls (native order),
// 5 AddMethod calls (push order state, thread, id) and
// 2 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7F8D10, state 0x7F8F10
//   method 0x13c: thread 0x7F8D10, state 0x7F8D80
//   method 0x13e: thread 0x7F8D10, state 0x7F8DF0
//   method 0x1e7: thread 0x7F8D10, state 0x7F8DE0
//   method 0x216: thread 0x7F8D10, state 0x7F8F70
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x7F8D10.
class Trigger_Condition_Mission : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x7F8D10 when park-shaped,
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

	//  Purpose: park field_60 and thread handler and local proc @0x7F8D10 (methods 0x13b, 0x13c, 0x13e, 0x1e7, 0x216). Native body is the shared park shape; body in ParkHandler.
	static void Handler_7F8D10(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: local proc @0x7F8E20. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7F8E20(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7F8F10 for method(s) 0x13b.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F8F10(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F8D80 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F8D80(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F8DF0 for method(s) 0x13e.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F8DF0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F8DE0 for method(s) 0x1e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F8DE0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7F8F70 for method(s) 0x216.
	//  TODO: state body not yet ported (wave 3).
	static void State_7F8F70(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Condition_Mission", "Node", false, true);

		//  *(inst+0x60) = 0x7F8D10 (native ctor).
		inst->SetField60(&Handler_7F8D10);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x85d, nullptr, 0);
		inst->AddMember(0x835, (char*)"7", 0);
		inst->AddMember(0x833, nullptr, 0);
		inst->AddMember(0x834, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);

		inst->AddMethod(0x13b, &Handler_7F8D10, &State_7F8F10);
		inst->AddMethod(0x13c, &Handler_7F8D10, &State_7F8D80);
		inst->AddMethod(0x13e, &Handler_7F8D10, &State_7F8DF0);
		inst->AddMethod(0x1e7, &Handler_7F8D10, &State_7F8DE0);
		inst->AddMethod(0x216, &Handler_7F8D10, &State_7F8F70);

		inst->AddLocal(&Handler_7F8D10, nullptr);
		inst->AddLocal(&Handler_7F8E20, nullptr);

		//  TODO: unported 5 method handler(s) and 1 local(s).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Condition_Mission::Create();
