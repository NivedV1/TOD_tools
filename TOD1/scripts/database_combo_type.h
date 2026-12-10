class database_combo_type : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the database_combo_type data
	//  script (combo definition record; its paired state registers
	//  the five combo entries into the shared list). Handler
	//  @0x642240 (field_60; thread handler for method 0x13A; REA
	//  observed FUN_00642240): no AdjustStackSize on state 0, states
	//  1/2 pop via @48E8F0(2), no decrement on pops, park epilogue.
	static void Handler_642240(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x6422B0, objdump):
	//  rebuilds this combo's entries in the list(handle) slot at
	//  params+0x24 (type GlobalScriptsArray[216], [0xA3BB04]):
	//  _86B4B0(8) + PerformOperation(3) clears the list, then for each
	//  of params+0x0C/+0x10/+0x14/+0x18/...1C entry words: _86B4B0(8)
	//  + PerformOperation(9, {entry, list(handle)}) pushes the entry;
	//  finally _86B4B0(7), params+0x20 = 0, DecreaseStateMessageCount.
	//  Native stores the handle word at params+0x24 and passes its
	//  address; repo ListType::PerformOperation dereferences p[0]/p[1],
	//  so callers pass {&word-at-params+0x24} for case 3 and
	//  {entry, &that-word} for case 9 (the established convention).
	//  Passing `&key` (one dereference short) crashed with
	//  vector<char>::clear(this=0x0)
	//  in run44; the handle may also be zero when the owning combo
	//  node was never seeded, so both ops are gated port-side.
	static void State_6422B0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		DataType* list216 = (DataType*)GlobalScriptsArray[216];
		uint32_t& listWord = parameters[0x24 / sizeof(uint32_t)];

		node->_86B4B0(8);
		if (list216 && listWord)
		{
			int* pp[1] = {(int*)&listWord};
			list216->PerformOperation(3, pp);
		}
		const int entryOffsets[5] = {0x0C, 0x10, 0x14, 0x18, 0x1C};
		for (int i = 0; i < 5; ++i)
		{
			node->_86B4B0(8);
			if (list216 && listWord)
			{
				const uint32_t entryWord = parameters[entryOffsets[i] / sizeof(uint32_t)];
				int* pp[2] = {(int*)(intptr_t)entryWord, (int*)&listWord};
				list216->PerformOperation(9, pp);
			}
		}
		node->_86B4B0(7);
		parameters[0x20 / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_combo_type", "Node", false, false);

		//  *(inst+0x60) = FUN_00642240 (REA @0x6423D0, observed).
		inst->SetField60(&Handler_642240);

		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x1349, (char*)"0", 0);
		inst->AddMember(0x148b, nullptr, 0);
		inst->AddMember(0x148c, nullptr, 0);
		inst->AddMember(0x148d, nullptr, 0);
		inst->AddMember(0x148e, nullptr, 0);
		inst->AddMember(0x148f, nullptr, 0);
		inst->AddMember(0x1490, nullptr, 0);
		inst->AddMember(0x1491, nullptr, 0);
		inst->AddMember(0x883, (char*)"5", 0);

		//  Method registration in @0x6423D0 (observed): 0x13A (thread
		//  @642240, state @6422B0).
		inst->AddMethod(0x13a, &Handler_642240, &State_6422B0);

		//  Local registration in @0x6423D0 (observed): (@642240, null).
		inst->AddLocal(&Handler_642240, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

database_combo_type::Create();
