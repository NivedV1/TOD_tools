class target_system_database : public Scriptbaked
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
	//  first (target_ctrl PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll one script-entity property word
	//  (@0x86A6A0 GetScriptEntityPropertyValue) into a zeroed
	//  word (camera_system PollPropNode_86A6A0 precedent).
	static uint32_t GetPropWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: call a property setter (@0x86A6C0
	//  CallPropertySetter) on a node with one word of payload;
	//  null node is a port-side guard (native dereferences).
	static void CallSetter_86A6C0(Node* node, uint32_t propertyIndex, uint32_t value)
	{
		//  Registered-node guard: callers pass property-poll
		//  words reinterpreted as nodes (e.g. prop 0x69F read
		//  as an entity word); unregistered garbage (observed
		//  0xD0 live) must not be dereferenced.
		if (node && Node::IsLiveRegisteredNode(node))
			node->CallPropertySetter((unsigned short)propertyIndex, &value);
	}

	//  Purpose: add one script property (@0x869EA0
	//  AddScriptProperty) on a node; the inline native helper
	//  dereferences m_ScriptEntity->Script unchecked, so the
	//  null guards here are port-side (camera_basic_ai
	//  AddProp869EA0 precedent).
	static void AddProp_869EA0(Node* node, uint32_t propertyIndex, uint32_t value)
	{
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, &value);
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

	//  Purpose: raw list(entity) count for a native-layout list
	//  storage word: [storage+8] / elemSizeDwords (target_ctrl
	//  EntityListCount precedent). Used only by the
	//  journal-per-element loops whose native bodies read the
	//  count this way (@0x7B65B0/@0x7B6820/@0x7B6940).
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

	//  Purpose: pointer to the raw element slot at an index in
	//  a native-layout list storage word
	//  (buffer = [[storage+4]+4], slot = buffer +
	//  elemSize*index*4 bytes, target_ctrl EntityListElemWord
	//  precedent); null when any link is missing (port-side).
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

	//  Purpose: list(index) lookup of a value word in a
	//  list(entity) word via operation 7 on
	//  GlobalScriptsArray[65], repo pointer-array convention
	//  (global_prop_list State_6890B0 precedent); -1 when the
	//  type/list is missing (port-side guard).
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
	//  back (global_prop_list State_689060 precedent).
	static void ListPushBack(DataType* type, uint32_t value, uint32_t& listWord)
	{
		if (type)
		{
			int lw = (int)listWord;
			//  Op9 Clone reads the element type's Size dwords from
			//  the params array (native VM operand stack); size the
			//  placeholder to the element and zero-fill so complex
			//  element pushes do not over-read the stack array
			//  (BlockLoadListPushClone precedent in load_ctrl).
			const int elemSize = *(const int*)((const char*)type + 0x24);
			//  Port convention: {element words..., &handleWord at [1]};
			//  case 9 reads the handle pointer at p[1]. Keep the buffer
			//  sized to the element so the Clone cannot over-read.
			std::vector<int*> ppStorage(elemSize > 2 ? (size_t)elemSize : 2, nullptr);
			ppStorage[0] = (int*)(intptr_t)value;
			ppStorage[1] = &lw;
			type->PerformOperation(9, ppStorage.data());
			listWord = (uint32_t)lw;
		}
	}

	//  Purpose: erase the element at an index from a
	//  list(entity) word via operation 4 on
	//  GlobalScriptsArray[65], repo pointer-array convention
	//  (ScriptThread FilterListPair adaptation precedent).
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
	//  (target_ctrl ParamEntityListClear precedent).
	static void ListClear(DataType* type, uint32_t& listWord)
	{
		if (type && listWord)
		{
			int* pp[1] = {(int*)&listWord};
			type->PerformOperation(3, pp);
		}
	}

	//  Purpose: script-local helper @0x7B6790 (cdecl
	//  (thread, 0); called by State_7B6CE0). The GOG exe has the
	//  real body here (the old RELOADED dump had a SecuROM thunk
	//  `jmp *0x12AFE2C` at this VA): journals 0, then sweeps the
	//  params+0x04 entity list (raw count/elems): per element
	//  journals 0, polls property 6 on the element and
	//  AddScriptProperty(0xB, 1) on the poll-6 node, journals 0
	//  and recomputes the raw count each pass.
	static void Helper_7B6790(ScriptThread*, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		node->_86B4B0(0);
		int count = RawListCount(params[0x04 / sizeof(uint32_t)], list65);
		for (int i = 0; i < count; ++i)
		{
			Node* const elem = (Node*)(uintptr_t)RawListElemWord(
				params[0x04 / sizeof(uint32_t)], i, list65);
			uint32_t poll6 = 0;
			PollWord_869E80(elem, 6, poll6);
			AddProp_869EA0((Node*)(uintptr_t)poll6, 0xB, 1);
			node->_86B4B0(0);
			count = RawListCount(params[0x04 / sizeof(uint32_t)], list65);
		}
	}

	//  Purpose: park thread handler @0x7B5DA0 (field_60; thread
	//  handler for methods 0x13A/0x13C): no AdjustStackSize on
	//  state 0, states 1/2 gate pop(2), -1 pops the callstack
	//  without a stack-size decrement, gate result 1 returns,
	//  default pops; park epilogue (Handler_688F40 precedent
	//  in global_prop_list.h).
	static void Handler_7B5DA0(ScriptThread* thread)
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

	//  Purpose: sleep thread handler @0x7B5F70 (thread handler
	//  for method 0x11E): state 0 writes state 1 and sleeps
	//  -1.0 s (SetSleepTime @48F2E0); states 1/2 gate pop(2) --
	//  only a result of 1 returns quietly, every other path
	//  (including no saved ref) pops the callstack with no
	//  stack-size decrement (target_ctrl Handler_7ACA20 shape).
	static void Handler_7B5F70(ScriptThread* thread)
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

	//  Purpose: park thread handler @0x7B5FC0 (thread handler
	//  for methods 0x1F7/0x1F8/0x202/0x2C8-0x2CC): identical
	//  no-Adjust park shape to Handler_7B5DA0 (objdump
	//  @0x7B5FC0-@0x7B6024).
	static void Handler_7B5FC0(ScriptThread* thread)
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

	//  Purpose: dispatcher thread handler @0x7B6310 (thread
	//  handler for method 0x11F): state 0 writes state 1 and
	//  PushToCallStack (@48E700) Handler_7B5FC0 with argument
	//  count 0 on the current element's node and dummy
	//  GlobalScriptsArray[151] ([0xA3BA00]); states 1/2 gate
	//  pop(2) -- only a result of 1 returns, every other path
	//  pops the callstack with no stack-size decrement;
	//  default pops.
	static void Handler_7B6310(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_7B5FC0, 0,
			                        thread->GetCurrentStackElement()->m_NodePtr,
			                        (void*)GlobalScriptsArray[151]);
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

	//  Purpose: paired state for method 0x13C (@0x7B5E10,
	//  objdump): refreshes the params+0x04/+0x08 entity lists
	//  through FilterListPairEraseTaggedForUnload (@62F310)
	//  under the Common node (journals 0/1, each followed by a
	//  Global65 list Delete @8718D0 of the old list before the
	//  filtered clone is stored), then the params+0x24/+0x28
	//  node words through ClearNodePairIfTaggedForUnload
	//  (@629490, journals 8/9), then journals 4 and zeroes
	//  params+0x14; a set saved callstack ref after any step
	//  bails to the Decrease tail. Ends with
	//  DecreaseStateMessageCount. CurrentScriptNode is set to
	//  CommonScriptNode before each pair helper (native does
	//  so; the local node pointer is kept separately).
	static void State_7B5E10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			DataType* const listType = (DataType*)GlobalScriptsArray[65];

			auto refreshList = [&](int offset, int journal) {
				node->_86B4B0(journal);
				uint32_t pair[2] = {0, params[offset / sizeof(uint32_t)]};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
				node->_86B4B0(journal);
				if (listType)
					listType->Delete((char*)&params[offset / sizeof(uint32_t)]);
				params[offset / sizeof(uint32_t)] = pair[0];
			};
			auto refreshNode = [&](int offset, int journal) {
				uint32_t pair[2] = {0, params[offset / sizeof(uint32_t)]};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
				node->_86B4B0(journal);
				params[offset / sizeof(uint32_t)] = pair[0];
			};

			refreshList(0x04, 0);
			if (!thread->HasCallStackRef())
			{
				refreshList(0x08, 1);
				if (!thread->HasCallStackRef())
				{
					refreshNode(0x24, 8);
					if (!thread->HasCallStackRef())
					{
						refreshNode(0x28, 9);
						if (!thread->HasCallStackRef())
						{
							node->_86B4B0(4);
							params[0x14 / sizeof(uint32_t)] = 0;
						}
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: script-local helper @0x7B6060 (cdecl
	//  (thread, 0); called by State_7B63A0 and
	//  Helper_7B6640, objdump): journals 0, looks up
	//  params+0x24 in the params+0x04 entity list (Global65
	//  operation 7). Found: polls property 6 on params+0x24
	//  and Adds property 0xB=0 on the result node, then when
	//  params+0x24 HasPropertyId(Cache params+0xC8) journals 4
	//  and zeroes params+0x14. Not found: polls property 0 on
	//  params+0x24; on zero, reads its property 0x69F node and
	//  calls setter 0x4A=0 on it, polls property 1, and unless
	//  it is 7 triggers global script 0x2C7 on params+0x24
	//  (bailing on a set saved callstack ref); then, gated on
	//  HasPropertyId, journals 0, push_backs params+0x24 onto
	//  the params+0x04 list (operation 9), journals 4 and
	//  zeroes params+0x14.
	static void Helper_7B6060(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(0);
		const int index = List65IndexOf(params[0x24 / sizeof(uint32_t)],
		                                params[0x04 / sizeof(uint32_t)]);
		Node* const target = ParamNode(node, 0x24);
		if (index != -1)
		{
			uint32_t poll6 = 0;
			PollWord_869E80(target, 6, poll6);
			AddProp_869EA0((Node*)(uintptr_t)poll6, 0xB, 0);
			if (HasPropId_86A130(target, ParamWord(CacheScriptNode, 0xC8)) == 0)
				return;
			node->_86B4B0(4);
			params[0x14 / sizeof(uint32_t)] = 0;
			return;
		}

		uint32_t poll0 = 0;
		PollWord_869E80(target, 0, poll0);
		if (poll0 == 0)
		{
			const uint32_t prop69F = GetPropWord_86A6A0(target, 0x69F);
			CallSetter_86A6C0((Node*)(uintptr_t)prop69F, 0x4A, 0);

			uint32_t poll1 = 0;
			PollWord_869E80(target, 1, poll1);
			if (poll1 != 7)
			{
				if (target)
					target->TriggerGlobalScript(0x2c7, nullptr);
				if (thread->HasCallStackRef())
					return;
			}
		}

		if (HasPropId_86A130(target, ParamWord(CacheScriptNode, 0xC8)) == 0)
			return;
		node->_86B4B0(0);
		ListPushBack((DataType*)GlobalScriptsArray[65],
		             params[0x24 / sizeof(uint32_t)],
		             params[0x04 / sizeof(uint32_t)]);
		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] = 0;
	}

	//  Purpose: script-local helper @0x7B6200 (cdecl
	//  (thread, 0); called by State_7B63E0, objdump):
	//  journals 0, looks up params+0x28 in the params+0x04
	//  entity list (Global65 operation 7); on an index > 0
	//  journals 0, erases that index (operation 4), journals 4
	//  and zeroes params+0x14.
	static void Helper_7B6200(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(0);
		const int index = List65IndexOf(params[0x28 / sizeof(uint32_t)],
		                                params[0x04 / sizeof(uint32_t)]);
		if (index <= 0)
			return;
		node->_86B4B0(0);
		List65Erase(index, params[0x04 / sizeof(uint32_t)]);
		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] = 0;
		(void)thread;
	}

	//  Purpose: recursive subtree helper @0x7B6280
	//  (cdecl (thread, nodeSlot); objdump): walks the node's
	//  first-child/next-sibling chain (@0x7B62A0 loop over
	//  +0x44/+0x34), recursing into each child with
	//  CurrentScriptNode restored to the saved node, bailing
	//  on a set saved callstack ref; then, when the node
	//  HasPropertyId(Cache params+0xC8), sets its user type
	//  (@48F390/@48F3A0) bit 0x40. No direct caller exists in
	//  the unpacked text (only its own recursive call), so it
	//  is kept decoded here for completeness; it is not
	//  registered. Null guards are port-side.
	static void Helper_7B6280(ScriptThread* thread, uint32_t* nodeSlot)
	{
		if (!thread || !nodeSlot)
			return;
		Node* const node = (Node*)(uintptr_t)nodeSlot[0];
		if (!node)
			return;
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
		{
			uint32_t childSlot = (uint32_t)(uintptr_t)child;
			ScriptThread::CurrentScriptNode = savedCurrent;
			Helper_7B6280(thread, &childSlot);
			if (thread->HasCallStackRef())
				return;
		}
		if (HasPropId_86A130(node, ParamWord(CacheScriptNode, 0xC8)) != 0)
			node->SetUserType(node->GetUserType() | 0x40);
	}

	//  Purpose: script-local helper @0x7B6450 (cdecl
	//  (thread, 0); called by State_7B6C60, objdump): builds an
	//  empty entity list (Global65 ReturnNew @4C8A50) and a
	//  zeroed s_target_cache_info struct (Global[107]
	//  ReturnNew @87AE70; the repo StructType has no
	//  ReturnNew, so a zeroed 3-dword buffer is modelled
	//  here, master_control WaitingStruct precedent), journals
	//  2 and clears the params+0x0C list(list(entity)) via
	//  Global[203] operation 3, journals 3 and clears the
	//  params+0x10 list(s_target_cache_info) via Global[345]
	//  operation 3, then once per Common params+0x25C count:
	//  journals 2, push_backs the empty list onto params+0x0C
	//  (operation 9), resets the struct to {0,-1,-1}
	//  (Valid/Type/Relation), journals 3 and push_backs it
	//  onto params+0x10. Finally Deletes the empty list
	//  (@8718D0) and the struct slot (@87AE10; delete[]-modelled
	//  buffer needs no free, the type Delete is called for
	//  fidelity).
	static void Helper_7B6450(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list203 = (DataType*)GlobalScriptsArray[203];
		DataType* const list345 = (DataType*)GlobalScriptsArray[345];
		DataType* const struct107 = (DataType*)GlobalScriptsArray[107];

		uint32_t emptyList = 0;
		if (list65)
			list65->ReturnNew(&emptyList);
		uint32_t structBuf[3] = {0, 0, 0};
		uint32_t structWord = (uint32_t)(uintptr_t)structBuf;

		node->_86B4B0(2);
		ListClear(list203, params[0x0C / sizeof(uint32_t)]);
		node->_86B4B0(3);
		ListClear(list345, params[0x10 / sizeof(uint32_t)]);

		const int count = (int)ParamWord(CommonScriptNode, 0x25C);
		for (int i = 0; i < count; ++i)
		{
			node->_86B4B0(2);
			ListPushBack(list203, emptyList, params[0x0C / sizeof(uint32_t)]);
			structBuf[0] = 0;
			structBuf[1] = (uint32_t)-1;
			structBuf[2] = (uint32_t)-1;
			node->_86B4B0(3);
			ListPushBack(list345, structWord, params[0x10 / sizeof(uint32_t)]);
		}

		if (list65)
			list65->Delete((char*)&emptyList);
		//  Delete takes the record itself (struct records are stored
		//  inline in the port), not the slot word that points at it.
		if (struct107)
			struct107->Delete((char*)structBuf);
		(void)thread;
	}

	//  Purpose: script-local helper @0x7B65B0 (cdecl
	//  (thread, 0); called by State_7B6C60/State_7B6CC0,
	//  objdump): journals 0, journals 0 once per element of
	//  the params+0x04 entity list (raw count), journals 0
	//  again, clears that list (Global65 operation 3),
	//  journals 0xD and zeroes params+0x38.
	static void Helper_7B65B0(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		node->_86B4B0(0);
		const int count = RawListCount(params[0x04 / sizeof(uint32_t)], list65);
		for (int i = 0; i < count; ++i)
			node->_86B4B0(0);
		node->_86B4B0(0);
		ListClear(list65, params[0x04 / sizeof(uint32_t)]);
		node->_86B4B0(0xD);
		params[0x38 / sizeof(uint32_t)] = 0;
		(void)thread;
	}

	//  Purpose: script-local helper @0x7B6640 (cdecl
	//  (thread, 0); called by State_7B6D20, objdump): runs
	//  Helper_7B6060, bails on a set saved callstack ref;
	//  journals 0, looks up params+0x28 in the params+0x04
	//  list (operation 7); polls property 0 on that element
	//  -- on zero, journals 0, calls setter 0x4A=1 on its
	//  property-0x69F node, journals 0 and triggers global
	//  script 0x2C7 on the element with a zeroed argument
	//  word (bailing on a set saved callstack ref); then
	//  journals 0 and erases the element (operation 4).
	static void Helper_7B6640(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		Helper_7B6060(thread, 0);
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(0);
		const int index = List65IndexOf(params[0x28 / sizeof(uint32_t)],
		                                params[0x04 / sizeof(uint32_t)]);
		Node* const elem = (Node*)(uintptr_t)RawListElemWord(
			params[0x04 / sizeof(uint32_t)], index, list65);
		uint32_t poll0 = 0;
		PollWord_869E80(elem, 0, poll0);
		if (poll0 == 0)
		{
			node->_86B4B0(0);
			const uint32_t prop69F = GetPropWord_86A6A0(elem, 0x69F);
			CallSetter_86A6C0((Node*)(uintptr_t)prop69F, 0x4A, 1);
			node->_86B4B0(0);
			uint32_t triggerArg = 0;
			if (elem)
				elem->TriggerGlobalScript(0x2c7, &triggerArg);
			if (thread->HasCallStackRef())
				return;
		}
		node->_86B4B0(0);
		List65Erase(index, params[0x04 / sizeof(uint32_t)]);
	}

	//  Purpose: script-local helper @0x7B6820 (cdecl
	//  (thread, 0); called by State_7B6D00, objdump): sweeps
	//  the params+0x04 entity list (raw count/elems):
	//  journals 0, polls property 6 on the element then
	//  property 0xB on the property-6 node; on a nonzero
	//  property 0xB it journals 0, repeats the property-6
	//  poll, AddScriptProperty(0xB, 0) on it, journals 0,
	//  erases the element (operation 4), journals 4 and
	//  zeroes params+0x14 without advancing the index;
	//  otherwise advances. Journals 0 at the loop tail and
	//  recomputes the raw count each pass.
	static void Helper_7B6820(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		node->_86B4B0(0);
		int count = RawListCount(params[0x04 / sizeof(uint32_t)], list65);
		int index = 0;
		while (index < count)
		{
			node->_86B4B0(0);
			Node* const elem = (Node*)(uintptr_t)RawListElemWord(
				params[0x04 / sizeof(uint32_t)], index, list65);
			uint32_t poll6 = 0;
			PollWord_869E80(elem, 6, poll6);
			uint32_t pollB = 0;
			PollWord_869E80((Node*)(uintptr_t)poll6, 0xB, pollB);
			if (pollB != 0)
			{
				node->_86B4B0(0);
				uint32_t poll6b = 0;
				PollWord_869E80(elem, 6, poll6b);
				AddProp_869EA0((Node*)(uintptr_t)poll6b, 0xB, 0);
				node->_86B4B0(0);
				List65Erase(index, params[0x04 / sizeof(uint32_t)]);
				node->_86B4B0(4);
				params[0x14 / sizeof(uint32_t)] = 0;
			}
			else
			{
				++index;
			}
			node->_86B4B0(0);
			count = RawListCount(params[0x04 / sizeof(uint32_t)], list65);
		}
		(void)thread;
	}

	//  Purpose: script-local helper @0x7B6940 (cdecl
	//  (thread, 0); called by State_7B6D70, objdump) --
	//  DOCUMENTED STRUCTURAL SKELETON of a large native body
	//  (~0x320 bytes): the cache-hit/initialise skeleton and
	//  the tail sweep journals, property polls, mask tests
	//  and final cache stores below are decoded from objdump;
	//  the nested list(list(entity)) Global[203] /
	//  list(s_target_cache_info) Global[345] /
	//  list(list(integer)) Global[58] element accesses are
	//  modelled with the native raw storage layout
	//  (RawListElemPtr precedent), which the repo ListType
	//  storage does not reproduce, so those accesses are
	//  guarded and may no-op on repo lists -- a deeper pass
	//  with repo list operations is still needed for exact
	//  element semantics. Skeleton: when params+0x14 is zero,
	//  clears Valid (@+0) of every cache entry
	//  (journalling 3 per entry, count = Common
	//  params+0x25C), journals 4 and sets params+0x14=1.
	//  Mid: journals 3 per field and returns on a cache hit
	//  (entry at params+0x30 has Valid!=0, Type (@+4) ==
	//  params+0x2C and Relation (@+8) == params+0x34).
	//  Tail: journals 2, clears the params+0x0C inner list at
	//  index params+0x30 (Global65 operation 3), polls
	//  property 7 on the parent node, journals 0, then sweeps
	//  the params+0x04 list: element accepted when
	//  (params+0x2C & poll6Node params+0x0C) != 0, the
	//  poll-7 node's params+0x04 nested integer at
	//  (params+0x30, property-0x2A8 of the element) satisfies
	//  (params+0x34 & inner) != 0 (journalling 0 on the
	//  poll-7 node), and the element IsDisabled (@88C8D0) is
	//  false; accepted elements are push_back'd (operation 9)
	//  onto the params+0x0C inner list after journal 2.
	//  Journals 0 per element. Finally journals 3 three times
	//  storing Valid=1, Type=params+0x2C, Relation=params+0x34
	//  into the params+0x30 cache entry.
	static void Helper_7B6940(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list58 = (DataType*)GlobalScriptsArray[58];
		DataType* const list203 = (DataType*)GlobalScriptsArray[203];
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];
		DataType* const list345 = (DataType*)GlobalScriptsArray[345];
		auto cacheElem = [&](int idx) -> uint32_t* {
			return RawListElemPtr(params[0x10 / sizeof(uint32_t)], idx, list345);
		};
		const int cacheIndex = (int)params[0x30 / sizeof(uint32_t)];

		if (params[0x14 / sizeof(uint32_t)] == 0)
		{
			const int count = (int)ParamWord(CommonScriptNode, 0x25C);
			for (int i = 0; i < count; ++i)
			{
				node->_86B4B0(3);
				uint32_t* const elem = cacheElem(i);
				if (elem)
					elem[0] = 0;
			}
			node->_86B4B0(4);
			params[0x14 / sizeof(uint32_t)] = 1;
		}

		bool cacheHit = false;
		bool cacheMiss = false;
		node->_86B4B0(3);
		{
			uint32_t* const elem = cacheElem(cacheIndex);
			if (!elem || elem[0] == 0)
				cacheMiss = true;
		}
		if (!cacheMiss)
		{
			node->_86B4B0(3);
			uint32_t* const elem = cacheElem(cacheIndex);
			if (!elem || (int)elem[1] != (int)params[0x2C / sizeof(uint32_t)])
				cacheMiss = true;
		}
		if (!cacheMiss)
		{
			node->_86B4B0(3);
			uint32_t* const elem = cacheElem(cacheIndex);
			if (elem && (int)elem[2] == (int)params[0x34 / sizeof(uint32_t)])
				cacheHit = true;
			else
				cacheMiss = true;
		}
		if (cacheHit)
			return;

		node->_86B4B0(2);
		{
			uint32_t* const slot = RawListElemPtr(
				params[0x0C / sizeof(uint32_t)], cacheIndex, list203);
			if (slot)
			{
				uint32_t inner = *slot;
				ListClear(list65, inner);
				*slot = inner;
			}
		}
		uint32_t poll7 = 0;
		PollWord_869E80(node->m_Parent, 7, poll7);
		node->_86B4B0(0);

		Node* const poll7Node = (Node*)(uintptr_t)poll7;
		int count = RawListCount(params[0x04 / sizeof(uint32_t)], list65);
		for (int i = 0; i < count; )
		{
			const uint32_t elemWord = RawListElemWord(
				params[0x04 / sizeof(uint32_t)], i, list65);
			Node* const elem = (Node*)(uintptr_t)elemWord;
			uint32_t poll6 = 0;
			PollWord_869E80(elem, 6, poll6);
			const uint32_t maskWord = ParamWord((Node*)(uintptr_t)poll6, 0x0C);
			if (((int)params[0x2C / sizeof(uint32_t)] & (int)maskWord) != 0)
			{
				if (poll7Node)
					poll7Node->_86B4B0(0);
				const uint32_t prop2A8 = GetPropWord_86A6A0(elem, 0x2A8);
				uint32_t innerInt = 0;
				bool haveInner = false;
				{
					uint32_t* const outerSlot = RawListElemPtr(
						ParamWord(poll7Node, 0x04), cacheIndex, list58);
					if (outerSlot)
					{
						innerInt = RawListElemWord(*outerSlot, (int)prop2A8, list216);
						haveInner = true;
					}
				}
				if (haveInner &&
				    (((int)params[0x34 / sizeof(uint32_t)] & (int)innerInt) != 0))
				{
					bool disabled = false;
					if (elem)
						elem->IsDisabled(&disabled);
					if (!disabled)
					{
						node->_86B4B0(2);
						uint32_t* const slot = RawListElemPtr(
							params[0x0C / sizeof(uint32_t)], cacheIndex, list203);
						if (slot)
						{
							uint32_t inner = *slot;
							ListPushBack(list65, elemWord, inner);
							*slot = inner;
						}
					}
				}
			}
			node->_86B4B0(0);
			++i;
			count = RawListCount(params[0x04 / sizeof(uint32_t)], list65);
		}

		node->_86B4B0(3);
		if (uint32_t* const elem = cacheElem(cacheIndex))
			elem[0] = 1;
		node->_86B4B0(3);
		if (uint32_t* const elem = cacheElem(cacheIndex))
			elem[1] = params[0x2C / sizeof(uint32_t)];
		node->_86B4B0(3);
		if (uint32_t* const elem = cacheElem(cacheIndex))
			elem[2] = params[0x34 / sizeof(uint32_t)];
		(void)thread;
	}

	//  Purpose: paired state for method 0x11E (@0x7B6420,
	//  objdump): installs the Handler_7B5F70 -> Handler_7B6310
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[151] ([0xA3BA00]).
	//  Ends with DecreaseStateMessageCount.
	static void State_7B6420(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7B5F70, -1, &Handler_7B6310,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[151]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11F (@0x7B6370,
	//  objdump): installs the Handler_7B6310 -> Handler_7B5F70
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[151]. Ends with
	//  DecreaseStateMessageCount.
	static void State_7B6370(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7B6310, -1, &Handler_7B5F70,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[151]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x7B6C60,
	//  objdump): runs Helper_7B6450 (list/struct rebuild),
	//  then, gated on a set saved callstack ref, restores the
	//  current node and runs Helper_7B65B0 (list clear); when
	//  still ungated, installs the Handler_7B5DA0 ->
	//  Handler_7B5F70 transition pair (@0x48CE10, field_4=0)
	//  on the current node with dummy GlobalScriptsArray[151].
	//  Ends with DecreaseStateMessageCount.
	static void State_7B6C60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (thread)
			Helper_7B6450(thread, 0);
		if (thread && !thread->HasCallStackRef())
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_7B65B0(thread, 0);
			if (!thread->HasCallStackRef())
			{
				thread->StoreMethodInformation(&Handler_7B5DA0, 0, &Handler_7B5F70,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[151]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1F7 (@0x7B63A0,
	//  objdump): journals 8, stores args[0] into
	//  params+0x24, restores the current node and runs
	//  Helper_7B6060. Ends with DecreaseStateMessageCount.
	static void State_7B63A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(8);
			node->m_Parameters[0x24 / sizeof(uint32_t)] = args ? *(const uint32_t*)args : 0;
			ScriptThread::CurrentScriptNode = node;
		}
		if (thread)
			Helper_7B6060(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1F8 (@0x7B6030,
	//  objdump): journals 4 and zeroes params+0x14. Ends with
	//  DecreaseStateMessageCount.
	static void State_7B6030(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(4);
			node->m_Parameters[0x14 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x202 (@0x7B63E0,
	//  objdump): journals 9, stores args[0] into
	//  params+0x28, restores the current node and runs
	//  Helper_7B6200. Ends with DecreaseStateMessageCount.
	static void State_7B63E0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(9);
			node->m_Parameters[0x28 / sizeof(uint32_t)] = args ? *(const uint32_t*)args : 0;
			ScriptThread::CurrentScriptNode = node;
		}
		if (thread)
			Helper_7B6200(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2C8 (@0x7B6CC0,
	//  objdump): runs Helper_7B65B0 (journal-per-element +
	//  list clear). Ends with DecreaseStateMessageCount.
	static void State_7B6CC0(ScriptThread* thread, void*)
	{
		if (thread)
			Helper_7B65B0(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2C9 (@0x7B6CE0,
	//  objdump): runs Helper_7B6790 (mark each list element's
	//  property-6 node with property 0xB=1). Ends with
	//  DecreaseStateMessageCount.
	static void State_7B6CE0(ScriptThread* thread, void*)
	{
		if (thread)
			Helper_7B6790(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2CA (@0x7B6D00,
	//  objdump): runs Helper_7B6820 (list sweep/erase). Ends
	//  with DecreaseStateMessageCount.
	static void State_7B6D00(ScriptThread* thread, void*)
	{
		if (thread)
			Helper_7B6820(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2CB (@0x7B6D20,
	//  objdump): journals 8, stores args[0] into params+0x24,
	//  journals 9, stores args[1] into params+0x28, restores
	//  the current node and runs Helper_7B6640. Ends with
	//  DecreaseStateMessageCount.
	static void State_7B6D20(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			const uint32_t* const argWords = (const uint32_t*)args;
			node->_86B4B0(8);
			params[0x24 / sizeof(uint32_t)] = args ? argWords[0] : 0;
			node->_86B4B0(9);
			params[0x28 / sizeof(uint32_t)] = args ? argWords[1] : 0;
			ScriptThread::CurrentScriptNode = node;
		}
		if (thread)
			Helper_7B6640(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2CC (@0x7B6D70,
	//  objdump): ProfileBegin (@484F50 on tBuiltin) with
	//  {"query target list", 1}, journals 0xA/0xB/0xC storing
	//  args[0..2] into params+0x2C/+0x30/+0x34,
	//  restores the current node and runs Helper_7B6940;
	//  when no saved callstack ref is set, ProfileEnd
	//  (@484F60) with the same buffer. Ends with
	//  DecreaseStateMessageCount.
	static void State_7B6D70(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			const uint32_t* const argWords = (const uint32_t*)args;
			int profileBuf[2] = {(int)(uintptr_t)"query target list", 1};
			if (tBuiltin)
				tBuiltin->ProfileBegin(profileBuf);
			node->_86B4B0(0xA);
			params[0x2C / sizeof(uint32_t)] = args ? argWords[0] : 0;
			node->_86B4B0(0xB);
			params[0x30 / sizeof(uint32_t)] = args ? argWords[1] : 0;
			node->_86B4B0(0xC);
			params[0x34 / sizeof(uint32_t)] = args ? argWords[2] : 0;
			ScriptThread::CurrentScriptNode = node;
		}
		if (thread)
			Helper_7B6940(thread, 0);
		if (thread && !thread->HasCallStackRef())
		{
			int profileBuf[2] = {(int)(uintptr_t)"query target list", 1};
			if (tBuiltin)
				tBuiltin->ProfileEnd(profileBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("target_system_database", "Node", false, true);

		inst->AddMember(0x9e4, nullptr, 0);
		inst->AddMember(0x9fe, nullptr, 0);
		inst->AddMember(0x9ff, nullptr, 0);
		inst->AddMember(0xa00, nullptr, 0);
		inst->AddMember(0x903, (char*)"false", 0);
		inst->AddMember(0xa01, (char*)"-1", 0);
		inst->AddMember(0xa02, (char*)"-1", 0);
		inst->AddMember(0xa03, (char*)"-1", 0);
		inst->AddMember(0xa04, nullptr, 0);
		inst->AddMember(0xa05, nullptr, 0);
		inst->AddMember(0xa06, nullptr, 0);
		inst->AddMember(0xa07, nullptr, 0);
		inst->AddMember(0xa08, nullptr, 0);
		inst->AddMember(0xa09, (char*)"0", 0);
		inst->AddMember(0xa0a, (char*)"0", 0);
		//  *(inst+0x60) = @0x7B5DA0 (verified registration).
		inst->SetField60(&Handler_7B5DA0);

		//  Method registrations in Create (verified): 0x11E
		//  (thread @7B5F70, state @7B6420), 0x11F
		//  (@7B6310/@7B6370), 0x13A (@7B5DA0/@7B6C60), 0x13C
		//  (@7B5DA0/@7B5E10), 0x1F7 (@7B5FC0/@7B63A0), 0x1F8
		//  (@7B5FC0/@7B6030), 0x202 (@7B5FC0/@7B63E0), 0x2C8
		//  (@7B5FC0/@7B6CC0), 0x2C9 (@7B5FC0/@7B6CE0), 0x2CA
		//  (@7B5FC0/@7B6D00), 0x2CB (@7B5FC0/@7B6D20), 0x2CC
		//  (@7B5FC0/@7B6D70).
		inst->AddMethod(0x11e, &Handler_7B5F70, &State_7B6420);
		inst->AddMethod(0x11f, &Handler_7B6310, &State_7B6370);
		inst->AddMethod(0x13a, &Handler_7B5DA0, &State_7B6C60);
		inst->AddMethod(0x13c, &Handler_7B5DA0, &State_7B5E10);
		inst->AddMethod(0x1f7, &Handler_7B5FC0, &State_7B63A0);
		inst->AddMethod(0x1f8, &Handler_7B5FC0, &State_7B6030);
		inst->AddMethod(0x202, &Handler_7B5FC0, &State_7B63E0);
		inst->AddMethod(0x2c8, &Handler_7B5FC0, &State_7B6CC0);
		inst->AddMethod(0x2c9, &Handler_7B5FC0, &State_7B6CE0);
		inst->AddMethod(0x2ca, &Handler_7B5FC0, &State_7B6D00);
		inst->AddMethod(0x2cb, &Handler_7B5FC0, &State_7B6D20);
		inst->AddMethod(0x2cc, &Handler_7B5FC0, &State_7B6D70);

		//  Local registrations in Create (verified, all null):
		//  (@7B5DA0), (@7B5F70), (@7B6310), (@7B5FC0).
		inst->AddLocal(&Handler_7B5DA0, nullptr);
		inst->AddLocal(&Handler_7B5F70, nullptr);
		inst->AddLocal(&Handler_7B6310, nullptr);
		inst->AddLocal(&Handler_7B5FC0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

target_system_database::Create();
