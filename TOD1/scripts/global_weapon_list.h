class global_weapon_list : public Scriptbaked
{
public:
	//  Purpose: park thread handler @0x689480 (field_60 and the method
	//  0x13A handler): no AdjustStackSize on state 0, states 1/2 gate
	//  pop(2), -1 pops without a stack-size decrement, state 1 returns,
	//  default pops; park epilogue (state 1, Sleeping set, deadline -1).
	static void Handler_689480(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x6897A0, objdump):
	//  installs the Handler_689480 -> Proc_6894F0 transition pair
	//  (@0x48CE10, field_4=0) with the current node and the global
	//  script at GlobalScriptsArray[77] (GetGlobalScriptById(216));
	//  ends with DecreaseStateMessageCount.
	static void State_6897A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_689480, 0, &Proc_6894F0,
		                               node, (Scriptbaked*)GlobalScriptsArray[77]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x50A (@0x689580, objdump):
	//  journals _86B4B0(0x132) on the cache node, finds args[0] in the
	//  cache weapon list (params+0x548) via list(entity) op 7 (index)
	//  and stores the index into the current local slot. On -1 it
	//  retries with value 0; a positive index is then written to 0 with
	//  op 0xB, otherwise args[0] is appended with op 9. Finally
	//  AddScriptProperty(9, &index) (@0x869EA0) is issued on args[0]
	//  and the state count is decreased. Body decoded structurally;
	//  null guards are port-side.
	static void State_689580(ScriptThread* thread, void* args)
	{
		Node* cache = CacheScriptNode;
		Node* target = args ? (Node*)(uintptr_t)*(const uint32_t*)args : nullptr;
		int index = -1;
		if (cache && cache->m_Parameters)
		{
			cache->_86B4B0(0x132);
			uint32_t listWord = cache->m_Parameters[0x548 / sizeof(uint32_t)];
			DataType* listType = (DataType*)GlobalScriptsArray[65];
			if (listType && listWord)
			{
				const int value = (int)(uintptr_t)target;
				int* pp[3] = {&index, (int*)&value, (int*)&listWord};
				listType->PerformOperation(7, pp);
				thread->CurrentLocalSlot(0) = index;
				if (index == -1)
				{
					const int zero = 0;
					int* retry[3] = {&index, (int*)&zero, (int*)&listWord};
					listType->PerformOperation(7, retry);
					thread->CurrentLocalSlot(0) = index;
					if (index > 0)
					{
						const int clear = 0;
						int* set[3] = {&index, (int*)&clear, (int*)&listWord};
						listType->PerformOperation(0xb, set);
					}
					else
					{
						int* push[2] = {(int*)(intptr_t)value, (int*)&listWord};
						listType->PerformOperation(9, push);
					}
				}
				cache->m_Parameters[0x548 / sizeof(uint32_t)] = listWord;
			}
		}
		if (target && target->m_ScriptEntity)
		{
			const uint32_t prop = (uint32_t)index;
			target->AddScriptProperty(9, &prop);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x50B (@0x6896F0, objdump):
	//  journals _86B4B0(0x132) on the cache node, looks up args[0] in
	//  cache params+0x548 (list op 7), snapshots the index into the
	//  local slot and, when positive, writes 0 over the element with
	//  op 0xB. Ends with DecreaseStateMessageCount.
	static void State_6896F0(ScriptThread* thread, void* args)
	{
		Node* cache = CacheScriptNode;
		if (cache && cache->m_Parameters)
		{
			cache->_86B4B0(0x132);
			uint32_t listWord = cache->m_Parameters[0x548 / sizeof(uint32_t)];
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
				cache->m_Parameters[0x548 / sizeof(uint32_t)] = listWord;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: script-local weapon-list transition handler @0x6894F0
	//  (one tINTEGER local): state 0 reserves one stack slot, journals
	//  _86B4B0(0x132) on the cache node, clears the cache weapon list
	//  (params+0x548) with list operation 3, sets state 1 and sleeps
	//  -1.0 s; states 1/2 gate pop(2) with a one-slot decrement on -1;
	//  other states decrement one slot and pop. Fully decoded from
	//  objdump; null guards are port-side.
	static void Proc_6894F0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(1);
			Node* cache = CacheScriptNode;
			if (cache && cache->m_Parameters)
			{
				cache->_86B4B0(0x132);
				uint32_t listWord = cache->m_Parameters[0x548 / sizeof(uint32_t)];
				DataType* listType = (DataType*)GlobalScriptsArray[65];
				if (listType && listWord)
				{
					int* pp[1] = {(int*)&listWord};
					listType->PerformOperation(3, pp);
					cache->m_Parameters[0x548 / sizeof(uint32_t)] = listWord;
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
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			return;

		default:
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("global_weapon_list", "Node", false, true);

		//  *(inst+0x60) = FUN_00689480 (objdump @0x68981E).
		inst->SetField60(&Handler_689480);

		//  Method registrations in Create @0x689825/0x68983B/0x689851:
		//  0x13A (@689480/@6897A0), 0x50A (@6894F0/@689580),
		//  0x50B (@6894F0/@6896F0).
		inst->AddMethod(0x13a, &Handler_689480, &State_6897A0);
		inst->AddMethod(0x50a, &Proc_6894F0, &State_689580);
		inst->AddMethod(0x50b, &Proc_6894F0, &State_6896F0);

		//  Local registrations in Create: (@689480, null) and
		//  (@6894F0, tINTEGER) (objdump @0x68985F/@0x689872).
		inst->AddLocal(&Handler_689480, nullptr);
		inst->AddLocal(&Proc_6894F0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

global_weapon_list::Create();
