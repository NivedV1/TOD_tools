// Trigger_Lock_To_Mounted_Weapon script class. Native ctor @0x7FC520: Scriptbaked
// ctor 0x48A530 ("Trigger_Lock_To_Mounted_Weapon", "Node", 0, 1),
// field_60 = 0x7FBE30, 14 AddMember calls (native order),
// 5 AddMethod calls (push order state, thread, id) and
// 2 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7FBE30, state 0x7FC280
//   method 0x13c: thread 0x7FBE30, state 0x7FBEB0
//   method 0x1d7: thread 0x7FBE30, state 0x7FC2F0
//   method 0x1e7: thread 0x7FBE30, state 0x7FBEA0
//   method 0x1fb: thread 0x7FBE30, state 0x7FC4E0
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x7FBE30.
class Trigger_Lock_To_Mounted_Weapon : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x7FBE30 when park-shaped,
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

	//  Purpose: park field_60 and thread handler and local proc @0x7FBE30 (methods 0x13a, 0x13c, 0x1d7, 0x1e7, 0x1fb). Native body is the shared park shape; body in ParkHandler.
	static void Handler_7FBE30(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: local proc @0x7FC340. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_7FC340(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x7FC280 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FC280(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FBEB0 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FBEB0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FC2F0 for method(s) 0x1d7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FC2F0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FBEA0 for method(s) 0x1e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FBEA0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x7FC4E0 for method(s) 0x1fb.
	//  TODO: state body not yet ported (wave 3).
	static void State_7FC4E0(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Lock_To_Mounted_Weapon", "Node", false, true);

		//  *(inst+0x60) = 0x7FBE30 (native ctor).
		inst->SetField60(&Handler_7FBE30);

		inst->AddMember(0x837, (char*)"0", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x838, nullptr, 0);
		inst->AddMember(0x839, nullptr, 0);
		inst->AddMember(0x5b7, (char*)"56", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_7FBE30, &State_7FC280);
		inst->AddMethod(0x13c, &Handler_7FBE30, &State_7FBEB0);
		inst->AddMethod(0x1d7, &Handler_7FBE30, &State_7FC2F0);
		inst->AddMethod(0x1e7, &Handler_7FBE30, &State_7FBEA0);
		inst->AddMethod(0x1fb, &Handler_7FBE30, &State_7FC4E0);

		inst->AddLocal(&Handler_7FBE30, nullptr);
		inst->AddLocal(&Handler_7FC340, nullptr);

		//  TODO: unported 5 method handler(s) and 1 local(s).
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Lock_To_Mounted_Weapon::Create();
