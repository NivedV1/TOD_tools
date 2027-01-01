class database_timeCtrl_root : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the database_timeCtrl_root
	//  data script (time control root record; its paired state fires
	//  timestamp triggers over its child chain). Handler @0x6548E0
	//  (field_60; thread handler for method 0x357; objdump):
	//  AdjustStackSize(1) on state 0, states 1/2 pop via @48E8F0(2),
	//  stack decremented by 1 on pops, park epilogue.
	static void Handler_6548E0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x357 (@0x654960, objdump):
	//  two child walks keyed by the "Time_Stamp" property (@86A0E0
	//  HasProperty). Phase 1: cursor params+0x04 over the first-child
	//  chain -- children with the property get
	//  TriggerGlobalScript(0x53D, nullptr) (@86A340); journal
	//  _86B4B0(0) before each advance. Phase 2: slot-0 counter passes
	//  0..args[0] (signed): each pass re-walks the chain, polling
	//  property 0 (@869E80); the first child whose value equals the
	//  counter gets TriggerGlobalScript(0x53C, nullptr) (gated on
	//  thread+0x3C), then the counter increments. Journals
	//  _86B4B0(0) before each store/advance. Ends
	//  DecreaseStateMessageCount (regular call). (Null guards on the
	//  cursor chain are port-side; native dereferences directly.)
	static void State_654960(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int bound = args ? *(const int*)args : 0;
		auto hasTimestamp = [](Node* child) -> bool
		{
			int ga[2] = {0, (int)"Time_Stamp"};
			child->HasProperty(ga);
			return ga[0] != 0;
		};

		node->_86B4B0(0);
		Node* cursor = node->m_FirstChild;
		parameters[0x04 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)cursor;
		while (cursor)
		{
			if (hasTimestamp(cursor))
			{
				cursor->TriggerGlobalScript(0x53D, nullptr);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			Node* next = cursor->m_NextSibling;
			node->_86B4B0(0);
			cursor = next;
			parameters[0x04 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)cursor;
		}

		thread->CurrentLocalSlot(0) = 0;
		for (int pass = 0; pass <= bound; ++pass)
		{
			thread->CurrentLocalSlot(0) = pass;
			cursor = node->m_FirstChild;
			node->_86B4B0(0);
			parameters[0x04 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)cursor;
			while (cursor)
			{
				bool fired = false;
				if (hasTimestamp(cursor))
				{
					int value = 0;
					if (cursor->m_ScriptEntity && cursor->m_ScriptEntity->Script)
						cursor->m_ScriptEntity->Script->PollPropertyWord_869E80(cursor, 0, &value);
					if (value == pass)
					{
						cursor->TriggerGlobalScript(0x53C, nullptr);
						fired = true;
					}
				}
				if (fired && thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				if (fired)
					break;
				Node* next = cursor->m_NextSibling;
				node->_86B4B0(0);
				cursor = next;
				parameters[0x04 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)cursor;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_timeCtrl_root", "Node", false, false);
		
		inst->AddMember(0x1391, nullptr, 0);
		//  *(inst+0x60) = FUN_006548E0 (objdump, observed).
		inst->SetField60(&Handler_6548E0);

		//  Method registration (observed): 0x357 (thread @6548E0,
		//  state @654960).
		inst->AddMethod(0x357, &Handler_6548E0, &State_654960);

		//  Local registration (observed): (@6548E0, tINTEGER)
		//  (DAT_00A3CEB8 = tINTEGER).
		inst->AddLocal(&Handler_6548E0, tINTEGER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_timeCtrl_root::Create();