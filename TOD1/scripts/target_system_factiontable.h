class target_system_factiontable : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: read one parameters word at a byte offset
	//  (null-guarded; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (target_system_database PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll one script-entity property word
	//  (@0x86A6A0 GetScriptEntityPropertyValue) into a zeroed
	//  word (target_system_database GetPropWord_86A6A0 precedent;
	//  the m_ScriptEntity guard is port-side).
	static uint32_t GetPropWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node && node->m_ScriptEntity)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: test HasPropertyId (@0x86A130) for a property
	//  id word on a node, returning ga[0] (0 when the node is
	//  null, port-side guard).
	static int HasPropId_86A130(Node* node, uint32_t propertyId)
	{
		int ga[2] = {0, (int)propertyId};
		if (node)
			node->HasPropertyId(ga);
		return ga[0];
	}

	//  Purpose: element size in dwords of a list type
	//  ([type+0x24]); 0 for a null type (port-side guard).
	static int ListElemSizeDwords(DataType* type)
	{
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}

	//  Purpose: pointer to the raw element slot at an index in
	//  a native-layout list storage word
	//  (buffer = [[storage+4]+4], slot = buffer +
	//  elemSize*index*4 bytes, target_system_database
	//  RawListElemPtr precedent); null when any link is
	//  missing (port-side). The repo ListType storage does
	//  not reproduce the native raw layout, so raw nested
	//  accesses may no-op on repo lists (documented
	//  deviation shared with the sibling landed files).
	static uint32_t* RawListElemPtr(uint32_t storageWord, int index, DataType* type)
	{
		const int elemSize = ListElemSizeDwords(type);
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0 || index < 0)
			return nullptr;
		//  Port ListType storage is a std::vector<char>* element
		//  buffer (see RawListCount); bounds-checked slot.
		auto* list = (std::vector<char>*)(uintptr_t)storageWord;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return nullptr;
		return (uint32_t*)(list->data() + (size_t)index * stride);
	}

	//  Purpose: raw element word at an index (see
	//  RawListElemPtr); 0 when the slot is unavailable.
	static uint32_t RawListElemWord(uint32_t storageWord, int index, DataType* type)
	{
		uint32_t* const slot = RawListElemPtr(storageWord, index, type);
		return slot ? *slot : 0;
	}

	//  Purpose: raw list(entity) count for a native-layout
	//  list storage word: [storage+8] / elemSizeDwords
	//  (target_system_database RawListCount precedent).
	static int RawListCount(uint32_t storageWord, DataType* type)
	{
		const int elemSize = ListElemSizeDwords(type);
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0)
			return 0;
		//  Port ListType storage is a std::vector<char>* (ReturnNew);
		//  the native [storage+8] word count does not exist here, so
		//  count = size / (elemSize*4) with a heap-plausibility guard.
		const auto* list = (const std::vector<char>*)(uintptr_t)storageWord;
		return (int)(list->size() / ((size_t)elemSize * 4));
	}

	//  Purpose: list(index) lookup of a value word in a
	//  list(entity) word via operation 7 on
	//  GlobalScriptsArray[65], repo pointer-array convention
	//  (bd807ca; target_system_database List65IndexOf
	//  precedent); -1 when the type/list is missing
	//  (port-side guard).
	static int List65IndexOf(uint32_t value, uint32_t listWord)
	{
		int index = -1;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType && listWord)
		{
			int v = (int)value;
			int lw = (int)listWord;
			int* pp[3] = {&index, &v, &lw};
			listType->PerformOperation(7, pp);
		}
		return index;
	}

	//  Purpose: push_back a value word onto a list word via
	//  operation 9 on the given list type, repo pointer-array
	//  convention, storing the (possibly relocated) list word
	//  back (target_system_database ListPushBack precedent).
	static void ListPushBack(DataType* type, uint32_t value, uint32_t& listWord)
	{
		if (type)
		{
			int lw = (int)listWord;
			int* pp[2] = {(int*)(intptr_t)value, &lw};
			type->PerformOperation(9, pp);
			listWord = (uint32_t)lw;
		}
	}

	//  Purpose: erase the element at an index from a
	//  list(entity) word via operation 4 on
	//  GlobalScriptsArray[65], repo pointer-array convention
	//  (target_system_database List65Erase precedent).
	static void List65Erase(int index, uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType && listWord)
		{
			int lw = (int)listWord;
			int* pp[2] = {&index, &lw};
			listType->PerformOperation(4, pp);
		}
	}

	//  Purpose: clear a list word in place via operation 3 on
	//  the given list type, repo pointer-array convention
	//  (target_system_database ListClear precedent).
	static void ListClear(DataType* type, uint32_t& listWord)
	{
		if (type && listWord)
		{
			int* pp[1] = {(int*)&listWord};
			type->PerformOperation(3, pp);
		}
	}

	//  Purpose: assign one element word in a list via
	//  operation 11 on the given list type, repo pointer-array
	//  convention {&index, &value, &listWord}
	//  (global_prop_list State_6890B0 op11 precedent); no-op
	//  when the type/list word is missing (port-side guard).
	static void ListAssignOp11(DataType* type, int index, uint32_t value, uint32_t listWord)
	{
		if (!type || listWord < 0x1000000)
			return;
		int idx = index;
		int val = (int)value;
		uint32_t lw = listWord;
		int* pp[3] = {&idx, &val, (int*)&lw};
		type->PerformOperation(11, pp);
	}

	//  Purpose: native @0x62E140 helper ((thread, targetSlot)
	//  cdecl; target_dummy_aictrl/bird_root copy): under the
	//  current script node, sets the target node's Disable
	//  bit unless the target is the node's params+0x84 node,
	//  params+0x88 is set, or the target is null. Callers set
	//  CurrentScriptNode to CommonScriptNode first (native
	//  does so at @0x7B73F7).
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xffe) | 1));
	}

	//  Purpose: native @0x62E110 helper (the @0x44F946 thunk
	//  body; barrel_respawn_manager copy): clears the target
	//  node's Disable bit via SetFlags(flags & 0xFFE) unless
	//  CommonScriptNode params+0x88 is set.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		if (CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: sleep thread handler @0x7B70C0 (thread handler
	//  for method 0x11E): state 0 writes state 1 and sleeps
	//  -1.0 s (SetSleepTime @48F2E0); states 1/2 gate pop(2) --
	//  only a result of 1 returns quietly, every other path
	//  (including no saved ref) pops the callstack with no
	//  stack-size decrement (target_system_database
	//  Handler_7B5F70 shape, objdump @0x7B70C0-@0x7B710E).
	static void Handler_7B70C0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				if (thread->PopFromStackAndSetCurrent(2) == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: Adjust(4) park thread handler @0x7B7110
	//  (field_60; thread handler for methods
	//  0x13A/0x13C/0x27A/0x27D/0x2BE/0x2BF/0x2C0; four locals
	//  tINTEGER/tEntity/tINTEGER/tINTEGER span 4 dwords):
	//  state 0 adjusts 4 then parks; states 1/2 gate pop(2)
	//  with a four-slot decrement on the pop paths; park
	//  epilogue (target_ctrl Handler_7AD160 Adjust(5) shape,
	//  objdump @0x7B7110-@0x7B7189).
	static void Handler_7B7110(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(4);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					for (int i = 0; i < 4; ++i)
						thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			for (int i = 0; i < 4; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: Adjust(2)+sleep thread handler @0x7B7630
	//  (thread handler for methods 0x2C1-0x2C6; locals
	//  tTRUTH/tINTEGER span 2 dwords): state 0 adjusts 2,
	//  writes state 1 and sleeps -1.0 s; states 1/2 gate
	//  pop(2) with a two-slot decrement on every pop path
	//  (objdump @0x7B7630-@0x7B7690).
	static void Handler_7B7630(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			for (int i = 0; i < 2; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;

		default:
			for (int i = 0; i < 2; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: dispatcher thread handler @0x7B8690 (thread
	//  handler for method 0x11F): state 0 writes state 1 and
	//  PushToCallStack (@48E700) Handler_7B7630 with argument
	//  count 0 on the current element's node and dummy
	//  GlobalScriptsArray[256] ([0xA3BBA4]); states 1/2 gate
	//  pop(2) -- only a result of 1 returns, every other path
	//  pops the callstack with no stack-size decrement;
	//  default pops (objdump @0x7B8690-@0x7B86E7).
	static void Handler_7B8690(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_7B7630, 0,
			                        thread->GetCurrentStackElement()->m_NodePtr,
			                        (void*)GlobalScriptsArray[256]);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				if (thread->PopFromStackAndSetCurrent(2) == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: paired state for method 0x13C (@0x7B7190,
	//  objdump): journals 0xC, refreshes the params+0x34 list
	//  through FilterListPairEraseTaggedForUnload (@62F430
	//  reverse variant; the repo @62F310 wrapper is used per
	//  camera_sound_ctrl precedent) under the Common node,
	//  journals 0xC again, Deletes the old params+0x34 list
	//  (Global65 Delete @8718D0) and stores the filtered
	//  clone. Ends with DecreaseStateMessageCount.
	static void State_7B7190(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0xC);
			uint32_t pair[2] = {0, params[0x34 / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			node->_86B4B0(0xC);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
				listType->Delete((char*)&params[0x34 / sizeof(uint32_t)]);
			params[0x34 / sizeof(uint32_t)] = pair[0];
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2BF (@0x7B7210,
	//  objdump): journals 0xC, looks up args[0] in the
	//  params+0x34 entity list (Global65 operation 7) into
	//  local slot 0; when absent (< 0) journals 0xC again and
	//  push_backs args[0] onto that list (operation 9). Ends
	//  with DecreaseStateMessageCount.
	static void State_7B7210(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0xC);
			const uint32_t arg0 = args ? *(const uint32_t*)args : 0;
			const int index = List65IndexOf(arg0, params[0x34 / sizeof(uint32_t)]);
			thread->CurrentLocalSlot(0) = index;
			if (index < 0)
			{
				node->_86B4B0(0xC);
				ListPushBack((DataType*)GlobalScriptsArray[65], arg0,
				             params[0x34 / sizeof(uint32_t)]);
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2C0 (@0x7B72B0,
	//  objdump): journals 0xC, looks up args[0] in the
	//  params+0x34 entity list (Global65 operation 7) into
	//  local slot 0; when present (>= 0) journals 0xC again
	//  and erases that index (operation 4). Ends with
	//  DecreaseStateMessageCount.
	static void State_7B72B0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0xC);
			const uint32_t arg0 = args ? *(const uint32_t*)args : 0;
			const int index = List65IndexOf(arg0, params[0x34 / sizeof(uint32_t)]);
			thread->CurrentLocalSlot(0) = index;
			if (index >= 0)
			{
				node->_86B4B0(0xC);
				List65Erase(index, params[0x34 / sizeof(uint32_t)]);
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x27A (@0x7B7350,
	//  objdump): journals 0xC, zeroes local slot 1 (entity)
	//  and starts local slot 2 (index) at 0, then sweeps the
	//  params+0x34 entity list (raw count/elems, recomputed
	//  each pass) skipping the args[0] element: disables each
	//  other element via Helper_62E140 under the Common node
	//  (bailing to the Decrease tail on a set saved
	//  callstack ref), polls property 0 on it, and on nonzero
	//  reads its property-0x8C3 node, polls property 1 and
	//  fires TriggerScript(0x49, 0xFB, {poll1}) on the
	//  property node (bailing likewise). Journals 0xC per
	//  element at the loop tail. Ends with
	//  DecreaseStateMessageCount.
	static void State_7B7350(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			const uint32_t arg0 = args ? *(const uint32_t*)args : 0;

			node->_86B4B0(0xC);
			thread->CurrentLocalSlot(1) = 0;
			thread->CurrentLocalSlot(2) = -1;
			++thread->CurrentLocalSlot(2);

			int count = RawListCount(params[0x34 / sizeof(uint32_t)], list65);
			while (thread->CurrentLocalSlot(2) < count)
			{
				const uint32_t elemWord = RawListElemWord(
					params[0x34 / sizeof(uint32_t)], thread->CurrentLocalSlot(2), list65);
				thread->CurrentLocalSlot(1) = (int)elemWord;
				Node* const elem = (Node*)(uintptr_t)elemWord;

				if (elemWord != arg0)
				{
					int elemSlot = (int)elemWord;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &elemSlot);
					if (thread->HasCallStackRef())
						break;

					uint32_t poll0 = 0;
					PollWord_869E80(elem, 0, poll0);
					if (poll0 != 0)
					{
						const uint32_t prop8C3 = GetPropWord_86A6A0(elem, 0x8C3);
						uint32_t poll1 = 0;
						PollWord_869E80(elem, 1, poll1);
						uint32_t trigBuf[1] = {poll1};
						Node* const propNode = (Node*)(uintptr_t)prop8C3;
						if (propNode && propNode->m_ScriptEntity)
							propNode->TriggerScript(0x49, 0xfb, (const uint8_t*)trigBuf);
						if (thread->HasCallStackRef())
							break;
					}
				}

				node->_86B4B0(0xC);
				++thread->CurrentLocalSlot(2);
				count = RawListCount(params[0x34 / sizeof(uint32_t)], list65);
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x27D (@0x7B74C0,
	//  objdump): same params+0x34 sweep as State_7B7350 but
	//  with the index in local slot 3, Helper_62E110 (enable)
	//  under the Common node instead of Helper_62E140, and
	//  TriggerGlobalScript(0xF7, {poll1}) on the
	//  property-0x8C3 node instead of TriggerScript. Ends
	//  with DecreaseStateMessageCount.
	static void State_7B74C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			const uint32_t arg0 = args ? *(const uint32_t*)args : 0;

			node->_86B4B0(0xC);
			thread->CurrentLocalSlot(1) = 0;
			thread->CurrentLocalSlot(3) = -1;
			++thread->CurrentLocalSlot(3);

			int count = RawListCount(params[0x34 / sizeof(uint32_t)], list65);
			while (thread->CurrentLocalSlot(3) < count)
			{
				const uint32_t elemWord = RawListElemWord(
					params[0x34 / sizeof(uint32_t)], thread->CurrentLocalSlot(3), list65);
				thread->CurrentLocalSlot(1) = (int)elemWord;
				Node* const elem = (Node*)(uintptr_t)elemWord;

				if (elemWord != arg0)
				{
					int elemSlot = (int)elemWord;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E110(thread, &elemSlot);
					if (thread->HasCallStackRef())
						break;

					uint32_t poll0 = 0;
					PollWord_869E80(elem, 0, poll0);
					if (poll0 != 0)
					{
						const uint32_t prop8C3 = GetPropWord_86A6A0(elem, 0x8C3);
						uint32_t poll1 = 0;
						PollWord_869E80(elem, 1, poll1);
						uint32_t trigBuf[1] = {poll1};
						Node* const propNode = (Node*)(uintptr_t)prop8C3;
						if (propNode)
							propNode->TriggerGlobalScript(0xf7, trigBuf);
						if (thread->HasCallStackRef())
							break;
					}
				}

				node->_86B4B0(0xC);
				++thread->CurrentLocalSlot(3);
				count = RawListCount(params[0x34 / sizeof(uint32_t)], list65);
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2C1 (@0x7B76A0,
	//  objdump): journals 0 then 0xD, then stores into
	//  params+0x38 the nested integer at
	//  params+0x04[args[0]][args[1]] (list(list(integer))
	//  Global[58] outer, list(integer) Global[216] inner,
	//  raw native storage layout). Ends with
	//  DecreaseStateMessageCount.
	static void State_7B76A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			DataType* const type58 = (DataType*)GlobalScriptsArray[58];
			DataType* const type216 = (DataType*)GlobalScriptsArray[216];
			const uint32_t* const argWords = (const uint32_t*)args;

			node->_86B4B0(0);
			node->_86B4B0(0xD);
			const uint32_t outer = RawListElemWord(
				params[0x04 / sizeof(uint32_t)], args ? (int)argWords[0] : 0, type58);
			params[0x38 / sizeof(uint32_t)] = RawListElemWord(
				outer, args ? (int)argWords[1] : 0, type216);
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2C2 (@0x7B7700,
	//  objdump): sets local slot 0 (truth) to 1, clearing it
	//  when args[0] == args[1] or when (args[0], args[1])
	//  straddle the Common params+0x258 base by exact offset
	//  (args[0] >= base > args[1] with args[0]-base == args[1]
	//  clears and falls through; the mirror straddle
	//  args[0] < base <= args[1] with args[0] == args[1]-base
	//  clears and returns straight to the Decrease tail).
	//  When the slot survives, journals 0 and assigns
	//  args[2] into the inner list at
	//  params+0x04[args[0]] at index args[1] (Global[216]
	//  operation 11). Ends with DecreaseStateMessageCount.
	static void State_7B7700(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			DataType* const type58 = (DataType*)GlobalScriptsArray[58];
			DataType* const type216 = (DataType*)GlobalScriptsArray[216];
			const uint32_t* const argWords = (const uint32_t*)args;
			const int arg0 = args ? (int)argWords[0] : 0;
			const int arg1 = args ? (int)argWords[1] : 0;
			const uint32_t arg2 = args ? argWords[2] : 0;

			int& slot0 = thread->CurrentLocalSlot(0);
			slot0 = 1;
			if (arg0 == arg1)
				slot0 = 0;

			const int base = (int)ParamWord(CommonScriptNode, 0x258);
			if (arg0 >= base && arg1 < base && arg0 - base == arg1)
				slot0 = 0;

			bool earlyReturn = false;
			if (arg0 < base && arg1 >= base && arg0 == arg1 - base)
			{
				slot0 = 0;
				earlyReturn = true;
			}

			if (!earlyReturn && slot0 != 0)
			{
				node->_86B4B0(0);
				const uint32_t outer = RawListElemWord(
					params[0x04 / sizeof(uint32_t)], arg0, type58);
				ListAssignOp11(type216, arg1, arg2, outer);
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2C3 (@0x7B7810,
	//  objdump): stores args[1] into local slot 1, adds the
	//  Common params+0x258 base when args[1] < base, and
	//  writes the result back into args[0] (mutable caller
	//  buffer). No journal. Ends with
	//  DecreaseStateMessageCount.
	static void State_7B7810(ScriptThread* thread, void* args)
	{
		if (thread && args)
		{
			uint32_t* const argWords = (uint32_t*)args;
			int& slot1 = thread->CurrentLocalSlot(1);
			slot1 = (int)argWords[1];
			const int base = (int)ParamWord(CommonScriptNode, 0x258);
			if (slot1 < base)
				slot1 += base;
			argWords[0] = (uint32_t)slot1;
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2C4 (@0x7B7850,
	//  objdump): journals 1 twice, then assigns
	//  (params+0x08[args[0]] + 1) back into the params+0x08
	//  list(integer) at args[0] (Global[216] operation 11,
	//  raw element read). Ends with
	//  DecreaseStateMessageCount.
	static void State_7B7850(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			DataType* const type216 = (DataType*)GlobalScriptsArray[216];

			node->_86B4B0(1);
			node->_86B4B0(1);
			const int arg0 = args ? (int)*(const uint32_t*)args : 0;
			const uint32_t elem = RawListElemWord(
				params[0x08 / sizeof(uint32_t)], arg0, type216);
			ListAssignOp11(type216, arg0, elem + 1,
			               params[0x08 / sizeof(uint32_t)]);
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: script-local helper @0x7B85C0 (cdecl
	//  (thread, slotPtr); called by State_7B8720/State_7B8870
	//  and Helper_7B88A0, objdump): when *slotPtr is below
	//  the Common params+0x258 base, returns; else journals
	//  0 twice, assigns the params+0x04 inner list at
	//  (*slotPtr - base) into params+0x04 at *slotPtr
	//  (Global[58] operation 11), journals 0, and assigns 8
	//  into that inner list at *slotPtr (Global[216]
	//  operation 11), all with raw native element reads.
	static void Helper_7B85C0(ScriptThread* thread, uint32_t* slotPtr)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !slotPtr)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const type58 = (DataType*)GlobalScriptsArray[58];
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];

		const int base = (int)ParamWord(CommonScriptNode, 0x258);
		const int value = (int)*slotPtr;
		if (value < base)
			return;

		node->_86B4B0(0);
		node->_86B4B0(0);
		const uint32_t outerMinus = RawListElemWord(
			params[0x04 / sizeof(uint32_t)], value - base, type58);
		ListAssignOp11(type58, value, outerMinus, params[0x04 / sizeof(uint32_t)]);
		node->_86B4B0(0);
		const uint32_t outer = RawListElemWord(
			params[0x04 / sizeof(uint32_t)], value, type58);
		ListAssignOp11(type216, value, 8, outer);
		(void)thread;
	}

	//  Purpose: paired state for method 0x2C6 (@0x7B8870,
	//  objdump): runs Helper_7B85C0 on a slot holding
	//  args[0]. Ends with DecreaseStateMessageCount.
	static void State_7B8870(ScriptThread* thread, void* args)
	{
		if (thread)
		{
			uint32_t slotWord = args ? *(const uint32_t*)args : 0;
			Helper_7B85C0(thread, &slotWord);
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2C5 (@0x7B8720,
	//  objdump): journals 1; when params+0x08[args[0]] > 0
	//  (raw read) journals 1 twice more and assigns
	//  (that element - 1) back at args[0] (Global[216]
	//  operation 11), journals 1 a fourth time, and when the
	//  re-read element is 0 runs Helper_7B85C0 on args[0]
	//  (bailing on a set saved callstack ref); then journals
	//  0 twice and assigns the inner integer at
	//  params+0x04[0][args[0] - Common params+0x258] into
	//  params+0x04[0] at args[0] (Global[216] operation 11).
	//  Ends with DecreaseStateMessageCount.
	static void State_7B8720(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			DataType* const type58 = (DataType*)GlobalScriptsArray[58];
			DataType* const type216 = (DataType*)GlobalScriptsArray[216];
			const int arg0 = args ? (int)*(const uint32_t*)args : 0;

			node->_86B4B0(1);
			const int elem = (int)RawListElemWord(
				params[0x08 / sizeof(uint32_t)], arg0, type216);
			if (elem > 0)
			{
				node->_86B4B0(1);
				node->_86B4B0(1);
				ListAssignOp11(type216, arg0, (uint32_t)(elem - 1),
				               params[0x08 / sizeof(uint32_t)]);
				node->_86B4B0(1);
				const int elemNow = (int)RawListElemWord(
					params[0x08 / sizeof(uint32_t)], arg0, type216);
				if (elemNow == 0)
				{
					uint32_t slotWord = (uint32_t)arg0;
					ScriptThread::CurrentScriptNode = node;
					Helper_7B85C0(thread, &slotWord);
					if (!thread->HasCallStackRef())
					{
						node->_86B4B0(0);
						node->_86B4B0(0);
						const int base = (int)ParamWord(CommonScriptNode, 0x258);
						const uint32_t firstOuter = RawListElemWord(
							params[0x04 / sizeof(uint32_t)], 0, type58);
						const uint32_t result = RawListElemWord(
							firstOuter, arg0 - base, type216);
						ListAssignOp11(type216, arg0, result, firstOuter);
					}
				}
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: recursive sibling-walk helper @0x7B78C0
	//  (cdecl (thread, nodeSlot); called by Helper_7B88A0 on
	//  the current node's first child, objdump): returns on
	//  a null node word; when the node
	//  HasPropertyId(Cache params+0x144), reads its
	//  property-0x2A8 index and runs 38 unrolled entries
	//  (two passes of properties 1..0x11, 0x13, 0x12 at
	//  fields 0x00-0x12 and 0x13-0x25): journals 0, polls
	//  the property on the node, and assigns the poll into
	//  the inner list at params+0x04[property-0x2A8] at the
	//  field index (Global[216] operation 11, raw outer
	//  read each entry). Always recurses on the node's
	//  next sibling (node+0x34, m_NextSibling) with the
	//  entry CurrentScriptNode restored.
	static void Helper_7B78C0(ScriptThread* thread, uint32_t* nodeSlot)
	{
		if (!nodeSlot)
			return;
		Node* const node = (Node*)(uintptr_t)*nodeSlot;
		if (!node)
			return;

		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		const bool hasProperty =
			HasPropId_86A130(node, ParamWord(CacheScriptNode, 0x144)) != 0;
		if (hasProperty && savedCurrent && savedCurrent->m_Parameters)
		{
			uint32_t* const params = savedCurrent->m_Parameters;
			DataType* const type58 = (DataType*)GlobalScriptsArray[58];
			DataType* const type216 = (DataType*)GlobalScriptsArray[216];
			const int prop2A8 = (int)GetPropWord_86A6A0(node, 0x2A8);
			static const int kProperties[19] = {
				1, 2, 3, 4, 5, 6, 7, 8, 9, 0xa, 0xb, 0xc, 0xd, 0xe, 0xf, 0x10, 0x11, 0x13, 0x12,
			};
			for (int pass = 0; pass < 2; ++pass)
			{
				for (int i = 0; i < 19; ++i)
				{
					savedCurrent->_86B4B0(0);
					uint32_t poll = 0;
					PollWord_869E80(node, (uint32_t)kProperties[i], poll);
					const uint32_t outer = RawListElemWord(
						params[0x04 / sizeof(uint32_t)], prop2A8, type58);
					ListAssignOp11(type216, pass * 0x13 + i, poll, outer);
				}
			}
		}

		uint32_t nextWord = (uint32_t)(uintptr_t)node->m_NextSibling;
		ScriptThread::CurrentScriptNode = savedCurrent;
		Helper_7B78C0(thread, &nextWord);
	}

	//  Purpose: script-local helper @0x7B88A0 (cdecl
	//  (thread, 0); called by State_7B8AE0/State_7B8B50,
	//  objdump): builds an empty list(integer) (Global[216]
	//  ReturnNew @4C8A50), journals 0 and clears the
	//  params+0x04 list(list(integer)) (Global[58] operation
	//  3), journals 1 and clears the params+0x08 list(integer)
	//  (Global[216] operation 3), then once per Common
	//  params+0x25C count: clears the empty list, push_backs
	//  8 at the diagonal index and 2 elsewhere (operation 9
	//  per element), journals 0 and push_backs the empty list
	//  onto params+0x04, journals 1 and push_backs 0 onto
	//  params+0x08. Finally runs Helper_7B78C0 on the current
	//  node's first child (restoring the current node), and
	//  when no saved callstack ref is set runs Helper_7B85C0
	//  for each value from Common params+0x258 through the
	//  Common params+0x25C count-1; Deletes the empty list
	//  (Global[216] Delete @8718D0).
	static void Helper_7B88A0(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const type58 = (DataType*)GlobalScriptsArray[58];
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];

		uint32_t emptyList = 0;
		if (type216)
			type216->ReturnNew(&emptyList);

		node->_86B4B0(0);
		ListClear(type58, params[0x04 / sizeof(uint32_t)]);
		node->_86B4B0(1);
		ListClear(type216, params[0x08 / sizeof(uint32_t)]);

		const int count = (int)ParamWord(CommonScriptNode, 0x25C);
		for (int i = 0; i < count; ++i)
		{
			ListClear(type216, emptyList);
			for (int j = 0; j < count; ++j)
				ListPushBack(type216, j == i ? 8u : 2u, emptyList);
			node->_86B4B0(0);
			ListPushBack(type58, emptyList, params[0x04 / sizeof(uint32_t)]);
			node->_86B4B0(1);
			ListPushBack(type216, 0u, params[0x08 / sizeof(uint32_t)]);
		}

		{
			uint32_t firstWord = (uint32_t)(uintptr_t)node->m_FirstChild;
			ScriptThread::CurrentScriptNode = node;
			Helper_7B78C0(thread, &firstWord);
		}

		if (!thread || !thread->HasCallStackRef())
		{
			const int base = (int)ParamWord(CommonScriptNode, 0x258);
			for (int value = base;
			     value <= (int)ParamWord(CommonScriptNode, 0x25C) - 1; ++value)
			{
				uint32_t slotWord = (uint32_t)value;
				ScriptThread::CurrentScriptNode = node;
				Helper_7B85C0(thread, &slotWord);
				if (thread && thread->HasCallStackRef())
					break;
			}
		}

		if (type216)
			type216->Delete((char*)&emptyList);
	}

	//  Purpose: paired state for method 0x13A (@0x7B8AE0,
	//  objdump): journals 0xC, clears the params+0x34 entity
	//  list (Global65 operation 3), restores the current
	//  node and runs Helper_7B88A0; when no saved callstack
	//  ref is set, installs the Handler_7B7110 ->
	//  Handler_7B70C0 transition pair (@0x48CE10, field_4=0)
	//  on the current node with dummy GlobalScriptsArray[256]
	//  ([0xA3BBA4]). Ends with DecreaseStateMessageCount.
	static void State_7B8AE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0xC);
			ListClear((DataType*)GlobalScriptsArray[65],
			          params[0x34 / sizeof(uint32_t)]);
			ScriptThread::CurrentScriptNode = node;
			Helper_7B88A0(thread, 0);
			if (!thread->HasCallStackRef())
			{
				thread->StoreMethodInformation(&Handler_7B7110, 0, &Handler_7B70C0,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[256]);
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2BE (@0x7B8B50,
	//  objdump): runs Helper_7B88A0 (matrix rebuild). Ends
	//  with DecreaseStateMessageCount.
	static void State_7B8B50(ScriptThread* thread, void*)
	{
		if (thread)
			Helper_7B88A0(thread, 0);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E (@0x7B8B70,
	//  objdump): installs the Handler_7B70C0 -> Handler_7B8690
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[256]. Ends with
	//  DecreaseStateMessageCount.
	static void State_7B8B70(ScriptThread* thread, void*)
	{
		if (thread)
			thread->StoreMethodInformation(&Handler_7B70C0, -1, &Handler_7B8690,
			                               ScriptThread::CurrentScriptNode,
			                               (Scriptbaked*)GlobalScriptsArray[256]);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11F (@0x7B86F0,
	//  objdump): installs the Handler_7B8690 -> Handler_7B70C0
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[256]. Ends with
	//  DecreaseStateMessageCount.
	static void State_7B86F0(ScriptThread* thread, void*)
	{
		if (thread)
			thread->StoreMethodInformation(&Handler_7B8690, -1, &Handler_7B70C0,
			                               ScriptThread::CurrentScriptNode,
			                               (Scriptbaked*)GlobalScriptsArray[256]);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("target_system_factiontable", "Node", false, true);

		//  *(inst+0x60) = @0x7B7110 (verified registration,
		//  written before the first member in the binary
		//  Create @0x7B8BA0).
		inst->SetField60(&Handler_7B7110);
		inst->AddMember(0x6ab, nullptr, 0);
		inst->AddMember(0x9e6, nullptr, 0);
		inst->AddMember(0x874, (char*)"false", 0);
		inst->AddMember(0x904, (char*)"true", 0);
		inst->AddMember(0x905, (char*)"13", 0);
		inst->AddMember(0x90c, (char*)"false", 0);
		inst->AddMember(0x90d, nullptr, 0);
		inst->AddMember(0x906, (char*)"1", 0);
		inst->AddMember(0x907, (char*)"1", 0);
		inst->AddMember(0x908, (char*)"1", 0);
		inst->AddMember(0x909, (char*)"18", 0);
		inst->AddMember(0x90a, (char*)"false", 0);
		inst->AddMember(0x9e7, nullptr, 0);
		inst->AddMember(0x9e8, nullptr, 0);

		//  Method registrations in Create @0x7B8BA0
		//  (verified): 0x11E (thread @7B70C0, state
		//  @7B8B70), 0x11F (@7B8690/@7B86F0), 0x13A
		//  (@7B7110/@7B8AE0), 0x13C (@7B7110/@7B7190), 0x27A
		//  (@7B7110/@7B7350), 0x27D (@7B7110/@7B74C0), 0x2BE
		//  (@7B7110/@7B8B50), 0x2BF (@7B7110/@7B7210), 0x2C0
		//  (@7B7110/@7B72B0), 0x2C1 (@7B7630/@7B76A0), 0x2C2
		//  (@7B7630/@7B7700), 0x2C3 (@7B7630/@7B7810), 0x2C4
		//  (@7B7630/@7B7850), 0x2C5 (@7B7630/@7B8720), 0x2C6
		//  (@7B7630/@7B8870).
		inst->AddMethod(0x11e, &Handler_7B70C0, &State_7B8B70);
		inst->AddMethod(0x11f, &Handler_7B8690, &State_7B86F0);
		inst->AddMethod(0x13a, &Handler_7B7110, &State_7B8AE0);
		inst->AddMethod(0x13c, &Handler_7B7110, &State_7B7190);
		inst->AddMethod(0x27a, &Handler_7B7110, &State_7B7350);
		inst->AddMethod(0x27d, &Handler_7B7110, &State_7B74C0);
		inst->AddMethod(0x2be, &Handler_7B7110, &State_7B8B50);
		inst->AddMethod(0x2bf, &Handler_7B7110, &State_7B7210);
		inst->AddMethod(0x2c0, &Handler_7B7110, &State_7B72B0);
		inst->AddMethod(0x2c1, &Handler_7B7630, &State_7B76A0);
		inst->AddMethod(0x2c2, &Handler_7B7630, &State_7B7700);
		inst->AddMethod(0x2c3, &Handler_7B7630, &State_7B7810);
		inst->AddMethod(0x2c4, &Handler_7B7630, &State_7B7850);
		inst->AddMethod(0x2c5, &Handler_7B7630, &State_7B8720);
		inst->AddMethod(0x2c6, &Handler_7B7630, &State_7B8870);

		//  Local registrations in Create @0x7B8BA0
		//  (verified): (@7B7110, tINTEGER [0xA3CEB8]),
		//  (@7B7110, tEntity [0xA3CEE0]), (@7B7110, tINTEGER),
		//  (@7B7110, tINTEGER), (@7B70C0, null), (@7B8690,
		//  null), (@7B7630, tTRUTH [0xA3CEC4]), (@7B7630,
		//  tINTEGER).
		inst->AddLocal(&Handler_7B7110, tINTEGER);
		inst->AddLocal(&Handler_7B7110, tEntity);
		inst->AddLocal(&Handler_7B7110, tINTEGER);
		inst->AddLocal(&Handler_7B7110, tINTEGER);
		inst->AddLocal(&Handler_7B70C0, nullptr);
		inst->AddLocal(&Handler_7B8690, nullptr);
		inst->AddLocal(&Handler_7B7630, tTRUTH);
		inst->AddLocal(&Handler_7B7630, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

target_system_factiontable::Create();
