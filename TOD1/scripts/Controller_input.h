class Controller_input : public Scriptbaked
{
public:
	//  Purpose: direct script send (@0x869E60 thunk): forwards to the
	//  target node's script _48A7E0(node, scriptId, args); null
	//  guards are port-side (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: park thread handler for the Controller_input script
	//  (controller input routing; its paired state forwards input
	//  activation to the cache-chain node). Handler @0x6321D0
	//  (field_60; thread handler for method 0x521; REA observed
	//  FUN_006321d0): no AdjustStackSize on state 0, states 1/2 pop
	//  via @48E8F0(2), no decrement on pops, park epilogue.
	static void Handler_6321D0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x521 (@0x632240, objdump):
	//  sends -38 (0xFFFFFFDA, null args) via @869E60 to the
	//  CacheScriptNode params[0x254] node, then tail-decreases.
	static void State_632240(ScriptThread* thread, void*)
	{
		Node* target = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)];
		SendScript(target, -38, nullptr);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Controller_input", "Node", false, false);

		//  *(inst+0x60) = FUN_006321D0 (REA @0x632260, observed).
		inst->SetField60(&Handler_6321D0);

		//  No members in @0x632260 (observed).

		//  Method registration in @0x632260 (observed): 0x521 (thread
		//  @6321D0, state @632240).
		inst->AddMethod(0x521, &Handler_6321D0, &State_632240);

		//  Local registration in @0x632260 (observed): (@6321D0, null).
		inst->AddLocal(&Handler_6321D0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

Controller_input::Create();
