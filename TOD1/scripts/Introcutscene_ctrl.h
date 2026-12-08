class Introcutscene_ctrl : public Scriptbaked
{
public:
	//  Entry handler @0x722900 (field_60), ported from observed pseudocode
	//  (FUN_00722900, unpacked EXE). Same prologue shape as IntroMain's
	//  @723BB0 except state 0 adjusts nothing and the default path does
	//  not decrement the stack size before PopFromCallstack.
	static void Handler_722900(ScriptThread* thread)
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

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Introcutscene_ctrl", "Node", false, false);

		//  *(inst+0x60) = FUN_00722900, first registration in @0x723040.
		inst->SetField60(&Handler_722900);
		
		inst->AddMember(0xe2f, (char*)"false", 0);
		inst->AddMember(0xe30, nullptr, 0);
		inst->AddMember(0xe31, nullptr, 0);
		inst->AddMember(0xe32, nullptr, 0);
		inst->AddMember(0xe33, (char*)"false", 0);
		inst->AddMember(0xe34, nullptr, 0);
		inst->AddMember(0xe35, nullptr, 0);
		inst->AddMember(0xe36, nullptr, 0);
		inst->AddMember(0xe37, (char*)"false", 0);
		//  REA evidence @0x723040 (observed): Scriptbaked("Introcutscene_ctrl", "Node", 0, 1),
		//  *(inst+0x60) = FUN_00722900 (field_60), members above verified in order (defaults
		//  "false" on 0xE2F/0xE33/0xE37). Methods (observed; AddMethod @48A690 =
		//  (id, thread, state)): 0xE4:722970->722E30, 0xE5:722970->722E40,
		//  0x282:722900->722FF0, 0x3D9:722970->722F20, 0x454:722970->722E90,
		//  0x455:722970->722EE0. Locals (observed; AddLocal @48A700):
		//  722900:null, 722970:tTRUTH (DAT_A3CEC4, DataType.h:122). Handlers unported:
		//  same protected-ScriptThread-field blocker as IntroMain.h @0x723BB0.
		//  (Update: field_60 @722900 is now ported above via the port-side
		//  ScriptThread accessors shared with IntroMain. The thread handler
		//  @722970 is a 15-state switch over this script's parameter slots
		//  (member writes via @86B4B0, triggers via @86A2B0/@86A340) whose
		//  case 0 builds "%s_Sound" through formatter @485E20 - a SecuROM
		//  VM thunk with no recoverable body - so method registration
		//  waits on that recovery plus the paired state handlers
		//  @722E30/@722E40/@722FF0/@722F20/@722E90/@722EE0.)
		//	TODO: unported 6 method handler(s) and 1 local(s) (722970:tTRUTH).
		
		//  AddLocal(@722900, nullptr) from @0x723040; the @722970 local
		//  (tTRUTH) belongs to the unported thread handler.
		inst->AddLocal(&Handler_722900, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

Introcutscene_ctrl::Create();