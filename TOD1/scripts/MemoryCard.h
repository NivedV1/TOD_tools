class MemoryCard : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the MemoryCard script (save/
	//  memory-card related node; its paired state fires a global
	//  script on a cache-chain target). Handler @0x7918D0 (field_60;
	//  thread handler for method 0x3B9; REA observed FUN_007918d0):
	//  no AdjustStackSize on state 0, states 1/2 pop via @48E8F0(2),
	//  no decrement on pops, park epilogue.
	static void Handler_7918D0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x3B9 (@0x791940, objdump):
	//  resolves CacheScriptNode params[0x254] -> params[0x5C] ->
	//  params[0x48] target node and fires TriggerGlobalScript(0x3B9,
	//  nullptr) (@86A340) on it, then tail-decreases.
	static void State_791940(ScriptThread* thread, void*)
	{
		Node* target = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)];
		target = (Node*)(uintptr_t)target->m_Parameters[0x5C / sizeof(uint32_t)];
		target = (Node*)(uintptr_t)target->m_Parameters[0x48 / sizeof(uint32_t)];
		target->TriggerGlobalScript(0x3B9, nullptr);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("MemoryCard", "Node", false, false);

		//  *(inst+0x60) = FUN_007918D0 (REA @0x791970, observed).
		inst->SetField60(&Handler_7918D0);

		//  No members in @0x791970 (observed).

		//  Method registration in @0x791970 (observed): 0x3B9 (thread
		//  @7918D0, state @791940).
		inst->AddMethod(0x3b9, &Handler_7918D0, &State_791940);

		//  Local registration in @0x791970 (observed): (@7918D0, null).
		inst->AddLocal(&Handler_7918D0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

MemoryCard::Create();
