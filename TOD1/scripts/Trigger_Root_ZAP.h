// Trigger_Root_ZAP script class. Native ctor @0x8007B0: Scriptbaked
// ctor 0x48A530 ("Trigger_Root_ZAP", "Node", 0, 0),
// field_60 = 0x800650, 2 AddMember calls (native order),
// 2 AddMethod calls (push order state, thread, id) and
// 1 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x204: thread 0x800650, state 0x800770
//   method 0x205: thread 0x800650, state 0x800790
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x800650.
class Trigger_Root_ZAP : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x800650 when park-shaped,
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

	//  Purpose: park field_60 and thread handler and local proc @0x800650 (methods 0x204, 0x205). Native body is the shared park shape; body in ParkHandler.
	static void Handler_800650(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: state handler @0x800770 for method(s) 0x204.
	//  TODO: state body not yet ported (wave 3).
	static void State_800770(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x800790 for method(s) 0x205.
	//  TODO: state body not yet ported (wave 3).
	static void State_800790(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Root_ZAP", "Node", false, false);

		//  *(inst+0x60) = 0x800650 (native ctor).
		inst->SetField60(&Handler_800650);

		inst->AddMember(0x7f7, (char*)"0", 0);
		inst->AddMember(0x7f8, nullptr, 0);

		inst->AddMethod(0x204, &Handler_800650, &State_800770);
		inst->AddMethod(0x205, &Handler_800650, &State_800790);

		inst->AddLocal(&Handler_800650, nullptr);

		//  TODO: unported 2 method handler(s).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Root_ZAP::Create();
