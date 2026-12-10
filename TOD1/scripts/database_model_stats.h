class database_model_stats : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the database_model_stats data
	//  script (model statistics record; its paired state resolves the
	//  WearPivot child node). Handler @0x649BB0 (field_60; thread
	//  handler for method 0x13A; objdump): no AdjustStackSize on
	//  state 0, states 1/2 pop via @48E8F0(2), no decrement on pops,
	//  park epilogue.
	static void Handler_649BB0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x649C20, objdump):
	//  FindNode("WearPivot") (@88EB60) on this node, then
	//  _86B4B0(0x2B) and store the found node into params+0xB8;
	//  ends with DecreaseStateMessageCount.
	static void State_649C20(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int args[2] = {0, (int)"WearPivot"};
		node->FindNode_Impl(args);
		node->_86B4B0(0x2B);
		node->m_Parameters[0xB8 / sizeof(uint32_t)] = (uint32_t)args[0];
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_model_stats", "Node", false, false);

		//  *(inst+0x60) = FUN_00649BB0 (objdump @0x649C70, observed).
		inst->SetField60(&Handler_649BB0);

		inst->AddMember(0x11b6, nullptr, 0);
		inst->AddMember(0x619, (char*)"0.000000", 0);
		inst->AddMember(0xe0, (char*)"0.800000", 0);
		inst->AddMember(0xada, (char*)"0.000000", 0);
		inst->AddMember(0x1442, (char*)"0.200000", 0);
		inst->AddMember(0x1443, (char*)"0", 0);
		inst->AddMember(0x83, nullptr, 0);
		inst->AddMember(0x1242, (char*)"10", 0);
		inst->AddMember(0x1355, (char*)"5", 0);
		inst->AddMember(0x7c5, nullptr, 0);
		inst->AddMember(0xa2b, (char*)"0.000000", 0);
		inst->AddMember(0x1444, (char*)"0.000000", 0);
		inst->AddMember(0x1445, (char*)"3.000000", 0);
		inst->AddMember(0x1446, (char*)"4.000000", 0);
		inst->AddMember(0x1447, (char*)"3.000000", 0);
		inst->AddMember(0x1448, (char*)"4.000000", 0);
		inst->AddMember(0x1449, (char*)"1.000000", 0);
		inst->AddMember(0x144a, (char*)"3.000000", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x144b, (char*)"50.000000", 0);
		inst->AddMember(0x144c, (char*)"15.000000", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x144d, (char*)"50.000000", 0);
		inst->AddMember(0x144e, (char*)"50.000000", 0);
		inst->AddMember(0x144f, (char*)"50.000000", 0);
		inst->AddMember(0x1450, (char*)"50.000000", 0);
		inst->AddMember(0x9b, nullptr, 0);
		inst->AddMember(0x1451, (char*)"20.000000", 0);
		inst->AddMember(0x1452, (char*)"20.000000", 0);
		inst->AddMember(0x1453, (char*)"0.000000", 0);
		inst->AddMember(0x1454, (char*)"0.000000", 0);
		inst->AddMember(0x1455, (char*)"0.000000", 0);
		inst->AddMember(0x1456, (char*)"0.000000", 0);
		inst->AddMember(0x1457, (char*)"0.000000", 0);
		inst->AddMember(0x1458, (char*)"0.000000", 0);
		inst->AddMember(0x1459, (char*)"0.000000", 0);
		inst->AddMember(0x145a, (char*)"0.000000", 0);
		inst->AddMember(0x145b, (char*)"false", 0);
		inst->AddMember(0x145c, (char*)"15.000000", 0);
		inst->AddMember(0xa3, nullptr, 0);
		inst->AddMember(0x294, (char*)"0", 0);
		inst->AddMember(0x298, (char*)"1", 0);
		inst->AddMember(0xac3, (char*)"0.000000", 0);
		inst->AddMember(0xa4c, nullptr, 0);

		//  Method registration in @0x649C70 (observed): 0x13A (thread
		//  @649BB0, state @649C20).
		inst->AddMethod(0x13a, &Handler_649BB0, &State_649C20);

		//  Local registration in @0x649C70 (observed): (@649BB0, null).
		inst->AddLocal(&Handler_649BB0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

database_model_stats::Create();
