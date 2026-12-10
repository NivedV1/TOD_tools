class tutorial_menu_root : public Scriptbaked
{
public:
	//  Entry/park handler @0x801BE0 (field_60 + thread handler for method
	//  0x13B; REA observed FUN_00801be0): identical shape to HUD_menues
	//  @6D8360 - states 1/2 pop via @48E8F0(2), default pops the callstack,
	//  epilogue parks the thread (state=1, Sleeping set, scene-time sync,
	//  sleep-until -1).
	static void Handler_801BE0(ScriptThread* thread)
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

	//  Paired state handler for method 0x13B (@0x801C50, objdump):
	//  TriggerGlobalScript(0x1E8, &slot) @86A340 on the node stored at
	//  CacheScriptNode ([0xA3B58C]) parameters byte +0x310, with slot =
	//  CurrentScriptNode ([0xA3B75C]); then DecreaseStateMessageCount.
	static void State_801C50(ScriptThread* thread, void*)
	{
		Node* slot = ScriptThread::CurrentScriptNode;
		Node* target = (Node*)CacheScriptNode->m_Parameters[0x310 / sizeof(uint32_t)];
		target->TriggerGlobalScript(0x1E8, &slot);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("tutorial_menu_root", "Node", false, false);

		//  *(inst+0x60) = FUN_00801BE0 (REA @0x801C90, observed).
		inst->SetField60(&Handler_801BE0);

		inst->AddMember(0x7ca, (char*)"0", 0);
		inst->AddMember(0x7c7, nullptr, 0);

		//  Method registration in @0x801C90 (observed; AddMethod @48A690).
		inst->AddMethod(0x13b, &Handler_801BE0, &State_801C50);

		//  Local registration in @0x801C90 (observed; AddLocal @48A700(proc, 0)).
		inst->AddLocal(&Handler_801BE0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

tutorial_menu_root::Create();
