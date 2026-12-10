class database_trafficPlaceholderResources : public Scriptbaked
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

	//  Purpose: park thread handler for the traffic placeholder
	//  resources record (its paired state fans a -4 send out to
	//  grandchildren). Handler @0x6566D0 (field_60; thread handler
	//  for method 0x13B; objdump): AdjustStackSize(1) on state 0,
	//  states 1/2 pop via @48E8F0(2), stack decremented by 1 on pops,
	//  park epilogue.
	static void Handler_6566D0(ScriptThread* thread)
	{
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

	//  Purpose: paired state for method 0x13B (@0x656750, objdump):
	//  walks slot-0 cursor over this node's first-child chain;
	//  for each child with a first child, sends -4 (@869E60) with
	//  {grandchild} to the CacheScriptNode params[0x254] ->
	//  params[0x40] node (gated on thread+0x3C after each send);
	//  advances via m_NextSibling. Ends DecreaseStateMessageCount
	//  (regular call).
	static void State_656750(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* child = node->m_FirstChild;
		thread->CurrentLocalSlot(0) = (int)(uintptr_t)child;
		if (!child)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		for (;;)
		{
			Node* grandChild = child->m_FirstChild;
			if (grandChild)
			{
				Node* cacheParamsNode = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)];
				Node* target = (Node*)(uintptr_t)cacheParamsNode->m_Parameters[0x40 / sizeof(uint32_t)];
				int buf[1] = {(int)(uintptr_t)grandChild};
				SendScript(target, -4, buf);
				if (thread->HasCallStackRef())
					break;
			}
			child = child->m_NextSibling;
			thread->CurrentLocalSlot(0) = (int)(uintptr_t)child;
			if (!child)
				break;
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_trafficPlaceholderResources", "Node", false, false);

		//  *(inst+0x60) = FUN_006566D0 (objdump @0x6567E0, observed).
		inst->SetField60(&Handler_6566D0);

		//  No members in @0x6567E0 (observed).

		//  Method registration in @0x6567E0 (observed): 0x13B (thread
		//  @6566D0, state @656750).
		inst->AddMethod(0x13b, &Handler_6566D0, &State_656750);

		//  Local registration in @0x6567E0 (observed): (@6566D0, tEntity)
		//  (DAT_00A3CEE0 = tEntity).
		inst->AddLocal(&Handler_6566D0, tEntity);

		inst->CalculateSize();

		return inst;
	};
};

database_trafficPlaceholderResources::Create();
