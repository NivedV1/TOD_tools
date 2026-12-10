class database_pedestrian_speaks : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the
	//  database_pedestrian_speaks data script (Folder record of
	//  pedestrian discussion lines; its paired states rebuild the
	//  Cache record's twelve discussion lists). Handler @0x64A940
	//  (field_60; thread handler for methods 0x13B/0x13C; objdump):
	//  no AdjustStackSize on state 0, states 1/2 pop via @48E8F0(2)
	//  gated on [thread+0x3C], no stack decrement on the pop paths,
	//  park epilogue (same shape as Lever_Root Handler_728D10).
	static void Handler_64A940(ScriptThread* thread)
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

	//  Purpose: script-local list filter (@0x64A9B0; entry sets an
	//  ebp frame then indirect-jmps via [0x12AED34] to the body at
	//  @0x64A9BF, ported directly here; sole caller State_64ABA0):
	//  clones the list(entity) value in pair[1] with null and
	//  tagged-for-unload elements erased, installs the filtered
	//  clone in pair[0] (deleting the list originally in pair[0]),
	//  and deletes the pre-clone working list. The thread argument
	//  is never read. Native walks the clone backwards from
	//  count-1 (count = [list+8] / [list65+0x24] read from pair[1]),
	//  erasing via PerformOperation(4) when the element word
	//  ([[list+4]+4] buffer, elemSize*index*4 stride) is null or
	//  Node::GetIsTaggedForUnload (@88D490) is set; the port uses
	//  repo ops 5/10/4 on the working handle instead (repo list
	//  storage is a std::vector<char>*, not the native raw layout;
	//  cf. ScriptThread::FilterListPairEraseTaggedForUnload).
	//  Null pair/type guards are port-side (native dereferences
	//  both unchecked).
	static void Helper_64A9B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		if (!list65)
			return;

		uint32_t tmp = 0;
		list65->ReturnNew(&tmp); //  @4C8A50 empty temp
		uint32_t working = pair[1];
		list65->Clone((const int*)&working, (int*)&working); //  @8717D0
		list65->Delete((char*)&tmp); //  @8718D0 delete the empty temp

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
			if ((!element || element->GetIsTaggedForUnload()) && working)
			{
				int* eraseParams[2] = {&index, (int*)&working};
				list65->PerformOperation(4, eraseParams); //  erase(integer)
			}
		}

		const uint32_t staleWorking = working;
		list65->Clone((const int*)&working, (int*)&working);
		list65->Delete((char*)pair);
		pair[0] = working;
		list65->Delete((char*)&staleWorking);
	}

	//  Purpose: script-local list builder (@0x64AAC0; sole caller
	//  State_64B110): clones the Cache list(entity) value in
	//  pair[2], pushes every node on the first-child chain of the
	//  found node in pair[1] (m_FirstChild at node+0x44, then
	//  m_NextSibling at node+0x34) onto the clone via
	//  PerformOperation(9) (repo pointer-array convention: the
	//  element word itself in slot 0, &working in slot 1), then
	//  installs a further clone in pair[0] (deleting the list
	//  originally in pair[0]) and deletes the pre-clone working
	//  list. The thread argument is never read. A null found node
	//  or a null first child pushes nothing. Null pair/type guards
	//  are port-side (native dereferences both unchecked).
	static void Helper_64AAC0(ScriptThread*, uint32_t pair[3])
	{
		if (!pair)
			return;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		if (!list65)
			return;

		uint32_t tmp = 0;
		list65->ReturnNew(&tmp); //  @4C8A50 empty temp
		uint32_t working = pair[2];
		list65->Clone((const int*)&working, (int*)&working); //  @8717D0
		list65->Delete((char*)&tmp); //  @8718D0 delete the empty temp

		const uint32_t staleWorking = working;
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

		list65->Clone((const int*)&working, (int*)&working);
		list65->Delete((char*)pair);
		pair[0] = working;
		list65->Delete((char*)&staleWorking);
	}

	//  Purpose: paired state for method 0x13C (@0x64ABA0, objdump):
	//  refreshes the Cache record's twelve discussion lists
	//  (params+0x4D8..0x504, journals 0x116..0x121): per list,
	//  Cache->_86B4B0(journal) with the Cache list word taken
	//  before journaling, Helper_64A9B0 filters a clone of it
	//  (pair {0, cacheWord}) under the entry CurrentScriptNode,
	//  Scriptbaked::AddProperty (@489EA0 on
	//  GlobalScriptsArray[240] at [0xA3BB64], the GetGlobalScriptById(1)
	//  script) stores the filtered list into the Cache slot, and
	//  the list65 copy in the out word is deleted (ListType::Delete
	//  @8718D0, virtual). A set [thread+0x3C] saved-callstack word
	//  after blocks 1-11 bails to the DecreaseStateMessageCount
	//  (@48CD50) epilogue; block 12 falls through to it. The
	//  sequence is perfectly regular (verified block by block in
	//  the disassembly), so it is ported as a table loop. Null
	//  guards on the Cache chain / global script are port-side.
	static void State_64ABA0(ScriptThread* thread, void*)
	{
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Scriptbaked* const script240 = (Scriptbaked*)GlobalScriptsArray[240];

		for (int i = 0; i < 12; ++i)
		{
			const uint32_t journal = 0x116 + (uint32_t)i;
			const int cacheOffset = 0x4D8 + i * 4;
			uint32_t cacheWord = 0;
			if (CacheScriptNode && CacheScriptNode->m_Parameters)
			{
				cacheWord = CacheScriptNode->m_Parameters[cacheOffset / sizeof(uint32_t)];
				CacheScriptNode->_86B4B0(journal);
			}

			uint32_t pair[2] = {0, cacheWord};
			ScriptThread::CurrentScriptNode = savedCurrent;
			Helper_64A9B0(thread, pair);

			uint32_t outWord = pair[0];
			if (script240 && CacheScriptNode)
				script240->AddProperty(CacheScriptNode, journal, (const int*)&outWord);
			if (list65)
				list65->Delete((char*)&outWord);

			if (i < 11 && thread && thread->HasCallStackRef())
				goto END;
		}

	END:
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x64B110, objdump):
	//  rebuilds the Cache record's twelve discussion lists from
	//  this node's children (params+0x4D8..0x504, journals
	//  0x116..0x121): per list, FindNode_Impl (@88EB60) on the
	//  entry CurrentScriptNode resolves the discussion child by
	//  the names below, Cache->_86B4B0(journal) is called with the
	//  Cache list word taken before journaling, Helper_64AAC0
	//  clones that list and appends the child's first-child chain
	//  (pair {0, foundNode, cacheWord}) under the entry
	//  CurrentScriptNode, Scriptbaked::AddProperty (@489EA0 on
	//  GlobalScriptsArray[240]) stores the result into the Cache
	//  slot, and the list65 copy in the out word is deleted
	//  (ListType::Delete @8718D0, virtual). A set [thread+0x3C]
	//  saved-callstack word after blocks 1-11 bails to the
	//  DecreaseStateMessageCount (@48CD50) epilogue; block 12
	//  falls through to it. The sequence is perfectly regular
	//  (names/journals/offsets verified block by block against
	//  the string literals at 0x9C138C..0x9C12EC), so it is ported
	//  as a table loop. Null guards on the context/Cache chain
	//  and the global script are port-side.
	static void State_64B110(ScriptThread* thread, void*)
	{
		Node* const context = ScriptThread::CurrentScriptNode;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Scriptbaked* const script240 = (Scriptbaked*)GlobalScriptsArray[240];
		const char* const discussionNames[12] = {
			"Discussions", "Interest", "Laughs", "Walkaround",
			"Phonetalk", "Panic", "Female_Discussions",
			"Female_Interest", "Female_Laughs", "Female_Walkaround",
			"Female_Phonetalk", "Female_Panic",
		};

		for (int i = 0; i < 12; ++i)
		{
			const uint32_t journal = 0x116 + (uint32_t)i;
			const int cacheOffset = 0x4D8 + i * 4;

			Node* foundNode = nullptr;
			if (context)
			{
				int args[3] = {0, (int)(uintptr_t)discussionNames[i], 0};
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
			Helper_64AAC0(thread, pair);

			uint32_t outWord = pair[0];
			if (script240 && CacheScriptNode)
				script240->AddProperty(CacheScriptNode, journal, (const int*)&outWord);
			if (list65)
				list65->Delete((char*)&outWord);

			if (i < 11 && thread && thread->HasCallStackRef())
				goto END;
		}

	END:
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_pedestrian_speaks", "Folder", false, false);
		
		//  *(inst+0x60) = @0x64A940 (objdump @0x64B81E, observed).
		inst->SetField60(&Handler_64A940);

		//  Method registrations in @0x64B825/@0x64B83B (observed):
		//  0x13B (thread @64A940, state @64B110), 0x13C (thread
		//  @64A940, state @64ABA0).
		inst->AddMethod(0x13b, &Handler_64A940, &State_64B110);
		inst->AddMethod(0x13c, &Handler_64A940, &State_64ABA0);

		//  Local registration in @0x64B840 (observed): (@64A940, null).
		inst->AddLocal(&Handler_64A940, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_pedestrian_speaks::Create();