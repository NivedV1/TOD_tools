class database_ram_taunts : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the database_ram_taunts data
	//  script (Folder record of ram taunts; states walk the Cache
	//  taunt list). Handler @0x650530 (field_60; thread handler for
	//  methods 0x13B/0x144; objdump): AdjustStackSize(2) on state 0,
	//  states 1/2 pop via @48E8F0(2), stack decremented by 2 on pops,
	//  park epilogue.
	static void Handler_650530(ScriptThread* thread)
	{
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

	//  Purpose: paired state for method 0x144 (@0x6505B0, objdump):
	//  prune pass over the Cache params[0x474] list (type
	//  GlobalScriptsArray[65]): Cache->_86B4B0(0xFD); slot0 =
	//  count-1 (signed idiv by elemSize); while slot0 >= 0:
	//  Cache->_86B4B0(0xFD) per element, element fetch, when the
	//  element is non-null and not tagged-for-unload
	//  (@88D490 GetIsTaggedForUnload via @88D490 call) also
	//  Cache->_86B4B0(0xFD), then PerformOperation(4) erase
	//  {&slot0, &listWord} (@8712F0 case 4, ListType pointer-array
	//  convention, gated on the handle word port-side); slot0--.
	//  Ends DecreaseStateMessageCount (regular call).
	static void State_6505B0(ScriptThread* thread, void*)
	{
		DataType* list65 = (DataType*)GlobalScriptsArray[65];
		const int elemSize = *(int*)((char*)list65 + 0x24);

		CacheScriptNode->_86B4B0(0xFD);
		uint32_t listWord = CacheScriptNode->m_Parameters[0x474 / sizeof(uint32_t)];
		int index = (listWord >= 0x1000000 && elemSize != 0)
			? (int)(((const std::vector<char>*)(uintptr_t)listWord)->size()
			        / ((size_t)elemSize * 4)) - 1
			: -1;
		thread->CurrentLocalSlot(0) = index;
		while (index >= 0)
		{
			CacheScriptNode->_86B4B0(0xFD);
			listWord = CacheScriptNode->m_Parameters[0x474 / sizeof(uint32_t)];
			Node* element = nullptr;
			if (listWord >= 0x1000000 && elemSize != 0 && index >= 0)
			{
				auto* list = (std::vector<char>*)(uintptr_t)listWord;
				const size_t stride = (size_t)elemSize * 4;
				if (((size_t)index + 1) * stride <= list->size())
					element = *(Node**)(list->data() + (size_t)index * stride);
			}
			bool keep = false;
			if (element)
			{
				CacheScriptNode->_86B4B0(0xFD);
				keep = element->GetIsTaggedForUnload();
			}
			if (keep)
			{
				CacheScriptNode->_86B4B0(0xFD);
				int* pp[2] = {&index, (int*)&listWord};
				list65->PerformOperation(4, pp);
			}
			else if (!element)
		{
				CacheScriptNode->_86B4B0(0xFD);
				int* pp[2] = {&index, (int*)&listWord};
				list65->PerformOperation(4, pp);
			}
			index = thread->CurrentLocalSlot(0) - 1;
			thread->CurrentLocalSlot(0) = index;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x6506D0, objdump):
	//  slot1-cursor walk over this node's first-child chain:
	//  Cache->_86B4B0(0xFD) per child, PerformOperation(9) push
	//  {child, Cache params[0x474] list} onto list65 (pointer-array
	//  convention, gated on the handle word port-side); slot1 =
	//  m_NextSibling each step. Ends DecreaseStateMessageCount
	//  (regular call).
	static void State_6506D0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		DataType* list65 = (DataType*)GlobalScriptsArray[65];

		Node* child = node->m_FirstChild;
		thread->CurrentLocalSlot(1) = (int)(uintptr_t)child;
		while (child)
		{
			CacheScriptNode->_86B4B0(0xFD);
			uint32_t listWord = CacheScriptNode->m_Parameters[0x474 / sizeof(uint32_t)];
			if (list65 && listWord)
			{
				int value = (int)(uintptr_t)child;
				int* pp[2] = {(int*)(intptr_t)value, (int*)&listWord};
				list65->PerformOperation(9, pp);
			}
			child = child->m_NextSibling;
			thread->CurrentLocalSlot(1) = (int)(uintptr_t)child;
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_ram_taunts", "Folder", false, false);
		
		inst->AddMember(0x883, (char*)"6", 0);
		inst->AddMember(0x134a, (char*)"2", 0);
		//  *(inst+0x60) = FUN_00650530 (objdump @0x650782, observed).
		inst->SetField60(&Handler_650530);

		//  Method registrations in @0x650782 (observed): 0x13B (thread
		//  @650530, state @6506D0), 0x144 (thread @650530, state @6505B0).
		inst->AddMethod(0x13b, &Handler_650530, &State_6506D0);
		inst->AddMethod(0x144, &Handler_650530, &State_6505B0);

		//  Local registrations in @0x650782 (observed): (@650530,
		//  tINTEGER) (DAT_00A3CEB8), (@650530, tEntity)
		//  (DAT_00A3CEE0).
		inst->AddLocal(&Handler_650530, tINTEGER);
		inst->AddLocal(&Handler_650530, tEntity);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_ram_taunts::Create();