class target_trig_forwarder : public Scriptbaked
{
public:
	//  Purpose: recursive subtree trigger helper @0x7B95D0
	//  (cdecl (thread, nodeSlot); called by State_7B9710 and by
	//  itself, objdump): walks the node in *nodeSlot, triggering
	//  global script 0x1F4 (@86A340 TriggerGlobalScript) on it,
	//  then recursing into its first-child chain (m_FirstChild
	//  at node+0x44) with CurrentScriptNode restored to the
	//  entry node, bailing on a set saved callstack ref
	//  ([thread+0x3C]) between steps, then continuing with the
	//  next sibling (m_NextSibling at node+0x34). Null guards
	//  are port-side (native dereferences the slot/node).
	static void Helper_7B95D0(ScriptThread* thread, uint32_t* nodeSlot)
	{
		if (!nodeSlot)
			return;
		Node* const savedNode = ScriptThread::CurrentScriptNode;
		for (Node* node = (Node*)(uintptr_t)nodeSlot[0]; node;)
		{
			node->TriggerGlobalScript(0x1f4, nullptr);
			if (thread && thread->HasCallStackRef())
				return;
			uint32_t childSlot = (uint32_t)(uintptr_t)node->m_FirstChild;
			ScriptThread::CurrentScriptNode = savedNode;
			Helper_7B95D0(thread, &childSlot);
			if (thread && thread->HasCallStackRef())
				return;
			node = node->m_NextSibling;
		}
	}

	//  Purpose: recursive subtree trigger helper @0x7B9630
	//  (cdecl (thread, nodeSlot); called by State_7B9750 and by
	//  itself, objdump): identical shape to Helper_7B95D0 but
	//  triggers global script 0x1F5 on each visited node.
	static void Helper_7B9630(ScriptThread* thread, uint32_t* nodeSlot)
	{
		if (!nodeSlot)
			return;
		Node* const savedNode = ScriptThread::CurrentScriptNode;
		for (Node* node = (Node*)(uintptr_t)nodeSlot[0]; node;)
		{
			node->TriggerGlobalScript(0x1f5, nullptr);
			if (thread && thread->HasCallStackRef())
				return;
			uint32_t childSlot = (uint32_t)(uintptr_t)node->m_FirstChild;
			ScriptThread::CurrentScriptNode = savedNode;
			Helper_7B9630(thread, &childSlot);
			if (thread && thread->HasCallStackRef())
				return;
			node = node->m_NextSibling;
		}
	}

	//  Purpose: park thread handler @0x7B9690 (field_60; thread
	//  handler for methods 0x1F4/0x1F5, objdump): AdjustStackSize(1)
	//  on state 0, states 1/2 gate pop(2) -- -1 decrements the
	//  stack size by 1 and pops the callstack, 1 returns plain,
	//  otherwise (or no saved ref) falls to the park epilogue;
	//  default decrements 1 and pops. Park epilogue: state 1,
	//  Sleeping set / SleepRealTime clear, GetSceneTime, sleep
	//  deadline -1 (Handler_4A5F40 precedent in bird_root.h).
	//  Null guards are port-side.
	static void Handler_7B9690(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x1F4 (@0x7B9710,
	//  objdump): stores the current node's first child
	//  (m_FirstChild at node+0x44) into local slot 0 and into
	//  a stack slot passed to Helper_7B95D0, which triggers
	//  0x1F4 recursively over that subtree. Ends with
	//  DecreaseStateMessageCount (native tail jmp @48CD50).
	//  Null guards are port-side.
	static void State_7B9710(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t firstChild = node ? (uint32_t)(uintptr_t)node->m_FirstChild : 0;
		if (thread)
			thread->CurrentLocalSlot(0) = (int)firstChild;
		if (node)
			ScriptThread::CurrentScriptNode = node;
		Helper_7B95D0(thread, &firstChild);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1F5 (@0x7B9750,
	//  objdump): identical shape to State_7B9710 but runs
	//  Helper_7B9630, which triggers 0x1F5 over the subtree.
	static void State_7B9750(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t firstChild = node ? (uint32_t)(uintptr_t)node->m_FirstChild : 0;
		if (thread)
			thread->CurrentLocalSlot(0) = (int)firstChild;
		if (node)
			ScriptThread::CurrentScriptNode = node;
		Helper_7B9630(thread, &firstChild);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("target_trig_forwarder", "Folder", false, false);
		
		//  *(inst+0x60) = @0x7B9690 (objdump Create @0x7B97DE).
		inst->SetField60(&Handler_7B9690);

		//  Method registrations in Create @0x7B97CD/@0x7B97EA:
		//  0x1F4 (thread @7B9690, state @7B9710), 0x1F5
		//  (@7B9690/@7B9750). No member registrations.
		inst->AddMethod(0x1f4, &Handler_7B9690, &State_7B9710);
		inst->AddMethod(0x1f5, &Handler_7B9690, &State_7B9750);

		//  Local registration in Create (@0x7B9800):
		//  (@7B9690, tEntity [0xA3CEE0]).
		inst->AddLocal(&Handler_7B9690, tEntity);
		
		inst->CalculateSize();
		
		return inst;
	};
};

target_trig_forwarder::Create();
