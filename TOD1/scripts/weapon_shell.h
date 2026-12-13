// weapon_shell script class. Native ctor @0x848DA0: Scriptbaked
// ctor 0x48A530 ("weapon_shell", "Model", 0, 1),
// field_60 = 0x843D10, 31 AddMember calls (native order),
// 15 AddMethod calls (push order state, thread, id) and
// 11 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0xd7: thread 0x844310, state 0x845840
//   method 0xd7: thread 0x845960, state 0x845FD0
//   method 0x13a: thread 0x843D10, state 0x8442C0
//   method 0x13b: thread 0x843D10, state 0x843E40
//   method 0x13c: thread 0x843D10, state 0x843D80
//   method 0x161: thread 0x843D10, state 0x843FB0
//   method 0x1d7: thread 0x844310, state 0x845240
//   method 0x4db: thread 0x844310, state 0x848AA0
//   method 0x4db: thread 0x845960, state 0x848C40
//   method 0x4e4: thread 0x843EB0, state 0x8486D0
//   method 0x4e5: thread 0x843EB0, state 0x848730
//   method 0x4e6: thread 0x843EB0, state 0x8489F0
//   method 0x4e7: thread 0x844310, state 0x845300
//   method 0x4e8: thread 0x844310, state 0x8454A0
//   method 0x4e9: thread 0x844310, state 0x8454C0
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x843D10.
class weapon_shell : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x843D10 when park-shaped,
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

	//  Purpose: park field_60 and thread handler and local proc @0x843D10 (methods 0x13a, 0x13b, 0x13c, 0x161). Native body is the shared park shape; body in ParkHandler.
	static void Handler_843D10(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: thread handler and local proc @0x844310 (methods 0xd7, 0x1d7, 0x4db, 0x4e7, 0x4e8, 0x4e9). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_844310(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x845960 (methods 0xd7, 0x4db). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_845960(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x843EB0 (methods 0x4e4, 0x4e5, 0x4e6). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_843EB0(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x845840 for method(s) 0xd7.
	//  TODO: state body not yet ported (wave 3).
	static void State_845840(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x845FD0 for method(s) 0xd7.
	//  TODO: state body not yet ported (wave 3).
	static void State_845FD0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8442C0 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_8442C0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x843E40 for method(s) 0x13b.
	//  TODO: state body not yet ported (wave 3).
	static void State_843E40(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x843D80 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_843D80(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x843FB0 for method(s) 0x161.
	//  TODO: state body not yet ported (wave 3).
	static void State_843FB0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x845240 for method(s) 0x1d7.
	//  TODO: state body not yet ported (wave 3).
	static void State_845240(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x848AA0 for method(s) 0x4db.
	//  TODO: state body not yet ported (wave 3).
	static void State_848AA0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x848C40 for method(s) 0x4db.
	//  TODO: state body not yet ported (wave 3).
	static void State_848C40(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8486D0 for method(s) 0x4e4.
	//  TODO: state body not yet ported (wave 3).
	static void State_8486D0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x848730 for method(s) 0x4e5.
	//  TODO: state body not yet ported (wave 3).
	static void State_848730(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8489F0 for method(s) 0x4e6.
	//  TODO: state body not yet ported (wave 3).
	static void State_8489F0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x845300 for method(s) 0x4e7.
	//  TODO: state body not yet ported (wave 3).
	static void State_845300(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8454A0 for method(s) 0x4e8.
	//  TODO: state body not yet ported (wave 3).
	static void State_8454A0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8454C0 for method(s) 0x4e9.
	//  TODO: state body not yet ported (wave 3).
	static void State_8454C0(ScriptThread*, void*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("weapon_shell", "Model", false, true);

		//  *(inst+0x60) = 0x843D10 (native ctor).
		inst->SetField60(&Handler_843D10);

		inst->AddMember(0x373, (char*)"14", 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x2a8, (char*)"2", 0);
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x110f, nullptr, 0);
		inst->AddMember(0x625, nullptr, 0);
		inst->AddMember(0x6bb, nullptr, 0);
		inst->AddMember(0x1110, nullptr, 0);
		inst->AddMember(0x110b, nullptr, 0);
		inst->AddMember(0x1111, nullptr, 0);
		inst->AddMember(0x110c, nullptr, 0);
		inst->AddMember(0x1112, nullptr, 0);
		inst->AddMember(0x1108, nullptr, 0);
		inst->AddMember(0x1113, nullptr, 0);
		inst->AddMember(0x110d, nullptr, 0);
		inst->AddMember(0x1114, nullptr, 0);
		inst->AddMember(0x1115, nullptr, 0);
		inst->AddMember(0x1116, nullptr, 0);
		inst->AddMember(0x1117, nullptr, 0);
		inst->AddMember(0x1118, nullptr, 0);
		inst->AddMember(0x1119, nullptr, 0);
		inst->AddMember(0x1109, nullptr, 0);
		inst->AddMember(0x110a, nullptr, 0);
		inst->AddMember(0x111a, nullptr, 0);
		inst->AddMember(0x111b, nullptr, 0);
		inst->AddMember(0x5cb, nullptr, 0);
		inst->AddMember(0x110e, nullptr, 0);
		inst->AddMember(0x111c, nullptr, 0);
		inst->AddMember(0x111d, nullptr, 0);
		inst->AddMember(0x111e, nullptr, 0);

		inst->AddMethod(0xd7, &Handler_844310, &State_845840);
		inst->AddMethod(0xd7, &Handler_845960, &State_845FD0);
		inst->AddMethod(0x13a, &Handler_843D10, &State_8442C0);
		inst->AddMethod(0x13b, &Handler_843D10, &State_843E40);
		inst->AddMethod(0x13c, &Handler_843D10, &State_843D80);
		inst->AddMethod(0x161, &Handler_843D10, &State_843FB0);
		inst->AddMethod(0x1d7, &Handler_844310, &State_845240);
		inst->AddMethod(0x4db, &Handler_844310, &State_848AA0);
		inst->AddMethod(0x4db, &Handler_845960, &State_848C40);
		inst->AddMethod(0x4e4, &Handler_843EB0, &State_8486D0);
		inst->AddMethod(0x4e5, &Handler_843EB0, &State_848730);
		inst->AddMethod(0x4e6, &Handler_843EB0, &State_8489F0);
		inst->AddMethod(0x4e7, &Handler_844310, &State_845300);
		inst->AddMethod(0x4e8, &Handler_844310, &State_8454A0);
		inst->AddMethod(0x4e9, &Handler_844310, &State_8454C0);

		inst->AddLocal(&Handler_843D10, nullptr);
		inst->AddLocal(&Handler_843EB0, nullptr);
		inst->AddLocal(&Handler_844310, tTRUTH);
		inst->AddLocal(&Handler_844310, tNUMBER);
		inst->AddLocal(&Handler_844310, tNUMBER);
		inst->AddLocal(&Handler_844310, tTRUTH);
		inst->AddLocal(&Handler_844310, tVECTOR);
		inst->AddLocal(&Handler_844310, tVECTOR);
		inst->AddLocal(&Handler_845960, tVECTOR);
		inst->AddLocal(&Handler_845960, tVECTOR);
		inst->AddLocal(&Handler_845960, tTRUTH);

		//  TODO: unported 15 method handler(s) and 10 local(s).
		inst->CalculateSize();
		
		return inst;
	};
};

weapon_shell::Create();
