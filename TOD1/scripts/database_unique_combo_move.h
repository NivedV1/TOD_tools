class database_unique_combo_move : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the database_unique_combo_move
	//  data script (unique combo move record; its paired state ORs
	//  property 0 across its child chain). Handler @0x656860
	//  (field_60; thread handler for method 0x13A; objdump):
	//  AdjustStackSize(1) on state 0, states 1/2 pop via @48E8F0(2),
	//  stack decremented by 1 on pops, park epilogue.
	static void Handler_656860(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x6568E0, objdump):
	//  _86B4B0(3) + params+0x10 = 0; walks slot-0 cursor over the
	//  first-child chain: polls property 0 on each child (@869E80),
	//  _86B4B0(3), params+0x10 |= polled value; advances via
	//  m_NextSibling. Ends DecreaseStateMessageCount (regular call).
	static void State_6568E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(3);
		parameters[0x10 / sizeof(uint32_t)] = 0;
		Node* child = node->m_FirstChild;
		thread->CurrentLocalSlot(0) = (int)(uintptr_t)child;
		while (child)
		{
			int value = 0;
			if (child->m_ScriptEntity && child->m_ScriptEntity->Script)
				child->m_ScriptEntity->Script->PollPropertyWord_869E80(child, 0, &value);
			node->_86B4B0(3);
			parameters[0x10 / sizeof(uint32_t)] |= (uint32_t)value;
			child = child->m_NextSibling;
			thread->CurrentLocalSlot(0) = (int)(uintptr_t)child;
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_unique_combo_move", "Node", false, false);
		
		inst->AddMember(0x134c, (char*)"0", 0);
		inst->AddMember(0x134d, nullptr, 0);
		inst->AddMember(0x1385, (char*)"-1", 0);
		inst->AddMember(0x1386, nullptr, 0);
		inst->AddMember(0x134b, (char*)"-1", 0);
		inst->AddMember(0x1387, (char*)"1.000000", 0);
		inst->AddMember(0x1388, nullptr, 0);
		inst->AddMember(0x883, (char*)"5", 0);
		//  *(inst+0x60) = FUN_00656860 (objdump, observed).
		inst->SetField60(&Handler_656860);

		//  Method registration (observed): 0x13A (thread @656860,
		//  state @6568E0).
		inst->AddMethod(0x13a, &Handler_656860, &State_6568E0);

		//  Local registration (observed): (@656860, tEntity)
		//  (DAT_00A3CEE0 = tEntity).
		inst->AddLocal(&Handler_656860, tEntity);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_unique_combo_move::Create();