class database_mod : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the database_mod data script
	//  (gameplay tuning data record; its paired state scales three
	//  float fields by 0.01 for a specific mode). Handler @0x649970
	//  (field_60; thread handler for method 0x13A; objdump): no
	//  AdjustStackSize on state 0, states 1/2 pop via @48E8F0(2), no
	//  decrement on pops, park epilogue.
	static void Handler_649970(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x6499E0, objdump):
	//  when params+0x04 == 2, journal _86B4B0(1/2/3) and multiply
	//  params+0x08/+0x0C/+0x10 each by 0.01 ([0x9B342C]); then
	//  DecreaseStateMessageCount.
	static void State_6499E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		if (parameters[0x04 / sizeof(uint32_t)] == 2)
		{
			node->_86B4B0(1);
			*(float*)&parameters[0x08 / sizeof(uint32_t)] *= 0.01f;
			node->_86B4B0(2);
			*(float*)&parameters[0x0C / sizeof(uint32_t)] *= 0.01f;
			node->_86B4B0(3);
			*(float*)&parameters[0x10 / sizeof(uint32_t)] *= 0.01f;
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_mod", "Node", false, false);

		//  *(inst+0x60) = FUN_00649970 (objdump @0x649A50, observed).
		inst->SetField60(&Handler_649970);

		inst->AddMember(0x11b7, nullptr, 0);
		inst->AddMember(0x145f, nullptr, 0);
		inst->AddMember(0x1460, nullptr, 0);
		inst->AddMember(0x1461, nullptr, 0);

		//  Method registration in @0x649A50 (observed): 0x13A (thread
		//  @649970, state @6499E0).
		inst->AddMethod(0x13a, &Handler_649970, &State_6499E0);

		//  Local registration in @0x649A50 (observed): (@649970, null).
		inst->AddLocal(&Handler_649970, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

database_mod::Create();
