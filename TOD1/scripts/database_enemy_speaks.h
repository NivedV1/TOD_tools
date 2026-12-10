class database_enemy_speaks : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the database_enemy_speaks
	//  data script (Folder record of enemy speech lists; its paired
	//  states rebuild the Cache record's speech lists per enemy
	//  category). Handler @0x644CE0 (field_60; thread handler for
	//  methods 0x13B/0x13C; objdump): state 0 AdjustStackSize(3)
	//  @48E6A0, then ReturnNew (@4C8A50, ListType::ReturnNew) on the
	//  three list(entity) locals (type GlobalScriptsArray[65] at
	//  [0xA3B8A8]) at slots contents+LocalOffset*4 .. +8, then the
	//  park epilogue. States 1/2 gate pop(2) @48E8F0 when
	//  [thread+0x3C] is set: -1 -> cleanup, 1 -> plain return,
	//  otherwise park; all other states go straight to cleanup.
	//  Cleanup @0x644D25 Deletes (@8718D0) the three locals,
	//  subtracts 3 from the stack size word ([thread+0x34] addw
	//  $-3), and tail-calls PopFromCallstack @48E470. Park epilogue
	//  @0x644DA1: state=1, Sleeping set / SleepRealTime cleared,
	//  GetSceneTime @48CD00 (bit25 clear after the mask), sleep
	//  until -1.
	static void Handler_644CE0(ScriptThread* thread)
	{
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(3);
			if (list65)
			{
				for (int i = 0; i < 3; ++i)
					list65->ReturnNew(&thread->CurrentLocalSlot(i));
			}
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
					goto CLEANUP;
				if (result == 1)
					return;
			}
			break;

		default:
			goto CLEANUP;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
		return;

	CLEANUP:
		if (list65)
		{
			for (int i = 0; i < 3; ++i)
				list65->Delete((char*)&thread->CurrentLocalSlot(i));
		}
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: script-local list filter (@0x644DE0, cdecl
	//  (thread, pair); sole caller State_644FD0): clones the
	//  list(entity) value in pair[1] (type GlobalScriptsArray[65]),
	//  erases elements tagged for unload, installs the filtered
	//  clone in pair[0] (deleting the list originally in pair[0]),
	//  and deletes the pre-clone working list. The thread argument
	//  is never read. Native walks the clone backwards from
	//  count-1 (count = [working+8] / [list65+0x24] read from
	//  pair[1]), calling Node::GetIsTaggedForUnload (@88D490) on
	//  each non-null element word ([[working+4]+4] buffer,
	//  elemSize*index*4 stride) and erasing via
	//  PerformOperation(4) (vtable+0x44) when tagged; null elements
	//  are kept. The port uses repo ops 5/10/4 on the working
	//  handle instead (repo list storage is a std::vector<char>*,
	//  not the native raw layout; cf.
	//  ScriptThread::FilterListPairEraseTaggedForUnload).
	//  Null pair/type guards are port-side (native dereferences
	//  both unchecked).
	static void Helper_644DE0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		if (!list65)
			return;

		uint32_t tmp[2] = {0, 0};
		list65->ReturnNew(&tmp[0]); //  @4C8A50 empty temp
		uint32_t working = pair[1];
		list65->Clone((const int*)&working, (int*)&working); //  @8717D0
		list65->Delete((char*)&tmp[0]); //  @8718D0 delete the empty temp

		int count = 0;
		if (working)
		{
			int* sizeParams[2] = {&count, (int*)&working};
			list65->PerformOperation(5, sizeParams); //  size
		}
		for (int index = count - 1; index >= 0; --index)
		{
			uint32_t elementWord = 0;
			Node* element = nullptr;
			if (working)
			{
				int elemIndex = index;
				int* getParams[3] = {(int*)&elementWord, &elemIndex, (int*)&working};
				list65->PerformOperation(10, getParams); //  [](integer)
				element = (Node*)(uintptr_t)elementWord;
			}
			if (element && element->GetIsTaggedForUnload() && working)
			{
				int eraseIndex = index;
				int* eraseParams[2] = {&eraseIndex, (int*)&working};
				list65->PerformOperation(4, eraseParams); //  erase(integer)
			}
		}

		const uint32_t staleWorking = working;
		list65->Clone((const int*)&working, (int*)&working);
		list65->Delete((char*)pair);
		pair[0] = working;
		list65->Delete((char*)&staleWorking);
	}

	//  Purpose: script-local list builder (@0x644EF0; entry is a
	//  sub $0x14 + jmp *[0x12AEE90] SecuROM thunk with the
	//  plaintext body at @0x644EF9, ported directly here; sole
	//  caller State_645620): clones the Cache list(entity) value
	//  in pair[2], pushes every node on the first-child chain of
	//  the found node in pair[1] (m_FirstChild at node+0x44, then
	//  m_NextSibling at node+0x34) onto the clone via
	//  PerformOperation(9), then installs a further clone in
	//  pair[0] (deleting the list originally in pair[0]) and
	//  deletes the pre-clone working list. The thread argument is
	//  never read. Per ListType::PerformOperation case 9 the
	//  element source is the params array itself, so slot 0 holds
	//  the element word inline and slot 1 is &working (repo
	//  pointer-slot convention for the handle). A null found node
	//  or a null first child pushes nothing. Null pair/type guards
	//  are port-side (native dereferences both unchecked).
	static void Helper_644EF0(ScriptThread*, uint32_t pair[3])
	{
		if (!pair)
			return;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		if (!list65)
			return;

		uint32_t tmp[2] = {0, 0};
		list65->ReturnNew(&tmp[0]); //  @4C8A50 empty temp
		uint32_t working = pair[2];
		list65->Clone((const int*)&working, (int*)&working); //  @8717D0
		list65->Delete((char*)&tmp[0]); //  @8718D0 delete the empty temp

		Node* const foundNode = (Node*)(uintptr_t)pair[1];
		if (foundNode)
		{
			for (Node* child = foundNode->m_FirstChild; child; child = child->m_NextSibling)
			{
				if (working)
				{
					int* pushParams[2] = {(int*)(uintptr_t)child, (int*)&working};
					list65->PerformOperation(9, pushParams); //  push_back(entity)
				}
			}
		}

		const uint32_t staleWorking = working;
		list65->Clone((const int*)&working, (int*)&working);
		list65->Delete((char*)pair);
		pair[0] = working;
		list65->Delete((char*)&staleWorking);
	}

	//  Purpose: paired state for method 0x13C (@0x644FD0, objdump):
	//  refreshes three Cache speech lists selected by this node's
	//  params+0x04 (0: params+0x48C/+0x484/+0x488, journals
	//  0x103/0x101/0x102; 1 and 2: +0x498/+0x490/+0x494,
	//  0x106/0x104/0x105; 3: +0x4A4/+0x49C/+0x4A0,
	//  0x109/0x107/0x108; 4: +0x4B0/+0x4A8/+0x4AC,
	//  0x10C/0x10A/0x10B; 5: +0x4BC/+0x4B4/+0x4B8,
	//  0x10F/0x10D/0x10E; anything else goes straight to the
	//  Decrease tail): per list, Cache->_86B4B0(journal) with the
	//  Cache list word taken before journaling, Helper_644DE0
	//  filters a clone of it (pair {0, cacheWord}) under the entry
	//  CurrentScriptNode, Scriptbaked::AddProperty (@489EA0 on
	//  GlobalScriptsArray[240] at [0xA3BB64], the
	//  GetGlobalScriptById(1) script) stores the filtered list
	//  into the Cache slot, and the list65 copy in the out word is
	//  deleted (ListType::Delete @8718D0). A set [thread+0x3C]
	//  saved-callstack word after blocks 1-2 bails to the
	//  DecreaseStateMessageCount (@48CD50) epilogue; block 3 falls
	//  through to it (native last blocks jump via the SecuROM
	//  thunk at @0x6455D9 to the shared AddProperty/Delete
	//  continuation @0x6455DF, same semantics). The per-case
	//  sequences are perfectly regular, so this is ported as a
	//  table loop. Null guards on the context/Cache chain and the
	//  global script are port-side.
	static void State_644FD0(ScriptThread* thread, void*)
	{
		Node* const context = ScriptThread::CurrentScriptNode;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Scriptbaked* const script240 = (Scriptbaked*)GlobalScriptsArray[240];

		int group = -1;
		if (context && context->m_Parameters)
		{
			switch ((int)context->m_Parameters[0x04 / sizeof(uint32_t)])
			{
			case 0: group = 0; break;
			case 1:
			case 2: group = 1; break;
			case 3: group = 2; break;
			case 4: group = 3; break;
			case 5: group = 4; break;
			default: break;
			}
		}

		if (group >= 0)
		{
			const int cacheOffsets[5][3] = {
				{0x48C, 0x484, 0x488},
				{0x498, 0x490, 0x494},
				{0x4A4, 0x49C, 0x4A0},
				{0x4B0, 0x4A8, 0x4AC},
				{0x4BC, 0x4B4, 0x4B8},
			};
			const uint32_t journals[5][3] = {
				{0x103, 0x101, 0x102},
				{0x106, 0x104, 0x105},
				{0x109, 0x107, 0x108},
				{0x10C, 0x10A, 0x10B},
				{0x10F, 0x10D, 0x10E},
			};

			for (int i = 0; i < 3; ++i)
			{
				const uint32_t journal = journals[group][i];
				const int cacheOffset = cacheOffsets[group][i];

				uint32_t cacheWord = 0;
				if (CacheScriptNode && CacheScriptNode->m_Parameters)
				{
					cacheWord = CacheScriptNode->m_Parameters[cacheOffset / sizeof(uint32_t)];
					CacheScriptNode->_86B4B0(journal);
				}

				uint32_t pair[2] = {0, cacheWord};
				ScriptThread::CurrentScriptNode = context;
				Helper_644DE0(thread, pair);

				uint32_t outWord = pair[0];
				if (script240 && CacheScriptNode)
					script240->AddProperty(CacheScriptNode, journal, (const int*)&outWord);
				if (list65)
					list65->Delete((char*)&outWord);

				if (i < 2 && thread && thread->HasCallStackRef())
					goto END;
			}
		}

	END:
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x645620, objdump):
	//  rebuilds three Cache speech lists from this node's named
	//  children (Spotting_Ram, Giving_Order, Answer at
	//  0x9C0C98/0x9C0C88/0x9C0C80, in that order for every
	//  category), selected by this node's params+0x04 with the
	//  same Cache offset/journal table as State_644FD0 (anything
	//  outside 0..5 goes straight to the Decrease tail): per list,
	//  FindNode_Impl (@88EB60) on the entry CurrentScriptNode
	//  resolves the child, Cache->_86B4B0(journal) is called with
	//  the Cache list word taken before journaling,
	//  Helper_644EF0 clones that list and appends the child's
	//  first-child chain (pair {0, foundNode, cacheWord}) under
	//  the entry CurrentScriptNode, Scriptbaked::AddProperty
	//  (@489EA0 on GlobalScriptsArray[240]) stores the result into
	//  the Cache slot, and the list65 copy in the out word is
	//  deleted (ListType::Delete @8718D0). A set [thread+0x3C]
	//  saved-callstack word after blocks 1-2 bails to the
	//  DecreaseStateMessageCount (@48CD50) epilogue; block 3 falls
	//  through to it (native last blocks jump via the SecuROM
	//  stub at @0x4CF430/@0x645DC7 to the shared
	//  AddProperty/Delete continuation @0x645DD0, same semantics).
	//  The per-case sequences are perfectly regular, so this is
	//  ported as a table loop. Null guards on the context/Cache
	//  chain and the global script are port-side.
	static void State_645620(ScriptThread* thread, void*)
	{
		Node* const context = ScriptThread::CurrentScriptNode;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Scriptbaked* const script240 = (Scriptbaked*)GlobalScriptsArray[240];
		const char* const childNames[3] = {"Spotting_Ram", "Giving_Order", "Answer"};

		int group = -1;
		if (context && context->m_Parameters)
		{
			switch ((int)context->m_Parameters[0x04 / sizeof(uint32_t)])
			{
			case 0: group = 0; break;
			case 1:
			case 2: group = 1; break;
			case 3: group = 2; break;
			case 4: group = 3; break;
			case 5: group = 4; break;
			default: break;
			}
		}

		if (group >= 0)
		{
			const int cacheOffsets[5][3] = {
				{0x48C, 0x484, 0x488},
				{0x498, 0x490, 0x494},
				{0x4A4, 0x49C, 0x4A0},
				{0x4B0, 0x4A8, 0x4AC},
				{0x4BC, 0x4B4, 0x4B8},
			};
			const uint32_t journals[5][3] = {
				{0x103, 0x101, 0x102},
				{0x106, 0x104, 0x105},
				{0x109, 0x107, 0x108},
				{0x10C, 0x10A, 0x10B},
				{0x10F, 0x10D, 0x10E},
			};

			for (int i = 0; i < 3; ++i)
			{
				const uint32_t journal = journals[group][i];
				const int cacheOffset = cacheOffsets[group][i];

				Node* foundNode = nullptr;
				if (context)
				{
					int args[3] = {0, (int)(uintptr_t)childNames[i], 0};
					context->FindNode_Impl(args);
					foundNode = (Node*)(uintptr_t)(uint32_t)args[0];
				}

				uint32_t cacheWord = 0;
				if (CacheScriptNode && CacheScriptNode->m_Parameters)
				{
					cacheWord = CacheScriptNode->m_Parameters[cacheOffset / sizeof(uint32_t)];
					CacheScriptNode->_86B4B0(journal);
				}

				uint32_t pair[3] = {0, (uint32_t)(uintptr_t)foundNode, cacheWord};
				ScriptThread::CurrentScriptNode = context;
				Helper_644EF0(thread, pair);

				uint32_t outWord = pair[0];
				if (script240 && CacheScriptNode)
					script240->AddProperty(CacheScriptNode, journal, (const int*)&outWord);
				if (list65)
					list65->Delete((char*)&outWord);

				if (i < 2 && thread && thread->HasCallStackRef())
					goto END;
			}
		}

	END:
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_enemy_speaks", "Folder", false, false);
		
		inst->AddMember(0x1485, (char*)"0", 0);
		inst->AddMember(0x883, (char*)"6", 0);
		inst->AddMember(0x134a, (char*)"3", 0);
		//  *(inst+0x60) = @0x644CE0 (objdump @0x645E4B, observed).
		inst->SetField60(&Handler_644CE0);

		//  Method registrations in @0x645E8E/@0x645EA4 (observed):
		//  0x13B (thread @644CE0, state @645620), 0x13C (thread
		//  @644CE0, state @644FD0).
		inst->AddMethod(0x13b, &Handler_644CE0, &State_645620);
		inst->AddMethod(0x13c, &Handler_644CE0, &State_644FD0);

		//  Local registrations in @0x645EB7/@0x645ECA/@0x645EDC
		//  (observed): three times (@644CE0, type value from
		//  [0xA3B8A8] = GlobalScriptsArray[65], list(entity)).
		inst->AddLocal(&Handler_644CE0, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_644CE0, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_644CE0, (DataType*)GlobalScriptsArray[65]);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_enemy_speaks::Create();
