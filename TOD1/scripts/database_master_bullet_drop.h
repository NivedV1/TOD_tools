class database_master_bullet_drop : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the database_master_bullet_drop
	//  data script (bullet drop tuning record; its paired state
	//  rebuilds the shared bullet-drop list from the record's fields).
	//  Handler @0x6470B0 (field_60; thread handler for method 0x13A;
	//  objdump): no AdjustStackSize on state 0, states 1/2 pop via
	//  @48E8F0(2), no decrement on pops, park epilogue.
	static void Handler_6470B0(ScriptThread* thread)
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

	//  Purpose: script-local list builder (@0x647120, cdecl
	//  (thread, 0)): rebuilds the shared bullet-drop list
	//  GlobalScriptsArray[216] (@A3BB04) from this record's fields.
	//  _86B4B0(0x1D) before each list op. ListType::PerformOperation
	//  takes a pointer array (see character_sentry_ai fix bd807ca);
	//  op9 gets {&value, &handle}, op0xB {&index, &value, &handle}.
	//  First pushes a 3-element list buffer keyed by params+0x7C, repeated
	//  CommonScriptNode params[0x16C]-1 times; then for each of 17
	//  field words params+0x38..+0x78 performs a PerformOperation(0xB)
	//  element set with its index and the same key. Native indexes
	//  are replicated exactly (0x12/0x13 between 0xA and 0xB).
	static void Helper_647120(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		DataType* list216 = (DataType*)GlobalScriptsArray[216];

		uint32_t& handle = parameters[0x7C / sizeof(uint32_t)];
		node->_86B4B0(0x1D);
		const int repeats = (int)CommonScriptNode->m_Parameters[0x16C / sizeof(uint32_t)] - 1;
		for (int i = 0; i < repeats; ++i)
		{
			node->_86B4B0(0x1D);
			if (!list216 || !handle)
				continue;
			const int initial = 3;
			int* pp[2] = {(int*)(intptr_t)initial, (int*)&handle};
			list216->PerformOperation(9, pp);
		}
		node->_86B4B0(0x1D);

		const int indices[17] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 0x12, 0x13, 0xB, 0xC, 0xD, 0xE};
		const int offsets[17] = {0x38, 0x3C, 0x44, 0x40, 0x4C, 0x48, 0x50, 0x54, 0x58,
		                         0x5C, 0x60, 0x64, 0x68, 0x6C, 0x70, 0x74, 0x78};
		for (int i = 0; i < 17; ++i)
		{
			if (list216 && handle)
			{
				const uint32_t value = parameters[offsets[i] / sizeof(uint32_t)];
				int index = indices[i];
				int* pp[3] = {&index, (int*)&value, (int*)&handle};
				list216->PerformOperation(0xB, pp);
			}
			if (thread->HasCallStackRef())
				return;
			node->_86B4B0(0x1D);
		}
	}

	//  Purpose: paired state for method 0x13A (@0x6474E0, objdump):
	//  calls Helper_647120(thread, 0) (list rebuild, see above),
	//  then tail DecreaseStateMessageCount.
	static void State_6474E0(ScriptThread* thread, void*)
	{
		Helper_647120(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_master_bullet_drop", "Node", false, false);

		//  *(inst+0x60) = FUN_006470B0 (objdump @0x647500, observed).
		inst->SetField60(&Handler_6470B0);

		//  Members (native ctor @0x647500 AddMember sequence,
		//  objdump-verified 2026-12-12; the in-tree header had
		//  omitted all 30, leaving m_ScriptSize 0 and every
		//  params access in Helper_647120 (up to +0x7C) out of
		//  bounds): 0x8B null, 0x1248..0x1251 float defaults,
		//  0x93 null, 0x146A..0x147A "3", 0x1247 null.
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x1248, (char*)"0.000000", 0);
		inst->AddMember(0x1249, (char*)"10.000000", 0);
		inst->AddMember(0x124a, (char*)"20.000000", 0);
		inst->AddMember(0x124b, (char*)"30.000000", 0);
		inst->AddMember(0x124c, (char*)"40.000000", 0);
		inst->AddMember(0x124d, (char*)"60.000000", 0);
		inst->AddMember(0x124e, (char*)"80.000000", 0);
		inst->AddMember(0x124f, (char*)"100.000000", 0);
		inst->AddMember(0x1250, (char*)"150.000000", 0);
		inst->AddMember(0x1251, (char*)"200.000000", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x146a, (char*)"3", 0);
		inst->AddMember(0x146b, (char*)"3", 0);
		inst->AddMember(0x146c, (char*)"3", 0);
		inst->AddMember(0x146d, (char*)"3", 0);
		inst->AddMember(0x146e, (char*)"3", 0);
		inst->AddMember(0x146f, (char*)"3", 0);
		inst->AddMember(0x1470, (char*)"3", 0);
		inst->AddMember(0x1471, (char*)"3", 0);
		inst->AddMember(0x1472, (char*)"3", 0);
		inst->AddMember(0x1473, (char*)"3", 0);
		inst->AddMember(0x1474, (char*)"3", 0);
		inst->AddMember(0x1475, (char*)"3", 0);
		inst->AddMember(0x1476, (char*)"3", 0);
		inst->AddMember(0x1477, (char*)"3", 0);
		inst->AddMember(0x1478, (char*)"3", 0);
		inst->AddMember(0x1479, (char*)"3", 0);
		inst->AddMember(0x147a, (char*)"3", 0);
		inst->AddMember(0x1247, nullptr, 0);

		//  Method registration in @0x647500 (observed): 0x13A (thread
		//  @6470B0, state @6474E0).
		inst->AddMethod(0x13a, &Handler_6470B0, &State_6474E0);

		//  Local registration in @0x647500 (observed): (@6470B0, null).
		inst->AddLocal(&Handler_6470B0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

database_master_bullet_drop::Create();
