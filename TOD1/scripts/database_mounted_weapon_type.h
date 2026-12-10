class database_mounted_weapon_type : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the database_mounted_weapon_type
	//  data script (mounted weapon tuning record; its paired state
	//  resolves the bullet node and forwards a property). Handler
	//  @0x64A090 (field_60; thread handler for method 0x13A;
	//  objdump): no AdjustStackSize on state 0, states 1/2 pop via
	//  @48E8F0(2), no decrement on pops, park epilogue.
	static void Handler_64A090(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x64A100, objdump):
	//  FindNode("bullet") (@88EB60) on this node; _86B4B0(0) then
	//  params+0x08 = found node. If no saved callstack and found:
	//  CallPropertySetter(0x1A1, &paramsFloat+0x40) (@86A6C0) on the
	//  found node. Ends DecreaseStateMessageCount (regular call).
	static void State_64A100(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int args[2] = {0, (int)"bullet"};
		node->FindNode_Impl(args);
		node->_86B4B0(0);
		parameters[0x08 / sizeof(uint32_t)] = (uint32_t)args[0];
		if (!thread->HasCallStackRef() && args[0] != 0)
		{
			float value = *(float*)&parameters[0x40 / sizeof(uint32_t)];
			((Node*)(uintptr_t)(uint32_t)args[0])->CallPropertySetter(0x1A1, &value);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_mounted_weapon_type", "Node", false, false);
		
		inst->AddMember(0xbcd, nullptr, 0);
		inst->AddMember(0x83, nullptr, 0);
		inst->AddMember(0x78, (char*)"0.000000", 0);
		inst->AddMember(0x1134, (char*)"1", 0);
		inst->AddMember(0x114c, (char*)"0.000000", 0);
		inst->AddMember(0x619, (char*)"2000.000000", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x1d9, nullptr, 0);
		inst->AddMember(0x1152, (char*)"0.000000", 0);
		inst->AddMember(0x111f, (char*)"0.000000", 0);
		inst->AddMember(0x1153, (char*)"0.000000", 0);
		inst->AddMember(0xf5d, (char*)"0.000000", 0);
		inst->AddMember(0xc7c, (char*)"0.000000", 0);
		inst->AddMember(0xa2c, (char*)"0.000000", 0);
		inst->AddMember(0x1dd, (char*)"0.000000", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x1256, (char*)"0.000000", 0);
		inst->AddMember(0x1257, (char*)"0.040000", 0);
		inst->AddMember(0x112c, nullptr, 0);
		inst->AddMember(0x1258, nullptr, 0);
		inst->AddMember(0x1130, nullptr, 0);
		inst->AddMember(0x1259, nullptr, 0);
		inst->AddMember(0x125a, nullptr, 0);
		inst->AddMember(0x9b, nullptr, 0);
		inst->AddMember(0xd57, (char*)"0.750000", 0);
		inst->AddMember(0xd58, (char*)"2.500000", 0);
		inst->AddMember(0xd59, (char*)"1.500000", 0);
		inst->AddMember(0x143f, (char*)"10.000000", 0);
		//  *(inst+0x60) = FUN_0064A090 (objdump @0x64A170, observed).
		inst->SetField60(&Handler_64A090);

		//  Method registration in @0x64A170 (observed): 0x13A (thread
		//  @64A090, state @64A100).
		inst->AddMethod(0x13a, &Handler_64A090, &State_64A100);

		//  Local registration in @0x64A170 (observed): (@64A090, null).
		inst->AddLocal(&Handler_64A090, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_mounted_weapon_type::Create();