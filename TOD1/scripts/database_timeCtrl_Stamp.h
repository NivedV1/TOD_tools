class database_timeCtrl_Stamp : public Scriptbaked
{
public:
	//  Purpose: read one parameter word by byte offset from a
	//  node's m_Parameters (native dereferences unchecked; the
	//  null guards here are port-side).
	static uint32_t ParamWord(Node* node, unsigned byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: Global[65] list(entity) op5 (size) on a list
	//  word held in a parameter (database_mission_specific
	//  ListCountOf precedent; native reads the raw
	//  [listWord+8] byte size divided by the type scale at
	//  [type+0x24], the repo op5 is the equivalent).
	static int ListCountOf(DataType* type, const uint32_t listWord)
	{
		int count = 0;
		if (type && listWord)
		{
			uint32_t list = listWord;
			int* pp[2] = {&count, (int*)&list};
			type->PerformOperation(5, pp);
		}
		return count;
	}

	//  Purpose: Global[65] list(entity) op10 ([] integer)
	//  element word of a list at an index
	//  (database_mission_specific ListElemOf precedent; native
	//  reads [[listWord+4]+4 + scale*index*4] raw).
	static uint32_t ListElemOf(DataType* type, const uint32_t listWord, const int index)
	{
		uint32_t out = 0;
		int idx = index;
		if (type && listWord)
		{
			uint32_t list = listWord;
			int* pp[3] = {(int*)&out, &idx, (int*)&list};
			type->PerformOperation(10, pp);
		}
		return out;
	}

	//  Purpose: Global[65] list(entity) op3 (clear) on a copy
	//  of a list word (native PerformOperation(3) via
	//  vtable+0x44 on &stackCopy of params+0x0C).
	static void ListClearOf(DataType* type, const uint32_t listWord)
	{
		if (!type || !listWord)
			return;
		uint32_t list = listWord;
		int* pp[1] = {(int*)&list};
		type->PerformOperation(3, pp);
	}

	//  Purpose: Global[65] list(entity) op9 (push_back x) with
	//  the repo pointer-slot convention {x, &list}
	//  (database_mission_specific ListPushBackOf precedent).
	static void ListPushBackOf(DataType* type, const uint32_t listWord, const uint32_t value)
	{
		if (!type || !listWord)
			return;
		uint32_t list = listWord;
		int* pp[2] = {(int*)(uintptr_t)value, (int*)&list};
		type->PerformOperation(9, pp);
	}

	//  Purpose: poll one entity property word (@869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out). Out is
	//  zeroed first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: park thread handler for the
	//  database_timeCtrl_Stamp data script (time-control stamp
	//  record: its states rebuild the params+0x0C entity list
	//  from the first-child chain and replay it). Handler
	//  @0x654B90 (field_60; thread handler for methods
	//  0x13A/0x53C/0x53D; objdump): state 0
	//  AdjustStackSize(2) @48E6A0 (locals slot0 tEntity, slot1
	//  tINTEGER); states 1/2 gate PopFromStackAndSetCurrent(2)
	//  @48E8F0 when a saved callstack ref exists (-1 or any
	//  other state -> release: stack size word -= 2 then
	//  PopFromCallstack @48E470; 1 -> plain return). Park
	//  epilogue: state=1, Sleeping set / SleepRealTime
	//  cleared, scene time read @48CD00, sleep until -1.
	static void Handler_654B90(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->DecrementStackSize();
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
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x13A (@0x654C10,
	//  objdump): seeds the stamp record -- journals
	//  _86B4B0(3), zeroes params+0x10, copies
	//  CommonScriptNode params+0x84 into params+0x14 (journal
	//  4 before the copy), journals _86B4B0(2), clears the
	//  params+0x0C Global[65] list copy (op3) -- then walks
	//  the first-child chain with slot0 (tEntity) as cursor:
	//  children passing HasPropertyId @86A130 (CacheScriptNode
	//  params+0xD4 word) whose property 1 (@869E80) polls 0,
	//  or polls non-zero then polls == 2 on the repeat poll,
	//  get journal _86B4B0(2) and a push_back (op9) of the
	//  child word onto the params+0x0C list; every child
	//  advances slot0 over m_NextSibling (+0x34) until null.
	//  Tail: DecreaseStateMessageCount @48CD50.
	static void State_654C10(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(3);
		parameters[0x10 / sizeof(uint32_t)] = 0;
		const uint32_t common84 = ParamWord(CommonScriptNode, 0x84);
		node->_86B4B0(4);
		parameters[0x14 / sizeof(uint32_t)] = common84;
		node->_86B4B0(2);
		ListClearOf(list65, parameters[0x0C / sizeof(uint32_t)]);

		int& slot0 = thread->CurrentLocalSlot(0);
		slot0 = (int)(uintptr_t)node->m_FirstChild;
		while (slot0 != 0)
		{
			Node* cursor = (Node*)(uintptr_t)(uint32_t)slot0;
			int hasArgs[2] = {0, (int)ParamWord(CacheScriptNode, 0xD4)};
			cursor->HasPropertyId(hasArgs);
			if (hasArgs[0] != 0)
			{
				uint32_t poll = 0;
				PollWord_869E80(cursor, 1, poll);
				bool push = (poll == 0);
				if (!push)
				{
					PollWord_869E80(cursor, 1, poll);
					push = (poll == 2);
				}
				if (push)
				{
					node->_86B4B0(2);
					ListPushBackOf(list65, parameters[0x0C / sizeof(uint32_t)], (uint32_t)slot0);
				}
			}
			slot0 = (int)(uintptr_t)cursor->m_NextSibling;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x53C (@0x654D50,
	//  objdump): replays the params+0x0C Global[65] list with
	//  slot1 (tINTEGER) as index -- sets slot1 = 0, journals
	//  _86B4B0(2); while slot1 <= count-1 (count from the raw
	//  [list+8]/scale bound, modelled as op5): journals 2,
	//  CallPropertySetter(0x5BE, {0}) @86A6C0 on list[slot1]
	//  with a zeroed out word, journals 2 again,
	//  TriggerGlobalScript(0x1FB, null) @86A340 on the same
	//  element, bails to the Decrease tail when the thread
	//  gained a saved callstack ref, increments slot1 and
	//  journals 2 before the next bound check. Tail:
	//  DecreaseStateMessageCount.
	static void State_654D50(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		int& slot1 = thread->CurrentLocalSlot(1);
		slot1 = 0;
		node->_86B4B0(2);
		while (slot1 <= ListCountOf(list65, parameters[0x0C / sizeof(uint32_t)]) - 1)
		{
			node->_86B4B0(2);
			Node* elem = (Node*)(uintptr_t)ListElemOf(list65, parameters[0x0C / sizeof(uint32_t)], slot1);
			uint32_t out = 0;
			if (elem)
				elem->CallPropertySetter(0x5BE, &out);
			node->_86B4B0(2);
			if (elem)
				elem->TriggerGlobalScript(0x1FB, nullptr);
			if (thread->HasCallStackRef())
				break;
			++slot1;
			node->_86B4B0(2);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x53D (@0x654E60,
	//  objdump): like State_654D50 (slot1 index over the
	//  params+0x0C Global[65] list, journal _86B4B0(2)
	//  around each step), but between the
	//  CallPropertySetter(0x5BE, {0}) @86A6C0 on list[slot1]
	//  and the advance it tests HasPropertyId @86A130 on the
	//  element (CacheScriptNode params+0x1D8 word); on a hit
	//  it journals 2 and calls
	//  CallPropertySetter(0x88C, {0}) @86A6C0 on the same
	//  element. Tail: DecreaseStateMessageCount.
	static void State_654E60(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		int& slot1 = thread->CurrentLocalSlot(1);
		slot1 = 0;
		node->_86B4B0(2);
		while (slot1 <= ListCountOf(list65, parameters[0x0C / sizeof(uint32_t)]) - 1)
		{
			node->_86B4B0(2);
			Node* elem = (Node*)(uintptr_t)ListElemOf(list65, parameters[0x0C / sizeof(uint32_t)], slot1);
			uint32_t out = 0;
			if (elem)
				elem->CallPropertySetter(0x5BE, &out);
			node->_86B4B0(2);
			if (elem)
			{
				int hasArgs[2] = {0, (int)ParamWord(CacheScriptNode, 0x1D8)};
				elem->HasPropertyId(hasArgs);
				if (hasArgs[0] != 0)
				{
					node->_86B4B0(2);
					uint32_t out2 = 0;
					elem->CallPropertySetter(0x88C, &out2);
				}
			}
			++slot1;
			node->_86B4B0(2);
		}

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_timeCtrl_Stamp", "Node", false, false);
		inst->AddMember(0x138f, nullptr, 0);
		inst->AddMember(0x1390, nullptr, 0);
		inst->AddMember(0x5b8, nullptr, 0);
		inst->AddMember(0x5b9, (char*)"false", 0);
		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x7fd, (char*)"0", 0);
		inst->SetField60(&Handler_654B90);
		inst->AddMethod(0x13a, &Handler_654B90, &State_654C10);
		inst->AddMethod(0x53c, &Handler_654B90, &State_654D50);
		inst->AddMethod(0x53d, &Handler_654B90, &State_654E60);
		inst->AddLocal(&Handler_654B90, tEntity);
		inst->AddLocal(&Handler_654B90, tINTEGER);
		inst->CalculateSize();
		return inst;
	};
};

database_timeCtrl_Stamp::Create();
