class global_prop_list : public Scriptbaked
{
public:
	//  Purpose: park thread handler @0x688F40 (field_60 and the method
	//  0x13A handler): no AdjustStackSize on state 0, states 1/2 gate
	//  pop(2), -1 pops the callstack without a stack-size decrement,
	//  state 1 returns, default pops. Park epilogue writes state 1,
	//  Sleeping set / SleepRealTime clear, GetSceneTime and deadline -1.
	static void Handler_688F40(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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

	//  Purpose: paired state for method 0x13A (@0x689160, objdump):
	//  installs the Handler_688F40 -> Proc_688FB0 transition pair
	//  (@0x48CE10, field_4=0) with this node and the global script at
	//  GlobalScriptsArray[208] (GetGlobalScriptById(218)); ends with
	//  DecreaseStateMessageCount. Faithful to objdump; null guards are
	//  port-side (native dereferences CurrentScriptNode unchecked).
	static void State_689160(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_688F40, 0, &Proc_688FB0,
		                               node, (Scriptbaked*)GlobalScriptsArray[208]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x50C (@0x689060, objdump):
	//  journals _86B4B0(0x135) on the cache node and pushes args[0]
	//  (an entity/list element word) into the cache's global prop
	//  list at params+0x554 through list(entity) (GlobalScriptsArray[65])
	//  operation 9 (push_back). Ends with DecreaseStateMessageCount.
	//  Null guards are port-side; list params use the repo pointer-array
	//  convention (ListType.cpp, commit bd807ca).
	static void State_689060(ScriptThread* thread, void* args)
	{
		Node* cache = CacheScriptNode;
		if (cache && cache->m_Parameters)
		{
			cache->_86B4B0(0x135);
			uint32_t listWord = cache->m_Parameters[0x554 / sizeof(uint32_t)];
			DataType* listType = (DataType*)GlobalScriptsArray[65];
			const int value = args ? (int)*(const uint32_t*)args : 0;
			if (listType && listWord)
			{
				int* pp[2] = {(int*)(intptr_t)value, (int*)&listWord};
				listType->PerformOperation(9, pp);
				cache->m_Parameters[0x554 / sizeof(uint32_t)] = listWord;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x50D (@0x6890B0, objdump):
	//  journals _86B4B0(0x135) on the cache node, looks up args[0] in
	//  the cache's prop list (params+0x554) via list(entity) operation
	//  7 (index), snapshots the resulting index into the current local
	//  slot, and, when positive, writes 0 over that list element with
	//  operation 0xB ([](integer,x)). Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_6890B0(ScriptThread* thread, void* args)
	{
		Node* cache = CacheScriptNode;
		if (cache && cache->m_Parameters)
		{
			cache->_86B4B0(0x135);
			uint32_t listWord = cache->m_Parameters[0x554 / sizeof(uint32_t)];
			DataType* listType = (DataType*)GlobalScriptsArray[65];
			const int value = args ? (int)*(const uint32_t*)args : 0;
			int index = -1;
			if (listType && listWord)
			{
				int* pp[3] = {&index, (int*)&value, (int*)&listWord};
				listType->PerformOperation(7, pp);
				thread->CurrentLocalSlot(0) = index;
				if (index > 0)
				{
					const int zero = 0;
					int* set[3] = {&index, (int*)&zero, (int*)&listWord};
					listType->PerformOperation(0xb, set);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: script-local prop-list transition handler @0x688FB0
	//  (two tINTEGER locals): state 0 reserves 2 stack slots, zeroes
	//  local 0, journals _86B4B0(0x135) on the cache node, clears the
	//  cache prop list (params+0x554) via list operation 3, sets state
	//  1 and sleeps for -1.0 s; states 1/2 gate pop(2) with a two-slot
	//  decrement on -1; other states decrement 2 slots and pop. The
	//  native body is fully decoded; null guards are port-side.
	static void Proc_688FB0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(2);
			thread->CurrentLocalSlot(0) = 0;
			Node* cache = CacheScriptNode;
			if (cache && cache->m_Parameters)
			{
				cache->_86B4B0(0x135);
				uint32_t listWord = cache->m_Parameters[0x554 / sizeof(uint32_t)];
				DataType* listType = (DataType*)GlobalScriptsArray[65];
				if (listType && listWord)
				{
					int* pp[1] = {(int*)&listWord};
					listType->PerformOperation(3, pp);
					cache->m_Parameters[0x554 / sizeof(uint32_t)] = listWord;
				}
			}
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;
		}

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
			return;

		default:
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("global_prop_list", "Node", false, true);

		//  *(inst+0x60) = FUN_00688F40 (objdump @0x6891DE).
		inst->SetField60(&Handler_688F40);

		//  Method registrations in Create @0x6891E5/0x6891FB/0x689211:
		//  0x13A (handler @688F40, state @689160), 0x50C
		//  (@688FB0/@689060), 0x50D (@688FB0/@6890B0).
		inst->AddMethod(0x13a, &Handler_688F40, &State_689160);
		inst->AddMethod(0x50c, &Proc_688FB0, &State_689060);
		inst->AddMethod(0x50d, &Proc_688FB0, &State_6890B0);

		//  Local registrations in Create: (@688F40, null) and two
		//  (@688FB0, tINTEGER) slots (objdump @0x68921F/@0x689232/
		//  @0x689245).
		inst->AddLocal(&Handler_688F40, nullptr);
		inst->AddLocal(&Proc_688FB0, tINTEGER);
		inst->AddLocal(&Proc_688FB0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

global_prop_list::Create();
