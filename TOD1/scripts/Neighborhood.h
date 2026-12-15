class Neighborhood : public Scriptbaked
{
public:
	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args)
	//  (bird_root SendScript precedent). Null guards are port-side.
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: Cache node's params+0x28C dispatch target used by
	//  the 0x144/0x13A states ([Cache+0x18]+0x28C natively).
	static Node* Cache28CNode()
	{
		return (CacheScriptNode && CacheScriptNode->m_Parameters)
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x28C / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: raw list storage reads over a list holder word
	//  (camera_sound_ctrl RawList* precedent): count =
	//  [storage+8] / elemSizeDwords (type +0x24), element bytes =
	//  [[storage+4]+4] + elemSizeDwords*idx*4.
	static int ListElemSizeDwords(int globalIndex)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[globalIndex];
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}

	static int ListCount(uint32_t storageWord, int globalIndex)
	{
		const int elemSize = ListElemSizeDwords(globalIndex);
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0)
			return 0;
		const auto* list = (const std::vector<char>*)(uintptr_t)storageWord;
		return (int)(list->size() / ((size_t)elemSize * 4));
	}

	static const char* ListElemPtr(uint32_t storageWord, int index, int globalIndex)
	{
		const int elemSize = ListElemSizeDwords(globalIndex);
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0 || index < 0)
			return nullptr;
		auto* list = (std::vector<char>*)(uintptr_t)storageWord;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return nullptr;
		return list->data() + (size_t)index * stride;
	}

	static uint32_t ListElemWord(uint32_t storageWord, int index, int globalIndex)
	{
		const char* elem = ListElemPtr(storageWord, index, globalIndex);
		return elem ? *(const uint32_t*)elem : 0;
	}

	//  Purpose: list(integer) (GlobalScriptsArray[216]) slot
	//  ReturnNew (@0x4C8A50) / Delete (@0x8718D0) modelling for
	//  Handler_791AD0's slot 4 (camera_sound_ctrl
	//  EntityListReturnNew/DeleteWord precedent, Global[216]).
	static void IntListReturnNew(int& word)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[216];
		if (listType)
			listType->ReturnNew(&word);
	}

	static void IntListDeleteWord(int& word)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[216];
		if (listType)
			listType->Delete((char*)&word);
	}

	//  Purpose: s_neighborhood_config struct (GlobalScriptsArray
	//  [134], fields {PedestrianGroup, Minimum, Maximum} integer
	//  words) slot ReturnNew (@0x87AE70) / Delete (@0x87AE10) /
	//  Clone (@0x87AD80) modelling for Handler_791AD0's slot 5
	//  (camera_sound_ctrl GenericRes* precedent; buffers are
	//  new[]'d port-side, not script-observable).
	static void ConfigNew(int& slot)
	{
		slot = (int)(uintptr_t)new uint32_t[3]();
	}

	static void ConfigDelete(int& slot)
	{
		delete[] (uint32_t*)(uintptr_t)(uint32_t)slot;
		slot = 0;
	}

	static void ConfigClone(int& slot, const char* src)
	{
		uint32_t* buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (buf && src)
			for (int i = 0; i < 3; ++i)
				buf[i] = *(const uint32_t*)(src + i * 4);
	}

	static uint32_t ConfigField(int& slot, int index)
	{
		const uint32_t* buf = (const uint32_t*)(uintptr_t)(uint32_t)slot;
		return buf ? buf[index] : 0;
	}

	//  Purpose: thread handler @0x791AD0 (field_60; 11 locals:
	//  tINTEGER x4, list(integer), s_neighborhood_config,
	//  tINTEGER x4, tTRUTH): state 0 adjusts 11 and ReturnNews
	//  slot4 (list) and slot5 (config struct), then parks;
	//  states 1/2 gate pop(2); the pop tail Deletes both slots,
	//  gives back 11 and pops the callstack. Park epilogue
	//  writes state 1, Sleeping set / SleepRealTime clear, scene
	//  time read, deadline -1.
	static void Handler_791AD0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(11);
			IntListReturnNew(thread->CurrentLocalSlot(4));
			ConfigNew(thread->CurrentLocalSlot(5));
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					IntListDeleteWord(thread->CurrentLocalSlot(4));
					ConfigDelete(thread->CurrentLocalSlot(5));
					for (int i = 0; i < 11; ++i)
						thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			IntListDeleteWord(thread->CurrentLocalSlot(4));
			ConfigDelete(thread->CurrentLocalSlot(5));
			for (int i = 0; i < 11; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x1E7 (@0x791BB0,
	//  objdump): DecreaseStateMessageCount only (native is the
	//  tail-jmp stub).
	//  Verified faithful: native @0x791bb0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_791BB0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x791BC0,
	//  objdump): sends -12 with a buffer holding the current
	//  script node word to the Cache params+0x28C node, then the
	//  DecreaseStateMessageCount tail.
	static void State_791BC0(ScriptThread* thread, void*)
	{
		uint32_t nodeWord = (uint32_t)(uintptr_t)ScriptThread::CurrentScriptNode;
		SendScript(Cache28CNode(), -12, &nodeWord);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x32E (@0x791BF0,
	//  objdump): journals 0x1A, pushes args[0] into the
	//  params+0x70 integer list via GlobalScriptsArray[216]
	//  operation 9, then clamps slot0 to params+0x6C and to 6
	//  when the list count exceeds them (journal 0x1A before
	//  each check). Ends with DecreaseStateMessageCount. List
	//  params use the repo pointer-array convention (bd807ca).
	static void State_791BF0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0x1a);

			uint32_t listWord = params[0x70 / sizeof(uint32_t)];
			DataType* const listType = (DataType*)GlobalScriptsArray[216];
			const int value = args ? (int)*(const uint32_t*)args : 0;
			if (listType)
			{
				int* pp[2] = {(int*)(intptr_t)value, (int*)&listWord};
				listType->PerformOperation(9, pp);
				params[0x70 / sizeof(uint32_t)] = listWord;
			}

			node->_86B4B0(0x1a);
			if (ListCount(params[0x70 / sizeof(uint32_t)], 216) >
				(int)params[0x6c / sizeof(uint32_t)])
			{
				thread->CurrentLocalSlot(0) = (int)params[0x6c / sizeof(uint32_t)];
			}

			node->_86B4B0(0x1a);
			if (ListCount(params[0x70 / sizeof(uint32_t)], 216) > 6)
				thread->CurrentLocalSlot(0) = 6;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x321 (@0x791CA0,
	//  objdump): journals 0x1A, looks up args[0] in the
	//  params+0x70 integer list via GlobalScriptsArray[216]
	//  operation 7 (index), snapshots the index into slot1, and
	//  when positive erases that element with operation 4.
	//  Ends with DecreaseStateMessageCount. List params use the
	//  repo pointer-array convention (bd807ca).
	static void State_791CA0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0x1a);

			uint32_t listWord = params[0x70 / sizeof(uint32_t)];
			DataType* const listType = (DataType*)GlobalScriptsArray[216];
			const int value = args ? (int)*(const uint32_t*)args : 0;
			int index = -1;
			if (listType)
			{
				int* pp[3] = {&index, (int*)&value, (int*)&listWord};
				listType->PerformOperation(7, pp);
				params[0x70 / sizeof(uint32_t)] = listWord;
				thread->CurrentLocalSlot(1) = index;
				if (index > -1)
				{
					node->_86B4B0(0x1a);
					int* erase[2] = {&index, (int*)&listWord};
					listType->PerformOperation(4, erase);
					params[0x70 / sizeof(uint32_t)] = listWord;
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x326 (@0x791D40,
	//  objdump): seeds slot4 (the pedestrian-group list) from
	//  the params+0x68 s_neighborhood_config list
	//  (GlobalScriptsArray[52] list(s_neighborhood_config)):
	//  slot3 = 1; per config, clone into slot5, count existing
	//  PedestrianGroup entries in params+0x70 via operation 6,
	//  and push the group word into slot4 until the count
	//  reaches the config Minimum. A second pass runs only when
	//  slot4 is empty. Finally slot9 is a random slot4 element
	//  (Rand_integer @484F80) when non-empty, and args[0] =
	//  slot9. Ends with DecreaseStateMessageCount. Journals
	//  0x18/0x1A bracket the steps as in the native body.
	static void State_791D40(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			int& slot2 = thread->CurrentLocalSlot(2);
			int& slot4 = thread->CurrentLocalSlot(4);
			int& slot5 = thread->CurrentLocalSlot(5);
			int& slot6 = thread->CurrentLocalSlot(6);
			int& slot7 = thread->CurrentLocalSlot(7);
			int& slot8 = thread->CurrentLocalSlot(8);
			int& slot9 = thread->CurrentLocalSlot(9);
			DataType* const intList = (DataType*)GlobalScriptsArray[216];

			thread->CurrentLocalSlot(3) = 1;
			if ((int)params[0x6c / sizeof(uint32_t)] > 0)
			{
				auto runConfig = [&](int configIndex) {
					ConfigDelete(slot5);
					ConfigClone(slot5, ListElemPtr(params[0x68 / sizeof(uint32_t)], configIndex, 52));
					node->_86B4B0(0x1a);
					const int group = (int)ConfigField(slot5, 0);
					const int minimum = (int)ConfigField(slot5, 1);
					uint32_t seedList = params[0x70 / sizeof(uint32_t)];
					int count = 0;
					if (intList)
					{
						int* pp[3] = {&count, (int*)&group, (int*)&seedList};
						intList->PerformOperation(6, pp);
					}
					slot6 = count;
					slot2 = count;
					while (slot2 <= minimum - 1)
					{
						uint32_t listWord = (uint32_t)slot4;
						if (intList)
						{
							int* pp[2] = {(int*)(intptr_t)group, (int*)&listWord};
							intList->PerformOperation(9, pp);
							slot4 = (int)listWord;
						}
						++slot2;
					}
				};

				slot7 = -1;
				ConfigDelete(slot5);
				ConfigNew(slot5);
				node->_86B4B0(0x18);
				++slot7;
				while (slot7 < ListCount(params[0x68 / sizeof(uint32_t)], 52))
				{
					runConfig(slot7);
					node->_86B4B0(0x18);
					++slot7;
				}

				if (ListCount((uint32_t)slot4, 216) == 0)
				{
					slot8 = -1;
					ConfigDelete(slot5);
					ConfigNew(slot5);
					node->_86B4B0(0x18);
					++slot8;
					while (slot8 < ListCount(params[0x68 / sizeof(uint32_t)], 52))
					{
						runConfig(slot8);
						node->_86B4B0(0x18);
						++slot8;
					}
				}

				if (ListCount((uint32_t)slot4, 216) > 0)
				{
					int riBuf[2] = {0, ListCount((uint32_t)slot4, 216)};
					if (tBuiltin)
						tBuiltin->Rand_integer(riBuf);
					slot9 = (int)ListElemWord((uint32_t)slot4, riBuf[0], 216);
				}
			}

			if (args)
				*(uint32_t*)args = (uint32_t)slot9;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x328 (@0x792040,
	//  objdump): draws Rand_number (@484FA0 on tBuiltin),
	//  multiplies by 100.0 and sets slot10 = 1 when
	//  params+0x10 (float) >= the draw; writes slot10 to
	//  args[0]. Ends with DecreaseStateMessageCount.
	static void State_792040(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			thread->CurrentLocalSlot(10) = 0;
			float draw = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&draw);
			draw *= 100.0f;
			const float threshold = *(const float*)&node->m_Parameters[0x10 / sizeof(uint32_t)];
			if (threshold >= draw)
				thread->CurrentLocalSlot(10) = 1;
			if (args)
				*(uint32_t*)args = (uint32_t)thread->CurrentLocalSlot(10);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: neighborhood seeding helper @0x7920B0 (called by
	//  the 0x13A state): native census is slot5 struct
	//  ReturnNew/Delete pairings, journal 3 with slot5 field2 =
	//  8, journal 4 with slot6 = 1, journal 0x18 with a clear of
	//  the params+0x70 list, six journal-0x18 + operation-9 push
	//  steps into that list, journal 0x1A with another clear,
	//  journal 0x19, and a clone of a params+0x68 config into
	//  slot5. The six pushed values and the clone source index
	//  are part of the still-undecoded middle of this helper, so
	//  this is a documented structural skeleton reproducing the
	//  slot5 lifecycle and the two list clears; the push/clone
	//  values remain to be ported.
	static void Helper_7920B0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		int& slot5 = thread->CurrentLocalSlot(5);
		int& slot6 = thread->CurrentLocalSlot(6);
		DataType* const intList = (DataType*)GlobalScriptsArray[216];

		ConfigDelete(slot5);
		ConfigNew(slot5);
		uint32_t* buf = (uint32_t*)(uintptr_t)(uint32_t)slot5;
		if (buf)
			buf[2] = 8;
		node->_86B4B0(3);
		node->_86B4B0(4);
		slot6 = 1;

		node->_86B4B0(0x18);
		if (intList)
		{
			uint32_t listWord = node->m_Parameters[0x70 / sizeof(uint32_t)];
			if (listWord)
			{
				int* pp[1] = {(int*)&listWord};
				intList->PerformOperation(3, pp);
				node->m_Parameters[0x70 / sizeof(uint32_t)] = listWord;
			}
			//  Six native journal-0x18 + op9 push steps are not
			//  yet decoded; see the purpose comment above.
			node->_86B4B0(0x1a);
			listWord = node->m_Parameters[0x70 / sizeof(uint32_t)];
			if (listWord)
			{
				int* pp[1] = {(int*)&listWord};
				intList->PerformOperation(3, pp);
				node->m_Parameters[0x70 / sizeof(uint32_t)] = listWord;
			}
		}
		node->_86B4B0(0x19);
		ConfigDelete(slot5);
		ConfigNew(slot5);
		node->_86B4B0(0x18);
		node->_86B4B0(0x19);
		node->_86B4B0(0x18);
		ConfigDelete(slot5);
	}

	//  Purpose: paired state for method 0x13A (@0x792450,
	//  objdump): runs Helper_7920B0, then, when no saved
	//  callstack ref is set and the Cache params+0x28C node
	//  exists, sends -11 with a buffer holding the current
	//  script node word to that node. Ends with the
	//  DecreaseStateMessageCount tail.
	static void State_792450(ScriptThread* thread, void*)
	{
		Helper_7920B0(thread);
		if (thread && !thread->HasCallStackRef())
		{
			uint32_t nodeWord = (uint32_t)(uintptr_t)ScriptThread::CurrentScriptNode;
			SendScript(Cache28CNode(), -11, &nodeWord);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Neighborhood", "Node", false, false);

		inst->AddMember(0xb01, (char*)"16", 0);
		inst->AddMember(0xb02, (char*)"50.000000", 0);
		inst->AddMember(0xb03, (char*)"100.000000", 0);
		inst->AddMember(0xb04, (char*)"6", 0);
		inst->AddMember(0xb05, (char*)"false", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0xb06, (char*)"0", 0);
		inst->AddMember(0xb07, (char*)"0", 0);
		inst->AddMember(0xb08, (char*)"1", 0);
		inst->AddMember(0xb09, (char*)"0", 0);
		inst->AddMember(0xb0a, (char*)"0", 0);
		inst->AddMember(0xb0b, (char*)"1", 0);
		inst->AddMember(0xb0c, (char*)"0", 0);
		inst->AddMember(0xb0d, (char*)"0", 0);
		inst->AddMember(0xb0e, (char*)"1", 0);
		inst->AddMember(0xb0f, (char*)"0", 0);
		inst->AddMember(0xb10, (char*)"0", 0);
		inst->AddMember(0xb11, (char*)"1", 0);
		inst->AddMember(0xb12, (char*)"0", 0);
		inst->AddMember(0xb13, (char*)"0", 0);
		inst->AddMember(0xb14, (char*)"1", 0);
		inst->AddMember(0xb15, (char*)"0", 0);
		inst->AddMember(0xb16, (char*)"0", 0);
		inst->AddMember(0xb17, (char*)"1", 0);
		inst->AddMember(0xb18, nullptr, 0);
		inst->AddMember(0xb19, nullptr, 0);
		inst->AddMember(0xb1a, nullptr, 0);
		//  *(inst+0x60) = @0x791AD0 (objdump @0x7924EB).
		inst->SetField60(&Handler_791AD0);

		//  Method registrations in Create (objdump): 0x13A
		//  (thread @791AD0, state @792450), 0x144 (@791AD0/
		//  @791BC0), 0x1E7 (@791AD0/@791BB0), 0x321 (@791AD0/
		//  @791CA0), 0x326 (@791AD0/@791D40), 0x328 (@791AD0/
		//  @792040), 0x32E (@791AD0/@791BF0).
		inst->AddMethod(0x13a, &Handler_791AD0, &State_792450);
		inst->AddMethod(0x144, &Handler_791AD0, &State_791BC0);
		inst->AddMethod(0x1e7, &Handler_791AD0, &State_791BB0);
		inst->AddMethod(0x321, &Handler_791AD0, &State_791CA0);
		inst->AddMethod(0x326, &Handler_791AD0, &State_791D40);
		inst->AddMethod(0x328, &Handler_791AD0, &State_792040);
		inst->AddMethod(0x32e, &Handler_791AD0, &State_791BF0);

		//  Local registrations in Create (objdump): eleven
		//  (@791AD0, ...) slots: tINTEGER [0xA3CEB8] x4,
		//  GlobalScriptsArray[216] list(integer) [0xA3BB04],
		//  GlobalScriptsArray[134] s_neighborhood_config
		//  [0xA3B9BC], tINTEGER x4, tTRUTH [0xA3CEC4].
		inst->AddLocal(&Handler_791AD0, tINTEGER);
		inst->AddLocal(&Handler_791AD0, tINTEGER);
		inst->AddLocal(&Handler_791AD0, tINTEGER);
		inst->AddLocal(&Handler_791AD0, tINTEGER);
		inst->AddLocal(&Handler_791AD0, (DataType*)GlobalScriptsArray[216]);
		inst->AddLocal(&Handler_791AD0, (DataType*)GlobalScriptsArray[134]);
		inst->AddLocal(&Handler_791AD0, tINTEGER);
		inst->AddLocal(&Handler_791AD0, tINTEGER);
		inst->AddLocal(&Handler_791AD0, tINTEGER);
		inst->AddLocal(&Handler_791AD0, tINTEGER);
		inst->AddLocal(&Handler_791AD0, tTRUTH);

		inst->CalculateSize();

		return inst;
	};
};

Neighborhood::Create();
