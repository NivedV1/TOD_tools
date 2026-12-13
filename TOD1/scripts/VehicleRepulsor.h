// VehicleRepulsor script class. Native ctor @0x833240: Scriptbaked
// ctor 0x48A530 ("VehicleRepulsor", "Node", 0, 1),
// field_60 = 0x832750, 1 AddMember calls (native order),
// 1 AddMethod calls (push order state, thread, id) and
// 7 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x832750, state 0x833210
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x832750.
class VehicleRepulsor : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x832750 when park-shaped,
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

	//  Purpose: park field_60 and thread handler and local proc @0x832750 (methods 0x13a). Native body is the shared park shape; body in ParkHandler.
	static void Handler_832750(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: local proc @0x8327C0. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_8327C0(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x833210 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_833210(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("VehicleRepulsor", "Node", false, true);

		//  *(inst+0x60) = 0x832750 (native ctor).
		inst->SetField60(&Handler_832750);

		inst->AddMember(0x6d1, (char*)"5000.000000", 0);

		inst->AddMethod(0x13a, &Handler_832750, &State_833210);

		inst->AddLocal(&Handler_832750, nullptr);
		inst->AddLocal(&Handler_8327C0, nullptr);
		inst->AddLocal(&Handler_8327C0, tINTEGER);
		inst->AddLocal(&Handler_8327C0, nullptr);
		inst->AddLocal(&Handler_8327C0, tVECTOR);
		inst->AddLocal(&Handler_8327C0, nullptr);
		inst->AddLocal(&Handler_8327C0, tINTEGER);

		//  TODO: unported 1 method handler(s) and 6 local(s).
		inst->CalculateSize();
		
		return inst;
	};
};

VehicleRepulsor::Create();
